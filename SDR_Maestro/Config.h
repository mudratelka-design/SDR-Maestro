//=============================================================================
// File: Config.h
// Commit: 12
// Version: 0.4.0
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

// How many quadrature transitions make up one physical detent click.
// Most cheap mechanical rotary encoders (e.g. EC11 / KY-040 modules) output
// 4 transitions per detent. If turning one "click" fires two or more events,
// try 2 instead. If it fires nothing, try 1.
constexpr int8_t ENCODER_STEPS_PER_DETENT = 4;

//=============================================================================
// Buttons
//=============================================================================

constexpr uint16_t BUTTON_DEBOUNCE_MS   = 30;
constexpr uint16_t BUTTON_LONG_PRESS_MS = 800;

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
// USB pins (19, 20), or the octal SPI flash/PSRAM pins (26-32, 33-37 on
// N16R8 boards that use octal PSRAM). Re-check this table if you move to a
// different ESP32-S3 board/module.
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
// GPIO21 is chosen because it is one of the few pins on an ESP32-S3 N16R8
// free of every constraint that matters here: not a strapping pin
// (0/3/45/46), not part of the native USB pair (19/20), not used by the
// octal flash/PSRAM (26-37), and outside the GPIO4-GPIO18 block already
// taken by the five encoders. It is a normal push-pull output.
//
// WIRING (passive piezo / piezo transducer - NOT a self-oscillating
// "active" buzzer, which ignores the frequency and just squawks):
//
//     GPIO21 ---[ 150R ]--- piezo (+)
//                           piezo (-) --- GND
//
// 4 kHz is used because human hearing peaks in sensitivity around 3-4 kHz
// and almost every small piezo disc has its mechanical resonance in that
// same band - so this is close to the loudest possible tone for a given
// drive voltage. If your piezo is marked with a resonant frequency
// (commonly 2.048, 2.7, 3.1 or 4.0 kHz), put that value here instead: at
// resonance it will be dramatically louder than anywhere else.
//
constexpr uint8_t  BUZZER_PIN          = 21;
constexpr uint16_t BUZZER_FREQUENCY_HZ = 4000;

// Set to false if no buzzer is connected (silences everything).
constexpr bool BUZZER_ENABLED = true;

constexpr uint16_t BEEP_SHORT_MS = 90;   // "short beep"
constexpr uint16_t BEEP_LONG_MS  = 500;  // "long beep"
constexpr uint16_t BEEP_GAP_MS   = 130;  // silence between beeps in a burst

//=============================================================================
// Built-in RGB status LED
//=============================================================================
//
// Almost every ESP32-S3 DevKitC-1 / N16R8 clone carries a single WS2812
// ("NeoPixel") addressable RGB LED on GPIO48. A minority of boards use
// GPIO38 instead - if the LED stays dark, change this to 38.
//
// ESP32 Arduino core 3.x provides rgbLedWrite() for exactly this LED, so
// no external NeoPixel library is needed.
//
constexpr uint8_t RGB_LED_PIN = 48;

// Set to false if the board has no addressable RGB LED.
constexpr bool RGB_LED_ENABLED = true;

// 0-255. Keep it low - these LEDs are painfully bright at full scale.
constexpr uint8_t RGB_LED_BRIGHTNESS = 40;

// Blink half-period for every blinking status.
constexpr uint16_t STATUS_BLINK_MS = 400;

//=============================================================================
// Profiles
//=============================================================================

// One profile per supported SDR application. Profile 0 is OpenWebRX (the
// original compiled-in layout); 1-6 are starting layouts for the desktop
// SDR programs, all freely editable from the web config page.
//
// Index: 0 OpenWebRX | 1 SDRuno | 2 SDRangel | 3 SDR++
//        4 SDR Console | 5 HDSDR | 6 CubicSDR
constexpr uint8_t PROFILE_COUNT = 7;

// How long after boot the device watches the encoders for a profile pick:
//   short-press encoder N -> profile N       (encoders 1-5 -> profiles 0-4)
//   long-press  encoder N -> profile N + 5   (encoders 1-2 -> profiles 5-6)
// No press within this window -> profile 0 (OpenWebRX).
constexpr uint32_t BOOT_PROFILE_SELECT_WINDOW_MS = 5000;

//=============================================================================
// WiFi Config Portal
//=============================================================================

// A small access point + web page ("http://192.168.4.1/" once connected)
// for defining what each encoder's 4 events send, per profile, and for
// switching the active profile - all without re-flashing the sketch.
//
// The AP name intentionally matches the BLE device name.
constexpr char AP_SSID[]     = "SDR Maestro";
constexpr char AP_PASSWORD[] = "aaaaaaaa"; // 8 chars = WPA2 minimum length

// The AP shuts itself off this long after boot, PROVIDED nobody is
// connected at that point - if a browser is still connected when the timer
// elapses, the AP stays up until that client disconnects, then shuts down.
constexpr uint32_t AP_TIMEOUT_MS = 5UL * 60UL * 1000UL; // 5 minutes

//=============================================================================
// HID transport
//=============================================================================

// When true, key presses are routed over USB HID whenever a USB host is
// attached, and fall back to BLE HID the moment the cable is unplugged.
// When false, BLE is always used.
//
// NOTE: USB HID requires Tools > USB Mode = "USB-OTG (TinyUSB)" in the
// Arduino IDE. With "Hardware CDC and JTAG" the sketch still compiles and
// runs perfectly - the USB HID half simply compiles out and everything
// goes over BLE. See UsbHidTransport.h.
constexpr bool USB_HID_AUTO_SWITCH = true;

//=============================================================================
// Hardware Notes
//=============================================================================
//
// Rotary encoder modules contain onboard pull-up resistors.
//
// GPIO configuration:
//
//     pinMode(pin, INPUT);
//
// If another encoder without onboard pull-ups is used:
//
//     pinMode(pin, INPUT_PULLUP);
//
//=============================================================================

#endif
