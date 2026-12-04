//=============================================================================
// File: EncoderManager.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Reads both quadrature pins and only counts a click once a full detent's
// worth of valid transitions has accumulated. Invalid / bounced
// transitions are ignored instead of turning into phantom steps.
//
// Commit 13: decoding moved into a pin-change interrupt (both pins, both
// edges), so turns are never missed while the loop is blocked sending key
// presses. The interrupt routine and everything it touches live in IRAM /
// DRAM, so it is also safe while flash is being written (saving settings).
//
// If a knob feels reversed (turnRight fires turnLeft's action), swap pinA
// and pinB for that encoder in Config.h.
//=============================================================================

#include "EncoderManager.h"

#include "soc/soc.h"
#include "soc/gpio_reg.h"

#include "Events.h"
#include "Queue.h"
#include "Settings.h"

namespace
{
    // Index = (previous 2-bit AB state << 2) | (current 2-bit AB state).
    // Value = +1 for a valid clockwise step, -1 for counter-clockwise,
    //          0 for a repeated/invalid/bounced transition (ignored).
    DRAM_ATTR const int8_t QUADRATURE_TABLE[16] =
    {
         0, -1,  1,  0,
         1,  0,  0, -1,
        -1,  0,  0,  1,
         0,  1, -1,  0
    };

    struct EncoderState
    {
        uint32_t maskA;
        uint32_t maskB;
        uint8_t  lastState;
        int8_t   accumulator;
        int16_t  clicks;      // + clockwise, - counter-clockwise, not yet reported
    };

    DRAM_ATTR volatile EncoderState encoderStates[ENCODER_COUNT];
    DRAM_ATTR volatile int8_t stepsPerDetent = ENCODER_STEPS_PER_DETENT;

    portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;

    void IRAM_ATTR onEncoderEdge(void* arg)
    {
        const uint32_t index = reinterpret_cast<uint32_t>(arg);
        volatile EncoderState& enc = encoderStates[index];

        // Encoder pins are all below GPIO32 (see Config.h), so the low
        // input register holds them.
        const uint32_t in = REG_READ(GPIO_IN_REG);
        const uint8_t state = static_cast<uint8_t>((((in & enc.maskA) ? 1 : 0) << 1) | ((in & enc.maskB) ? 1 : 0));

        portENTER_CRITICAL_ISR(&encoderMux);

        if (state != enc.lastState)
        {
            const uint8_t tableIndex = static_cast<uint8_t>(((enc.lastState << 2) | state) & 0x0F);
            enc.accumulator = static_cast<int8_t>(enc.accumulator + QUADRATURE_TABLE[tableIndex]);
            enc.lastState = state;

            if (enc.accumulator >= stepsPerDetent)
            {
                enc.accumulator = 0;
                enc.clicks = static_cast<int16_t>(enc.clicks + 1);
            }
            else if (enc.accumulator <= -stepsPerDetent)
            {
                enc.accumulator = 0;
                enc.clicks = static_cast<int16_t>(enc.clicks - 1);
            }
        }

        portEXIT_CRITICAL_ISR(&encoderMux);
    }
}

void EncoderManager::begin()
{
    stepsPerDetent = static_cast<int8_t>(SettingsInstance.get().stepsPerDetent);

    for (uint8_t i = 0; i < ENCODER_COUNT; i++)
    {
        pinMode(ENCODERS[i].pinA, INPUT);
        pinMode(ENCODERS[i].pinB, INPUT);

        const uint8_t a = digitalRead(ENCODERS[i].pinA);
        const uint8_t b = digitalRead(ENCODERS[i].pinB);

        encoderStates[i].maskA = 1UL << ENCODERS[i].pinA;
        encoderStates[i].maskB = 1UL << ENCODERS[i].pinB;
        encoderStates[i].lastState = static_cast<uint8_t>((a << 1) | b);
        encoderStates[i].accumulator = 0;
        encoderStates[i].clicks = 0;

        void* arg = reinterpret_cast<void*>(static_cast<uint32_t>(i));
        attachInterruptArg(ENCODERS[i].pinA, onEncoderEdge, arg, CHANGE);
        attachInterruptArg(ENCODERS[i].pinB, onEncoderEdge, arg, CHANGE);
    }
}

void EncoderManager::update()
{
    // Pick up a changed "steps per click" setting.
    stepsPerDetent = static_cast<int8_t>(SettingsInstance.get().stepsPerDetent);

    const uint32_t now = millis();

    for (uint8_t i = 0; i < ENCODER_COUNT; i++)
    {
        portENTER_CRITICAL(&encoderMux);
        int16_t clicks = encoderStates[i].clicks;
        encoderStates[i].clicks = 0;
        portEXIT_CRITICAL(&encoderMux);

        // One event per click, so per-click tuning (divider, acceleration)
        // keeps working. If the queue is full, the rest are dropped rather
        // than replayed late.
        while (clicks != 0)
        {
            Event event;
            event.encoder = i;
            event.time = now;

            if (clicks > 0)
            {
                event.type = EventType::EncoderClockwise;
                event.value = 1;
                clicks--;
            }
            else
            {
                event.type = EventType::EncoderCounterClockwise;
                event.value = -1;
                clicks++;
            }

            if (!EventQueue.push(event))
            {
                break;
            }
        }
    }
}
