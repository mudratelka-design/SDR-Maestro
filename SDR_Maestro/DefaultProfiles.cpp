//=============================================================================
// File: DefaultProfiles.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Starting layouts for all 7 profiles x 5 encoders x 4 events.
//
// IMPORTANT - READ THIS BEFORE COMPLAINING THAT A KEY DOES NOTHING:
// ----------------------------------------------------------------------
// Only profile 0 (OpenWebRX) is a layout with keys known to be bound in
// the target application. The six desktop-SDR profiles below are
// *starting points*: every one of those programs either ships very few
// keyboard shortcuts, lets you reassign them, or expects you to drive
// tuning with the mouse wheel. They are laid out consistently -
//
//     Encoder 1  tuning / step through the spectrum
//     Encoder 2  volume  (BLE/USB media keys - these work everywhere,
//                         in every program, with no configuration)
//     Encoder 3  next/previous item (Tab / Shift+Tab)
//     Encoder 4  Page Up / Page Down
//     Encoder 5  bracket keys [ ] and braces { }
//
// - so that every knob does something predictable the first time you power
// up, and you can then reassign whatever you like from the web page at
// http://192.168.4.1/ without re-flashing. Encoder 2 in particular will
// control system volume in all seven profiles regardless of which SDR
// program (if any) has focus.
//
// Helpers available below:
//   key(HidKey::SOME_KEY, [modifier])  -> a specific HID keycode
//   charKey('m')                       -> a character typed as-is
//   media(HidMediaKey::SOME_KEY)       -> a consumer-control / media key
//   wheel(+1 / -1)                     -> mouse wheel up / down one notch
//   none()                             -> no action
//
// Anything richer (combos, macros, delays) is easiest to set up on the web
// page; see ActionCodec.h for the text format.
//=============================================================================

#include "DefaultProfiles.h"

#include "HidCodes.h"

namespace
{
    Binding single(const ActionStep& step)
    {
        Binding binding;
        binding.steps[0] = step;
        return binding;
    }

    Binding key(uint8_t code, uint8_t modifier = 0)
    {
        ActionStep step;
        step.type = StepType::Combo;
        step.keys[0] = code;
        step.modifiers = modifier;
        return single(step);
    }

    Binding charKey(char c)
    {
        return single(HidKey::fromChar(c));
    }

    Binding media(uint16_t code)
    {
        ActionStep step;
        step.type = StepType::Media;
        step.setValue(code);
        return single(step);
    }

    [[maybe_unused]] Binding wheel(int8_t notches)
    {
        ActionStep step;
        step.type = StepType::Combo;
        step.wheel = notches;
        return single(step);
    }

    Binding none()
    {
        return Binding{};
    }

    const char* PROFILE_NAMES[PROFILE_COUNT] =
    {
        "OpenWebRX",    // 0
        "SDRuno",       // 1
        "SDRangel",     // 2
        "SDR++",        // 3
        "SDR Console",  // 4
        "HDSDR",        // 5
        "CubicSDR"      // 6
        // NOTE: sized for PROFILE_COUNT == 7. If you change PROFILE_COUNT
        // in Config.h, add or remove names here to match.
    };

    //-------------------------------------------------------------------------
    // The four encoders that are identical in every desktop-SDR profile.
    // Only encoder 1 (tuning) differs from program to program.
    //-------------------------------------------------------------------------
    void applyCommonEncoders(
        Binding clockwise[],
        Binding counterClockwise[],
        Binding shortPress[],
        Binding longPress[])
    {
        // Encoder #2 - Volume. Media keys, so this works in every program.
        clockwise[1]        = media(HidMediaKey::VOLUME_UP);
        counterClockwise[1] = media(HidMediaKey::VOLUME_DOWN);
        shortPress[1]       = media(HidMediaKey::MUTE);
        longPress[1]        = media(HidMediaKey::PLAY_PAUSE);

        // Encoder #3 - Move between controls / list entries.
        clockwise[2]        = key(HidKey::TAB);
        counterClockwise[2] = key(HidKey::TAB, HidKey::LEFT_SHIFT);
        shortPress[2]       = key(HidKey::ENTER);
        longPress[2]        = key(HidKey::ESC);

        // Encoder #4 - Page Up / Page Down (band or memory paging in most
        // programs; scrolls the memory/bookmark list otherwise).
        clockwise[3]        = key(HidKey::PAGE_UP);
        counterClockwise[3] = key(HidKey::PAGE_DOWN);
        shortPress[3]       = key(HidKey::HOME);
        longPress[3]        = key(HidKey::END);

        // Encoder #5 - Bracket keys. [ ] are the most commonly reassigned
        // "narrow/widen filter" pair across SDR programs; { } (the same
        // physical keys with SHIFT) usually do the coarse version.
        clockwise[4]        = key(HidKey::RIGHT_BRACKET);                       // ]
        counterClockwise[4] = key(HidKey::LEFT_BRACKET);                        // [
        shortPress[4]       = key(HidKey::RIGHT_BRACKET, HidKey::LEFT_SHIFT);   // }
        longPress[4]        = key(HidKey::LEFT_BRACKET, HidKey::LEFT_SHIFT);    // {
    }
}

const char* DefaultProfiles::name(uint8_t profile)
{
    if (profile >= PROFILE_COUNT)
    {
        return "?";
    }

    return PROFILE_NAMES[profile];
}

void DefaultProfiles::load(uint8_t profile, Binding bindings[ENCODER_COUNT][EVENTS_PER_ENCODER])
{
    Binding clockwise[ENCODER_COUNT];
    Binding counterClockwise[ENCODER_COUNT];
    Binding shortPress[ENCODER_COUNT];
    Binding longPress[ENCODER_COUNT];

    loadInto(profile, clockwise, counterClockwise, shortPress, longPress);

    for (uint8_t e = 0; e < ENCODER_COUNT; e++)
    {
        bindings[e][SLOT_TURN_LEFT]  = counterClockwise[e];
        bindings[e][SLOT_TURN_RIGHT] = clockwise[e];
        bindings[e][SLOT_SHORT]      = shortPress[e];
        bindings[e][SLOT_LONG]       = longPress[e];
    }
}

void DefaultProfiles::loadInto(
    uint8_t profile,
    Binding clockwise[],
    Binding counterClockwise[],
    Binding shortPress[],
    Binding longPress[])
{
    for (uint8_t i = 0; i < ENCODER_COUNT; i++)
    {
        clockwise[i] = none();
        counterClockwise[i] = none();
        shortPress[i] = none();
        longPress[i] = none();
    }

    if (profile >= PROFILE_COUNT)
    {
        return;
    }

    switch (profile)
    {
        //---------------------------------------------------------------------
        case 0: // OpenWebRX - the original, verified layout
        //---------------------------------------------------------------------
            // Encoder #1 - Frequency tuning
            clockwise[0]        = key(HidKey::UP_ARROW);
            counterClockwise[0] = key(HidKey::DOWN_ARROW);
            shortPress[0]       = charKey('m');   // mute, as bound in OpenWebRX

            // Encoder #2 - Volume
            clockwise[1]        = media(HidMediaKey::VOLUME_UP);
            counterClockwise[1] = media(HidMediaKey::VOLUME_DOWN);
            shortPress[1]       = media(HidMediaKey::MUTE);

            // Encoder #3 - Mode switching
            clockwise[2]        = key(HidKey::TAB);
            counterClockwise[2] = key(HidKey::TAB, HidKey::LEFT_SHIFT);

            // Encoder #4 - Waterfall / page navigation
            clockwise[3]        = key(HidKey::PAGE_UP);
            counterClockwise[3] = key(HidKey::PAGE_DOWN);

            // Encoder #5 - Bracket pair
            clockwise[4]        = key(HidKey::RIGHT_BRACKET);
            counterClockwise[4] = key(HidKey::LEFT_BRACKET);
            break;

        //---------------------------------------------------------------------
        case 1: // SDRuno
        //---------------------------------------------------------------------
            // SDRuno tunes with left/right on the VFO digit under the
            // cursor; up/down move the selected digit.
            clockwise[0]        = key(HidKey::RIGHT_ARROW);
            counterClockwise[0] = key(HidKey::LEFT_ARROW);
            shortPress[0]       = key(HidKey::UP_ARROW);
            longPress[0]        = key(HidKey::DOWN_ARROW);

            applyCommonEncoders(clockwise, counterClockwise, shortPress, longPress);
            break;

        //---------------------------------------------------------------------
        case 2: // SDRangel
        //---------------------------------------------------------------------
            clockwise[0]        = key(HidKey::RIGHT_ARROW);
            counterClockwise[0] = key(HidKey::LEFT_ARROW);
            shortPress[0]       = key(HidKey::UP_ARROW);
            longPress[0]        = key(HidKey::DOWN_ARROW);

            applyCommonEncoders(clockwise, counterClockwise, shortPress, longPress);
            break;

        //---------------------------------------------------------------------
        case 3: // SDR++
        //---------------------------------------------------------------------
            // SDR++ tunes with the mouse wheel by default; arrows are the
            // usual first thing people bind instead.
            clockwise[0]        = key(HidKey::UP_ARROW);
            counterClockwise[0] = key(HidKey::DOWN_ARROW);
            shortPress[0]       = key(HidKey::SPACE);
            longPress[0]        = key(HidKey::ESC);

            applyCommonEncoders(clockwise, counterClockwise, shortPress, longPress);
            break;

        //---------------------------------------------------------------------
        case 4: // SDR Console
        //---------------------------------------------------------------------
            // SDR Console steps the VFO with left/right and jumps a larger
            // step with Ctrl held.
            clockwise[0]        = key(HidKey::RIGHT_ARROW);
            counterClockwise[0] = key(HidKey::LEFT_ARROW);
            shortPress[0]       = key(HidKey::RIGHT_ARROW, HidKey::LEFT_CTRL);
            longPress[0]        = key(HidKey::LEFT_ARROW, HidKey::LEFT_CTRL);

            applyCommonEncoders(clockwise, counterClockwise, shortPress, longPress);
            break;

        //---------------------------------------------------------------------
        case 5: // HDSDR
        //---------------------------------------------------------------------
            // HDSDR moves the tuned frequency with the arrow keys and
            // changes the step size with Page Up / Page Down.
            clockwise[0]        = key(HidKey::UP_ARROW);
            counterClockwise[0] = key(HidKey::DOWN_ARROW);
            shortPress[0]       = key(HidKey::RIGHT_ARROW);
            longPress[0]        = key(HidKey::LEFT_ARROW);

            applyCommonEncoders(clockwise, counterClockwise, shortPress, longPress);
            break;

        //---------------------------------------------------------------------
        case 6: // CubicSDR
        //---------------------------------------------------------------------
            // CubicSDR uses left/right to nudge the active demodulator and
            // space to toggle mute on it.
            clockwise[0]        = key(HidKey::RIGHT_ARROW);
            counterClockwise[0] = key(HidKey::LEFT_ARROW);
            shortPress[0]       = key(HidKey::SPACE);
            longPress[0]        = key(HidKey::ESC);

            applyCommonEncoders(clockwise, counterClockwise, shortPress, longPress);
            break;

        default:
            break;
    }
}
