//=============================================================================
// File: Buzzer.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "Buzzer.h"

#include <math.h>

#include "Config.h"
#include "Settings.h"

Buzzer BuzzerInstance;

namespace
{
    constexpr uint8_t  PWM_RESOLUTION_BITS = 10;
    constexpr uint32_t PWM_FULL_SCALE = (1UL << PWM_RESOLUTION_BITS);

    // Volume % -> PWM duty. The tone's fundamental is proportional to
    // sin(pi * duty), so 50 % duty is loudest; asin() makes the volume
    // scale roughly linear: 50 % volume -> ~17 % duty.
    uint32_t dutyForVolume(uint8_t volumePercent)
    {
        if (volumePercent == 0)
        {
            return 0;
        }
        if (volumePercent >= 100)
        {
            return PWM_FULL_SCALE / 2;
        }

        const float v = volumePercent / 100.0f;
        const float duty = asinf(v) / static_cast<float>(M_PI);   // 0 .. 0.5
        uint32_t d = static_cast<uint32_t>(duty * PWM_FULL_SCALE + 0.5f);
        return d == 0 ? 1 : d;
    }
}

void Buzzer::begin()
{
    if (!BUZZER_ENABLED)
    {
        return;
    }

    attachedFrequency = SettingsInstance.get().buzzerFrequencyHz;
    attached = ledcAttach(BUZZER_PIN, attachedFrequency, PWM_RESOLUTION_BITS);

    if (attached)
    {
        ledcWrite(BUZZER_PIN, 0);
    }

    head = 0;
    tail = 0;
    pending = 0;

    current = Sequence{};
    toneOn = false;
    nextChangeAt = 0;
}

void Buzzer::beepShort(uint8_t count)
{
    enqueue(count, BEEP_SHORT_MS, BEEP_GAP_MS, SettingsInstance.get().buzzerVolume);
}

void Buzzer::beepLong(uint8_t count)
{
    enqueue(count, BEEP_LONG_MS, BEEP_GAP_MS, SettingsInstance.get().buzzerVolume);
}

void Buzzer::click()
{
    const DeviceSettings& s = SettingsInstance.get();

    if (!s.clickEnabled || isBusy())
    {
        return; // never delay or drown a real status / alert beep
    }

    enqueue(1, s.clickMs, 0, s.clickVolume);
}

void Buzzer::test(uint16_t frequencyHz, uint8_t volumePercent)
{
    enqueue(1, 400, 0, volumePercent, frequencyHz);
}

bool Buzzer::isBusy() const
{
    return (current.count > 0) || (pending > 0);
}

void Buzzer::enqueue(uint8_t count, uint16_t onMs, uint16_t offMs, uint8_t volume, uint16_t frequency)
{
    if (!BUZZER_ENABLED || !SettingsInstance.get().buzzerEnabled || count == 0 || pending >= QueueCapacity)
    {
        return;
    }

    queue[head].count = count;
    queue[head].onMs = onMs;
    queue[head].offMs = offMs;
    queue[head].volume = volume;
    queue[head].frequency = frequency;

    head = static_cast<uint8_t>((head + 1) % QueueCapacity);
    pending++;
}

void Buzzer::startTone()
{
    if (!attached)
    {
        return;
    }

    const uint16_t wanted = current.frequency != 0 ? current.frequency : SettingsInstance.get().buzzerFrequencyHz;

    if (wanted != attachedFrequency)
    {
        ledcChangeFrequency(BUZZER_PIN, wanted, PWM_RESOLUTION_BITS);
        attachedFrequency = wanted;
    }

    ledcWrite(BUZZER_PIN, dutyForVolume(current.volume));
    toneOn = true;
}

void Buzzer::stopTone()
{
    if (attached)
    {
        ledcWrite(BUZZER_PIN, 0);
    }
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
        if (pending == 0 || static_cast<int32_t>(now - nextChangeAt) < 0)
        {
            return; // nothing queued, or still in the gap after the last one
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
            // Leave a gap before the next queued sequence starts.
            nextChangeAt = now + (current.offMs != 0 ? current.offMs : 20);
            return;
        }

        nextChangeAt = now + current.offMs;
    }
    else
    {
        startTone();
        nextChangeAt = now + current.onMs;
    }
}
