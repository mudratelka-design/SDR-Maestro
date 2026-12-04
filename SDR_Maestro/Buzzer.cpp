//=============================================================================
// File: Buzzer.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "Buzzer.h"

#include "Config.h"

Buzzer BuzzerInstance;

void Buzzer::begin()
{
    if (!BUZZER_ENABLED)
    {
        return;
    }

    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    head = 0;
    tail = 0;
    pending = 0;

    current = Sequence{};
    toneOn = false;
    nextChangeAt = 0;
}

void Buzzer::beepShort(uint8_t count)
{
    enqueue(count, BEEP_SHORT_MS, BEEP_GAP_MS);
}

void Buzzer::beepLong(uint8_t count)
{
    enqueue(count, BEEP_LONG_MS, BEEP_GAP_MS);
}

bool Buzzer::isBusy() const
{
    return (current.count > 0) || (pending > 0);
}

void Buzzer::enqueue(uint8_t count, uint16_t onMs, uint16_t offMs)
{
    if (!BUZZER_ENABLED || count == 0 || pending >= QueueCapacity)
    {
        return;
    }

    queue[head].count = count;
    queue[head].onMs = onMs;
    queue[head].offMs = offMs;

    head = static_cast<uint8_t>((head + 1) % QueueCapacity);
    pending++;
}

void Buzzer::startTone()
{
    // tone() is provided by the ESP32 Arduino core itself (esp32-hal-ledc),
    // so no external library or manual LEDC channel juggling is needed.
    tone(BUZZER_PIN, BUZZER_FREQUENCY_HZ);
    toneOn = true;
}

void Buzzer::stopTone()
{
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);
    toneOn = false;
}

void Buzzer::update()
{
    if (!BUZZER_ENABLED)
    {
        return;
    }

    const uint32_t now = millis();

    // Idle: pull the next queued sequence, if any.
    if (current.count == 0)
    {
        if (pending == 0)
        {
            return;
        }

        current = queue[tail];
        tail = static_cast<uint8_t>((tail + 1) % QueueCapacity);
        pending--;

        startTone();
        nextChangeAt = now + current.onMs;
        return;
    }

    if (static_cast<int32_t>(now - nextChangeAt) < 0)
    {
        return; // still inside the current on/off phase
    }

    if (toneOn)
    {
        stopTone();

        current.count--;

        if (current.count == 0)
        {
            return; // sequence finished; next update() picks up the next one
        }

        nextChangeAt = now + current.offMs;
    }
    else
    {
        startTone();
        nextChangeAt = now + current.onMs;
    }
}
