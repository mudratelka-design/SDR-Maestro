//=============================================================================
// File: HIDManager.h
// Commit: 13
// Version: 0.5.0
//=============================================================================

#ifndef HID_MANAGER_H
#define HID_MANAGER_H

#include <Arduino.h>

#include "Types.h"
#include "BleHidKeyboard.h"
#include "UsbHidTransport.h"

// Owns both HID transports, decides which one output goes to, and plays
// bindings / macros step by step.
//
// Routing (Settings > "USB auto-switch"):
//   USB host attached  -> USB HID
//   otherwise          -> BLE HID
//
// Both interfaces stay live at the same time, so unplugging the cable
// hands control straight back to the BLE host, with no re-pairing.
class HIDManager
{
public:
    void begin();
    void update();

    bool isBleConnected() const;
    bool isUsbConnected() const;
    bool isUsbAvailable() const;

    // True if EITHER transport currently has a host.
    bool isConnected() const;

    // Plays a binding `repeat` times (each step pressed and released in
    // order; MACRO: steps expand to the macro's steps).
    void run(const Binding& binding, uint8_t repeat = 1);

    // Reports the battery level to the BLE host (Battery Service) and, if
    // attached, to the USB host.
    void setBatteryLevel(uint8_t percent);

private:
    BleHidKeyboard ble;
    UsbHidTransport usb;

    bool useUsb() const;

    void runStep(const ActionStep& step, bool insideMacro);

    void sendKeyboard(uint8_t modifiers, const uint8_t keys[6]);
    void sendConsumer(uint16_t usage);
    void sendMouse(uint8_t buttons, int8_t wheel, int8_t pan);
};

extern HIDManager HIDManagerInstance;

#endif
