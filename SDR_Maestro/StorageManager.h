//=============================================================================
// File: StorageManager.h
// Commit: 13
// Version: 0.5.0
//=============================================================================

#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>

#include "Config.h"
#include "Types.h"

// Everything that survives a reboot lives here, in flash (NVS) via the
// Preferences library bundled with the ESP32 core.
//
// Keys (namespace "sdrmaestro"):
//   prof0 .. prof6   one blob per profile: 20 bindings + 5 encoder tunings
//   macros           the macro table
//   settings         DeviceSettings (see Settings.h)
//   p0c3, p0w3, ...  OLD (v0.3-v0.4) per-binding 3-byte format. Read once
//                    and converted automatically; removed on the next save.
class StorageManager
{
public:
    void begin();

    // Fills bindings/tunings with whatever was saved for this profile.
    // Returns false (and leaves the arrays untouched) if nothing is saved.
    bool loadProfile(uint8_t profile,
                     Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER],
                     EncoderTuning tunings[ENCODER_COUNT]);

    void saveProfile(uint8_t profile,
                     const Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER],
                     const EncoderTuning tunings[ENCODER_COUNT]);

    // Removes every saved binding for one profile (back to defaults).
    void clearProfile(uint8_t profile);

    bool loadMacros(Macro macros[MACRO_COUNT]);
    void saveMacros(const Macro macros[MACRO_COUNT]);

    // Generic helpers (used by SettingsManager).
    size_t loadBlob(const char* key, void* data, size_t size);
    void   saveBlob(const char* key, const void* data, size_t size);
    void   removeKey(const char* key);

private:
    Preferences preferences;

    bool loadLegacyProfile(uint8_t profile, Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER]);
    void removeLegacyProfile(uint8_t profile);
};

extern StorageManager StorageManagerInstance;

#endif
