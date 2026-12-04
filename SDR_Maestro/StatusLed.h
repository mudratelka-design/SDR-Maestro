//=============================================================================
// File: StatusLed.h
// Commit: 12
// Version: 0.4.0
//=============================================================================
//
// Drives the board's built-in WS2812 RGB LED (GPIO48 on most ESP32-S3
// N16R8 boards - see Config.h) as a single status indicator.
//
// Exactly one status is shown at a time, highest priority first:
//
//   1. RED, blinking    - a USB host is attached; key presses are going
//                         out over USB HID (the auto-switch is active)
//   2. BLUE, steady     - a BLE host is connected
//   3. GREEN, steady    - a client is connected to the WiFi config AP
//   4. GREEN, blinking  - the config AP is up and waiting for a client
//   5. BLUE, blinking   - AP is off, BLE is advertising and waiting
//   -  off              - nothing to report
//
// USB outranks BLE because when the cable is in, USB is the transport
// actually carrying your key presses. BLE-connected (2) outranks both AP
// states, as specified. Blue-blinking (5) only ever appears once the AP
// has shut down, which falls out of the ordering automatically.
//
// Uses rgbLedWrite() from ESP32 Arduino core 3.x - no NeoPixel library.
//=============================================================================

#ifndef STATUS_LED_H
#define STATUS_LED_H

#include <Arduino.h>

class StatusLed
{
public:
    void begin();

    // Called every loop with the current state of everything it reports.
    void update(bool usbConnected, bool bleConnected, bool apActive, bool apClientConnected);

private:
    bool     blinkPhase = false;
    uint32_t lastToggle = 0;

    uint8_t  lastR = 0xFF; // deliberately invalid so the first write happens
    uint8_t  lastG = 0xFF;
    uint8_t  lastB = 0xFF;

    void show(uint8_t r, uint8_t g, uint8_t b);
};

extern StatusLed StatusLedInstance;

#endif
