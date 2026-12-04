//=============================================================================
// File: BleHidKeyboard.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Self-contained BLE HID device for ESP32-S3: keyboard + consumer control
// (media keys) + mouse (buttons and wheel) + BLE Battery Service.
//
// WHY NOT THE "ESP32 BLE Keyboard" LIBRARY?
// ----------------------------------------------------------------------
// T-vK/ESP32-BLE-Keyboard hasn't been updated since 2021 and does not
// compile against ESP32 Arduino core 3.x. This file is the small amount of
// HID glue on top of the BLE classes bundled with the core itself - nothing
// extra to install.
//
// WINDOWS (Commit 13)
// ----------------------------------------------------------------------
// Windows needs a BONDED, encrypted link before its HID driver accepts key
// reports from a BLE keyboard; Android is more forgiving. Earlier versions
// set no security at all, so Windows paired but received nothing. This
// version requests "Just Works" bonding with Secure Connections (no PIN -
// silent pairing is normal), and also exposes the standard keyboard LED
// output report that Windows' keyboard driver expects.
//
// After updating the firmware, REMOVE "SDR Maestro" from the Bluetooth
// device list on every PC / phone and pair it again: the host caches the
// old HID description.
//=============================================================================

#ifndef BLE_HID_KEYBOARD_H
#define BLE_HID_KEYBOARD_H

#include <Arduino.h>

#include "Types.h"
#include "HidCodes.h"

class BLECharacteristic; // defined in the ESP32 core's bundled BLE library

class BleHidKeyboard
{
public:
    void begin(const char* deviceName, const char* manufacturer, uint8_t batteryLevel = 100);

    bool isConnected() const;

    // Raw reports. keys = up to 6 keyboard usage codes (0 = unused).
    void sendKeyboard(uint8_t modifiers, const uint8_t keys[6]);
    void sendConsumer(uint16_t usage);   // 0 = release
    void sendMouse(uint8_t buttons, int8_t x, int8_t y, int8_t wheel, int8_t pan);

    // Battery Service (0x180F / 0x2A19): updates the value and notifies
    // the connected host, so the PC / phone shows the new percentage.
    void setBatteryLevel(uint8_t percent);

    // Called by the internal BLE server callbacks - not for outside use.
    void setConnected(bool state);

private:
    BLECharacteristic* keyboardReport = nullptr;
    BLECharacteristic* keyboardLedReport = nullptr;
    BLECharacteristic* mediaReport = nullptr;
    BLECharacteristic* mouseReport = nullptr;
    BLECharacteristic* batteryLevel = nullptr;

    volatile bool connected = false;
    uint8_t lastBattery = 100;
};

#endif
