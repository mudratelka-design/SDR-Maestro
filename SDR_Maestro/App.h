//=============================================================================
// File: App.h
// Commit: 12
// Version: 0.4.0
//=============================================================================

#ifndef APP_H
#define APP_H

#include "EncoderManager.h"
#include "ButtonManager.h"
#include "WebConfigServer.h"

class App
{
public:
    void begin();
    void update();

private:
    EncoderManager encoderManager;
    ButtonManager buttonManager;

    // Edge-detection state for the buzzer signals.
    bool previousBleConnected = false;
    bool previousApActive = false;

    // Blocks for up to BOOT_PROFILE_SELECT_WINDOW_MS right after boot,
    // watching the encoders for a profile pick:
    //   short-press encoder N -> profile N
    //   long-press  encoder N -> profile N + 5
    // No press -> profile 0 stays active.
    void runBootProfileSelection();

    // Drives the RGB status LED and fires the connect/AP-off beeps.
    void updateStatusIndicators();
};

#endif
