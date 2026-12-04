//=============================================================================
// File: UsbHidTransport.h
// Commit: 12
// Version: 0.4.0
//=============================================================================
//
// USB HID keyboard + consumer-control transmitter over the ESP32-S3's
// native USB port, using only the USB/USBHID classes bundled with ESP32
// Arduino core 3.x (no external library).
//
// HOW THE AUTO-SWITCH WORKS
// ----------------------------------------------------------------------
// The USB device stack tells us when a host has enumerated/resumed us
// (ARDUINO_USB_STARTED_EVENT / ARDUINO_USB_RESUME_EVENT) and when it has
// gone away (ARDUINO_USB_STOPPED_EVENT / ARDUINO_USB_SUSPEND_EVENT).
// While a host is attached, HIDManager routes every key press over USB;
// the moment the cable is pulled, it silently falls back to BLE. Plugging
// into a plain USB charger does not enumerate a HID host, so that stays on
// BLE too.
//
// BOARD SETTING THIS REQUIRES
// ----------------------------------------------------------------------
//     Tools > USB Mode  =  "USB-OTG (TinyUSB)"
//
// That is the ONLY way the ESP32-S3 can present itself as a USB keyboard;
// with "Hardware CDC and JTAG" the chip exposes a serial/JTAG device
// instead, and the HID classes are not built into the core at all.
//
// So that the sketch compiles either way, everything below is guarded on
// ARDUINO_USB_MODE. In Hardware-CDC mode this class degrades to a no-op
// that always reports "not connected", the sketch builds and runs exactly
// as before, and all key presses go over BLE. isAvailable() reports which
// of the two you compiled.
//=============================================================================

// NAMING NOTE: this file is deliberately NOT called UsbHidKeyboard.h.
// Windows filesystems are case-insensitive, and the sketch folder sits on
// the compiler's include path ahead of the core's libraries - so a sketch
// file named "UsbHidKeyboard.h" silently satisfies the core's own
// #include <USBHIDKeyboard.h>. Because the include guard has already
// fired by then, that include expands to nothing and USBHIDKeyboard is
// never declared. Keep this filename distinct from every ESP32 core
// header, case-insensitively.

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

    // True if this build can do USB HID at all (i.e. was compiled with
    // USB Mode = USB-OTG (TinyUSB)).
    bool isAvailable() const;

    // True if a USB host is currently attached and enumerated.
    bool isConnected() const;

    void sendKey(uint8_t keyCode, uint8_t modifier = 0);
    void sendMediaKey(uint8_t usageCode);

private:
    bool started = false;
};

#endif
