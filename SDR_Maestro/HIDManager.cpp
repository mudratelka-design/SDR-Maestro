//=============================================================================
// File: HIDManager.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "HIDManager.h"

#include "Config.h"
#include "Logger.h"

HIDManager HIDManagerInstance;

void HIDManager::begin()
{
    // USB first: enumeration takes a moment, and starting it before the
    // BLE stack keeps the two initializations from overlapping.
    usb.begin();

    if (usb.isAvailable())
    {
        LoggerInstance.info("USB HID interface enabled (USB-OTG / TinyUSB mode).");
    }
    else
    {
        LoggerInstance.info("USB HID not built in - USB Mode is \"Hardware CDC and JTAG\". BLE only.");
    }

    ble.begin("SDR Maestro", "mudratelka-design", 100);
}

void HIDManager::update()
{
    // Both transports report their state through callbacks/events, so
    // there is nothing to poll here. Kept for interface symmetry.
}

bool HIDManager::isBleConnected() const
{
    return ble.isConnected();
}

bool HIDManager::isUsbConnected() const
{
    return usb.isConnected();
}

bool HIDManager::isUsbAvailable() const
{
    return usb.isAvailable();
}

bool HIDManager::isConnected() const
{
    return isUsbConnected() || isBleConnected();
}

void HIDManager::execute(const KeyAction& action)
{
    const bool useUsb = USB_HID_AUTO_SWITCH && usb.isConnected();

    switch (action.type)
    {
        case KeyType::Key:
            if (useUsb)
            {
                usb.sendKey(action.key, action.modifier);
            }
            else
            {
                ble.sendKey(action.key, action.modifier);
            }
            break;

        case KeyType::MediaKey:
            if (useUsb)
            {
                usb.sendMediaKey(action.key);
            }
            else
            {
                ble.sendMediaKey(action.key);
            }
            break;

        case KeyType::None:
        default:
            break;
    }
}
