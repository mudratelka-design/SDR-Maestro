//=============================================================================
// File: Buzzer.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Non-blocking piezo beeper. Nothing here ever calls delay(): a request
// like "three short beeps" is queued and then clocked out from update().
//
// Signals used by this project:
//   N short beeps  - profile N-1 is active (1 beep = profile 0 / default)
//   2 long beeps   - a BLE host has connected
//   1 long beep    - the WiFi config AP has shut down
//   2 short + 1 long - battery fell to the first warning level (50 %)
//   3 long beeps   - battery fell to the second warning level (15 %)
//   tiny click     - every turn / press, if "click" is on in Settings
//
// Volume (Commit 13): the tone is PWM. 100 % = 50 % duty (strongest
// fundamental); lower volumes narrow the pulse. Frequency and volumes come
// from Settings (web page), defaults from Config.h.
//=============================================================================

#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

class Buzzer
{
public:
    void begin();
    void update();

    void beepShort(uint8_t count);
    void beepLong(uint8_t count);

    // Very short tick at the "click" volume - only if enabled in Settings,
    // and only when nothing more important is playing.
    void click();

    // Plays a test beep at the given frequency and volume right away
    // (web page "Test" button).
    void test(uint16_t frequencyHz, uint8_t volumePercent);

    // True while a beep sequence is still playing or queued.
    bool isBusy() const;

private:
    struct Sequence
    {
        uint8_t  count = 0;
        uint16_t onMs = 0;
        uint16_t offMs = 0;
        uint8_t  volume = 100;
        uint16_t frequency = 0;   // 0 = use Settings
    };

    static constexpr uint8_t QueueCapacity = 8;

    Sequence queue[QueueCapacity];
    uint8_t  head = 0;
    uint8_t  tail = 0;
    uint8_t  pending = 0;

    Sequence current;
    bool     toneOn = false;
    uint32_t nextChangeAt = 0;

    bool     attached = false;
    uint16_t attachedFrequency = 0;

    void enqueue(uint8_t count, uint16_t onMs, uint16_t offMs, uint8_t volume, uint16_t frequency = 0);
    void startTone();
    void stopTone();
};

extern Buzzer BuzzerInstance;

#endif
