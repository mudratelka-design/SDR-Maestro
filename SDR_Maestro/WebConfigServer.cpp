//=============================================================================
// File: WebConfigServer.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "WebConfigServer.h"

#include <stdio.h>
#include <WiFi.h>

#include "ProfileManager.h"
#include "ActionCodec.h"
#include "HIDManager.h"
#include "Logger.h"
#include "Events.h"

WebConfigServer WebConfigServerInstance;

namespace
{
    //-------------------------------------------------------------------------
    // Column order of the per-encoder editing table.
    //
    // Commit 12: Turn Left now comes BEFORE Turn Right, matching the way a
    // knob is normally described (left first, then right). The whole
    // column moved, header and input field together - the field NAMES are
    // deliberately unchanged ("cw" is still clockwise = Turn Right), so
    // nothing about what gets saved where has changed. Only the on-screen
    // order did.
    //-------------------------------------------------------------------------
    struct EventColumn
    {
        const char* label;
        const char* fieldSuffix;
        EventType   eventType;
    };

    const EventColumn EVENT_COLUMNS[4] =
    {
        { "Turn Left",   "ccw", EventType::EncoderCounterClockwise },
        { "Turn Right",  "cw",  EventType::EncoderClockwise        },
        { "Short Press", "sp",  EventType::ButtonPressed           },
        { "Long Press",  "lp",  EventType::ButtonLongPressed       },
    };
}

void WebConfigServer::begin()
{
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);

    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/activate", HTTP_POST, [this]() { handleActivate(); });
    server.on("/profile", HTTP_GET, [this]() { handleProfileGet(); });
    server.on("/profile", HTTP_POST, [this]() { handleProfileSave(); });
    server.on("/reset", HTTP_POST, [this]() { handleProfileReset(); });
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

    const uint32_t elapsed = millis() - apStartTime;

    if (!timeoutElapsed && elapsed >= AP_TIMEOUT_MS)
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

String WebConfigServer::pageHeader(const char* title) const
{
    String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>"
                  "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                  "<title>";
    html += title;
    html += "</title><style>"
            "body{font-family:sans-serif;max-width:860px;margin:20px auto;padding:0 12px;}"
            "table{border-collapse:collapse;width:100%;margin-bottom:12px;}"
            "th,td{border:1px solid #ccc;padding:6px;text-align:left;font-size:0.95em;}"
            "input[type=text]{width:100%;box-sizing:border-box;font-size:0.95em;}"
            "th{background:#eee;}"
            ".btn{display:inline-block;padding:8px 14px;margin:4px 4px 4px 0;background:#2b6cb0;"
            "color:#fff;text-decoration:none;border-radius:4px;border:none;font-size:1em;cursor:pointer;}"
            ".btn.grey{background:#718096;}"
            ".btn.red{background:#c53030;}"
            ".active{font-weight:bold;color:#2b6cb0;}"
            "code{background:#f0f0f0;padding:1px 4px;border-radius:3px;}"
            ".hint{font-size:0.9em;color:#444;}"
            "</style></head><body><h2>";
    html += title;
    html += "</h2>";
    return html;
}

String WebConfigServer::pageFooter() const
{
    return "</body></html>";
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

void WebConfigServer::handleRoot()
{
    String html = pageHeader("SDR Maestro Config");

    html += "<p>Active profile: <span class='active'>";
    html += ProfileManagerInstance.profileName(ProfileManagerInstance.activeProfileIndex());
    html += "</span><br><span class='hint'>Output: ";

    if (HIDManagerInstance.isUsbConnected())
    {
        html += "USB HID (cable attached)";
    }
    else if (HIDManagerInstance.isBleConnected())
    {
        html += "BLE HID (host connected)";
    }
    else
    {
        html += "waiting for a host - BLE advertising as \"SDR Maestro\"";
    }

    if (!HIDManagerInstance.isUsbAvailable())
    {
        html += " &middot; USB HID not built in (USB Mode = Hardware CDC and JTAG)";
    }

    html += "</span></p>";

    html += "<table><tr><th>Profile</th><th>Status</th><th></th></tr>";

    for (uint8_t p = 0; p < PROFILE_COUNT; p++)
    {
        html += "<tr><td>";
        html += String(p);
        html += " &ndash; ";
        html += ProfileManagerInstance.profileName(p);
        html += "</td><td>";

        if (p == ProfileManagerInstance.activeProfileIndex())
        {
            html += "<span class='active'>active now</span>";
        }
        else
        {
            html += "<form method='POST' action='/activate' style='margin:0;'>";
            html += "<input type='hidden' name='profile' value='";
            html += String(p);
            html += "'><button class='btn' type='submit'>Activate</button></form>";
        }

        html += "</td><td><a class='btn grey' href='/profile?profile=";
        html += String(p);
        html += "'>Edit</a></td></tr>";
    }

    html += "</table>";

    html += "<p class='hint'>Boot-time profile pick: within 5 seconds of power-on, "
            "<b>short-press</b> encoder N to load profile N (encoders 1-5 &rarr; profiles 0-4), "
            "or <b>long-press</b> encoder N to load profile N+5 (encoders 1-2 &rarr; profiles 5-6). "
            "The buzzer confirms with one short beep per profile number "
            "(1 beep = profile 0, 2 beeps = profile 1, and so on).</p>";

    html += pageFooter();

    server.send(200, "text/html", html);
}

void WebConfigServer::handleActivate()
{
    if (server.hasArg("profile"))
    {
        const int p = server.arg("profile").toInt();

        if (p >= 0 && p < PROFILE_COUNT)
        {
            ProfileManagerInstance.setActiveProfile(static_cast<uint8_t>(p));
        }
    }

    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
}

void WebConfigServer::handleProfileGet()
{
    bool ok = false;
    const int profile = profileIndexFromRequest(ok);

    if (!ok)
    {
        server.sendHeader("Location", "/");
        server.send(303, "text/plain", "");
        return;
    }

    String html = pageHeader(ProfileManagerInstance.profileName(static_cast<uint8_t>(profile)));

    html += "<p class='hint'>Each box takes one of: <code>NONE</code>, "
            "<code>KEY:&lt;name&gt;</code> (optionally <code>+SHIFT</code>, <code>+CTRL</code>, "
            "<code>+ALT</code>, <code>+GUI</code>), <code>CHAR:&lt;character&gt;</code>, or "
            "<code>MEDIA:&lt;name&gt;</code>. Raw hex works too: <code>KEY:0x29</code>. "
            "Blank means no action.</p>";

    html += "<form method='POST' action='/profile'>";
    html += "<input type='hidden' name='profile' value='";
    html += String(profile);
    html += "'>";

    html += "<table><tr><th>Encoder</th>";

    for (uint8_t slot = 0; slot < 4; slot++)
    {
        html += "<th>";
        html += EVENT_COLUMNS[slot].label;
        html += "</th>";
    }

    html += "</tr>";

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        html += "<tr><td>#";
        html += String(e + 1);
        html += "</td>";

        for (uint8_t slot = 0; slot < 4; slot++)
        {
            const KeyAction action = ProfileManagerInstance.getProfileAction(
                static_cast<uint8_t>(profile), e, EVENT_COLUMNS[slot].eventType);

            html += "<td><input type='text' name='e";
            html += String(e);
            html += "_";
            html += EVENT_COLUMNS[slot].fieldSuffix;
            html += "' value='";
            html += ActionCodec::toString(action);
            html += "'></td>";
        }

        html += "</tr>";
    }

    html += "</table>";
    html += "<p><button class='btn' type='submit'>Save</button> "
            "<a class='btn grey' href='/'>Back</a></p>";
    html += "</form>";

    html += "<form method='POST' action='/reset' "
            "onsubmit=\"return confirm('Discard saved changes for this profile?');\">";
    html += "<input type='hidden' name='profile' value='";
    html += String(profile);
    html += "'><button class='btn red' type='submit'>Reset to defaults</button></form>";

    //-------------------------------------------------------------------------
    // Key name reference
    //-------------------------------------------------------------------------
    html += "<h3>Key names</h3><p class='hint'>"
            "<b>Navigation:</b> <code>UP_ARROW</code> <code>DOWN_ARROW</code> "
            "<code>LEFT_ARROW</code> <code>RIGHT_ARROW</code> <code>PAGE_UP</code> "
            "<code>PAGE_DOWN</code> <code>HOME</code> <code>END</code> <code>INSERT</code> "
            "<code>DELETE</code><br>"
            "<b>Brackets and braces:</b> <code>LEFT_BRACKET</code> [ &nbsp; "
            "<code>RIGHT_BRACKET</code> ] &nbsp; <code>LEFT_BRACE</code> { &nbsp; "
            "<code>RIGHT_BRACE</code> } &nbsp; <code>LESS_THAN</code> &lt; &nbsp; "
            "<code>GREATER_THAN</code> &gt;<br>"
            "<b>Other punctuation:</b> <code>COMMA</code> <code>PERIOD</code> "
            "<code>SLASH</code> <code>BACKSLASH</code> <code>SEMICOLON</code> "
            "<code>APOSTROPHE</code> <code>GRAVE</code> <code>MINUS</code> "
            "<code>EQUAL</code> <code>PLUS</code> <code>UNDERSCORE</code> "
            "<code>COLON</code> <code>QUESTION</code> <code>PIPE</code> <code>TILDE</code><br>"
            "<b>Editing:</b> <code>ENTER</code> <code>ESC</code> <code>TAB</code> "
            "<code>SPACE</code> <code>BACKSPACE</code> <code>CAPS_LOCK</code> "
            "<code>PRINT_SCREEN</code> <code>SCROLL_LOCK</code> <code>PAUSE</code><br>"
            "<b>Function keys:</b> <code>F1</code> &hellip; <code>F12</code><br>"
            "<b>Media (MEDIA: prefix):</b> <code>VOLUME_UP</code> <code>VOLUME_DOWN</code> "
            "<code>MUTE</code> <code>PLAY_PAUSE</code> <code>STOP</code> "
            "<code>NEXT_TRACK</code> <code>PREV_TRACK</code><br>"
            "<b>Examples:</b> <code>KEY:PAGE_UP</code>, <code>KEY:LEFT_BRACE</code>, "
            "<code>KEY:TAB+SHIFT</code>, <code>KEY:F5+CTRL</code>, <code>CHAR:m</code>, "
            "<code>CHAR:{</code>, <code>MEDIA:VOLUME_UP</code></p>";

    html += pageFooter();

    server.send(200, "text/html", html);
}

void WebConfigServer::handleProfileSave()
{
    bool ok = false;
    const int profile = profileIndexFromRequest(ok);

    if (!ok)
    {
        server.sendHeader("Location", "/");
        server.send(303, "text/plain", "");
        return;
    }

    KeyAction clockwise[ENCODER_COUNT];
    KeyAction counterClockwise[ENCODER_COUNT];
    KeyAction shortPress[ENCODER_COUNT];
    KeyAction longPress[ENCODER_COUNT];

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        const String fieldBase = String("e") + String(e) + String("_");

        clockwise[e]        = ActionCodec::parse(server.arg(fieldBase + "cw"));
        counterClockwise[e] = ActionCodec::parse(server.arg(fieldBase + "ccw"));
        shortPress[e]       = ActionCodec::parse(server.arg(fieldBase + "sp"));
        longPress[e]        = ActionCodec::parse(server.arg(fieldBase + "lp"));
    }

    ProfileManagerInstance.setProfileActions(
        static_cast<uint8_t>(profile), clockwise, counterClockwise, shortPress, longPress);

    server.sendHeader("Location", String("/profile?profile=") + String(profile));
    server.send(303, "text/plain", "");
}

void WebConfigServer::handleProfileReset()
{
    bool ok = false;
    const int profile = profileIndexFromRequest(ok);

    if (ok)
    {
        ProfileManagerInstance.resetProfileToDefaults(static_cast<uint8_t>(profile));
    }

    server.sendHeader("Location", String("/profile?profile=") + String(profile));
    server.send(303, "text/plain", "");
}

void WebConfigServer::handleNotFound()
{
    server.send(404, "text/plain", "Not found");
}
