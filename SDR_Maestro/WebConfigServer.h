//=============================================================================
// File: WebConfigServer.h
// Commit: 13
// Version: 0.5.0
//=============================================================================

#ifndef WEB_CONFIG_SERVER_H
#define WEB_CONFIG_SERVER_H

#include <Arduino.h>
#include <WebServer.h>

#include "Config.h"
#include "Types.h"

// Small WiFi access point (SSID/password from Config.h) with a web page
// for configuring everything without re-flashing:
//
//   /          status (output, battery), profile list, activate a profile
//   /profile   bindings of one profile (5 encoders x 4 events) and the
//              turn speed (multiplier / divider / acceleration) per encoder
//   /macros    the 8 shared macros
//   /settings  buzzer, debug click, battery, encoders, AP timeout, LED, USB
//   /help      every key / character / media / mouse name, with codes
//
// The AP shuts itself off Settings > "AP timeout" minutes after boot,
// provided nobody is connected at that point; if a browser is still
// connected, the AP stays up until that client disconnects.
class WebConfigServer
{
public:
    void begin();
    void update();

    // Used by the status LED and the shutdown beep in App.cpp.
    bool isApActive() const;
    uint8_t clientCount() const;

private:
    WebServer server{80};

    uint32_t apStartTime = 0;
    bool apActive = false;
    bool timeoutElapsed = false;

    // Chunked page output, so big pages don't need one huge String.
    String out;
    void pageBegin(const char* title, const char* activeNav);
    void pageEnd();
    void emit(const String& text);
    void emit(const char* text);
    void flushOut();

    void handleRoot();
    void handleActivate();
    void handleProfileGet();
    void handleProfileSave();
    void handleProfileReset();
    void handleMacrosGet();
    void handleMacrosSave();
    void handleSettingsGet();
    void handleSettingsSave();
    void handleSettingsReset();
    void handleBuzzerTest();
    void handleHelp();
    void handleNotFound();

    void renderProfilePage(uint8_t profile, bool fromRequest, const String errors[][EVENTS_PER_ENCODER],
                           const char* banner);
    void renderMacrosPage(bool fromRequest, const String errors[], const char* banner);

    void redirect(const String& location);
    void shutdownAP();

    // Reads/validates the "profile" argument. ok=false if missing / bad.
    int profileIndexFromRequest(bool& ok) const;
};

extern WebConfigServer WebConfigServerInstance;

#endif
