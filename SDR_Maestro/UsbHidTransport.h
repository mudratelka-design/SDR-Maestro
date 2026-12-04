//=============================================================================
// File: UsbHidTransport.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// USB HID over the ESP32-S3's native USB port: keyboard + consumer control
// + mouse + battery strength, using only the USB/USBHID classes bundled
// with ESP32 Arduino core 3.x (no external library).
//
// Commit 13: instead of the core's USBHIDKeyboard / USBHIDConsumerControl
// classes, this registers ONE custom HID device with its own report
// descriptor (the same layout as the BLE side). That gives raw usage
// codes for every key, several keys at once, the mouse, and a battery
// report - none of which the core's keyboard class can do.
//
// HOW THE AUTO-SWITCH WORKS
// ----------------------------------------------------------------------
// The USB stack reports when a host has enumerated/resumed us and when it
// has gone away. While a host is attached, HIDManager routes output over
// USB; unplug the cable and it falls back to BLE. A plain USB charger does
// not enumerate a HID host, so that stays on BLE.
//
// BOARD SETTING THIS REQUIRES
// ----------------------------------------------------------------------
//     Tools > USB Mode  =  "USB-OTG (TinyUSB)"
//
// With "Hardware CDC and JTAG" the HID classes are not built into the core.
// Everything below is guarded on ARDUINO_USB_MODE, so the sketch still
// compiles: this class becomes a no-op that always reports "not connected"
// and all output goes over BLE.
//=============================================================================

// NAMING NOTE: this file is deliberately NOT called UsbHidKeyboard.h.
// Windows file systems are case-insensitive, and the sketch folder sits on
// the include path ahead of the core's libraries - so a sketch file named
// "UsbHidKeyboard.h" would silently replace the core's <USBHIDKeyboard.h>.
// Keep this filename distinct from every ESP32 core header.

#ifndef SDR_MAESTRO_USB_HID_TRANSPORT_H
#define SDR_MAESTRO_USB_HID_TRANSPORT_H

#include <Arduino.h>

#include "Types.h"

// ARDUINO_USB_MODE == 0 -> USB-OTG (TinyUSB): HID is possible.
// ARDUINO_USB_MODE == 1 -> Hardware CDC and JTAG: HID is not available.
#if defined(ARDUINO_USB_MODE) && (ARDUINO_USB_MODE == 0)
    #define SDR_MAESTRO_USB_HID_SUPPORTED 1
#else
    #define SDR_MAESTRO_USB_HID_SUPPORTED 0
#endif

class UsbHidTransport
{
public:
    void begin();

    // True if this build can do USB HID at all (USB Mode = USB-OTG).
    bool isAvailable() const;

    // True if a USB host is currently attached and enumerated.
    bool isConnected() const;

    void sendKeyboard(uint8_t modifiers, const uint8_t keys[6]);
    void sendConsumer(uint16_t usage);
    void sendMouse(uint8_t buttons, int8_t x, int8_t y, int8_t wheel, int8_t pan);
    void setBatteryLevel(uint8_t percent);

private:
    bool started = false;
};

#endif
