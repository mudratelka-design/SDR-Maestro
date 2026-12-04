//=============================================================================
// File: ActionManager.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "ActionManager.h"

#include "Queue.h"
#include "ProfileManager.h"
#include "HIDManager.h"
#include "Buzzer.h"

ActionManager ActionManagerInstance;

namespace
{
    // Acceleration: clicks closer together than these get multiplied.
    constexpr uint32_t ACCEL_FAST_MS   = 40;   // x4
    constexpr uint32_t ACCEL_MEDIUM_MS = 80;   // x2

    constexpr uint8_t MAX_REPEAT = 60;
}

void ActionManager::begin()
{
    for (uint8_t i = 0; i < ENCODER_COUNT; i++)
    {
        dividerCount[i] = 0;
        lastTurnTime[i] = 0;
    }
}

void ActionManager::attachHID(HIDManager* hid)
{
    hidManager = hid;
}

uint8_t ActionManager::turnRepeat(const Event& event)
{
    const uint8_t e = event.encoder;
    const EncoderTuning& tuning = ProfileManagerInstance.getTuning(e);

    const int8_t direction = (event.type == EventType::EncoderClockwise) ? 1 : -1;

    // Divider: only every Nth click in the same direction fires.
    const uint8_t divider = constrain(tuning.divider, static_cast<uint8_t>(1), TUNING_MAX_DIVIDER);

    if (divider > 1)
    {
        if ((dividerCount[e] > 0 && direction < 0) || (dividerCount[e] < 0 && direction > 0))
        {
            dividerCount[e] = 0; // direction changed - start counting again
        }

        dividerCount[e] = static_cast<int8_t>(dividerCount[e] + direction);

        if (abs(dividerCount[e]) < divider)
        {
            return 0;
        }

        dividerCount[e] = 0;
    }

    uint16_t repeat = constrain(tuning.multiplier, static_cast<uint8_t>(1), TUNING_MAX_MULTIPLIER);

    if (tuning.acceleration)
    {
        const uint32_t dt = event.time - lastTurnTime[e];

        if (dt < ACCEL_FAST_MS)
        {
            repeat *= 4;
        }
        else if (dt < ACCEL_MEDIUM_MS)
        {
            repeat *= 2;
        }
    }

    lastTurnTime[e] = event.time;

    return static_cast<uint8_t>(min<uint16_t>(repeat, MAX_REPEAT));
}

void ActionManager::update()
{
    Event event;

    while (EventQueue.pop(event))
    {
        // Optional debug click on every turn / press (Settings).
        BuzzerInstance.click();

        uint8_t repeat = 1;

        if (event.type == EventType::EncoderClockwise || event.type == EventType::EncoderCounterClockwise)
        {
            repeat = turnRepeat(event);
            if (repeat == 0)
            {
                continue;
            }
        }

        const Binding& binding = ProfileManagerInstance.getBinding(event.encoder, event.type);

        if (binding.isEmpty() || hidManager == nullptr)
        {
            continue;
        }

        hidManager->run(binding, repeat);
    }
}
