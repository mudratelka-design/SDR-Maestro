//=============================================================================
// File: UsbHidTransport.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "UsbHidTransport.h"

#if SDR_MAESTRO_USB_HID_SUPPORTED

#include <USB.h>
#include <USBHID.h>

#include "HidCodes.h"

namespace
{
    // Same layout as the BLE report map (BleHidKeyboard.cpp), plus a
    // battery-strength input report (Generic Device Controls page) inside
    // the consumer collection. Linux shows that as the device's battery;
    // Windows and Android ignore it over USB (they show BLE battery only).
    const uint8_t USB_REPORT_DESCRIPTOR[] =
    {
        // ---- Keyboard ------------------------------------------------------
        0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
        0x85, HidReportId::KEYBOARD,
        0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
        0x75, 0x01, 0x95, 0x08, 0x81, 0x02,             // modifiers
        0x95, 0x01, 0x75, 0x08, 0x81, 0x01,             // reserved
        0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05,
        0x91, 0x02,                                     // LEDs (output)
        0x95, 0x01, 0x75, 0x03, 0x91, 0x01,             // LED padding
        0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x26, 0xFF, 0x00,
        0x05, 0x07, 0x19, 0x00, 0x29, 0xFF, 0x81, 0x00, // 6 key slots
        0xC0,

        // ---- Consumer control + battery ------------------------------------
        0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01,
        0x85, HidReportId::CONSUMER,
        0x15, 0x00, 0x26, 0xFF, 0x03, 0x19, 0x00, 0x2A, 0xFF, 0x03,
        0x75, 0x10, 0x95, 0x01, 0x81, 0x00,
        0x85, HidReportId::BATTERY,
        0x05, 0x06,                                     // USAGE_PAGE (Generic Device Controls)
        0x09, 0x20,                                     // USAGE (Battery Strength)
        0x15, 0x00, 0x25, 0x64,                         // 0..100 %
        0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
        0xC0,

        // ---- Mouse ---------------------------------------------------------
        0x05, 0x01, 0x09, 0x02, 0xA1, 0x01,
        0x85, HidReportId::MOUSE,
        0x09, 0x01, 0xA1, 0x00,
        0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
        0x95, 0x05, 0x75, 0x01, 0x81, 0x02,             // 5 buttons
        0x95, 0x01, 0x75, 0x03, 0x81, 0x03,             // padding
        0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09, 0x38,
        0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06, // X, Y, wheel
        0x05, 0x0C, 0x0A, 0x38, 0x02,
        0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06, // AC Pan
        0xC0,
        0xC0
    };

    USBHID usbHid;

    class MaestroUsbDevice : public USBHIDDevice
    {
    public:
        MaestroUsbDevice()
        {
            static bool registered = false;
            if (!registered)
            {
                registered = true;
                USBHID::addDevice(this, sizeof(USB_REPORT_DESCRIPTOR));
            }
        }

        uint16_t _onGetDescriptor(uint8_t* buffer) override
        {
            memcpy(buffer, USB_REPORT_DESCRIPTOR, sizeof(USB_REPORT_DESCRIPTOR));
            return sizeof(USB_REPORT_DESCRIPTOR);
        }

        // Keyboard LED state from the host (Caps Lock etc.) - not used.
        void _onOutput(uint8_t /*reportId*/, const uint8_t* /*buffer*/, uint16_t /*len*/) override {}
    };

    MaestroUsbDevice usbDevice;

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

    void send(uint8_t reportId, const void* data, size_t len)
    {
        if (usbHid.ready())
        {
            usbHid.SendReport(reportId, data, len);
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

    usbHid.begin();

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

void UsbHidTransport::sendKeyboard(uint8_t modifiers, const uint8_t keys[6])
{
    if (!isConnected())
    {
        return;
    }

    const uint8_t report[8] = { modifiers, 0, keys[0], keys[1], keys[2], keys[3], keys[4], keys[5] };
    send(HidReportId::KEYBOARD, report, sizeof(report));
}

void UsbHidTransport::sendConsumer(uint16_t usage)
{
    if (!isConnected())
    {
        return;
    }

    const uint8_t report[2] = { static_cast<uint8_t>(usage & 0xFF), static_cast<uint8_t>(usage >> 8) };
    send(HidReportId::CONSUMER, report, sizeof(report));
}

void UsbHidTransport::sendMouse(uint8_t buttons, int8_t x, int8_t y, int8_t wheel, int8_t pan)
{
    if (!isConnected())
    {
        return;
    }

    const uint8_t report[5] =
    {
        buttons,
        static_cast<uint8_t>(x),
        static_cast<uint8_t>(y),
        static_cast<uint8_t>(wheel),
        static_cast<uint8_t>(pan)
    };
    send(HidReportId::MOUSE, report, sizeof(report));
}

void UsbHidTransport::setBatteryLevel(uint8_t percent)
{
    if (!isConnected())
    {
        return;
    }

    const uint8_t report[1] = { percent > 100 ? static_cast<uint8_t>(100) : percent };
    send(HidReportId::BATTERY, report, sizeof(report));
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

void UsbHidTransport::sendKeyboard(uint8_t /*modifiers*/, const uint8_t /*keys*/[6])
{
}

void UsbHidTransport::sendConsumer(uint16_t /*usage*/)
{
}

void UsbHidTransport::sendMouse(uint8_t /*buttons*/, int8_t /*x*/, int8_t /*y*/, int8_t /*wheel*/, int8_t /*pan*/)
{
}

void UsbHidTransport::setBatteryLevel(uint8_t /*percent*/)
{
}

#endif
