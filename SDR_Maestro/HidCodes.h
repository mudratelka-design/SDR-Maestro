//=============================================================================
// File: HidCodes.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// HID usage codes shared by the BLE and USB transports. The codes are the
// same for BLE HID and USB HID - only the transport differs.
//
// Moved here from BleHidKeyboard.h in Commit 13 (BleHidKeyboard.h still
// includes this file, so old #includes keep working).
//=============================================================================

#ifndef HID_CODES_H
#define HID_CODES_H

#include <Arduino.h>

#include "Types.h"

// Standard keyboard usage codes (Usage Page 0x07).
//
// Note on the "shifted" characters: a HID keyboard has no separate key for
// '{'. The host produces '{' when it sees the '[' key WITH Shift. So
// LEFT_BRACE and LEFT_BRACKET are the same usage code 0x2F; the difference
// is only the modifier byte - which is why KEY:LEFT_BRACE and CHAR:{ add
// SHIFT automatically.
namespace HidKey
{
    // Modifier bits (OR together)
    constexpr uint8_t LEFT_CTRL   = 0x01;
    constexpr uint8_t LEFT_SHIFT  = 0x02;
    constexpr uint8_t LEFT_ALT    = 0x04;
    constexpr uint8_t LEFT_GUI    = 0x08;
    constexpr uint8_t RIGHT_CTRL  = 0x10;
    constexpr uint8_t RIGHT_SHIFT = 0x20;
    constexpr uint8_t RIGHT_ALT   = 0x40;
    constexpr uint8_t RIGHT_GUI   = 0x80;

    // Letters and digits
    constexpr uint8_t A = 0x04;   // ... Z = 0x1D
    constexpr uint8_t N1 = 0x1E;  // ... N9 = 0x26
    constexpr uint8_t N0 = 0x27;

    // Common keys
    constexpr uint8_t ENTER      = 0x28;
    constexpr uint8_t ESC        = 0x29;
    constexpr uint8_t BACKSPACE  = 0x2A;
    constexpr uint8_t TAB        = 0x2B;
    constexpr uint8_t SPACE      = 0x2C;
    constexpr uint8_t MINUS      = 0x2D;   // '-' , with SHIFT: '_'
    constexpr uint8_t EQUAL      = 0x2E;   // '=' , with SHIFT: '+'

    // Punctuation / bracket block
    constexpr uint8_t LEFT_BRACKET  = 0x2F;   // '[' , with SHIFT: '{'
    constexpr uint8_t RIGHT_BRACKET = 0x30;   // ']' , with SHIFT: '}'
    constexpr uint8_t BACKSLASH     = 0x31;   // '\' , with SHIFT: '|'
    constexpr uint8_t SEMICOLON     = 0x33;   // ';' , with SHIFT: ':'
    constexpr uint8_t APOSTROPHE    = 0x34;   // '\'', with SHIFT: '"'
    constexpr uint8_t GRAVE         = 0x35;   // '`' , with SHIFT: '~'
    constexpr uint8_t COMMA         = 0x36;   // ',' , with SHIFT: '<'
    constexpr uint8_t PERIOD        = 0x37;   // '.' , with SHIFT: '>'
    constexpr uint8_t SLASH         = 0x38;   // '/' , with SHIFT: '?'

    constexpr uint8_t CAPS_LOCK = 0x39;

    constexpr uint8_t F1  = 0x3A;
    constexpr uint8_t F2  = 0x3B;
    constexpr uint8_t F3  = 0x3C;
    constexpr uint8_t F4  = 0x3D;
    constexpr uint8_t F5  = 0x3E;
    constexpr uint8_t F6  = 0x3F;
    constexpr uint8_t F7  = 0x40;
    constexpr uint8_t F8  = 0x41;
    constexpr uint8_t F9  = 0x42;
    constexpr uint8_t F10 = 0x43;
    constexpr uint8_t F11 = 0x44;
    constexpr uint8_t F12 = 0x45;

    constexpr uint8_t PRINT_SCREEN = 0x46;
    constexpr uint8_t SCROLL_LOCK  = 0x47;
    constexpr uint8_t PAUSE        = 0x48;

    constexpr uint8_t INSERT     = 0x49;
    constexpr uint8_t HOME       = 0x4A;
    constexpr uint8_t PAGE_UP    = 0x4B;
    constexpr uint8_t DELETE_FWD = 0x4C;
    constexpr uint8_t END        = 0x4D;
    constexpr uint8_t PAGE_DOWN  = 0x4E;

    constexpr uint8_t RIGHT_ARROW = 0x4F;
    constexpr uint8_t LEFT_ARROW  = 0x50;
    constexpr uint8_t DOWN_ARROW  = 0x51;
    constexpr uint8_t UP_ARROW    = 0x52;

    constexpr uint8_t NUM_LOCK    = 0x53;
    constexpr uint8_t KP_SLASH    = 0x54;
    constexpr uint8_t KP_ASTERISK = 0x55;
    constexpr uint8_t KP_MINUS    = 0x56;
    constexpr uint8_t KP_PLUS     = 0x57;
    constexpr uint8_t KP_ENTER    = 0x58;
    constexpr uint8_t KP_1        = 0x59;   // ... KP_9 = 0x61
    constexpr uint8_t KP_0        = 0x62;
    constexpr uint8_t KP_PERIOD   = 0x63;

    constexpr uint8_t MENU = 0x65;          // "Application" / context-menu key

    constexpr uint8_t F13 = 0x68;           // ... F24 = 0x73

    // Converts a printable ASCII character into a one-key Combo step,
    // adding SHIFT automatically where the US layout needs it (so
    // CHAR:{ , CHAR:> , CHAR:? , CHAR:A all work). Unsupported characters
    // come back as an empty step (StepType::None).
    ActionStep fromChar(char c);
}

// Consumer-control (media) usage codes (Usage Page 0x0C), 16-bit.
namespace HidMediaKey
{
    constexpr uint16_t BRIGHTNESS_UP   = 0x006F;
    constexpr uint16_t BRIGHTNESS_DOWN = 0x0070;
    constexpr uint16_t FAST_FORWARD    = 0x00B3;
    constexpr uint16_t REWIND          = 0x00B4;
    constexpr uint16_t NEXT_TRACK      = 0x00B5;
    constexpr uint16_t PREV_TRACK      = 0x00B6;
    constexpr uint16_t STOP            = 0x00B7;
    constexpr uint16_t EJECT           = 0x00B8;
    constexpr uint16_t PLAY_PAUSE      = 0x00CD;
    constexpr uint16_t MUTE            = 0x00E2;
    constexpr uint16_t VOLUME_UP       = 0x00E9;
    constexpr uint16_t VOLUME_DOWN     = 0x00EA;
    constexpr uint16_t MAIL            = 0x018A;
    constexpr uint16_t CALCULATOR      = 0x0192;
    constexpr uint16_t MY_COMPUTER     = 0x0194;
    constexpr uint16_t WWW_SEARCH      = 0x0221;
    constexpr uint16_t WWW_HOME        = 0x0223;
    constexpr uint16_t WWW_BACK        = 0x0224;
    constexpr uint16_t WWW_FORWARD     = 0x0225;
    constexpr uint16_t WWW_STOP        = 0x0226;
    constexpr uint16_t WWW_REFRESH     = 0x0227;
    constexpr uint16_t WWW_BOOKMARKS   = 0x022A;
}

// Mouse button bits (Button page 0x09, buttons 1-5).
namespace HidMouse
{
    constexpr uint8_t LEFT    = 0x01;
    constexpr uint8_t RIGHT   = 0x02;
    constexpr uint8_t MIDDLE  = 0x04;   // wheel press
    constexpr uint8_t BACK    = 0x08;   // side button "back"
    constexpr uint8_t FORWARD = 0x10;   // side button "forward"
}

// Report IDs used by both transports' report descriptors.
namespace HidReportId
{
    constexpr uint8_t KEYBOARD = 0x01;
    constexpr uint8_t CONSUMER = 0x02;
    constexpr uint8_t MOUSE    = 0x03;
    constexpr uint8_t BATTERY  = 0x04;   // USB only (BLE uses the Battery Service)
}

#endif
