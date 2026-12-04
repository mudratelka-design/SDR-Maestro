//=============================================================================
// File: ProfileManager.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "ProfileManager.h"

#include <stdio.h>

#include "DefaultProfiles.h"
#include "StorageManager.h"
#include "Logger.h"

ProfileManager ProfileManagerInstance;

void ProfileManager::begin()
{
    // Compiled-in defaults for every profile first...
    for (uint8_t p = 0; p < PROFILE_COUNT; p++)
    {
        DefaultProfiles::load(
            p,
            clockwiseAction[p],
            counterClockwiseAction[p],
            shortPressAction[p],
            longPressAction[p]);
    }

    // ...then overlay anything saved from the web config page. A binding
    // that was never saved simply isn't found and keeps its default.
    for (uint8_t p = 0; p < PROFILE_COUNT; p++)
    {
        StorageManagerInstance.loadProfile(
            p,
            clockwiseAction[p],
            counterClockwiseAction[p],
            shortPressAction[p],
            longPressAction[p]);
    }

    activeProfile = 0;
}

KeyAction ProfileManager::getAction(uint8_t encoder, EventType eventType) const
{
    return getProfileAction(activeProfile, encoder, eventType);
}

KeyAction ProfileManager::getProfileAction(uint8_t profile, uint8_t encoder, EventType eventType) const
{
    if (profile >= PROFILE_COUNT || encoder >= ENCODER_COUNT)
    {
        return KeyAction{};
    }

    switch (eventType)
    {
        case EventType::EncoderClockwise:
            return clockwiseAction[profile][encoder];

        case EventType::EncoderCounterClockwise:
            return counterClockwiseAction[profile][encoder];

        case EventType::ButtonPressed:
            return shortPressAction[profile][encoder];

        case EventType::ButtonLongPressed:
            return longPressAction[profile][encoder];

        case EventType::ButtonReleased:
        case EventType::None:
        default:
            return KeyAction{};
    }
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

void ProfileManager::setProfileActions(
    uint8_t profile,
    const KeyAction clockwise[],
    const KeyAction counterClockwise[],
    const KeyAction shortPress[],
    const KeyAction longPress[])
{
    if (profile >= PROFILE_COUNT)
    {
        return;
    }

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        clockwiseAction[profile][e] = clockwise[e];
        counterClockwiseAction[profile][e] = counterClockwise[e];
        shortPressAction[profile][e] = shortPress[e];
        longPressAction[profile][e] = longPress[e];
    }

    StorageManagerInstance.saveProfile(
        profile,
        clockwiseAction[profile],
        counterClockwiseAction[profile],
        shortPressAction[profile],
        longPressAction[profile]);
}

void ProfileManager::resetProfileToDefaults(uint8_t profile)
{
    if (profile >= PROFILE_COUNT)
    {
        return;
    }

    StorageManagerInstance.clearProfile(profile);

    DefaultProfiles::load(
        profile,
        clockwiseAction[profile],
        counterClockwiseAction[profile],
        shortPressAction[profile],
        longPressAction[profile]);

    char buf[64];
    snprintf(buf, sizeof(buf), "Profile %u (%s) reset to defaults.", profile, profileName(profile));
    LoggerInstance.info(buf);
}
