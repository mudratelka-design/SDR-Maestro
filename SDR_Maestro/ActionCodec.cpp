//=============================================================================
// File: ActionCodec.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "ActionCodec.h"

#include <stdio.h>
#include <stdlib.h>

#include "HidCodes.h"

using ActionCodec::NamedCode;

namespace
{
    //-------------------------------------------------------------------------
    // Key names. `mod` is an IMPLIED modifier: a HID keyboard has no '{'
    // key, so KEY:LEFT_BRACE means "the '[' key, with SHIFT". The first
    // entry for a code is the one used when formatting; aliases come last.
    //-------------------------------------------------------------------------
    const NamedCode KEY_NAMES[] =
    {
        // --- shifted punctuation (implied SHIFT) ---------------------------
        { "LEFT_BRACE",    HidKey::LEFT_BRACKET,  HidKey::LEFT_SHIFT, "{" },
        { "RIGHT_BRACE",   HidKey::RIGHT_BRACKET, HidKey::LEFT_SHIFT, "}" },
        { "LESS_THAN",     HidKey::COMMA,         HidKey::LEFT_SHIFT, "<" },
        { "GREATER_THAN",  HidKey::PERIOD,        HidKey::LEFT_SHIFT, ">" },
        { "PLUS",          HidKey::EQUAL,         HidKey::LEFT_SHIFT, "+" },
        { "UNDERSCORE",    HidKey::MINUS,         HidKey::LEFT_SHIFT, "_" },
        { "COLON",         HidKey::SEMICOLON,     HidKey::LEFT_SHIFT, ":" },
        { "QUESTION",      HidKey::SLASH,         HidKey::LEFT_SHIFT, "?" },
        { "PIPE",          HidKey::BACKSLASH,     HidKey::LEFT_SHIFT, "|" },
        { "TILDE",         HidKey::GRAVE,         HidKey::LEFT_SHIFT, "~" },
        { "QUOTE",         HidKey::APOSTROPHE,    HidKey::LEFT_SHIFT, "\"" },

        // --- unshifted punctuation ----------------------------------------
        { "LEFT_BRACKET",  HidKey::LEFT_BRACKET,  0, "[" },
        { "RIGHT_BRACKET", HidKey::RIGHT_BRACKET, 0, "]" },
        { "COMMA",         HidKey::COMMA,         0, "," },
        { "PERIOD",        HidKey::PERIOD,        0, "." },
        { "SLASH",         HidKey::SLASH,         0, "/" },
        { "BACKSLASH",     HidKey::BACKSLASH,     0, "\\" },
        { "SEMICOLON",     HidKey::SEMICOLON,     0, ";" },
        { "APOSTROPHE",    HidKey::APOSTROPHE,    0, "'" },
        { "GRAVE",         HidKey::GRAVE,         0, "`" },
        { "MINUS",         HidKey::MINUS,         0, "-" },
        { "EQUAL",         HidKey::EQUAL,         0, "=" },

        // --- editing / navigation -----------------------------------------
        { "ENTER",         HidKey::ENTER,         0, "Enter / Return" },
        { "ESC",           HidKey::ESC,           0, "Escape" },
        { "BACKSPACE",     HidKey::BACKSPACE,     0, "" },
        { "TAB",           HidKey::TAB,           0, "" },
        { "SPACE",         HidKey::SPACE,         0, "space bar" },
        { "CAPS_LOCK",     HidKey::CAPS_LOCK,     0, "" },
        { "PRINT_SCREEN",  HidKey::PRINT_SCREEN,  0, "" },
        { "SCROLL_LOCK",   HidKey::SCROLL_LOCK,   0, "" },
        { "PAUSE",         HidKey::PAUSE,         0, "Pause / Break" },
        { "INSERT",        HidKey::INSERT,        0, "" },
        { "HOME",          HidKey::HOME,          0, "" },
        { "PAGE_UP",       HidKey::PAGE_UP,       0, "" },
        { "DELETE",        HidKey::DELETE_FWD,    0, "Delete (forward)" },
        { "END",           HidKey::END,           0, "" },
        { "PAGE_DOWN",     HidKey::PAGE_DOWN,     0, "" },
        { "RIGHT_ARROW",   HidKey::RIGHT_ARROW,   0, "" },
        { "LEFT_ARROW",    HidKey::LEFT_ARROW,    0, "" },
        { "DOWN_ARROW",    HidKey::DOWN_ARROW,    0, "" },
        { "UP_ARROW",      HidKey::UP_ARROW,      0, "" },
        { "MENU",          HidKey::MENU,          0, "context-menu key" },

        // --- function keys -------------------------------------------------
        { "F1",  0x3A, 0, "" }, { "F2",  0x3B, 0, "" }, { "F3",  0x3C, 0, "" },
        { "F4",  0x3D, 0, "" }, { "F5",  0x3E, 0, "" }, { "F6",  0x3F, 0, "" },
        { "F7",  0x40, 0, "" }, { "F8",  0x41, 0, "" }, { "F9",  0x42, 0, "" },
        { "F10", 0x43, 0, "" }, { "F11", 0x44, 0, "" }, { "F12", 0x45, 0, "" },
        { "F13", 0x68, 0, "" }, { "F14", 0x69, 0, "" }, { "F15", 0x6A, 0, "" },
        { "F16", 0x6B, 0, "" }, { "F17", 0x6C, 0, "" }, { "F18", 0x6D, 0, "" },
        { "F19", 0x6E, 0, "" }, { "F20", 0x6F, 0, "" }, { "F21", 0x70, 0, "" },
        { "F22", 0x71, 0, "" }, { "F23", 0x72, 0, "" }, { "F24", 0x73, 0, "" },

        // --- numeric keypad ------------------------------------------------
        { "NUM_LOCK",    HidKey::NUM_LOCK,    0, "" },
        { "KP_SLASH",    HidKey::KP_SLASH,    0, "keypad /" },
        { "KP_ASTERISK", HidKey::KP_ASTERISK, 0, "keypad *" },
        { "KP_MINUS",    HidKey::KP_MINUS,    0, "keypad -" },
        { "KP_PLUS",     HidKey::KP_PLUS,     0, "keypad +" },
        { "KP_ENTER",    HidKey::KP_ENTER,    0, "keypad Enter" },
        { "KP_1", 0x59, 0, "" }, { "KP_2", 0x5A, 0, "" }, { "KP_3", 0x5B, 0, "" },
        { "KP_4", 0x5C, 0, "" }, { "KP_5", 0x5D, 0, "" }, { "KP_6", 0x5E, 0, "" },
        { "KP_7", 0x5F, 0, "" }, { "KP_8", 0x60, 0, "" }, { "KP_9", 0x61, 0, "" },
        { "KP_0", 0x62, 0, "" },
        { "KP_PERIOD",   HidKey::KP_PERIOD,   0, "keypad ." },

        // --- aliases (accepted when typing, never produced) ----------------
        { "ESCAPE",  HidKey::ESC,         0, "alias of ESC" },
        { "RETURN",  HidKey::ENTER,       0, "alias of ENTER" },
        { "DEL",     HidKey::DELETE_FWD,  0, "alias of DELETE" },
        { "PGUP",    HidKey::PAGE_UP,     0, "alias of PAGE_UP" },
        { "PGDN",    HidKey::PAGE_DOWN,   0, "alias of PAGE_DOWN" },
        { "UP",      HidKey::UP_ARROW,    0, "alias of UP_ARROW" },
        { "DOWN",    HidKey::DOWN_ARROW,  0, "alias of DOWN_ARROW" },
        { "LEFT",    HidKey::LEFT_ARROW,  0, "alias of LEFT_ARROW" },
        { "RIGHT",   HidKey::RIGHT_ARROW, 0, "alias of RIGHT_ARROW" },
    };
    constexpr size_t KEY_NAMES_COUNT = sizeof(KEY_NAMES) / sizeof(KEY_NAMES[0]);

    const NamedCode MEDIA_NAMES[] =
    {
        { "VOLUME_UP",       HidMediaKey::VOLUME_UP,       0, "" },
        { "VOLUME_DOWN",     HidMediaKey::VOLUME_DOWN,     0, "" },
        { "MUTE",            HidMediaKey::MUTE,            0, "" },
        { "PLAY_PAUSE",      HidMediaKey::PLAY_PAUSE,      0, "" },
        { "STOP",            HidMediaKey::STOP,            0, "" },
        { "NEXT_TRACK",      HidMediaKey::NEXT_TRACK,      0, "" },
        { "PREV_TRACK",      HidMediaKey::PREV_TRACK,      0, "" },
        { "FAST_FORWARD",    HidMediaKey::FAST_FORWARD,    0, "" },
        { "REWIND",          HidMediaKey::REWIND,          0, "" },
        { "EJECT",           HidMediaKey::EJECT,           0, "" },
        { "BRIGHTNESS_UP",   HidMediaKey::BRIGHTNESS_UP,   0, "screen brightness" },
        { "BRIGHTNESS_DOWN", HidMediaKey::BRIGHTNESS_DOWN, 0, "screen brightness" },
        { "CALCULATOR",      HidMediaKey::CALCULATOR,      0, "opens the calculator" },
        { "MY_COMPUTER",     HidMediaKey::MY_COMPUTER,     0, "opens the file manager" },
        { "MAIL",            HidMediaKey::MAIL,            0, "opens the mail program" },
        { "WWW_HOME",        HidMediaKey::WWW_HOME,        0, "browser" },
        { "WWW_BACK",        HidMediaKey::WWW_BACK,        0, "browser" },
        { "WWW_FORWARD",     HidMediaKey::WWW_FORWARD,     0, "browser" },
        { "WWW_REFRESH",     HidMediaKey::WWW_REFRESH,     0, "browser" },
        { "WWW_STOP",        HidMediaKey::WWW_STOP,        0, "browser" },
        { "WWW_SEARCH",      HidMediaKey::WWW_SEARCH,      0, "browser" },
        { "WWW_BOOKMARKS",   HidMediaKey::WWW_BOOKMARKS,   0, "browser" },
    };
    constexpr size_t MEDIA_NAMES_COUNT = sizeof(MEDIA_NAMES) / sizeof(MEDIA_NAMES[0]);

    const NamedCode MODIFIER_NAMES[] =
    {
        { "CTRL",   HidKey::LEFT_CTRL,   0, "left Ctrl" },
        { "SHIFT",  HidKey::LEFT_SHIFT,  0, "left Shift" },
        { "ALT",    HidKey::LEFT_ALT,    0, "left Alt" },
        { "GUI",    HidKey::LEFT_GUI,    0, "Windows / Command / Super key" },
        { "RCTRL",  HidKey::RIGHT_CTRL,  0, "right Ctrl" },
        { "RSHIFT", HidKey::RIGHT_SHIFT, 0, "right Shift" },
        { "RALT",   HidKey::RIGHT_ALT,   0, "right Alt / AltGr" },
        { "RGUI",   HidKey::RIGHT_GUI,   0, "right Windows key" },
        { "WIN",    HidKey::LEFT_GUI,    0, "alias of GUI" },
    };
    constexpr size_t MODIFIER_NAMES_COUNT = sizeof(MODIFIER_NAMES) / sizeof(MODIFIER_NAMES[0]);

    // mod field: 0 = button (code = button bit), 1 = wheel up, 2 = wheel
    // down, 3 = wheel left (pan), 4 = wheel right (pan).
    constexpr uint8_t MOUSE_BUTTON = 0;
    constexpr uint8_t MOUSE_WHEEL_UP = 1;
    constexpr uint8_t MOUSE_WHEEL_DOWN = 2;
    constexpr uint8_t MOUSE_WHEEL_LEFT = 3;
    constexpr uint8_t MOUSE_WHEEL_RIGHT = 4;

    const NamedCode MOUSE_NAMES[] =
    {
        { "LEFT",        HidMouse::LEFT,    MOUSE_BUTTON,      "left button" },
        { "RIGHT",       HidMouse::RIGHT,   MOUSE_BUTTON,      "right button" },
        { "MIDDLE",      HidMouse::MIDDLE,  MOUSE_BUTTON,      "wheel press" },
        { "BACK",        HidMouse::BACK,    MOUSE_BUTTON,      "side button: back" },
        { "FORWARD",     HidMouse::FORWARD, MOUSE_BUTTON,      "side button: forward" },
        { "WHEEL_UP",    0,                 MOUSE_WHEEL_UP,    "scroll up / away (one notch)" },
        { "WHEEL_DOWN",  0,                 MOUSE_WHEEL_DOWN,  "scroll down / toward you" },
        { "WHEEL_LEFT",  0,                 MOUSE_WHEEL_LEFT,  "horizontal scroll left" },
        { "WHEEL_RIGHT", 0,                 MOUSE_WHEEL_RIGHT, "horizontal scroll right" },
    };
    constexpr size_t MOUSE_NAMES_COUNT = sizeof(MOUSE_NAMES) / sizeof(MOUSE_NAMES[0]);

    //-------------------------------------------------------------------------

    String upperCopy(String s)
    {
        s.trim();
        s.toUpperCase();
        return s;
    }

    const NamedCode* findByName(const NamedCode* table, size_t count, const String& upperName)
    {
        for (size_t i = 0; i < count; i++)
        {
            if (upperName.equals(table[i].name))
            {
                return &table[i];
            }
        }
        return nullptr;
    }

    // "0x1B" style hex or a bare decimal number, within [0, maxValue].
    bool parseNumber(const String& text, uint32_t maxValue, uint32_t& value)
    {
        if (text.length() == 0)
        {
            return false;
        }

        char* endPtr = nullptr;
        const long parsed = strtol(text.c_str(), &endPtr, 0);

        if (endPtr == text.c_str() || *endPtr != '\0' || parsed < 0 || static_cast<uint32_t>(parsed) > maxValue)
        {
            return false;
        }

        value = static_cast<uint32_t>(parsed);
        return true;
    }

    // Keyboard key from a KEY: argument or a bare token: a name, a single
    // letter/digit, or a raw number. Fills code + implied modifier.
    bool lookupKey(const String& token, uint8_t& code, uint8_t& implied)
    {
        const String upper = upperCopy(token);

        const NamedCode* named = findByName(KEY_NAMES, KEY_NAMES_COUNT, upper);
        if (named != nullptr)
        {
            code = static_cast<uint8_t>(named->code);
            implied = named->mod;
            return true;
        }

        if (upper.length() == 1)
        {
            const char c = upper[0];
            if (c >= 'A' && c <= 'Z')
            {
                code = static_cast<uint8_t>(HidKey::A + (c - 'A'));
                implied = 0;
                return true;
            }
            if (c >= '1' && c <= '9')
            {
                code = static_cast<uint8_t>(HidKey::N1 + (c - '1'));
                implied = 0;
                return true;
            }
            if (c == '0')
            {
                code = HidKey::N0;
                implied = 0;
                return true;
            }
        }

        uint32_t number = 0;
        if (parseNumber(upper, 255, number) && number > 0)
        {
            code = static_cast<uint8_t>(number);
            implied = 0;
            return true;
        }

        return false;
    }

    bool addKey(ActionStep& step, uint8_t code, uint8_t modifiers, String& error)
    {
        if (step.type != StepType::None && step.type != StepType::Combo)
        {
            error = "MEDIA / DELAY / MACRO must stand alone in a step";
            return false;
        }

        step.type = StepType::Combo;
        step.modifiers |= modifiers;

        for (uint8_t k = 0; k < STEP_MAX_KEYS; k++)
        {
            if (step.keys[k] == code)
            {
                return true; // already pressed in this chord
            }
            if (step.keys[k] == 0)
            {
                step.keys[k] = code;
                return true;
            }
        }

        error = "at most 3 keys can be pressed together";
        return false;
    }

    // Applies one '+'-separated part to `step`.
    bool applyPart(const String& rawPart, bool isLiteralChar, char literal, ActionStep& step, String& error)
    {
        if (isLiteralChar)
        {
            const ActionStep c = HidKey::fromChar(literal);
            if (c.type == StepType::None)
            {
                error = String("CHAR:") + literal + " is not a character a US keyboard can type";
                return false;
            }
            return addKey(step, c.keys[0], c.modifiers, error);
        }

        String part = rawPart;
        part.trim();

        if (part.length() == 0)
        {
            return true;
        }

        const String upperPart = upperCopy(part);

        if (upperPart == "NONE")
        {
            return true;
        }

        const int colon = part.indexOf(':');
        const String prefix = (colon > 0) ? upperCopy(part.substring(0, colon)) : String("");
        String arg = (colon > 0) ? part.substring(colon + 1) : part;
        arg.trim();

        if (prefix == "KEY" || prefix.length() == 0)
        {
            // A bare modifier name?
            if (prefix.length() == 0)
            {
                const NamedCode* m = findByName(MODIFIER_NAMES, MODIFIER_NAMES_COUNT, upperPart);
                if (m != nullptr)
                {
                    if (step.type != StepType::None && step.type != StepType::Combo)
                    {
                        error = "MEDIA / DELAY / MACRO must stand alone in a step";
                        return false;
                    }
                    step.type = StepType::Combo;
                    step.modifiers |= static_cast<uint8_t>(m->code);
                    return true;
                }
            }

            uint8_t code = 0;
            uint8_t implied = 0;
            if (!lookupKey(arg, code, implied))
            {
                error = String("unknown key \"") + part + "\"";
                return false;
            }
            return addKey(step, code, implied, error);
        }

        if (prefix == "MOUSE")
        {
            const NamedCode* m = findByName(MOUSE_NAMES, MOUSE_NAMES_COUNT, upperCopy(arg));
            if (m == nullptr)
            {
                error = String("unknown mouse action \"") + part + "\"";
                return false;
            }
            if (step.type != StepType::None && step.type != StepType::Combo)
            {
                error = "MEDIA / DELAY / MACRO must stand alone in a step";
                return false;
            }

            step.type = StepType::Combo;

            switch (m->mod)
            {
                case MOUSE_BUTTON:      step.mouseButtons |= static_cast<uint8_t>(m->code); break;
                case MOUSE_WHEEL_UP:    if (step.wheel < 127)  step.wheel++;  break;
                case MOUSE_WHEEL_DOWN:  if (step.wheel > -127) step.wheel--;  break;
                case MOUSE_WHEEL_LEFT:  if (step.pan > -127)   step.pan--;    break;
                case MOUSE_WHEEL_RIGHT: if (step.pan < 127)    step.pan++;    break;
                default: break;
            }
            return true;
        }

        // The remaining forms must be alone in their step.
        if (step.type != StepType::None)
        {
            error = String("\"") + part + "\" must stand alone in a step (separate it with a comma)";
            return false;
        }

        if (prefix == "MEDIA")
        {
            const NamedCode* m = findByName(MEDIA_NAMES, MEDIA_NAMES_COUNT, upperCopy(arg));
            uint32_t number = 0;

            if (m != nullptr)
            {
                number = m->code;
            }
            else if (!parseNumber(arg, 0x3FF, number) || number == 0)
            {
                error = String("unknown media key \"") + part + "\"";
                return false;
            }

            step.type = StepType::Media;
            step.setValue(static_cast<uint16_t>(number));
            return true;
        }

        if (prefix == "DELAY")
        {
            uint32_t ms = 0;
            if (!parseNumber(arg, MAX_DELAY_STEP_MS, ms))
            {
                error = String("DELAY needs a number of milliseconds, 0-") + String(MAX_DELAY_STEP_MS);
                return false;
            }
            step.type = StepType::Delay;
            step.setValue(static_cast<uint16_t>(ms));
            return true;
        }

        if (prefix == "MACRO")
        {
            uint32_t n = 0;
            if (!parseNumber(arg, MACRO_COUNT, n) || n < 1)
            {
                error = String("MACRO needs a number 1-") + String(MACRO_COUNT);
                return false;
            }
            step.type = StepType::Macro;
            step.setValue(static_cast<uint16_t>(n - 1));
            return true;
        }

        error = String("unknown \"") + part + "\"";
        return false;
    }

    // Name of a keyboard usage for formatting, or hex.
    String keyToken(uint8_t code)
    {
        if (code >= HidKey::A && code <= HidKey::A + 25)
        {
            return String("KEY:") + static_cast<char>('A' + (code - HidKey::A));
        }
        if (code >= HidKey::N1 && code <= HidKey::N1 + 8)
        {
            return String("KEY:") + static_cast<char>('1' + (code - HidKey::N1));
        }
        if (code == HidKey::N0)
        {
            return "KEY:0";
        }

        for (size_t i = 0; i < KEY_NAMES_COUNT; i++)
        {
            if (KEY_NAMES[i].mod == 0 && KEY_NAMES[i].code == code)
            {
                return String("KEY:") + KEY_NAMES[i].name;
            }
        }

        char hex[8];
        snprintf(hex, sizeof(hex), "0x%02X", code);
        return String("KEY:") + hex;
    }

    String formatStep(const ActionStep& s)
    {
        switch (s.type)
        {
            case StepType::Media:
            {
                const uint16_t usage = s.value();
                for (size_t i = 0; i < MEDIA_NAMES_COUNT; i++)
                {
                    if (MEDIA_NAMES[i].code == usage)
                    {
                        return String("MEDIA:") + MEDIA_NAMES[i].name;
                    }
                }
                char hex[10];
                snprintf(hex, sizeof(hex), "0x%02X", usage);
                return String("MEDIA:") + hex;
            }

            case StepType::Delay:
                return String("DELAY:") + String(s.value());

            case StepType::Macro:
                return String("MACRO:") + String(s.value() + 1);

            case StepType::Combo:
                break;

            case StepType::None:
            default:
                return "";
        }

        uint8_t keyCount = 0;
        for (uint8_t k = 0; k < STEP_MAX_KEYS; k++)
        {
            if (s.keys[k] != 0)
            {
                keyCount++;
            }
        }

        const bool noMouse = (s.mouseButtons == 0 && s.wheel == 0 && s.pan == 0);

        // A single key on its own: prefer the friendliest spelling.
        if (keyCount == 1 && noMouse && s.keys[0] != 0)
        {
            const uint8_t code = s.keys[0];

            // Letters and digits as CHAR:x / CHAR:X
            if (code >= HidKey::A && code <= HidKey::A + 25)
            {
                if (s.modifiers == 0)
                {
                    return String("CHAR:") + static_cast<char>('a' + (code - HidKey::A));
                }
                if (s.modifiers == HidKey::LEFT_SHIFT)
                {
                    return String("CHAR:") + static_cast<char>('A' + (code - HidKey::A));
                }
            }
            if (s.modifiers == 0 && ((code >= HidKey::N1 && code <= HidKey::N1 + 8) || code == HidKey::N0))
            {
                return String("CHAR:") + static_cast<char>(code == HidKey::N0 ? '0' : '1' + (code - HidKey::N1));
            }

            // Names with an implied modifier: "[ + SHIFT" -> KEY:LEFT_BRACE
            for (size_t i = 0; i < KEY_NAMES_COUNT; i++)
            {
                if (KEY_NAMES[i].mod != 0 && KEY_NAMES[i].code == code && KEY_NAMES[i].mod == s.modifiers)
                {
                    return String("KEY:") + KEY_NAMES[i].name;
                }
            }
        }

        String out;

        auto append = [&out](const String& part)
        {
            if (out.length() > 0)
            {
                out += "+";
            }
            out += part;
        };

        // Legacy-friendly order for one key: KEY:TAB+SHIFT; otherwise
        // modifiers first: CTRL+KEY:C.
        const bool keyFirst = (keyCount == 1 && noMouse);

        if (keyFirst)
        {
            append(keyToken(s.keys[0]));
        }

        for (size_t i = 0; i < MODIFIER_NAMES_COUNT; i++)
        {
            const uint8_t bit = static_cast<uint8_t>(MODIFIER_NAMES[i].code);
            // skip aliases (WIN) - GUI already covers the bit
            bool seenBefore = false;
            for (size_t j = 0; j < i; j++)
            {
                if (MODIFIER_NAMES[j].code == bit)
                {
                    seenBefore = true;
                }
            }
            if (!seenBefore && (s.modifiers & bit))
            {
                append(MODIFIER_NAMES[i].name);
            }
        }

        if (!keyFirst)
        {
            for (uint8_t k = 0; k < STEP_MAX_KEYS; k++)
            {
                if (s.keys[k] != 0)
                {
                    append(keyToken(s.keys[k]));
                }
            }
        }

        for (size_t i = 0; i < MOUSE_NAMES_COUNT; i++)
        {
            if (MOUSE_NAMES[i].mod == MOUSE_BUTTON && (s.mouseButtons & MOUSE_NAMES[i].code))
            {
                append(String("MOUSE:") + MOUSE_NAMES[i].name);
            }
        }

        for (int8_t w = s.wheel; w > 0; w--)  append("MOUSE:WHEEL_UP");
        for (int8_t w = s.wheel; w < 0; w++)  append("MOUSE:WHEEL_DOWN");
        for (int8_t p = s.pan; p > 0; p--)    append("MOUSE:WHEEL_RIGHT");
        for (int8_t p = s.pan; p < 0; p++)    append("MOUSE:WHEEL_LEFT");

        return out;
    }
}

bool ActionCodec::parse(const String& text, ActionStep steps[], uint8_t maxSteps, String& error)
{
    for (uint8_t i = 0; i < maxSteps; i++)
    {
        steps[i] = ActionStep{};
    }

    error = "";

    uint8_t stepIndex = 0;
    bool ok = true;
    String part;
    const unsigned int len = text.length();
    unsigned int i = 0;

    ActionStep current;

    auto finishStep = [&]()
    {
        if (current.type == StepType::None)
        {
            return; // empty step (e.g. "NONE", or ",,") - ignore
        }

        if (stepIndex >= maxSteps)
        {
            if (ok)
            {
                error = String("too many steps - the limit here is ") + String(maxSteps);
            }
            ok = false;
        }
        else
        {
            steps[stepIndex++] = current;
        }

        current = ActionStep{};
    };

    while (i <= len)
    {
        // Skip leading blanks of a part.
        while (i < len && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
        {
            i++;
        }

        // CHAR:x takes exactly one literal character, whatever it is - so
        // CHAR:, CHAR:+ and CHAR:: work.
        if (i + 5 < len && text.substring(i, i + 5).equalsIgnoreCase("CHAR:"))
        {
            const char literal = text[i + 5];
            String partError;
            if (!applyPart("", true, literal, current, partError))
            {
                if (ok) error = partError;
                ok = false;
            }
            i += 6;

            // Whatever follows up to the next separator must be blank.
            while (i < len && text[i] == ' ')
            {
                i++;
            }
        }
        else if (i + 5 == len && text.substring(i).equalsIgnoreCase("CHAR:"))
        {
            if (ok) error = "CHAR: needs one character after the colon";
            ok = false;
            i = len;
        }
        else
        {
            part = "";
            while (i < len && text[i] != '+' && text[i] != ',')
            {
                part += text[i];
                i++;
            }

            String partError;
            if (!applyPart(part, false, 0, current, partError))
            {
                if (ok) error = partError;
                ok = false;
            }
        }

        if (i >= len)
        {
            finishStep();
            break;
        }

        const char sep = text[i];
        i++;

        if (sep == ',')
        {
            finishStep();
        }
        else if (sep != '+')
        {
            // Something after a CHAR:x that is not a separator.
            if (ok) error = "after CHAR:x put '+' or ','";
            ok = false;
            while (i < len && text[i] != '+' && text[i] != ',')
            {
                i++;
            }
        }
    }

    return ok;
}

String ActionCodec::format(const ActionStep steps[], uint8_t count)
{
    String out;

    for (uint8_t i = 0; i < count; i++)
    {
        const String s = formatStep(steps[i]);
        if (s.length() == 0)
        {
            continue;
        }
        if (out.length() > 0)
        {
            out += ", ";
        }
        out += s;
    }

    return (out.length() > 0) ? out : String("NONE");
}

const NamedCode* ActionCodec::keyNames(size_t& count)
{
    count = KEY_NAMES_COUNT;
    return KEY_NAMES;
}

const NamedCode* ActionCodec::mediaNames(size_t& count)
{
    count = MEDIA_NAMES_COUNT;
    return MEDIA_NAMES;
}

const NamedCode* ActionCodec::modifierNames(size_t& count)
{
    count = MODIFIER_NAMES_COUNT;
    return MODIFIER_NAMES;
}

const NamedCode* ActionCodec::mouseNames(size_t& count)
{
    count = MOUSE_NAMES_COUNT;
    return MOUSE_NAMES;
}
