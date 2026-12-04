//=============================================================================
// File: Settings.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "Settings.h"

#include "StorageManager.h"
#include "Logger.h"

SettingsManager SettingsInstance;

DeviceSettings SettingsManager::defaults()
{
    DeviceSettings s;

    s.version             = SETTINGS_VERSION;

    s.buzzerEnabled       = BUZZER_ENABLED ? 1 : 0;
    s.buzzerFrequencyHz   = BUZZER_FREQUENCY_HZ;
    s.buzzerVolume        = BUZZER_VOLUME_PERCENT;
    s.clickEnabled        = CLICK_BEEP_ENABLED ? 1 : 0;
    s.clickVolume         = CLICK_VOLUME_PERCENT;
    s.clickMs             = CLICK_BEEP_MS;

    s.batteryEnabled      = BATTERY_MONITOR_ENABLED ? 1 : 0;
    s.batteryDividerX1000 = BATTERY_DIVIDER_X1000;
    s.batteryAlertHigh    = BATTERY_ALERT_HIGH_PERCENT;
    s.batteryAlertLow     = BATTERY_ALERT_LOW_PERCENT;
    s.batteryAlertBeep    = BATTERY_ALERT_BEEP ? 1 : 0;

    s.stepsPerDetent      = ENCODER_STEPS_PER_DETENT;
    s.longPressMs         = BUTTON_LONG_PRESS_MS;

    s.usbAutoSwitch       = USB_HID_AUTO_SWITCH ? 1 : 0;
    s.keyHoldMs           = KEY_HOLD_MS;

    s.apTimeoutMinutes    = AP_TIMEOUT_MINUTES;
    s.ledBrightness       = RGB_LED_BRIGHTNESS;

    return s;
}

void SettingsManager::clamp(DeviceSettings& s)
{
    s.version = SETTINGS_VERSION;

    s.buzzerEnabled = s.buzzerEnabled ? 1 : 0;
    s.buzzerFrequencyHz = constrain(s.buzzerFrequencyHz, static_cast<uint16_t>(200), static_cast<uint16_t>(10000));
    s.buzzerVolume = min<uint8_t>(s.buzzerVolume, 100);
    s.clickEnabled = s.clickEnabled ? 1 : 0;
    s.clickVolume = min<uint8_t>(s.clickVolume, 100);
    s.clickMs = constrain(s.clickMs, static_cast<uint8_t>(3), static_cast<uint8_t>(200));

    s.batteryEnabled = s.batteryEnabled ? 1 : 0;
    s.batteryDividerX1000 = constrain(s.batteryDividerX1000, static_cast<uint16_t>(500), static_cast<uint16_t>(10000));
    s.batteryAlertHigh = min<uint8_t>(s.batteryAlertHigh, 100);
    s.batteryAlertLow = min<uint8_t>(s.batteryAlertLow, s.batteryAlertHigh);
    s.batteryAlertBeep = s.batteryAlertBeep ? 1 : 0;

    if (s.stepsPerDetent != 1 && s.stepsPerDetent != 2 && s.stepsPerDetent != 4)
    {
        s.stepsPerDetent = ENCODER_STEPS_PER_DETENT;
    }
    s.longPressMs = constrain(s.longPressMs, static_cast<uint16_t>(200), static_cast<uint16_t>(5000));

    s.usbAutoSwitch = s.usbAutoSwitch ? 1 : 0;
    s.keyHoldMs = constrain(s.keyHoldMs, static_cast<uint8_t>(2), static_cast<uint8_t>(100));
}

void SettingsManager::begin()
{
    current = defaults();

    DeviceSettings stored;
    const size_t got = StorageManagerInstance.loadBlob("settings", &stored, sizeof(stored));

    if (got == sizeof(stored) && stored.version == SETTINGS_VERSION)
    {
        current = stored;
        clamp(current);
        LoggerInstance.info("Settings loaded from flash.");
    }
    else
    {
        LoggerInstance.info("No saved settings - using defaults from Config.h.");
    }
}

void SettingsManager::save(const DeviceSettings& updated)
{
    current = updated;
    clamp(current);
    StorageManagerInstance.saveBlob("settings", &current, sizeof(current));
    LoggerInstance.info("Settings saved.");
}

void SettingsManager::resetToDefaults()
{
    current = defaults();
    StorageManagerInstance.removeKey("settings");
    LoggerInstance.info("Settings reset to defaults.");
}
