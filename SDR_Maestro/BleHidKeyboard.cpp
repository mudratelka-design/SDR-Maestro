//=============================================================================
// File: BleHidKeyboard.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "BleHidKeyboard.h"

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLEHIDDevice.h>
#include <BLESecurity.h>
#include <BLE2902.h>

namespace
{
    // Report map: keyboard (ID 1, with LED output), consumer control
    // (ID 2) and mouse (ID 3). The same layout is used over USB
    // (UsbHidTransport.cpp), plus a USB-only battery report.
    const uint8_t HID_REPORT_DESCRIPTOR[] =
    {
        // ---- Keyboard ------------------------------------------------------
        0x05, 0x01,              // USAGE_PAGE (Generic Desktop)
        0x09, 0x06,              // USAGE (Keyboard)
        0xA1, 0x01,              // COLLECTION (Application)
        0x85, HidReportId::KEYBOARD,
        0x05, 0x07,              //   USAGE_PAGE (Keyboard/Keypad)
        0x19, 0xE0,              //   USAGE_MINIMUM (Left Control)
        0x29, 0xE7,              //   USAGE_MAXIMUM (Right GUI)
        0x15, 0x00,              //   LOGICAL_MINIMUM (0)
        0x25, 0x01,              //   LOGICAL_MAXIMUM (1)
        0x75, 0x01,              //   REPORT_SIZE (1)
        0x95, 0x08,              //   REPORT_COUNT (8)   ; modifier byte
        0x81, 0x02,              //   INPUT (Data,Var,Abs)
        0x95, 0x01,              //   REPORT_COUNT (1)
        0x75, 0x08,              //   REPORT_SIZE (8)    ; reserved byte
        0x81, 0x01,              //   INPUT (Const,Array,Abs)
        0x95, 0x05,              //   REPORT_COUNT (5)   ; LEDs
        0x75, 0x01,              //   REPORT_SIZE (1)
        0x05, 0x08,              //   USAGE_PAGE (LEDs)
        0x19, 0x01,              //   USAGE_MINIMUM (Num Lock)
        0x29, 0x05,              //   USAGE_MAXIMUM (Kana)
        0x91, 0x02,              //   OUTPUT (Data,Var,Abs)
        0x95, 0x01,              //   REPORT_COUNT (1)   ; LED padding
        0x75, 0x03,              //   REPORT_SIZE (3)
        0x91, 0x01,              //   OUTPUT (Const,Array,Abs)
        0x95, 0x06,              //   REPORT_COUNT (6)   ; up to 6 keys
        0x75, 0x08,              //   REPORT_SIZE (8)
        0x15, 0x00,              //   LOGICAL_MINIMUM (0)
        0x26, 0xFF, 0x00,        //   LOGICAL_MAXIMUM (255)
        0x05, 0x07,              //   USAGE_PAGE (Keyboard/Keypad)
        0x19, 0x00,              //   USAGE_MINIMUM (0)
        0x29, 0xFF,              //   USAGE_MAXIMUM (255)
        0x81, 0x00,              //   INPUT (Data,Array,Abs)
        0xC0,                    // END_COLLECTION

        // ---- Consumer control (media keys) ---------------------------------
        0x05, 0x0C,              // USAGE_PAGE (Consumer)
        0x09, 0x01,              // USAGE (Consumer Control)
        0xA1, 0x01,              // COLLECTION (Application)
        0x85, HidReportId::CONSUMER,
        0x15, 0x00,              //   LOGICAL_MINIMUM (0)
        0x26, 0xFF, 0x03,        //   LOGICAL_MAXIMUM (1023)
        0x19, 0x00,              //   USAGE_MINIMUM (0)
        0x2A, 0xFF, 0x03,        //   USAGE_MAXIMUM (1023)
        0x75, 0x10,              //   REPORT_SIZE (16)
        0x95, 0x01,              //   REPORT_COUNT (1)
        0x81, 0x00,              //   INPUT (Data,Array,Abs)
        0xC0,                    // END_COLLECTION

        // ---- Mouse ---------------------------------------------------------
        0x05, 0x01,              // USAGE_PAGE (Generic Desktop)
        0x09, 0x02,              // USAGE (Mouse)
        0xA1, 0x01,              // COLLECTION (Application)
        0x85, HidReportId::MOUSE,
        0x09, 0x01,              //   USAGE (Pointer)
        0xA1, 0x00,              //   COLLECTION (Physical)
        0x05, 0x09,              //     USAGE_PAGE (Button)
        0x19, 0x01,              //     USAGE_MINIMUM (Button 1)
        0x29, 0x05,              //     USAGE_MAXIMUM (Button 5)
        0x15, 0x00,              //     LOGICAL_MINIMUM (0)
        0x25, 0x01,              //     LOGICAL_MAXIMUM (1)
        0x95, 0x05,              //     REPORT_COUNT (5)
        0x75, 0x01,              //     REPORT_SIZE (1)
        0x81, 0x02,              //     INPUT (Data,Var,Abs)
        0x95, 0x01,              //     REPORT_COUNT (1)   ; padding
        0x75, 0x03,              //     REPORT_SIZE (3)
        0x81, 0x03,              //     INPUT (Const,Var,Abs)
        0x05, 0x01,              //     USAGE_PAGE (Generic Desktop)
        0x09, 0x30,              //     USAGE (X)
        0x09, 0x31,              //     USAGE (Y)
        0x09, 0x38,              //     USAGE (Wheel)
        0x15, 0x81,              //     LOGICAL_MINIMUM (-127)
        0x25, 0x7F,              //     LOGICAL_MAXIMUM (127)
        0x75, 0x08,              //     REPORT_SIZE (8)
        0x95, 0x03,              //     REPORT_COUNT (3)
        0x81, 0x06,              //     INPUT (Data,Var,Rel)
        0x05, 0x0C,              //     USAGE_PAGE (Consumer)
        0x0A, 0x38, 0x02,        //     USAGE (AC Pan)  ; horizontal wheel
        0x15, 0x81,              //     LOGICAL_MINIMUM (-127)
        0x25, 0x7F,              //     LOGICAL_MAXIMUM (127)
        0x75, 0x08,              //     REPORT_SIZE (8)
        0x95, 0x01,              //     REPORT_COUNT (1)
        0x81, 0x06,              //     INPUT (Data,Var,Rel)
        0xC0,                    //   END_COLLECTION
        0xC0                     // END_COLLECTION
    };
}

// Bridges BLE connection events back onto the owning BleHidKeyboard.
class HidServerCallbacks : public BLEServerCallbacks
{
public:
    explicit HidServerCallbacks(BleHidKeyboard* owner) : owner(owner) {}

    void onConnect(BLEServer* /*pServer*/)
    {
        owner->setConnected(true);
    }

    void onDisconnect(BLEServer* /*pServer*/)
    {
        owner->setConnected(false);

        // A BLE peripheral stops advertising once connected; restart it so
        // the host (or another host) can reconnect after this disconnect.
        BLEDevice::startAdvertising();
    }

private:
    BleHidKeyboard* owner;
};

void BleHidKeyboard::begin(const char* deviceName, const char* manufacturer, uint8_t initialBattery)
{
    BLEDevice::init(deviceName);

    // Security: bond ("remember this host") + Secure Connections, no
    // keyboard/display on our side -> "Just Works" pairing without a PIN.
    // Windows requires the bond before it accepts HID reports.
    BLESecurity* security = new BLESecurity();
    security->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
    security->setCapability(ESP_IO_CAP_NONE);
    security->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    security->setRespEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);

    BLEServer* server = BLEDevice::createServer();
    server->setCallbacks(new HidServerCallbacks(this));

    BLEHIDDevice* hid = new BLEHIDDevice(server);

    hid->manufacturer()->setValue(manufacturer);  // Fix (Commit 10): create the characteristic via
                                                  // the no-arg getter first; the single-arg setter
                                                  // dereferences an uninitialized pointer and
                                                  // causes a LoadProhibited boot crash.
    hid->pnp(0x02, 0x303A, 0x0002, 0x0100);       // 0x303A = Espressif's USB VID
    hid->hidInfo(0x00, 0x01);

    keyboardReport    = hid->inputReport(HidReportId::KEYBOARD);
    keyboardLedReport = hid->outputReport(HidReportId::KEYBOARD);
    mediaReport       = hid->inputReport(HidReportId::CONSUMER);
    mouseReport       = hid->inputReport(HidReportId::MOUSE);

    hid->reportMap(const_cast<uint8_t*>(HID_REPORT_DESCRIPTOR), sizeof(HID_REPORT_DESCRIPTOR));

    // Battery Level characteristic (0x2A19) - created by BLEHIDDevice; we
    // keep a pointer so we can notify the host when the level changes.
    batteryLevel = hid->batteryService()->getCharacteristic(BLEUUID(static_cast<uint16_t>(0x2A19)));

    hid->startServices();

    lastBattery = initialBattery;
    hid->setBatteryLevel(initialBattery);

    BLEAdvertising* advertising = server->getAdvertising();
    advertising->setAppearance(HID_KEYBOARD);
    advertising->addServiceUUID(hid->hidService()->getUUID());
    advertising->setScanResponse(true);

    BLEDevice::startAdvertising();
}

bool BleHidKeyboard::isConnected() const
{
    return connected;
}

void BleHidKeyboard::setConnected(bool state)
{
    connected = state;
}

void BleHidKeyboard::sendKeyboard(uint8_t modifiers, const uint8_t keys[6])
{
    if (!connected || keyboardReport == nullptr)
    {
        return;
    }

    uint8_t report[8] = { modifiers, 0, keys[0], keys[1], keys[2], keys[3], keys[4], keys[5] };
    keyboardReport->setValue(report, sizeof(report));
    keyboardReport->notify();
}

void BleHidKeyboard::sendConsumer(uint16_t usage)
{
    if (!connected || mediaReport == nullptr)
    {
        return;
    }

    uint8_t report[2] = { static_cast<uint8_t>(usage & 0xFF), static_cast<uint8_t>(usage >> 8) };
    mediaReport->setValue(report, sizeof(report));
    mediaReport->notify();
}

void BleHidKeyboard::sendMouse(uint8_t buttons, int8_t x, int8_t y, int8_t wheel, int8_t pan)
{
    if (!connected || mouseReport == nullptr)
    {
        return;
    }

    uint8_t report[5] =
    {
        buttons,
        static_cast<uint8_t>(x),
        static_cast<uint8_t>(y),
        static_cast<uint8_t>(wheel),
        static_cast<uint8_t>(pan)
    };
    mouseReport->setValue(report, sizeof(report));
    mouseReport->notify();
}

void BleHidKeyboard::setBatteryLevel(uint8_t percent)
{
    if (percent > 100)
    {
        percent = 100;
    }

    lastBattery = percent;

    if (batteryLevel == nullptr)
    {
        return;
    }

    batteryLevel->setValue(&lastBattery, 1);

    if (connected)
    {
        batteryLevel->notify();
    }
}
