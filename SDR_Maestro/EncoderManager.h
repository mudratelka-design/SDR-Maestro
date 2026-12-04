//=============================================================================
// File: EncoderManager.h
// Commit: 13
// Version: 0.5.0
//=============================================================================

#ifndef ENCODER_MANAGER_H
#define ENCODER_MANAGER_H

#include <Arduino.h>

#include "Config.h"

// Commit 13: the quadrature pins are decoded in a pin-change interrupt, so
// no click is lost while the main loop is busy sending a long macro or a
// multiplied turn. update() only turns the counted clicks into events.
class EncoderManager
{
public:
    void begin();
    void update();
};

#endif
