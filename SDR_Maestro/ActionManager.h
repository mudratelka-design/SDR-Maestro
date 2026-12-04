//=============================================================================
// File: ActionManager.h
// Commit: 13
// Version: 0.5.0
//=============================================================================

#ifndef ACTION_MANAGER_H
#define ACTION_MANAGER_H

#include "Config.h"
#include "Events.h"
#include "Types.h"

class HIDManager;

// Takes input events off the queue, applies the active profile's encoder
// tuning (multiplier / divider / acceleration), optionally clicks the
// buzzer, and hands the binding to HIDManager.
class ActionManager
{
public:
    void begin();
    void update();

    void attachHID(HIDManager* hid);

private:
    HIDManager* hidManager = nullptr;

    int8_t   dividerCount[ENCODER_COUNT] = {0};
    uint32_t lastTurnTime[ENCODER_COUNT] = {0};

    // How many times a turn event should fire (0 = swallowed by divider).
    uint8_t turnRepeat(const Event& event);
};

extern ActionManager ActionManagerInstance;

#endif
