//=============================================================================
// File: StorageManager.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "StorageManager.h"

#include <stdio.h>

#include "Logger.h"

namespace
{
    constexpr uint8_t PROFILE_BLOB_VERSION = 2;
    constexpr uint8_t MACRO_BLOB_VERSION   = 1;

    struct ProfileBlob
    {
        uint8_t       version;
        Binding       bindings[ENCODER_COUNT][EVENTS_PER_ENCODER];
        EncoderTuning tunings[ENCODER_COUNT];
    };

    struct MacroBlob
    {
        uint8_t version;
        Macro   macros[MACRO_COUNT];
    };

    void profileKey(char* out, size_t outSize, uint8_t profile)
    {
        snprintf(out, outSize, "prof%u", profile);
    }

    // OLD format key: "p<profile><event><encoder>", event letter:
    // 'c' clockwise (turn right), 'w' counter-clockwise (turn left),
    // 's' short press, 'l' long press.
    void legacyKey(char* out, size_t outSize, uint8_t profile, char eventLetter, uint8_t encoder)
    {
        snprintf(out, outSize, "p%u%c%u", profile, eventLetter, encoder);
    }

    const char LEGACY_LETTERS[EVENTS_PER_ENCODER] =
    {
        'w',   // SLOT_TURN_LEFT
        'c',   // SLOT_TURN_RIGHT
        's',   // SLOT_SHORT
        'l'    // SLOT_LONG
    };
}

StorageManager StorageManagerInstance;

void StorageManager::begin()
{
    preferences.begin("sdrmaestro", false);
}

size_t StorageManager::loadBlob(const char* key, void* data, size_t size)
{
    if (!preferences.isKey(key))
    {
        return 0;
    }

    // getBytes() returns 0 if the stored length doesn't fit - check it.
    if (preferences.getBytesLength(key) != size)
    {
        return 0;
    }

    return preferences.getBytes(key, data, size);
}

void StorageManager::saveBlob(const char* key, const void* data, size_t size)
{
    if (preferences.putBytes(key, data, size) != size)
    {
        LoggerInstance.error("Saving to flash failed (NVS full?).");
    }
}

void StorageManager::removeKey(const char* key)
{
    if (preferences.isKey(key))
    {
        preferences.remove(key);
    }
}

bool StorageManager::loadProfile(uint8_t profile,
                                 Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER],
                                 EncoderTuning tunings[ENCODER_COUNT])
{
    char key[12];
    profileKey(key, sizeof(key), profile);

    // ProfileBlob is ~660 bytes - keep it off the (small) loop task stack.
    static ProfileBlob blob;

    if (loadBlob(key, &blob, sizeof(blob)) == sizeof(blob) && blob.version == PROFILE_BLOB_VERSION)
    {
        memcpy(bindings, blob.bindings, sizeof(blob.bindings));
        memcpy(tunings, blob.tunings, sizeof(blob.tunings));
        return true;
    }

    // Nothing in the new format - try bindings saved by v0.3 / v0.4.
    if (loadLegacyProfile(profile, bindings))
    {
        char msg[64];
        snprintf(msg, sizeof(msg), "Profile %u: converted bindings saved by v0.4.", profile);
        LoggerInstance.info(msg);
        return true;
    }

    return false;
}

void StorageManager::saveProfile(uint8_t profile,
                                 const Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER],
                                 const EncoderTuning tunings[ENCODER_COUNT])
{
    static ProfileBlob blob;

    blob.version = PROFILE_BLOB_VERSION;
    memcpy(blob.bindings, bindings, sizeof(blob.bindings));
    memcpy(blob.tunings, tunings, sizeof(blob.tunings));

    char key[12];
    profileKey(key, sizeof(key), profile);

    // Free the old per-binding keys first: they take more NVS space.
    removeLegacyProfile(profile);
    saveBlob(key, &blob, sizeof(blob));
}

void StorageManager::clearProfile(uint8_t profile)
{
    char key[12];
    profileKey(key, sizeof(key), profile);
    removeKey(key);
    removeLegacyProfile(profile);
}

bool StorageManager::loadMacros(Macro macros[MACRO_COUNT])
{
    static MacroBlob blob;

    if (loadBlob("macros", &blob, sizeof(blob)) == sizeof(blob) && blob.version == MACRO_BLOB_VERSION)
    {
        memcpy(macros, blob.macros, sizeof(blob.macros));

        for (uint8_t m = 0; m < MACRO_COUNT; m++)
        {
            macros[m].name[MACRO_NAME_LEN - 1] = '\0';
        }
        return true;
    }

    return false;
}

void StorageManager::saveMacros(const Macro macros[MACRO_COUNT])
{
    static MacroBlob blob;

    blob.version = MACRO_BLOB_VERSION;
    memcpy(blob.macros, macros, sizeof(blob.macros));
    saveBlob("macros", &blob, sizeof(blob));
}

bool StorageManager::loadLegacyProfile(uint8_t profile, Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER])
{
    bool foundAny = false;
    char key[8];

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        for (uint8_t slot = 0; slot < EVENTS_PER_ENCODER; slot++)
        {
            legacyKey(key, sizeof(key), profile, LEGACY_LETTERS[slot], e);

            uint8_t buf[3] = { 0, 0, 0 };

            if (loadBlob(key, buf, sizeof(buf)) != sizeof(buf))
            {
                continue;
            }

            foundAny = true;

            Binding converted;
            ActionStep& step = converted.steps[0];

            // Old KeyType: 0 None, 1 Key, 2 MediaKey.
            if (buf[0] == 1)
            {
                step.type = StepType::Combo;
                step.keys[0] = buf[1];
                step.modifiers = buf[2];
            }
            else if (buf[0] == 2)
            {
                step.type = StepType::Media;
                step.setValue(buf[1]);
            }

            bindings[e][slot] = converted;
        }
    }

    return foundAny;
}

void StorageManager::removeLegacyProfile(uint8_t profile)
{
    char key[8];

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        for (uint8_t slot = 0; slot < EVENTS_PER_ENCODER; slot++)
        {
            legacyKey(key, sizeof(key), profile, LEGACY_LETTERS[slot], e);
            removeKey(key);
        }
    }
}
