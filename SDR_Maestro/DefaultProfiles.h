//=============================================================================
// File: DefaultProfiles.h
// Commit: 13
// Version: 0.5.0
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
    // Fills bindings[encoder][slot] (slot order: see EventSlot in Types.h)
    // with profile `profile`'s defaults. Out-of-range indices produce an
    // all-empty layout.
    static void load(uint8_t profile, Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER]);

    // Display name shown in the web UI, e.g. "SDR++".
    static const char* name(uint8_t profile);

private:
    // The layouts below are written per direction, which reads naturally.
    static void loadInto(
        uint8_t profile,
        Binding clockwise[],
        Binding counterClockwise[],
        Binding shortPress[],
        Binding longPress[]);
};

#endif
