//=============================================================================
// File: Types.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// What an encoder event does is a Binding: a short list of ActionSteps
// played one after another. One ActionStep can press several things at
// the same time (a "chord"): modifiers + up to 3 keys + mouse buttons +
// a wheel movement - e.g. CTRL+MOUSE:WHEEL_UP (zoom). See ActionCodec.h
// for the text format used on the web page.
//=============================================================================

#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

#include "Config.h"

enum class StepType : uint8_t
{
    None  = 0,
    Combo = 1,   // modifiers + keys + mouse buttons + wheel, pressed together
    Media = 2,   // consumer-control usage (volume, mute, play, ...)
    Delay = 3,   // pause, in ms
    Macro = 4    // run macro number N (0-based index stored in value)
};

constexpr uint8_t STEP_MAX_KEYS = 3;

// Exactly 8 bytes - stored as-is in flash, so keep the layout stable.
struct ActionStep
{
    StepType type = StepType::None;
    uint8_t  modifiers = 0;                 // HidKey::LEFT_CTRL | ...
    uint8_t  keys[STEP_MAX_KEYS] = {0, 0, 0}; // keyboard usage codes; for
                                            // Media/Delay/Macro keys[0..1]
                                            // hold a 16-bit value instead
    uint8_t  mouseButtons = 0;              // HidMouse::LEFT | ...
    int8_t   wheel = 0;                     // + = scroll up
    int8_t   pan = 0;                       // + = scroll right

    uint16_t value() const
    {
        return static_cast<uint16_t>(keys[0] | (static_cast<uint16_t>(keys[1]) << 8));
    }

    void setValue(uint16_t v)
    {
        keys[0] = static_cast<uint8_t>(v & 0xFF);
        keys[1] = static_cast<uint8_t>(v >> 8);
        keys[2] = 0;
    }

    bool isEmpty() const
    {
        return type == StepType::None;
    }
};

static_assert(sizeof(ActionStep) == 8, "ActionStep must stay 8 bytes (stored in NVS)");

struct Binding
{
    ActionStep steps[BINDING_MAX_STEPS];

    bool isEmpty() const
    {
        for (uint8_t i = 0; i < BINDING_MAX_STEPS; i++)
        {
            if (!steps[i].isEmpty())
            {
                return false;
            }
        }
        return true;
    }
};

struct Macro
{
    char       name[MACRO_NAME_LEN] = {0};
    ActionStep steps[MACRO_MAX_STEPS];
};

// Per encoder, per profile: how a turn is translated into key presses.
struct EncoderTuning
{
    uint8_t multiplier = 1;   // presses sent per click (1..TUNING_MAX_MULTIPLIER)
    uint8_t divider = 1;      // clicks needed per press (1..TUNING_MAX_DIVIDER)
    uint8_t acceleration = 0; // 1 = fast turning sends more presses
};

// Column / storage order of the 4 events of one encoder.
enum EventSlot : uint8_t
{
    SLOT_TURN_LEFT  = 0,
    SLOT_TURN_RIGHT = 1,
    SLOT_SHORT      = 2,
    SLOT_LONG       = 3
};

#endif
