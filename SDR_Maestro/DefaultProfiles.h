//=============================================================================
// File: DefaultProfiles.h
// Commit: 12
// Version: 0.4.0
//=============================================================================

#ifndef DEFAULT_PROFILES_H
#define DEFAULT_PROFILES_H

#include <Arduino.h>

#include "Config.h"
#include "Types.h"

// The compiled-in starting layout for each of the PROFILE_COUNT profiles.
// Anything you later save from the web config page is stored in flash and
// overrides these on the next boot, per binding - so these are only ever
// the "factory" fallback for a slot you've never touched.
//
// This is the ONE file to edit if you'd rather change a default in the
// source than through the web page.
class DefaultProfiles
{
public:
    // Fills the four ENCODER_COUNT-long arrays with profile `profile`'s
    // defaults. Out-of-range indices produce an all-empty layout.
    static void load(
        uint8_t profile,
        KeyAction clockwise[],
        KeyAction counterClockwise[],
        KeyAction shortPress[],
        KeyAction longPress[]);

    // Display name shown in the web UI, e.g. "SDR++".
    static const char* name(uint8_t profile);
};

#endif
