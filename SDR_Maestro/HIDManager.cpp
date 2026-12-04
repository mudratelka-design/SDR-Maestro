//=============================================================================
// File: HIDManager.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "HIDManager.h"

#include "Config.h"
#include "Logger.h"
#include "Settings.h"
#include "ProfileManager.h"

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

bool HIDManager::useUsb() const
{
    return SettingsInstance.get().usbAutoSwitch && usb.isConnected();
}

void HIDManager::sendKeyboard(uint8_t modifiers, const uint8_t keys[6])
{
    if (useUsb())
    {
        usb.sendKeyboard(modifiers, keys);
    }
    else
    {
        ble.sendKeyboard(modifiers, keys);
    }
}

void HIDManager::sendConsumer(uint16_t usage)
{
    if (useUsb())
    {
        usb.sendConsumer(usage);
    }
    else
    {
        ble.sendConsumer(usage);
    }
}

void HIDManager::sendMouse(uint8_t buttons, int8_t wheel, int8_t pan)
{
    if (useUsb())
    {
        usb.sendMouse(buttons, 0, 0, wheel, pan);
    }
    else
    {
        ble.sendMouse(buttons, 0, 0, wheel, pan);
    }
}

void HIDManager::setBatteryLevel(uint8_t percent)
{
    ble.setBatteryLevel(percent);
    usb.setBatteryLevel(percent);
}

void HIDManager::run(const Binding& binding, uint8_t repeat)
{
    if (!isConnected() || binding.isEmpty())
    {
        return;
    }

    for (uint8_t r = 0; r < repeat; r++)
    {
        for (uint8_t i = 0; i < BINDING_MAX_STEPS; i++)
        {
            runStep(binding.steps[i], false);
        }
    }
}

void HIDManager::runStep(const ActionStep& step, bool insideMacro)
{
    const uint8_t holdMs = SettingsInstance.get().keyHoldMs;

    switch (step.type)
    {
        case StepType::Combo:
        {
            const uint8_t keys[6] = { step.keys[0], step.keys[1], step.keys[2], 0, 0, 0 };
            const uint8_t noKeys[6] = { 0, 0, 0, 0, 0, 0 };

            const bool hasKeyboard = (step.modifiers != 0) || (step.keys[0] | step.keys[1] | step.keys[2]) != 0;
            const bool hasMouse = (step.mouseButtons != 0) || (step.wheel != 0) || (step.pan != 0);

            // Press: keyboard part first, so CTRL+MOUSE:WHEEL_UP arrives
            // with Ctrl already held.
            if (hasKeyboard)
            {
                sendKeyboard(step.modifiers, keys);
            }
            if (hasMouse)
            {
                if (hasKeyboard)
                {
                    delay(holdMs);
                }
                sendMouse(step.mouseButtons, step.wheel, step.pan);
            }

            delay(holdMs);

            // Release in reverse order.
            if (hasMouse)
            {
                sendMouse(0, 0, 0);
                if (hasKeyboard)
                {
                    delay(holdMs);
                }
            }
            if (hasKeyboard)
            {
                sendKeyboard(0, noKeys);
            }

            delay(2);
            break;
        }

        case StepType::Media:
            sendConsumer(step.value());
            delay(holdMs);
            sendConsumer(0);
            delay(2);
            break;

        case StepType::Delay:
            delay(min<uint16_t>(step.value(), MAX_DELAY_STEP_MS));
            break;

        case StepType::Macro:
        {
            // Macros don't nest: a MACRO: step inside a macro is ignored,
            // which also rules out endless loops.
            if (insideMacro)
            {
                break;
            }

            const Macro& macro = ProfileManagerInstance.getMacro(static_cast<uint8_t>(step.value()));

            for (uint8_t i = 0; i < MACRO_MAX_STEPS; i++)
            {
                runStep(macro.steps[i], true);
            }
            break;
        }

        case StepType::None:
        default:
            break;
    }
}
