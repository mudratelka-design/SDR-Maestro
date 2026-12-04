//=============================================================================
// File: App.h
// Commit: 13
// Version: 0.5.0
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
    //   short-press encoder N -> profile N-1  (encoders 1-5 -> profiles 0-4)
    //   long-press  encoder N -> profile N+4  (encoders 1-2 -> profiles 5-6)
    // No press -> profile 0 stays active.
    void runBootProfileSelection();

    // Drives the RGB status LED and fires the connect/AP-off beeps.
    void updateStatusIndicators();
};

#endif
