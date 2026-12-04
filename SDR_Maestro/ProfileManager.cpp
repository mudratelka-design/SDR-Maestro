//=============================================================================
// File: ProfileManager.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "ProfileManager.h"

#include <stdio.h>

#include "DefaultProfiles.h"
#include "StorageManager.h"
#include "Logger.h"

ProfileManager ProfileManagerInstance;

namespace
{
    const Binding EMPTY_BINDING{};
    const EncoderTuning DEFAULT_TUNING{};
}

void ProfileManager::loadDefaults(uint8_t profile)
{
    DefaultProfiles::load(profile, bindings[profile]);

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        tunings[profile][e] = EncoderTuning{};
    }
}

void ProfileManager::begin()
{
    for (uint8_t p = 0; p < PROFILE_COUNT; p++)
    {
        // Compiled-in defaults first, then anything saved from the web page.
        loadDefaults(p);
        StorageManagerInstance.loadProfile(p, bindings[p], tunings[p]);
    }

    for (uint8_t m = 0; m < MACRO_COUNT; m++)
    {
        macros[m] = Macro{};
    }
    StorageManagerInstance.loadMacros(macros);

    activeProfile = 0;
}

uint8_t ProfileManager::slotFor(EventType eventType)
{
    switch (eventType)
    {
        case EventType::EncoderCounterClockwise: return SLOT_TURN_LEFT;
        case EventType::EncoderClockwise:        return SLOT_TURN_RIGHT;
        case EventType::ButtonPressed:           return SLOT_SHORT;
        case EventType::ButtonLongPressed:       return SLOT_LONG;
        default:                                 return EVENTS_PER_ENCODER;
    }
}

const Binding& ProfileManager::getBinding(uint8_t encoder, EventType eventType) const
{
    return getProfileBinding(activeProfile, encoder, slotFor(eventType));
}

const EncoderTuning& ProfileManager::getTuning(uint8_t encoder) const
{
    return getProfileTuning(activeProfile, encoder);
}

const Binding& ProfileManager::getProfileBinding(uint8_t profile, uint8_t encoder, uint8_t slot) const
{
    if (profile >= PROFILE_COUNT || encoder >= ENCODER_COUNT || slot >= EVENTS_PER_ENCODER)
    {
        return EMPTY_BINDING;
    }

    return bindings[profile][encoder][slot];
}

const EncoderTuning& ProfileManager::getProfileTuning(uint8_t profile, uint8_t encoder) const
{
    if (profile >= PROFILE_COUNT || encoder >= ENCODER_COUNT)
    {
        return DEFAULT_TUNING;
    }

    return tunings[profile][encoder];
}

uint8_t ProfileManager::activeProfileIndex() const
{
    return activeProfile;
}

void ProfileManager::setActiveProfile(uint8_t profile)
{
    if (profile >= PROFILE_COUNT)
    {
        return;
    }

    activeProfile = profile;

    char buf[64];
    snprintf(buf, sizeof(buf), "Active profile set to %u (%s).", profile, profileName(profile));
    LoggerInstance.info(buf);
}

const char* ProfileManager::profileName(uint8_t profile) const
{
    return DefaultProfiles::name(profile);
}

void ProfileManager::setProfile(uint8_t profile,
                                const Binding newBindings[ENCODER_COUNT][EVENTS_PER_ENCODER],
                                const EncoderTuning newTunings[ENCODER_COUNT])
{
    if (profile >= PROFILE_COUNT)
    {
        return;
    }

    memcpy(bindings[profile], newBindings, sizeof(bindings[profile]));
    memcpy(tunings[profile], newTunings, sizeof(tunings[profile]));

    StorageManagerInstance.saveProfile(profile, bindings[profile], tunings[profile]);
}

void ProfileManager::resetProfileToDefaults(uint8_t profile)
{
    if (profile >= PROFILE_COUNT)
    {
        return;
    }

    StorageManagerInstance.clearProfile(profile);
    loadDefaults(profile);

    char buf[64];
    snprintf(buf, sizeof(buf), "Profile %u (%s) reset to defaults.", profile, profileName(profile));
    LoggerInstance.info(buf);
}

const Macro& ProfileManager::getMacro(uint8_t index) const
{
    static const Macro EMPTY_MACRO{};

    if (index >= MACRO_COUNT)
    {
        return EMPTY_MACRO;
    }

    return macros[index];
}

void ProfileManager::setMacros(const Macro newMacros[MACRO_COUNT])
{
    memcpy(macros, newMacros, sizeof(macros));
    StorageManagerInstance.saveMacros(macros);
}
