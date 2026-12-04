//=============================================================================
// File: Config.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Compile-time hardware facts (pins, sizes) and the FACTORY DEFAULTS of
// every runtime setting. Almost everything below marked "default" can be
// changed later from the web page (Settings) without re-flashing - the
// web values are stored in flash (NVS) and win over these defaults.
//=============================================================================

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

//=============================================================================
// Serial
//=============================================================================

constexpr uint32_t SERIAL_BAUDRATE = 115200;

//=============================================================================
// Hardware
//=============================================================================

constexpr uint8_t ENCODER_COUNT = 5;

// Default: how many quadrature transitions make up one physical detent
// click. Most cheap mechanical encoders (EC11 / KY-040 modules) output 4.
// If one click fires two events, try 2. If it fires nothing, try 1.
// (Web page: Settings > Encoder steps per click.)
constexpr uint8_t ENCODER_STEPS_PER_DETENT = 4;

//=============================================================================
// Buttons
//=============================================================================

constexpr uint16_t BUTTON_DEBOUNCE_MS   = 30;
constexpr uint16_t BUTTON_LONG_PRESS_MS = 800;   // default, web-configurable

//=============================================================================
// Encoder Pins
//=============================================================================

struct EncoderPins
{
    uint8_t pinA;
    uint8_t pinB;
    uint8_t pinButton;
};

// GPIO4-GPIO18 are safe, freely usable pins on the ESP32-S3 N16R8 module:
// they don't collide with the strapping pins (0, 3, 45, 46), the native
// USB pins (19, 20), or the octal SPI flash/PSRAM pins (26-37).
// NOTE: encoder A/B pins must stay below GPIO32 - the interrupt routine in
// EncoderManager.cpp reads them from the low GPIO input register.
constexpr EncoderPins ENCODERS[ENCODER_COUNT] =
{
    {  4,  5, 14 },   // Encoder #1
    {  6,  7, 15 },   // Encoder #2
    {  8,  9, 16 },   // Encoder #3
    { 10, 11, 17 },   // Encoder #4
    { 12, 13, 18 }    // Encoder #5
};

//=============================================================================
// Piezo Buzzer
//=============================================================================
//
// GPIO21: not a strapping pin, not native USB, not flash/PSRAM, outside the
// encoder block. Normal push-pull output.
//
// WIRING (passive piezo - NOT a self-oscillating "active" buzzer):
//
//     GPIO21 ---[ 150R, optional ]--- piezo (+)   (piezo has a parallel
//                                     piezo (-) --- GND     LC tank)
//
// The piezo here has a parallel LC tank: L = 752 mH, C = 9.52 nF, which
// resonates at about 1880 Hz - the loudest point. Sweep 1800-2000 Hz by ear
// from the web page (Settings > Buzzer frequency) to find the exact peak.
//
// Volume: the buzzer is driven by PWM. 100 % volume = 50 % duty (strongest
// fundamental); lower volumes narrow the pulse, which lowers the level of
// the tone without changing its pitch.
//
constexpr uint8_t  BUZZER_PIN          = 21;
constexpr uint16_t BUZZER_FREQUENCY_HZ = 1880;   // default, web-configurable

// Set to false if no buzzer is fitted (silences everything, hard).
constexpr bool BUZZER_ENABLED = true;

constexpr uint16_t BEEP_SHORT_MS = 90;   // "short beep"
constexpr uint16_t BEEP_LONG_MS  = 500;  // "long beep"
constexpr uint16_t BEEP_GAP_MS   = 130;  // silence between beeps in a burst

// Defaults for the web-configurable buzzer options.
constexpr uint8_t BUZZER_VOLUME_PERCENT  = 100; // status / alert beeps
constexpr bool    CLICK_BEEP_ENABLED     = false; // debug: beep on every turn/press
constexpr uint8_t CLICK_VOLUME_PERCENT   = 50;
constexpr uint8_t CLICK_BEEP_MS          = 15;

//=============================================================================
// Built-in RGB status LED
//=============================================================================
//
// Most ESP32-S3 N16R8 boards carry a WS2812 on GPIO48; a few use GPIO38.
// Driven with the core's own rgbLedWrite() - no NeoPixel library.
//
constexpr uint8_t RGB_LED_PIN = 48;
constexpr bool    RGB_LED_ENABLED = true;
constexpr uint8_t RGB_LED_BRIGHTNESS = 40;   // default 0-255, web-configurable
constexpr uint16_t STATUS_BLINK_MS = 400;

//=============================================================================
// Battery monitor
//=============================================================================
//
// Wiring: 18650 cell B+ ---[100k]---+---[100k]--- GND
//                                   |      (100 nF across the lower 100k)
//                                 GPIO1
//
// ALWAYS measure the cell itself (B+), never the 5 V pin: that one reads
// 5 V the whole time the boost converter runs. GPIO1 is ADC1_CH0, which
// keeps working while WiFi is on (ADC2 does not). GPIO2 is the backup.
//
constexpr uint8_t  BATTERY_ADC_PIN = 1;

// Default divider ratio x 1000: 2 x 100k -> battery = 2 x pin voltage.
// Calibrate from the web page if the reading is a little off (measure the
// cell with a multimeter, then adjust).
constexpr uint16_t BATTERY_DIVIDER_X1000 = 2000;

constexpr bool    BATTERY_MONITOR_ENABLED = true;
constexpr uint8_t BATTERY_ALERT_HIGH_PERCENT = 50;   // first warning
constexpr uint8_t BATTERY_ALERT_LOW_PERCENT  = 15;   // second warning
constexpr bool    BATTERY_ALERT_BEEP = true;

// Below this the ADC sees "no battery connected" (e.g. powered by USB only).
constexpr uint16_t BATTERY_PRESENT_MIN_MV = 2500;

constexpr uint32_t BATTERY_SAMPLE_INTERVAL_MS = 500;
constexpr uint8_t  BATTERY_SAMPLES_PER_READ   = 16;

//=============================================================================
// Profiles, bindings, macros
//=============================================================================

// Index: 0 OpenWebRX | 1 SDRuno | 2 SDRangel | 3 SDR++
//        4 SDR Console | 5 HDSDR | 6 CubicSDR
constexpr uint8_t PROFILE_COUNT = 7;

// Every encoder has 4 events: turn left, turn right, short press, long press.
constexpr uint8_t EVENTS_PER_ENCODER = 4;

// One binding (one encoder event) can do up to this many steps in a row,
// e.g. "CTRL+KEY:C, DELAY:50, CTRL+KEY:V".
constexpr uint8_t BINDING_MAX_STEPS = 4;

// Named, reusable macros (MACRO:1 ... MACRO:8), each up to 8 steps.
constexpr uint8_t MACRO_COUNT      = 8;
constexpr uint8_t MACRO_MAX_STEPS  = 8;
constexpr uint8_t MACRO_NAME_LEN   = 16;   // incl. terminating zero

// Per-encoder turn tuning limits (web page, per profile).
constexpr uint8_t TUNING_MAX_MULTIPLIER = 20;
constexpr uint8_t TUNING_MAX_DIVIDER    = 10;

// Boot-time profile pick window:
//   short-press encoder N -> profile N-1  (encoders 1-5 -> profiles 0-4)
//   long-press  encoder N -> profile N+4  (encoders 1-2 -> profiles 5-6)
// No press -> profile 0 (OpenWebRX).
constexpr uint32_t BOOT_PROFILE_SELECT_WINDOW_MS = 5000;

//=============================================================================
// WiFi Config Portal
//=============================================================================

constexpr char AP_SSID[]     = "SDR Maestro";
constexpr char AP_PASSWORD[] = "aaaaaaaa"; // 8 chars = WPA2 minimum length

// Default: the AP shuts itself off this many minutes after boot (waits
// while a client is still connected). 0 = never switch off.
constexpr uint8_t AP_TIMEOUT_MINUTES = 5;

//=============================================================================
// HID
//=============================================================================

// Default: route output over USB HID while a USB host is attached, BLE
// otherwise. Requires Tools > USB Mode = "USB-OTG (TinyUSB)".
constexpr bool USB_HID_AUTO_SWITCH = true;

// Default: how long a key / mouse button is held down per press, in ms.
constexpr uint8_t KEY_HOLD_MS = 10;

// Longest DELAY: step allowed in a binding or macro.
constexpr uint16_t MAX_DELAY_STEP_MS = 5000;

//=============================================================================
// Hardware Notes
//=============================================================================
//
// Rotary encoder modules contain onboard pull-up resistors, so the pins use
//     pinMode(pin, INPUT);
// For bare encoders without pull-ups use INPUT_PULLUP instead.
//
//=============================================================================

#endif
