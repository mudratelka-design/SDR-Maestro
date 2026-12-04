//=============================================================================
// File: HidCodes.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "HidCodes.h"

namespace
{
    // ASCII -> (usage code, needs shift) for everything that isn't a
    // letter or a digit (US keyboard layout).
    struct CharMapEntry
    {
        char    character;
        uint8_t code;
        bool    shift;
    };

    const CharMapEntry CHAR_MAP[] =
    {
        { ' ',  HidKey::SPACE,         false },
        { '-',  HidKey::MINUS,         false },
        { '_',  HidKey::MINUS,         true  },
        { '=',  HidKey::EQUAL,         false },
        { '+',  HidKey::EQUAL,         true  },
        { '[',  HidKey::LEFT_BRACKET,  false },
        { '{',  HidKey::LEFT_BRACKET,  true  },
        { ']',  HidKey::RIGHT_BRACKET, false },
        { '}',  HidKey::RIGHT_BRACKET, true  },
        { '\\', HidKey::BACKSLASH,     false },
        { '|',  HidKey::BACKSLASH,     true  },
        { ';',  HidKey::SEMICOLON,     false },
        { ':',  HidKey::SEMICOLON,     true  },
        { '\'', HidKey::APOSTROPHE,    false },
        { '"',  HidKey::APOSTROPHE,    true  },
        { '`',  HidKey::GRAVE,         false },
        { '~',  HidKey::GRAVE,         true  },
        { ',',  HidKey::COMMA,         false },
        { '<',  HidKey::COMMA,         true  },
        { '.',  HidKey::PERIOD,        false },
        { '>',  HidKey::PERIOD,        true  },
        { '/',  HidKey::SLASH,         false },
        { '?',  HidKey::SLASH,         true  },
        { '!',  0x1E,                  true  },   // shift+1
        { '@',  0x1F,                  true  },   // shift+2
        { '#',  0x20,                  true  },   // shift+3
        { '$',  0x21,                  true  },   // shift+4
        { '%',  0x22,                  true  },   // shift+5
        { '^',  0x23,                  true  },   // shift+6
        { '&',  0x24,                  true  },   // shift+7
        { '*',  0x25,                  true  },   // shift+8
        { '(',  0x26,                  true  },   // shift+9
        { ')',  0x27,                  true  },   // shift+0
    };

    constexpr size_t CHAR_MAP_COUNT = sizeof(CHAR_MAP) / sizeof(CHAR_MAP[0]);

    ActionStep combo(uint8_t code, uint8_t modifiers)
    {
        ActionStep step;
        step.type = StepType::Combo;
        step.keys[0] = code;
        step.modifiers = modifiers;
        return step;
    }
}

ActionStep HidKey::fromChar(char c)
{
    if (c >= 'a' && c <= 'z')
    {
        return combo(static_cast<uint8_t>(A + (c - 'a')), 0);
    }

    if (c >= 'A' && c <= 'Z')
    {
        return combo(static_cast<uint8_t>(A + (c - 'A')), LEFT_SHIFT);
    }

    if (c >= '1' && c <= '9')
    {
        return combo(static_cast<uint8_t>(N1 + (c - '1')), 0);
    }

    if (c == '0')
    {
        return combo(N0, 0);
    }

    for (size_t i = 0; i < CHAR_MAP_COUNT; i++)
    {
        if (CHAR_MAP[i].character == c)
        {
            return combo(CHAR_MAP[i].code, CHAR_MAP[i].shift ? LEFT_SHIFT : 0);
        }
    }

    return ActionStep{}; // unsupported character
}
