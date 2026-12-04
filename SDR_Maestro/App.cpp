//=============================================================================
// File: App.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "App.h"

#include <stdio.h>

#include "Version.h"
#include "Logger.h"

#include "Queue.h"
#include "Events.h"

#include "ProfileManager.h"
#include "StorageManager.h"

#include "HIDManager.h"
#include "ActionManager.h"

#include "Buzzer.h"
#include "StatusLed.h"
#include "BatteryMonitor.h"
#include "Settings.h"

#include "Config.h"

void App::begin()
{
    LoggerInstance.begin();

    LoggerInstance.info("========================================");
    LoggerInstance.info(PROJECT_NAME);
    LoggerInstance.info(PROJECT_VERSION);
    LoggerInstance.info(PROJECT_COMMIT);
    LoggerInstance.info("========================================");

    EventQueue.begin();

    // Flash storage and settings first: the buzzer, LED, encoders and
    // buttons all read their tunables from Settings.
    StorageManagerInstance.begin();
    SettingsInstance.begin();

    BuzzerInstance.begin();
    StatusLedInstance.begin();

    // Loads every profile: compiled-in defaults from DefaultProfiles.cpp,
    // then overlaid with anything saved from the web config UI.
    ProfileManagerInstance.begin();

    HIDManagerInstance.begin();

    ActionManagerInstance.begin();
    ActionManagerInstance.attachHID(&HIDManagerInstance);

    encoderManager.begin();
    buttonManager.begin();

    BatteryMonitorInstance.begin();

    runBootProfileSelection();

    // One short beep per profile number: 1 beep = profile 0 (default),
    // 2 beeps = profile 1, 3 beeps = profile 2, and so on.
    BuzzerInstance.beepShort(static_cast<uint8_t>(ProfileManagerInstance.activeProfileIndex() + 1));

    WebConfigServerInstance.begin();

    previousBleConnected = HIDManagerInstance.isBleConnected();
    previousApActive = WebConfigServerInstance.isApActive();

    LoggerInstance.info("Initialization complete. Advertising over BLE as \"SDR Maestro\".");
}

void App::update()
{
    HIDManagerInstance.update();

    encoderManager.update();
    buttonManager.update();

    ActionManagerInstance.update();

    WebConfigServerInstance.update();

    BatteryMonitorInstance.update();

    updateStatusIndicators();

    BuzzerInstance.update();
}

void App::updateStatusIndicators()
{
    const bool bleConnected = HIDManagerInstance.isBleConnected();
    const bool usbConnected = HIDManagerInstance.isUsbConnected();
    const bool apActive     = WebConfigServerInstance.isApActive();
    const bool apClient     = WebConfigServerInstance.clientCount() > 0;

    // 2 long beeps the moment a BLE host connects.
    if (bleConnected && !previousBleConnected)
    {
        BuzzerInstance.beepLong(2);
        LoggerInstance.info("BLE host connected.");
    }
    previousBleConnected = bleConnected;

    // 1 long beep the moment the config AP shuts down.
    if (!apActive && previousApActive)
    {
        BuzzerInstance.beepLong(1);
    }
    previousApActive = apActive;

    StatusLedInstance.update(usbConnected, bleConnected, apActive, apClient);
}

void App::runBootProfileSelection()
{
    char msg[160];
    snprintf(msg, sizeof(msg),
             "Boot profile window open for %lu ms - short-press encoder N for profile N-1, "
             "long-press encoder 1-2 for profile 5-6.",
             static_cast<unsigned long>(BOOT_PROFILE_SELECT_WINDOW_MS));
    LoggerInstance.info(msg);

    const uint32_t start = millis();
    bool selected = false;

    while (!selected && (millis() - start) < BOOT_PROFILE_SELECT_WINDOW_MS)
    {
        encoderManager.update();
        buttonManager.update();

        Event event;

        while (EventQueue.pop(event))
        {
            uint8_t candidate = PROFILE_COUNT; // = "no valid pick"

            if (event.type == EventType::ButtonPressed)
            {
                candidate = event.encoder;
            }
            else if (event.type == EventType::ButtonLongPressed)
            {
                candidate = static_cast<uint8_t>(event.encoder + ENCODER_COUNT);
            }

            if (candidate < PROFILE_COUNT)
            {
                ProfileManagerInstance.setActiveProfile(candidate);
                selected = true;
                break;
            }
        }

        delay(1); // yield periodically so the task watchdog doesn't fire during this ~5s poll
    }

    // Discard anything else queued during the window (extra turns/presses)
    // so it isn't replayed as a real key-press once the main loop starts.
    Event discard;
    while (EventQueue.pop(discard)) {}

    if (!selected)
    {
        LoggerInstance.info("Boot profile window closed - using default profile (OpenWebRX).");
    }
}
