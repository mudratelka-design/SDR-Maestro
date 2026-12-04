//=============================================================================
// File: ProfileManager.h
// Commit: 13
// Version: 0.5.0
//=============================================================================

#ifndef PROFILE_MANAGER_H
#define PROFILE_MANAGER_H

#include <Arduino.h>

#include "Config.h"
#include "Types.h"
#include "Events.h"

// Holds PROFILE_COUNT layouts (one per supported SDR program - see
// DefaultProfiles.cpp), the per-encoder turn tuning of each, and the
// shared macro table. Tracks which profile is active.
class ProfileManager
{
public:
    void begin();

    // --- active profile -----------------------------------------------------
    uint8_t activeProfileIndex() const;
    void setActiveProfile(uint8_t profile);
    const char* profileName(uint8_t profile) const;

    // What the ACTIVE profile says encoder/eventType should do.
    const Binding& getBinding(uint8_t encoder, EventType eventType) const;
    const EncoderTuning& getTuning(uint8_t encoder) const;

    // --- any profile (web config page) --------------------------------------
    const Binding& getProfileBinding(uint8_t profile, uint8_t encoder, uint8_t slot) const;
    const EncoderTuning& getProfileTuning(uint8_t profile, uint8_t encoder) const;

    void setProfile(uint8_t profile,
                    const Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER],
                    const EncoderTuning tunings[ENCODER_COUNT]);

    // Throws away every stored customization for one profile and puts the
    // compiled-in defaults back.
    void resetProfileToDefaults(uint8_t profile);

    // --- macros ---------------------------------------------------------------
    const Macro& getMacro(uint8_t index) const;
    void setMacros(const Macro macros[MACRO_COUNT]);

    static uint8_t slotFor(EventType eventType); // EVENTS_PER_ENCODER = none

private:
    Binding       bindings[PROFILE_COUNT][ENCODER_COUNT][EVENTS_PER_ENCODER];
    EncoderTuning tunings[PROFILE_COUNT][ENCODER_COUNT];
    Macro         macros[MACRO_COUNT];

    uint8_t activeProfile = 0;

    void loadDefaults(uint8_t profile);
};

extern ProfileManager ProfileManagerInstance;

#endif
