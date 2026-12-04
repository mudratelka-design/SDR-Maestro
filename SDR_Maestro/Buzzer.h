//=============================================================================
// File: Buzzer.h
// Commit: 12
// Version: 0.4.0
//=============================================================================
//
// Non-blocking piezo beeper. Nothing here ever calls delay(): a request
// like "three short beeps" is queued and then clocked out from update(),
// so encoder turns are never missed while the device is chirping.
//
// Signals used by this project (see App.cpp):
//   N short beeps  - profile N is active (1 beep = profile 0 / default,
//                    2 beeps = profile 2, 3 beeps = profile 3, ...)
//   2 long beeps   - a BLE host has connected
//   1 long beep    - the WiFi config AP has shut down
//
// Wiring and the choice of GPIO21 / 4 kHz are explained in Config.h.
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

    // True while a beep sequence is still playing or queued.
    bool isBusy() const;

private:
    struct Sequence
    {
        uint8_t  count = 0;
        uint16_t onMs = 0;
        uint16_t offMs = 0;
    };

    static constexpr uint8_t QueueCapacity = 6;

    Sequence queue[QueueCapacity];
    uint8_t  head = 0;
    uint8_t  tail = 0;
    uint8_t  pending = 0;

    Sequence current;
    bool     toneOn = false;
    uint32_t nextChangeAt = 0;

    void enqueue(uint8_t count, uint16_t onMs, uint16_t offMs);
    void startTone();
    void stopTone();
};

extern Buzzer BuzzerInstance;

#endif
