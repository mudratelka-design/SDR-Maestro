//=============================================================================
// File: ActionCodec.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Converts between bindings/macros and the plain-text format used in every
// box of the web config page.
//
//   STEP, STEP, STEP          up to BINDING_MAX_STEPS (macros: MACRO_MAX_STEPS)
//                             steps, separated by commas, played in order
//
//   A STEP is one or more PARTS joined with '+', all pressed TOGETHER:
//     SHIFT CTRL ALT GUI        modifiers (also RSHIFT RCTRL RALT RGUI, WIN)
//     KEY:<name>                named key, e.g. KEY:PAGE_UP, KEY:F5
//     KEY:A  KEY:7              letter / digit key (no shift)
//     KEY:0x29                  raw HID usage code
//     <name>                    the KEY: prefix is optional: TAB, F5, UP_ARROW
//     CHAR:<c>                  one literal character, shift added if needed
//                               (CHAR:{  CHAR:A  CHAR:,  CHAR:+ all work)
//     MOUSE:<name>              LEFT RIGHT MIDDLE BACK FORWARD
//                               WHEEL_UP WHEEL_DOWN WHEEL_LEFT WHEEL_RIGHT
//   ...or exactly ONE of these on its own:
//     MEDIA:<name>              VOLUME_UP, MUTE, ... or MEDIA:0xE9
//     DELAY:<ms>                pause, max MAX_DELAY_STEP_MS
//     MACRO:<n>                 run macro n (1..MACRO_COUNT)
//
//   NONE or an empty box = do nothing.
//
// Examples:
//   KEY:UP_ARROW                    CTRL+KEY:C, DELAY:50, CTRL+KEY:V
//   KEY:TAB+SHIFT                   CTRL+MOUSE:WHEEL_UP
//   MOUSE:LEFT+MOUSE:RIGHT          MACRO:2
//=============================================================================

#ifndef ACTION_CODEC_H
#define ACTION_CODEC_H

#include <Arduino.h>

#include "Types.h"

namespace ActionCodec
{
    struct NamedCode
    {
        const char* name;
        uint16_t    code;
        uint8_t     mod;   // implied modifier (e.g. LEFT_BRACE = '[' + SHIFT)
        const char* note;  // short description for the help page
    };

    // Parses `text` into `steps` (array of `maxSteps`). Unused steps are
    // cleared. Returns true if everything was understood; on any problem
    // returns false and puts a short English explanation into `error` - the
    // parts that WERE understood are still filled in.
    bool parse(const String& text, ActionStep steps[], uint8_t maxSteps, String& error);

    // Inverse of parse(). Empty -> "NONE".
    String format(const ActionStep steps[], uint8_t count);

    // Name tables, for the help page.
    const NamedCode* keyNames(size_t& count);
    const NamedCode* mediaNames(size_t& count);
    const NamedCode* modifierNames(size_t& count);
    const NamedCode* mouseNames(size_t& count);
}

#endif
