//=============================================================================
// File: UsbHidTransport.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "UsbHidTransport.h"

#if SDR_MAESTRO_USB_HID_SUPPORTED

#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDConsumerControl.h>

namespace
{
    USBHIDKeyboard        usbKeyboard;
    USBHIDConsumerControl usbConsumer;

    volatile bool usbHostAttached = false;

    void usbEventCallback(void* /*arg*/, esp_event_base_t base, int32_t id, void* /*data*/)
    {
        if (base != ARDUINO_USB_EVENTS)
        {
            return;
        }

        switch (id)
        {
            case ARDUINO_USB_STARTED_EVENT:
            case ARDUINO_USB_RESUME_EVENT:
                usbHostAttached = true;
                break;

            case ARDUINO_USB_STOPPED_EVENT:
            case ARDUINO_USB_SUSPEND_EVENT:
                usbHostAttached = false;
                break;

            default:
                break;
        }
    }
}

void UsbHidTransport::begin()
{
    if (started)
    {
        return;
    }

    USB.onEvent(usbEventCallback);

    usbKeyboard.begin();
    usbConsumer.begin();

    USB.productName("SDR Maestro");
    USB.manufacturerName("mudratelka-design");
    USB.begin();

    started = true;
}

bool UsbHidTransport::isAvailable() const
{
    return true;
}

bool UsbHidTransport::isConnected() const
{
    return started && usbHostAttached;
}

void UsbHidTransport::sendKey(uint8_t keyCode, uint8_t modifier)
{
    if (!isConnected())
    {
        return;
    }

    // USBHIDKeyboard::write() takes ASCII and runs it through its own
    // US-layout table, so it cannot express PAGE_UP, F7 or any other
    // non-printing key. press() can, via the offset convention the
    // Arduino Keyboard API has used for years and which the ESP32 core
    // inherits verbatim:
    //
    //     press(0x80 + n)      -> sets modifier bit n
    //                             (0=LCTRL 1=LSHIFT 2=LALT 3=LGUI
    //                              4=RCTRL 5=RSHIFT 6=RALT 7=RGUI)
    //     press(0x88 + code)   -> presses raw HID usage `code`
    //
    // Every key this project can bind is below 0x77, so it fits.

    for (uint8_t bit = 0; bit < 8; bit++)
    {
        if (modifier & (1 << bit))
        {
            usbKeyboard.press(static_cast<uint8_t>(0x80 + bit));
        }
    }

    usbKeyboard.press(static_cast<uint8_t>(0x88 + keyCode));

    delay(8); // let the host register press-then-release as two events

    usbKeyboard.releaseAll();
}

void UsbHidTransport::sendMediaKey(uint8_t usageCode)
{
    if (!isConnected())
    {
        return;
    }

    usbConsumer.press(usageCode);
    delay(8);
    usbConsumer.release();
}

#else // ---------------------------------------------------------------------
      // USB Mode = "Hardware CDC and JTAG": no USB HID in this build.

void UsbHidTransport::begin()
{
    started = false;
}

bool UsbHidTransport::isAvailable() const
{
    return false;
}

bool UsbHidTransport::isConnected() const
{
    return false;
}

void UsbHidTransport::sendKey(uint8_t /*keyCode*/, uint8_t /*modifier*/)
{
}

void UsbHidTransport::sendMediaKey(uint8_t /*usageCode*/)
{
}

#endif
