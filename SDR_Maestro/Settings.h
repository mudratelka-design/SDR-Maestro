//=============================================================================
// File: Settings.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Device-wide settings that are editable on the web page (Settings) and
// stored in flash. Factory defaults come from Config.h.
//=============================================================================

#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>

#include "Config.h"

// Stored as a binary blob - only ever APPEND new fields at the end and bump
// SETTINGS_VERSION; older blobs are then upgraded field by field.
struct DeviceSettings
{
    uint8_t  version;

    // Buzzer
    uint8_t  buzzerEnabled;
    uint16_t buzzerFrequencyHz;
    uint8_t  buzzerVolume;        // % for status / alert beeps
    uint8_t  clickEnabled;        // debug: beep on every turn / press
    uint8_t  clickVolume;         // %
    uint8_t  clickMs;

    // Battery
    uint8_t  batteryEnabled;
    uint16_t batteryDividerX1000;
    uint8_t  batteryAlertHigh;    // %
    uint8_t  batteryAlertLow;     // %
    uint8_t  batteryAlertBeep;

    // Inputs
    uint8_t  stepsPerDetent;
    uint16_t longPressMs;

    // HID
    uint8_t  usbAutoSwitch;
    uint8_t  keyHoldMs;

    // WiFi / LED
    uint8_t  apTimeoutMinutes;    // 0 = AP stays on
    uint8_t  ledBrightness;
};

constexpr uint8_t SETTINGS_VERSION = 1;

class SettingsManager
{
public:
    void begin();

    const DeviceSettings& get() const { return current; }

    // Validates (clamps) and stores. Applied immediately by the modules
    // that read get() every time they need a value.
    void save(const DeviceSettings& updated);

    void resetToDefaults();

    static DeviceSettings defaults();

private:
    DeviceSettings current = defaults();

    static void clamp(DeviceSettings& s);
};

extern SettingsManager SettingsInstance;

#endif
