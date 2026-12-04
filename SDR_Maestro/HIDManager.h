//=============================================================================
// File: HIDManager.h
// Commit: 12
// Version: 0.4.0
//=============================================================================

#ifndef HID_MANAGER_H
#define HID_MANAGER_H

#include <Arduino.h>

#include "Types.h"
#include "BleHidKeyboard.h"
#include "UsbHidTransport.h"

// Owns both HID transports and decides which one a key press goes out on.
//
// Routing (USB_HID_AUTO_SWITCH in Config.h):
//   USB host attached  -> USB HID
//   otherwise          -> BLE HID
//
// Both interfaces stay live at the same time, so unplugging the cable
// hands control straight back to whatever the BLE host was, with no
// re-pairing and no reboot.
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

    void execute(const KeyAction& action);

private:
    BleHidKeyboard ble;
    UsbHidTransport usb;
};

extern HIDManager HIDManagerInstance;

#endif
