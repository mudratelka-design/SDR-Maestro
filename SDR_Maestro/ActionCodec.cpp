//=============================================================================
// File: ActionCodec.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "ActionCodec.h"

#include <stdio.h>
#include <stdlib.h>

#include "BleHidKeyboard.h"

namespace
{
    // `mod` is an IMPLIED modifier: a HID keyboard has no '{' key, so
    // KEY:LEFT_BRACE means "the '[' key, with SHIFT". Entries with mod = 0
    // are plain keys and may still take explicit +SHIFT / +CTRL suffixes.
    struct NamedCode
    {
        const char* name;
        uint8_t     code;
        uint8_t     mod;
    };

    const NamedCode KEY_NAMES[] =
    {
        // --- shifted punctuation (implied SHIFT) ---------------------------
        { "LEFT_BRACE",    HidKey::LEFT_BRACKET,  HidKey::LEFT_SHIFT },  // {
        { "RIGHT_BRACE",   HidKey::RIGHT_BRACKET, HidKey::LEFT_SHIFT },  // }
        { "LESS_THAN",     HidKey::COMMA,         HidKey::LEFT_SHIFT },  // <
        { "GREATER_THAN",  HidKey::PERIOD,        HidKey::LEFT_SHIFT },  // >
        { "PLUS",          HidKey::EQUAL,         HidKey::LEFT_SHIFT },  // +
        { "UNDERSCORE",    HidKey::MINUS,         HidKey::LEFT_SHIFT },  // _
        { "COLON",         HidKey::SEMICOLON,     HidKey::LEFT_SHIFT },  // :
        { "QUESTION",      HidKey::SLASH,         HidKey::LEFT_SHIFT },  // ?
        { "PIPE",          HidKey::BACKSLASH,     HidKey::LEFT_SHIFT },  // |
        { "TILDE",         HidKey::GRAVE,         HidKey::LEFT_SHIFT },  // ~

        // --- unshifted punctuation ----------------------------------------
        { "LEFT_BRACKET",  HidKey::LEFT_BRACKET,  0 },                   // [
        { "RIGHT_BRACKET", HidKey::RIGHT_BRACKET, 0 },                   // ]
        { "COMMA",         HidKey::COMMA,         0 },                   // ,
        { "PERIOD",        HidKey::PERIOD,        0 },                   // .
        { "SLASH",         HidKey::SLASH,         0 },                   // /
        { "BACKSLASH",     HidKey::BACKSLASH,     0 },                   // backslash
        { "SEMICOLON",     HidKey::SEMICOLON,     0 },                   // ;
        { "APOSTROPHE",    HidKey::APOSTROPHE,    0 },                   // '
        { "GRAVE",         HidKey::GRAVE,         0 },                   // `
        { "MINUS",         HidKey::MINUS,         0 },
        { "EQUAL",         HidKey::EQUAL,         0 },

        // --- editing / navigation -----------------------------------------
        { "ENTER",         HidKey::ENTER,         0 },
        { "ESC",           HidKey::ESC,           0 },
        { "BACKSPACE",     HidKey::BACKSPACE,     0 },
        { "TAB",           HidKey::TAB,           0 },
        { "SPACE",         HidKey::SPACE,         0 },
        { "CAPS_LOCK",     HidKey::CAPS_LOCK,     0 },
        { "PRINT_SCREEN",  HidKey::PRINT_SCREEN,  0 },
        { "SCROLL_LOCK",   HidKey::SCROLL_LOCK,   0 },
        { "PAUSE",         HidKey::PAUSE,         0 },
        { "INSERT",        HidKey::INSERT,        0 },
        { "HOME",          HidKey::HOME,          0 },
        { "PAGE_UP",       HidKey::PAGE_UP,       0 },
        { "DELETE",        HidKey::DELETE_FWD,    0 },
        { "END",           HidKey::END,           0 },
        { "PAGE_DOWN",     HidKey::PAGE_DOWN,     0 },
        { "RIGHT_ARROW",   HidKey::RIGHT_ARROW,   0 },
        { "LEFT_ARROW",    HidKey::LEFT_ARROW,    0 },
        { "DOWN_ARROW",    HidKey::DOWN_ARROW,    0 },
        { "UP_ARROW",      HidKey::UP_ARROW,      0 },

        // --- function keys -------------------------------------------------
        { "F1",  HidKey::F1,  0 }, { "F2",  HidKey::F2,  0 }, { "F3",  HidKey::F3,  0 },
        { "F4",  HidKey::F4,  0 }, { "F5",  HidKey::F5,  0 }, { "F6",  HidKey::F6,  0 },
        { "F7",  HidKey::F7,  0 }, { "F8",  HidKey::F8,  0 }, { "F9",  HidKey::F9,  0 },
        { "F10", HidKey::F10, 0 }, { "F11", HidKey::F11, 0 }, { "F12", HidKey::F12, 0 },
    };
    constexpr size_t KEY_NAMES_COUNT = sizeof(KEY_NAMES) / sizeof(KEY_NAMES[0]);

    const NamedCode MEDIA_NAMES[] =
    {
        { "PLAY_PAUSE",  HidMediaKey::PLAY_PAUSE,  0 },
        { "NEXT_TRACK",  HidMediaKey::NEXT_TRACK,  0 },
        { "PREV_TRACK",  HidMediaKey::PREV_TRACK,  0 },
        { "STOP",        HidMediaKey::STOP,        0 },
        { "MUTE",        HidMediaKey::MUTE,        0 },
        { "VOLUME_UP",   HidMediaKey::VOLUME_UP,   0 },
        { "VOLUME_DOWN", HidMediaKey::VOLUME_DOWN, 0 },
    };
    constexpr size_t MEDIA_NAMES_COUNT = sizeof(MEDIA_NAMES) / sizeof(MEDIA_NAMES[0]);

    const NamedCode MODIFIER_NAMES[] =
    {
        { "SHIFT",  HidKey::LEFT_SHIFT,  0 },
        { "CTRL",   HidKey::LEFT_CTRL,   0 },
        { "ALT",    HidKey::LEFT_ALT,    0 },
        { "GUI",    HidKey::LEFT_GUI,    0 },
        { "RSHIFT", HidKey::RIGHT_SHIFT, 0 },
        { "RCTRL",  HidKey::RIGHT_CTRL,  0 },
        { "RALT",   HidKey::RIGHT_ALT,   0 },
        { "RGUI",   HidKey::RIGHT_GUI,   0 },
    };
    constexpr size_t MODIFIER_NAMES_COUNT = sizeof(MODIFIER_NAMES) / sizeof(MODIFIER_NAMES[0]);

    String upperCopy(String s)
    {
        s.trim();
        s.toUpperCase();
        return s;
    }

    bool lookupByName(const NamedCode* table, size_t count, const String& upperName,
                      uint8_t& code, uint8_t& impliedModifier)
    {
        for (size_t i = 0; i < count; i++)
        {
            if (upperName.equals(table[i].name))
            {
                code = table[i].code;
                impliedModifier = table[i].mod;
                return true;
            }
        }
        return false;
    }

    bool lookupModifier(const String& upperName, uint8_t& bit)
    {
        uint8_t ignored = 0;
        return lookupByName(MODIFIER_NAMES, MODIFIER_NAMES_COUNT, upperName, bit, ignored);
    }

    // Accepts "0x1B" style hex or a bare decimal number.
    bool parseNumber(const String& text, uint8_t& value)
    {
        if (text.length() == 0)
        {
            return false;
        }

        char* endPtr = nullptr;
        const long parsed = strtol(text.c_str(), &endPtr, 0); // base 0 = auto-detect 0x

        if (endPtr == text.c_str() || *endPtr != '\0')
        {
            return false;
        }

        if (parsed < 0 || parsed > 255)
        {
            return false;
        }

        value = static_cast<uint8_t>(parsed);
        return true;
    }
}

KeyAction ActionCodec::parse(const String& rawText)
{
    KeyAction action; // defaults to KeyType::None

    String text = rawText;
    text.trim();

    if (text.length() == 0)
    {
        return action;
    }

    if (upperCopy(text) == "NONE")
    {
        return action;
    }

    const int colon = text.indexOf(':');

    if (colon < 0)
    {
        return action; // unrecognized form -> treat like "none"
    }

    const String prefix = upperCopy(text.substring(0, static_cast<unsigned int>(colon)));
    String rest = text.substring(static_cast<unsigned int>(colon) + 1);
    rest.trim();

    if (prefix == "CHAR")
    {
        if (rest.length() >= 1)
        {
            return HidKey::fromChar(rest[0]);
        }
        return action;
    }

    if (prefix == "KEY")
    {
        uint8_t modifier = 0;
        String keyToken;
        bool first = true;
        int start = 0;

        while (start <= static_cast<int>(rest.length()))
        {
            const int plus = rest.indexOf('+', start);
            String token = (plus < 0)
                ? rest.substring(static_cast<unsigned int>(start))
                : rest.substring(static_cast<unsigned int>(start), static_cast<unsigned int>(plus));
            token.trim();

            if (first)
            {
                keyToken = token;
                first = false;
            }
            else
            {
                uint8_t bit = 0;
                if (lookupModifier(upperCopy(token), bit))
                {
                    modifier |= bit;
                }
            }

            if (plus < 0)
            {
                break;
            }
            start = plus + 1;
        }

        uint8_t code = 0;
        uint8_t implied = 0;

        if (lookupByName(KEY_NAMES, KEY_NAMES_COUNT, upperCopy(keyToken), code, implied))
        {
            action.type = KeyType::Key;
            action.key = code;
            action.modifier = static_cast<uint8_t>(modifier | implied);
        }
        else if (parseNumber(keyToken, code))
        {
            action.type = KeyType::Key;
            action.key = code;
            action.modifier = modifier;
        }

        return action;
    }

    if (prefix == "MEDIA")
    {
        uint8_t code = 0;
        uint8_t implied = 0;

        if (lookupByName(MEDIA_NAMES, MEDIA_NAMES_COUNT, upperCopy(rest), code, implied) ||
            parseNumber(rest, code))
        {
            action.type = KeyType::MediaKey;
            action.key = code;
        }

        return action;
    }

    return action; // unrecognized prefix -> "none"
}

String ActionCodec::toString(const KeyAction& action)
{
    if (action.type == KeyType::Key)
    {
        // Prefer a name whose implied modifier exactly accounts for the
        // action's modifier byte, so that "[ with SHIFT" round-trips as
        // KEY:LEFT_BRACE rather than KEY:LEFT_BRACKET+SHIFT.
        for (size_t i = 0; i < KEY_NAMES_COUNT; i++)
        {
            if (KEY_NAMES[i].mod != 0 &&
                KEY_NAMES[i].code == action.key &&
                KEY_NAMES[i].mod == action.modifier)
            {
                return String("KEY:") + KEY_NAMES[i].name;
            }
        }

        String out = "KEY:";
        const char* plainName = nullptr;

        for (size_t i = 0; i < KEY_NAMES_COUNT; i++)
        {
            if (KEY_NAMES[i].mod == 0 && KEY_NAMES[i].code == action.key)
            {
                plainName = KEY_NAMES[i].name;
                break;
            }
        }

        if (plainName != nullptr)
        {
            out += plainName;
        }
        else
        {
            char hex[6];
            snprintf(hex, sizeof(hex), "0x%02X", action.key);
            out += hex;
        }

        for (size_t i = 0; i < MODIFIER_NAMES_COUNT; i++)
        {
            if (action.modifier & MODIFIER_NAMES[i].code)
            {
                out += "+";
                out += MODIFIER_NAMES[i].name;
            }
        }

        return out;
    }

    if (action.type == KeyType::MediaKey)
    {
        String out = "MEDIA:";

        for (size_t i = 0; i < MEDIA_NAMES_COUNT; i++)
        {
            if (MEDIA_NAMES[i].code == action.key)
            {
                out += MEDIA_NAMES[i].name;
                return out;
            }
        }

        char hex[6];
        snprintf(hex, sizeof(hex), "0x%02X", action.key);
        out += hex;
        return out;
    }

    return "NONE";
}
