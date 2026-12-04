//=============================================================================
// File: WebConfigServer.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "WebConfigServer.h"

#include <stdio.h>
#include <WiFi.h>

#include "Version.h"
#include "ProfileManager.h"
#include "ActionCodec.h"
#include "HidCodes.h"
#include "HIDManager.h"
#include "BatteryMonitor.h"
#include "Buzzer.h"
#include "Settings.h"
#include "Logger.h"
#include "Events.h"

WebConfigServer WebConfigServerInstance;

namespace
{
    // Column order of the per-encoder table: Turn Left before Turn Right.
    // The field suffixes are unchanged since v0.3 ("cw" = clockwise = Turn
    // Right).
    struct EventColumn
    {
        const char* label;
        const char* fieldSuffix;
        uint8_t     slot;
    };

    const EventColumn EVENT_COLUMNS[EVENTS_PER_ENCODER] =
    {
        { "Turn Left",   "ccw", SLOT_TURN_LEFT  },
        { "Turn Right",  "cw",  SLOT_TURN_RIGHT },
        { "Short Press", "sp",  SLOT_SHORT      },
        { "Long Press",  "lp",  SLOT_LONG       },
    };

    const char STYLE[] =
        "body{font-family:sans-serif;max-width:980px;margin:16px auto;padding:0 12px;color:#222;}"
        "nav{margin-bottom:12px;}nav a{margin-right:6px;}"
        "table{border-collapse:collapse;width:100%;margin-bottom:12px;}"
        "th,td{border:1px solid #ccc;padding:5px;text-align:left;font-size:0.92em;vertical-align:top;}"
        "th{background:#eee;}"
        "input[type=text]{width:100%;box-sizing:border-box;font-size:0.95em;font-family:monospace;}"
        "input[type=number]{width:6em;}"
        ".btn{display:inline-block;padding:7px 13px;margin:3px 3px 3px 0;background:#2b6cb0;color:#fff;"
        "text-decoration:none;border-radius:4px;border:none;font-size:1em;cursor:pointer;}"
        ".btn.grey{background:#718096;}.btn.red{background:#c53030;}.btn.on{background:#22543d;}"
        ".active{font-weight:bold;color:#2b6cb0;}"
        "code{background:#f0f0f0;padding:1px 4px;border-radius:3px;}"
        ".hint{font-size:0.9em;color:#444;}"
        ".err{color:#c53030;font-size:0.85em;}"
        ".ok{background:#e6ffed;border:1px solid #9ae6b4;padding:6px 10px;margin:8px 0;}"
        ".bad{background:#fff5f5;border:1px solid #feb2b2;padding:6px 10px;margin:8px 0;}"
        "td.e{border-color:#c53030;}";

    String htmlEscape(const String& in)
    {
        String outText;
        outText.reserve(in.length() + 8);

        for (unsigned int i = 0; i < in.length(); i++)
        {
            const char c = in[i];
            switch (c)
            {
                case '&':  outText += "&amp;";  break;
                case '<':  outText += "&lt;";   break;
                case '>':  outText += "&gt;";   break;
                case '\'': outText += "&#39;";  break;
                case '"':  outText += "&quot;"; break;
                default:   outText += c;        break;
            }
        }
        return outText;
    }

    String hex2(uint16_t v)
    {
        char buf[8];
        snprintf(buf, sizeof(buf), v > 0xFF ? "0x%03X" : "0x%02X", v);
        return String(buf);
    }

    String selectNumber(const String& name, uint8_t from, uint8_t to, uint8_t selected, const char* prefix)
    {
        String s = "<select name='" + name + "'>";
        for (uint8_t v = from; v <= to; v++)
        {
            s += "<option value='" + String(v) + "'";
            if (v == selected)
            {
                s += " selected";
            }
            s += ">";
            s += prefix;
            s += String(v);
            s += "</option>";
        }
        s += "</select>";
        return s;
    }

    String checkbox(const char* name, bool checked)
    {
        String s = "<input type='checkbox' name='";
        s += name;
        s += "' value='1'";
        if (checked)
        {
            s += " checked";
        }
        s += ">";
        return s;
    }

    String numberInput(const char* name, long value, long minValue, long maxValue)
    {
        return String("<input type='number' name='") + name + "' value='" + String(value) +
               "' min='" + String(minValue) + "' max='" + String(maxValue) + "'>";
    }
}

//=============================================================================
// AP lifecycle
//=============================================================================

void WebConfigServer::begin()
{
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);

    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/activate", HTTP_POST, [this]() { handleActivate(); });
    server.on("/profile", HTTP_GET, [this]() { handleProfileGet(); });
    server.on("/profile", HTTP_POST, [this]() { handleProfileSave(); });
    server.on("/reset", HTTP_POST, [this]() { handleProfileReset(); });
    server.on("/macros", HTTP_GET, [this]() { handleMacrosGet(); });
    server.on("/macros", HTTP_POST, [this]() { handleMacrosSave(); });
    server.on("/settings", HTTP_GET, [this]() { handleSettingsGet(); });
    server.on("/settings", HTTP_POST, [this]() { handleSettingsSave(); });
    server.on("/settings/reset", HTTP_POST, [this]() { handleSettingsReset(); });
    server.on("/buzzertest", HTTP_POST, [this]() { handleBuzzerTest(); });
    server.on("/help", HTTP_GET, [this]() { handleHelp(); });
    server.onNotFound([this]() { handleNotFound(); });

    server.begin();

    apStartTime = millis();
    apActive = true;
    timeoutElapsed = false;

    char buf[96];
    snprintf(buf, sizeof(buf), "Config AP \"%s\" is up - connect and open http://%s/ to configure.",
             AP_SSID, WiFi.softAPIP().toString().c_str());
    LoggerInstance.info(buf);
}

bool WebConfigServer::isApActive() const
{
    return apActive;
}

uint8_t WebConfigServer::clientCount() const
{
    if (!apActive)
    {
        return 0;
    }

    return static_cast<uint8_t>(WiFi.softAPgetStationNum());
}

void WebConfigServer::update()
{
    if (!apActive)
    {
        return;
    }

    server.handleClient();

    const uint8_t timeoutMinutes = SettingsInstance.get().apTimeoutMinutes;

    if (timeoutMinutes == 0)
    {
        timeoutElapsed = false; // "never switch off"
        return;
    }

    const uint32_t elapsed = millis() - apStartTime;

    if (!timeoutElapsed && elapsed >= static_cast<uint32_t>(timeoutMinutes) * 60UL * 1000UL)
    {
        timeoutElapsed = true;
        LoggerInstance.info("Config AP timeout reached; will shut down once no client is connected.");
    }

    if (timeoutElapsed && WiFi.softAPgetStationNum() == 0)
    {
        shutdownAP();
    }
}

void WebConfigServer::shutdownAP()
{
    server.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    apActive = false;

    LoggerInstance.info("Config AP turned off.");
}

//=============================================================================
// Page helpers
//=============================================================================

void WebConfigServer::emit(const String& text)
{
    out += text;
    if (out.length() > 2048)
    {
        flushOut();
    }
}

void WebConfigServer::emit(const char* text)
{
    out += text;
    if (out.length() > 2048)
    {
        flushOut();
    }
}

void WebConfigServer::flushOut()
{
    if (out.length() > 0)
    {
        server.sendContent(out);
        out = "";
    }
}

void WebConfigServer::pageBegin(const char* title, const char* activeNav)
{
    out = "";
    out.reserve(2600);

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", "");

    emit("<!DOCTYPE html><html><head><meta charset='utf-8'>"
         "<meta name='viewport' content='width=device-width, initial-scale=1'><title>");
    emit(htmlEscape(title));
    emit("</title><style>");
    emit(STYLE);
    emit("</style></head><body><nav>");

    struct NavItem { const char* href; const char* label; };
    const NavItem nav[] =
    {
        { "/",         "Home" },
        { "/macros",   "Macros" },
        { "/settings", "Settings" },
        { "/help",     "Key map &ndash; HELP" },
    };

    for (const NavItem& item : nav)
    {
        emit("<a class='btn");
        emit(strcmp(item.href, activeNav) == 0 ? "" : " grey");
        emit("' href='");
        emit(item.href);
        emit("'>");
        emit(item.label);
        emit("</a>");
    }

    emit("</nav><h2>");
    emit(htmlEscape(title));
    emit("</h2>");
}

void WebConfigServer::pageEnd()
{
    emit("<p class='hint'>" PROJECT_NAME " " PROJECT_VERSION " (" PROJECT_COMMIT ")</p></body></html>");
    flushOut();
    server.sendContent("");
}

void WebConfigServer::redirect(const String& location)
{
    server.sendHeader("Location", location);
    server.send(303, "text/plain", "");
}

int WebConfigServer::profileIndexFromRequest(bool& ok) const
{
    ok = false;

    if (!server.hasArg("profile"))
    {
        return 0;
    }

    const int p = server.arg("profile").toInt();

    if (p < 0 || p >= PROFILE_COUNT)
    {
        return 0;
    }

    ok = true;
    return p;
}

//=============================================================================
// Home
//=============================================================================

void WebConfigServer::handleRoot()
{
    pageBegin("SDR Maestro", "/");

    emit("<table><tr><th style='width:30%'>Output</th><td>");

    if (HIDManagerInstance.isUsbConnected())
    {
        emit("USB HID (cable attached)");
    }
    else if (HIDManagerInstance.isBleConnected())
    {
        emit("Bluetooth (host connected)");
    }
    else
    {
        emit("waiting for a host &ndash; Bluetooth advertising as \"SDR Maestro\"");
    }

    if (!HIDManagerInstance.isUsbAvailable())
    {
        emit("<br><span class='hint'>USB HID not built in (USB Mode = Hardware CDC and JTAG)</span>");
    }

    emit("</td></tr><tr><th>Battery</th><td>");

    if (!SettingsInstance.get().batteryEnabled)
    {
        emit("monitor switched off (Settings)");
    }
    else if (!BatteryMonitorInstance.isPresent())
    {
        emit("no battery detected on GPIO");
        emit(String(BATTERY_ADC_PIN));
        emit(" (pin reads ");
        emit(String(BatteryMonitorInstance.rawPinMillivolts()));
        emit(" mV)");
    }
    else
    {
        char buf[64];
        snprintf(buf, sizeof(buf), "<b>%u %%</b> &ndash; %.2f V",
                 BatteryMonitorInstance.percent(), BatteryMonitorInstance.millivolts() / 1000.0f);
        emit(buf);
    }

    emit("</td></tr><tr><th>Active profile</th><td><span class='active'>");
    emit(htmlEscape(ProfileManagerInstance.profileName(ProfileManagerInstance.activeProfileIndex())));
    emit("</span></td></tr></table>");

    emit("<table><tr><th>Profile</th><th>Status</th><th></th></tr>");

    for (uint8_t p = 0; p < PROFILE_COUNT; p++)
    {
        emit("<tr><td>");
        emit(String(p));
        emit(" &ndash; ");
        emit(htmlEscape(ProfileManagerInstance.profileName(p)));
        emit("</td><td>");

        if (p == ProfileManagerInstance.activeProfileIndex())
        {
            emit("<span class='active'>active now</span>");
        }
        else
        {
            emit("<form method='POST' action='/activate' style='margin:0;'>"
                 "<input type='hidden' name='profile' value='");
            emit(String(p));
            emit("'><button class='btn' type='submit'>Activate</button></form>");
        }

        emit("</td><td><a class='btn grey' href='/profile?profile=");
        emit(String(p));
        emit("'>Edit</a></td></tr>");
    }

    emit("</table>");

    emit("<p class='hint'>Boot-time profile pick: within 5 seconds of power-on, "
         "<b>short-press</b> encoder N to load profile N&minus;1 (encoders 1-5 &rarr; profiles 0-4), "
         "or <b>long-press</b> encoder 1 or 2 to load profile 5 or 6. "
         "The buzzer confirms with one short beep per profile number "
         "(1 beep = profile 0, 2 beeps = profile 1, and so on).</p>");

    pageEnd();
}

void WebConfigServer::handleActivate()
{
    bool ok = false;
    const int p = profileIndexFromRequest(ok);

    if (ok)
    {
        ProfileManagerInstance.setActiveProfile(static_cast<uint8_t>(p));
    }

    redirect("/");
}

//=============================================================================
// Profile editor
//=============================================================================

void WebConfigServer::handleProfileGet()
{
    bool ok = false;
    const int profile = profileIndexFromRequest(ok);

    if (!ok)
    {
        redirect("/");
        return;
    }

    const char* banner = nullptr;
    if (server.hasArg("saved"))
    {
        banner = "Saved.";
    }
    else if (server.hasArg("reset"))
    {
        banner = "Profile reset to its defaults.";
    }

    renderProfilePage(static_cast<uint8_t>(profile), false, nullptr, banner);
}

void WebConfigServer::renderProfilePage(uint8_t profile, bool fromRequest,
                                        const String errors[][EVENTS_PER_ENCODER], const char* banner)
{
    pageBegin(ProfileManagerInstance.profileName(profile), "");

    if (banner != nullptr)
    {
        emit("<div class='ok'>");
        emit(banner);
        emit("</div>");
    }

    if (errors != nullptr)
    {
        emit("<div class='bad'>Nothing was saved &ndash; please fix the boxes marked in red.</div>");
    }

    emit("<p class='hint'>Each box: one or more steps separated by commas; parts pressed together "
         "joined with <code>+</code>. Examples: <code>KEY:UP_ARROW</code>, <code>KEY:TAB+SHIFT</code>, "
         "<code>CHAR:{</code>, <code>MEDIA:VOLUME_UP</code>, <code>MOUSE:WHEEL_UP</code>, "
         "<code>CTRL+MOUSE:WHEEL_UP</code>, <code>CTRL+KEY:C, DELAY:50, CTRL+KEY:V</code>, "
         "<code>MACRO:1</code>. Blank or <code>NONE</code> = nothing. "
         "Up to ");
    emit(String(BINDING_MAX_STEPS));
    emit(" steps per box. <a href='/help' target='_blank'>All names &rarr; Key map / HELP</a></p>");

    emit("<form method='POST' action='/profile'><input type='hidden' name='profile' value='");
    emit(String(profile));
    emit("'>");

    // ---- bindings ----------------------------------------------------------
    emit("<table><tr><th style='width:4em'>Encoder</th>");
    for (uint8_t c = 0; c < EVENTS_PER_ENCODER; c++)
    {
        emit("<th>");
        emit(EVENT_COLUMNS[c].label);
        emit("</th>");
    }
    emit("</tr>");

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        emit("<tr><td>#");
        emit(String(e + 1));
        emit("</td>");

        for (uint8_t c = 0; c < EVENTS_PER_ENCODER; c++)
        {
            const String field = String("e") + String(e) + "_" + EVENT_COLUMNS[c].fieldSuffix;
            const bool hasError = (errors != nullptr) && errors[e][c].length() > 0;

            String value;
            if (fromRequest)
            {
                value = server.arg(field);
            }
            else
            {
                const Binding& b = ProfileManagerInstance.getProfileBinding(profile, e, EVENT_COLUMNS[c].slot);
                value = ActionCodec::format(b.steps, BINDING_MAX_STEPS);
            }

            emit(hasError ? "<td class='e'>" : "<td>");
            emit("<input type='text' maxlength='160' name='");
            emit(field);
            emit("' value='");
            emit(htmlEscape(value));
            emit("'>");

            if (hasError)
            {
                emit("<div class='err'>");
                emit(htmlEscape(errors[e][c]));
                emit("</div>");
            }

            emit("</td>");
        }

        emit("</tr>");
    }
    emit("</table>");

    // ---- turn speed --------------------------------------------------------
    emit("<h3>Turn speed</h3><p class='hint'><b>Presses per click</b>: how many times a turn "
         "binding fires for one click of the knob (bigger tuning steps). "
         "<b>Clicks per press</b>: how many clicks are needed for one press (slower, finer). "
         "<b>Acceleration</b>: turning fast sends 2&times; / 4&times; as many presses.</p>");

    emit("<table><tr><th style='width:4em'>Encoder</th><th>Presses per click</th>"
         "<th>Clicks per press</th><th>Acceleration</th></tr>");

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        EncoderTuning t = ProfileManagerInstance.getProfileTuning(profile, e);

        const String base = String("t") + String(e) + "_";

        if (fromRequest)
        {
            t.multiplier = static_cast<uint8_t>(server.arg(base + "m").toInt());
            t.divider = static_cast<uint8_t>(server.arg(base + "d").toInt());
            t.acceleration = server.hasArg(base + "a") ? 1 : 0;
        }

        emit("<tr><td>#");
        emit(String(e + 1));
        emit("</td><td>");
        emit(selectNumber(base + "m", 1, TUNING_MAX_MULTIPLIER, t.multiplier, "&times;"));
        emit("</td><td>");
        emit(selectNumber(base + "d", 1, TUNING_MAX_DIVIDER, t.divider, ""));
        emit("</td><td>");
        emit(checkbox((base + "a").c_str(), t.acceleration != 0));
        emit("</td></tr>");
    }

    emit("</table><p><label>");
    emit(checkbox("applyall", false));
    emit(" also copy these turn-speed values to <b>all profiles</b></label></p>");

    emit("<p><button class='btn' type='submit'>Save</button> "
         "<a class='btn grey' href='/'>Back</a></p></form>");

    emit("<form method='POST' action='/reset' "
         "onsubmit=\"return confirm('Discard saved changes for this profile?');\">"
         "<input type='hidden' name='profile' value='");
    emit(String(profile));
    emit("'><button class='btn red' type='submit'>Reset to defaults</button></form>");

    pageEnd();
}

void WebConfigServer::handleProfileSave()
{
    bool ok = false;
    const int profileIndex = profileIndexFromRequest(ok);

    if (!ok)
    {
        redirect("/");
        return;
    }

    const uint8_t profile = static_cast<uint8_t>(profileIndex);

    // Static: ~700 bytes, keep it off the loop task's stack.
    static Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER];
    static String errors[ENCODER_COUNT][EVENTS_PER_ENCODER];
    EncoderTuning tunings[ENCODER_COUNT];

    bool anyError = false;

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        for (uint8_t c = 0; c < EVENTS_PER_ENCODER; c++)
        {
            const String field = String("e") + String(e) + "_" + EVENT_COLUMNS[c].fieldSuffix;
            errors[e][c] = "";

            if (!ActionCodec::parse(server.arg(field), bindings[e][EVENT_COLUMNS[c].slot].steps,
                                    BINDING_MAX_STEPS, errors[e][c]))
            {
                anyError = true;
            }
        }

        const String base = String("t") + String(e) + "_";
        tunings[e].multiplier = static_cast<uint8_t>(constrain(server.arg(base + "m").toInt(), 1L, static_cast<long>(TUNING_MAX_MULTIPLIER)));
        tunings[e].divider = static_cast<uint8_t>(constrain(server.arg(base + "d").toInt(), 1L, static_cast<long>(TUNING_MAX_DIVIDER)));
        tunings[e].acceleration = server.hasArg(base + "a") ? 1 : 0;
    }

    if (anyError)
    {
        renderProfilePage(profile, true, errors, nullptr);
        return;
    }

    ProfileManagerInstance.setProfile(profile, bindings, tunings);

    if (server.hasArg("applyall"))
    {
        static Binding other[ENCODER_COUNT][EVENTS_PER_ENCODER];

        for (uint8_t p = 0; p < PROFILE_COUNT; p++)
        {
            if (p == profile)
            {
                continue;
            }

            for (uint8_t e = 0; e < ENCODER_COUNT; e++)
            {
                for (uint8_t s = 0; s < EVENTS_PER_ENCODER; s++)
                {
                    other[e][s] = ProfileManagerInstance.getProfileBinding(p, e, s);
                }
            }

            ProfileManagerInstance.setProfile(p, other, tunings);
        }
    }

    redirect(String("/profile?saved=1&profile=") + String(profile));
}

void WebConfigServer::handleProfileReset()
{
    bool ok = false;
    const int profile = profileIndexFromRequest(ok);

    if (ok)
    {
        ProfileManagerInstance.resetProfileToDefaults(static_cast<uint8_t>(profile));
    }

    redirect(String("/profile?reset=1&profile=") + String(profile));
}

//=============================================================================
// Macros
//=============================================================================

void WebConfigServer::handleMacrosGet()
{
    renderMacrosPage(false, nullptr, server.hasArg("saved") ? "Saved." : nullptr);
}

void WebConfigServer::renderMacrosPage(bool fromRequest, const String errors[], const char* banner)
{
    pageBegin("Macros", "/macros");

    if (banner != nullptr)
    {
        emit("<div class='ok'>");
        emit(banner);
        emit("</div>");
    }

    if (errors != nullptr)
    {
        emit("<div class='bad'>Nothing was saved &ndash; please fix the boxes marked in red.</div>");
    }

    emit("<p class='hint'>A macro is a list of up to ");
    emit(String(MACRO_MAX_STEPS));
    emit(" steps, played in order. Put <code>MACRO:1</code> &hellip; <code>MACRO:");
    emit(String(MACRO_COUNT));
    emit("</code> into any encoder box (turn left / right, short or long press) of any profile. "
         "Same format as the profile boxes, e.g. <code>CTRL+KEY:A, DELAY:100, MOUSE:LEFT</code> "
         "or <code>CTRL+SHIFT+KEY:S</code>. A macro cannot call another macro. "
         "<a href='/help' target='_blank'>Key map / HELP</a></p>");

    emit("<form method='POST' action='/macros'><table><tr><th style='width:5em'>Use as</th>"
         "<th style='width:22%'>Name (for you)</th><th>Steps</th></tr>");

    for (uint8_t m = 0; m < MACRO_COUNT; m++)
    {
        const String nameField = String("n") + String(m);
        const String stepsField = String("m") + String(m);

        String name;
        String steps;

        if (fromRequest)
        {
            name = server.arg(nameField);
            steps = server.arg(stepsField);
        }
        else
        {
            const Macro& macro = ProfileManagerInstance.getMacro(m);
            name = String(macro.name);
            steps = ActionCodec::format(macro.steps, MACRO_MAX_STEPS);
        }

        const bool hasError = (errors != nullptr) && errors[m].length() > 0;

        emit("<tr><td><code>MACRO:");
        emit(String(m + 1));
        emit("</code></td><td><input type='text' maxlength='");
        emit(String(MACRO_NAME_LEN - 1));
        emit("' name='");
        emit(nameField);
        emit("' value='");
        emit(htmlEscape(name));
        emit(hasError ? "'></td><td class='e'>" : "'></td><td>");
        emit("<input type='text' maxlength='300' name='");
        emit(stepsField);
        emit("' value='");
        emit(htmlEscape(steps));
        emit("'>");

        if (hasError)
        {
            emit("<div class='err'>");
            emit(htmlEscape(errors[m]));
            emit("</div>");
        }

        emit("</td></tr>");
    }

    emit("</table><p><button class='btn' type='submit'>Save macros</button></p></form>");

    pageEnd();
}

void WebConfigServer::handleMacrosSave()
{
    static Macro macros[MACRO_COUNT];
    static String errors[MACRO_COUNT];
    bool anyError = false;

    for (uint8_t m = 0; m < MACRO_COUNT; m++)
    {
        macros[m] = Macro{};
        errors[m] = "";

        String name = server.arg(String("n") + String(m));
        name.trim();
        strncpy(macros[m].name, name.c_str(), MACRO_NAME_LEN - 1);
        macros[m].name[MACRO_NAME_LEN - 1] = '\0';

        if (!ActionCodec::parse(server.arg(String("m") + String(m)), macros[m].steps, MACRO_MAX_STEPS, errors[m]))
        {
            anyError = true;
        }
    }

    if (anyError)
    {
        renderMacrosPage(true, errors, nullptr);
        return;
    }

    ProfileManagerInstance.setMacros(macros);
    redirect("/macros?saved=1");
}

//=============================================================================
// Settings
//=============================================================================

void WebConfigServer::handleSettingsGet()
{
    const DeviceSettings& s = SettingsInstance.get();

    pageBegin("Settings", "/settings");

    if (server.hasArg("saved"))
    {
        emit("<div class='ok'>Saved &ndash; active immediately.</div>");
    }
    if (server.hasArg("reset"))
    {
        emit("<div class='ok'>All settings are back to their factory defaults.</div>");
    }

    emit("<form method='POST' action='/settings'>");

    // ---- buzzer -------------------------------------------------------------
    emit("<h3>Buzzer</h3><table>");
    emit("<tr><th style='width:40%'>Buzzer on</th><td>");
    emit(checkbox("bz", s.buzzerEnabled));
    emit("</td></tr><tr><th>Frequency (Hz)<br><span class='hint'>LC tank resonance &asymp; 1880 Hz; "
         "try 1800-2000 by ear for the loudest point</span></th><td>");
    emit(numberInput("bzf", s.buzzerFrequencyHz, 200, 10000));
    emit("</td></tr><tr><th>Volume of status / alert beeps (%)</th><td>");
    emit(numberInput("bzv", s.buzzerVolume, 0, 100));
    emit("</td></tr><tr><th>Debug click on every turn and press</th><td>");
    emit(checkbox("ck", s.clickEnabled));
    emit("</td></tr><tr><th>Click volume (%)</th><td>");
    emit(numberInput("ckv", s.clickVolume, 0, 100));
    emit("</td></tr><tr><th>Click length (ms)</th><td>");
    emit(numberInput("ckm", s.clickMs, 3, 200));
    emit("</td></tr><tr><th>Try it</th><td>"
         "<button class='btn grey' type='submit' formaction='/buzzertest'>Test beep</button> "
         "<span class='hint'>plays the frequency and alert volume typed above (not saved)</span>"
         "</td></tr></table>");

    // ---- battery ------------------------------------------------------------
    emit("<h3>Battery</h3><table>");
    emit("<tr><th style='width:40%'>Battery monitor on</th><td>");
    emit(checkbox("bt", s.batteryEnabled));
    emit("</td></tr><tr><th>Now</th><td>");

    if (BatteryMonitorInstance.isPresent())
    {
        char buf[96];
        snprintf(buf, sizeof(buf), "%u %% &ndash; %.3f V (pin %u mV)", BatteryMonitorInstance.percent(),
                 BatteryMonitorInstance.millivolts() / 1000.0f, BatteryMonitorInstance.rawPinMillivolts());
        emit(buf);
    }
    else
    {
        emit("no battery detected (pin ");
        emit(String(BatteryMonitorInstance.rawPinMillivolts()));
        emit(" mV)");
    }

    emit("</td></tr><tr><th>Divider ratio &times; 1000<br><span class='hint'>2000 for 2 &times; 100 k&Omega;. "
         "Calibrate: measured cell voltage &divide; shown voltage &times; this value</span></th><td>");
    emit(numberInput("btd", s.batteryDividerX1000, 500, 10000));
    emit("</td></tr><tr><th>First warning at (%)</th><td>");
    emit(numberInput("bth", s.batteryAlertHigh, 0, 100));
    emit("</td></tr><tr><th>Second warning at (%)</th><td>");
    emit(numberInput("btl", s.batteryAlertLow, 0, 100));
    emit("</td></tr><tr><th>Beep on battery warnings</th><td>");
    emit(checkbox("btb", s.batteryAlertBeep));
    emit("</td></tr></table>");

    // ---- inputs -------------------------------------------------------------
    emit("<h3>Encoders and buttons</h3><table>");
    emit("<tr><th style='width:40%'>Encoder steps per click<br><span class='hint'>"
         "one click fires twice &rarr; 2; fires nothing &rarr; 1</span></th><td><select name='spd'>");
    const uint8_t stepsOptions[] = { 1, 2, 4 };
    for (uint8_t v : stepsOptions)
    {
        emit("<option value='");
        emit(String(v));
        emit(v == s.stepsPerDetent ? "' selected>" : "'>");
        emit(String(v));
        emit("</option>");
    }
    emit("</select></td></tr><tr><th>Long-press time (ms)</th><td>");
    emit(numberInput("lpm", s.longPressMs, 200, 5000));
    emit("</td></tr><tr><th>Key hold time (ms)<br><span class='hint'>raise if a host misses presses</span></th><td>");
    emit(numberInput("khm", s.keyHoldMs, 2, 100));
    emit("</td></tr></table>");

    // ---- connectivity / LED -------------------------------------------------
    emit("<h3>Connections and LED</h3><table>");
    emit("<tr><th style='width:40%'>Use USB when a cable to a PC is plugged in</th><td>");
    emit(checkbox("usb", s.usbAutoSwitch));
    emit("</td></tr><tr><th>WiFi config AP switches off after (minutes)<br>"
         "<span class='hint'>0 = never (uses more battery)</span></th><td>");
    emit(numberInput("apt", s.apTimeoutMinutes, 0, 240));
    emit("</td></tr><tr><th>RGB LED brightness (0-255)</th><td>");
    emit(numberInput("led", s.ledBrightness, 0, 255));
    emit("</td></tr></table>");

    emit("<p><button class='btn' type='submit'>Save settings</button></p></form>");

    emit("<form method='POST' action='/settings/reset' "
         "onsubmit=\"return confirm('Put ALL settings back to factory defaults? (Profiles and macros are kept.)');\">"
         "<button class='btn red' type='submit'>Factory defaults</button></form>");

    pageEnd();
}

void WebConfigServer::handleSettingsSave()
{
    DeviceSettings s = SettingsInstance.get();

    s.buzzerEnabled       = server.hasArg("bz") ? 1 : 0;
    s.buzzerFrequencyHz   = static_cast<uint16_t>(constrain(server.arg("bzf").toInt(), 200L, 10000L));
    s.buzzerVolume        = static_cast<uint8_t>(constrain(server.arg("bzv").toInt(), 0L, 100L));
    s.clickEnabled        = server.hasArg("ck") ? 1 : 0;
    s.clickVolume         = static_cast<uint8_t>(constrain(server.arg("ckv").toInt(), 0L, 100L));
    s.clickMs             = static_cast<uint8_t>(constrain(server.arg("ckm").toInt(), 3L, 200L));

    s.batteryEnabled      = server.hasArg("bt") ? 1 : 0;
    s.batteryDividerX1000 = static_cast<uint16_t>(constrain(server.arg("btd").toInt(), 500L, 10000L));
    s.batteryAlertHigh    = static_cast<uint8_t>(constrain(server.arg("bth").toInt(), 0L, 100L));
    s.batteryAlertLow     = static_cast<uint8_t>(constrain(server.arg("btl").toInt(), 0L, 100L));
    s.batteryAlertBeep    = server.hasArg("btb") ? 1 : 0;

    s.stepsPerDetent      = static_cast<uint8_t>(server.arg("spd").toInt());
    s.longPressMs         = static_cast<uint16_t>(constrain(server.arg("lpm").toInt(), 200L, 5000L));
    s.keyHoldMs           = static_cast<uint8_t>(constrain(server.arg("khm").toInt(), 2L, 100L));

    s.usbAutoSwitch       = server.hasArg("usb") ? 1 : 0;
    s.apTimeoutMinutes    = static_cast<uint8_t>(constrain(server.arg("apt").toInt(), 0L, 240L));
    s.ledBrightness       = static_cast<uint8_t>(constrain(server.arg("led").toInt(), 0L, 255L));

    SettingsInstance.save(s);

    redirect("/settings?saved=1");
}

void WebConfigServer::handleSettingsReset()
{
    SettingsInstance.resetToDefaults();
    redirect("/settings?reset=1");
}

void WebConfigServer::handleBuzzerTest()
{
    const uint16_t frequency = static_cast<uint16_t>(constrain(server.arg("bzf").toInt(), 200L, 10000L));
    const uint8_t volume = static_cast<uint8_t>(constrain(server.arg("bzv").toInt(), 0L, 100L));

    BuzzerInstance.test(frequency, volume);

    // 204: the browser stays on the page with whatever was typed.
    server.send(204, "text/plain", "");
}

//=============================================================================
// Help: every name the boxes understand
//=============================================================================

void WebConfigServer::handleHelp()
{
    pageBegin("Key map - HELP", "/help");

    emit("<p class='bad'><b>Keyboard layout:</b> the device sends <i>key positions</i> of a "
         "<b>US English</b> keyboard. Letters, digits, arrows, F-keys, Enter, Tab and so on work with "
         "any layout, but punctuation (<code>[ ] { } ; ' / - =</code> &hellip;) follows the layout "
         "set on the PC / phone. With a Slovak layout, <code>KEY:LEFT_BRACKET</code> types "
         "<b>&uacute;</b>. For SDR shortcuts that need brackets, add <b>English (US)</b> as a "
         "second input language on the computer.</p>");

    emit("<h3>How to write a box</h3><table>"
         "<tr><th style='width:34%'>Form</th><th>Meaning</th></tr>"
         "<tr><td><code>NONE</code> or empty</td><td>do nothing</td></tr>"
         "<tr><td><code>KEY:PAGE_UP</code> or just <code>PAGE_UP</code></td><td>a named key (tables below)</td></tr>"
         "<tr><td><code>KEY:A</code> &hellip; <code>KEY:Z</code>, <code>KEY:0</code> &hellip; <code>KEY:9</code></td>"
         "<td>letter / digit key, no Shift</td></tr>"
         "<tr><td><code>KEY:0x29</code></td><td>raw HID usage code</td></tr>"
         "<tr><td><code>CHAR:m</code> <code>CHAR:M</code> <code>CHAR:{</code></td>"
         "<td>type exactly this character (Shift added automatically)</td></tr>"
         "<tr><td><code>CTRL+KEY:C</code>, <code>KEY:TAB+SHIFT</code></td>"
         "<td><b>+</b> = pressed <b>together</b> (modifiers, up to 3 keys, mouse buttons, wheel)</td></tr>"
         "<tr><td><code>KEY:A+KEY:B</code></td><td>two keys held at once</td></tr>"
         "<tr><td><code>MOUSE:LEFT</code>, <code>MOUSE:WHEEL_UP</code></td><td>mouse button / wheel (table below)</td></tr>"
         "<tr><td><code>CTRL+MOUSE:WHEEL_UP</code></td><td>Ctrl held while scrolling (zoom in most programs)</td></tr>"
         "<tr><td><code>MEDIA:VOLUME_UP</code></td><td>media / consumer key (alone in its step)</td></tr>"
         "<tr><td><code>DELAY:100</code></td><td>wait 100 ms (max ");
    emit(String(MAX_DELAY_STEP_MS));
    emit(")</td></tr>"
         "<tr><td><code>MACRO:1</code></td><td>play macro 1 (see Macros page)</td></tr>"
         "<tr><td><code>STEP, STEP, STEP</code></td><td><b>,</b> = one <b>after</b> the other (a sequence). "
         "Up to ");
    emit(String(BINDING_MAX_STEPS));
    emit(" steps per encoder box, ");
    emit(String(MACRO_MAX_STEPS));
    emit(" per macro</td></tr></table>");

    size_t count = 0;

    // ---- modifiers ----------------------------------------------------------
    emit("<h3>Modifiers</h3><table><tr><th>Name</th><th>Meaning</th></tr>");
    const ActionCodec::NamedCode* mods = ActionCodec::modifierNames(count);
    for (size_t i = 0; i < count; i++)
    {
        emit("<tr><td><code>");
        emit(mods[i].name);
        emit("</code></td><td>");
        emit(htmlEscape(mods[i].note));
        emit("</td></tr>");
    }
    emit("</table>");

    // ---- mouse ----------------------------------------------------------------
    emit("<h3>Mouse (<code>MOUSE:</code>)</h3><table><tr><th>Name</th><th>Meaning</th></tr>");
    const ActionCodec::NamedCode* mouse = ActionCodec::mouseNames(count);
    for (size_t i = 0; i < count; i++)
    {
        emit("<tr><td><code>MOUSE:");
        emit(mouse[i].name);
        emit("</code></td><td>");
        emit(htmlEscape(mouse[i].note));
        emit("</td></tr>");
    }
    emit("</table>");

    // ---- named keys -----------------------------------------------------------
    emit("<h3>Named keys (<code>KEY:</code>)</h3><table><tr><th>Name</th><th>HID code</th><th>Character / note</th></tr>");
    const ActionCodec::NamedCode* keys = ActionCodec::keyNames(count);
    for (size_t i = 0; i < count; i++)
    {
        emit("<tr><td><code>KEY:");
        emit(keys[i].name);
        emit("</code></td><td>");
        emit(hex2(keys[i].code));
        if (keys[i].mod != 0)
        {
            emit(" + Shift");
        }
        emit("</td><td>");
        emit(htmlEscape(keys[i].note));
        emit("</td></tr>");
    }
    emit("<tr><td><code>KEY:A</code> &hellip; <code>KEY:Z</code></td><td>0x04 &hellip; 0x1D</td><td>letters</td></tr>"
         "<tr><td><code>KEY:1</code> &hellip; <code>KEY:9</code>, <code>KEY:0</code></td><td>0x1E &hellip; 0x27</td>"
         "<td>digits (top row)</td></tr></table>");

    // ---- media ------------------------------------------------------------------
    emit("<h3>Media keys (<code>MEDIA:</code>)</h3><table><tr><th>Name</th><th>Usage code</th><th>Note</th></tr>");
    const ActionCodec::NamedCode* media = ActionCodec::mediaNames(count);
    for (size_t i = 0; i < count; i++)
    {
        emit("<tr><td><code>MEDIA:");
        emit(media[i].name);
        emit("</code></td><td>");
        emit(hex2(media[i].code));
        emit("</td><td>");
        emit(htmlEscape(media[i].note));
        emit("</td></tr>");
    }
    emit("</table>");

    // ---- every printable character -----------------------------------------------
    emit("<h3>All characters (<code>CHAR:</code>)</h3><p class='hint'>What each "
         "<code>CHAR:x</code> sends (US layout), and the equivalent key form.</p>"
         "<table><tr><th>Char</th><th>Write</th><th>Sends</th><th>Char</th><th>Write</th><th>Sends</th></tr>");

    // Two characters per row to keep the page short.
    uint8_t column = 0;
    for (char c = 0x20; c <= 0x7E; c++)
    {
        const ActionStep step = HidKey::fromChar(c);

        if (column == 0)
        {
            emit("<tr>");
        }

        emit("<td><code>");
        emit(c == ' ' ? String("space") : htmlEscape(String(c)));
        emit("</code></td><td><code>CHAR:");
        emit(c == ' ' ? String("&nbsp;") : htmlEscape(String(c)));
        emit("</code></td><td>");

        if (step.type == StepType::None)
        {
            emit("&ndash;");
        }
        else
        {
            String keyForm;
            ActionStep plain = step;
            // Show the raw key + modifiers, e.g. "KEY:1+SHIFT".
            if (c >= 'a' && c <= 'z')
            {
                keyForm = String("KEY:") + static_cast<char>(c - 'a' + 'A');
            }
            else if (c >= 'A' && c <= 'Z')
            {
                keyForm = String("KEY:") + c + "+SHIFT";
            }
            else
            {
                keyForm = ActionCodec::format(&plain, 1);
            }
            emit(htmlEscape(keyForm));
            emit(" <span class='hint'>(");
            emit(hex2(step.keys[0]));
            emit(")</span>");
        }

        emit("</td>");

        column++;
        if (column == 2)
        {
            emit("</tr>");
            column = 0;
        }
    }
    if (column != 0)
    {
        emit("<td></td><td></td><td></td></tr>");
    }
    emit("</table>");

    pageEnd();
}

void WebConfigServer::handleNotFound()
{
    server.send(404, "text/plain", "Not found");
}
