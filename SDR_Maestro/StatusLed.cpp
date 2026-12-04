//=============================================================================
// File: StatusLed.cpp
// Commit: 12
// Version: 0.4.0
//=============================================================================

#include "StatusLed.h"

#include "Config.h"

StatusLed StatusLedInstance;

void StatusLed::begin()
{
    if (!RGB_LED_ENABLED)
    {
        return;
    }

    pinMode(RGB_LED_PIN, OUTPUT);

    lastR = 0xFF;
    lastG = 0xFF;
    lastB = 0xFF;

    blinkPhase = false;
    lastToggle = millis();

    show(0, 0, 0);
}

void StatusLed::show(uint8_t r, uint8_t g, uint8_t b)
{
    if (!RGB_LED_ENABLED)
    {
        return;
    }

    if (r == lastR && g == lastG && b == lastB)
    {
        return; // nothing changed - don't re-clock the LED every loop
    }

    lastR = r;
    lastG = g;
    lastB = b;

    rgbLedWrite(RGB_LED_PIN, r, g, b);
}

void StatusLed::update(bool usbConnected, bool bleConnected, bool apActive, bool apClientConnected)
{
    if (!RGB_LED_ENABLED)
    {
        return;
    }

    const uint32_t now = millis();

    if ((now - lastToggle) >= STATUS_BLINK_MS)
    {
        lastToggle = now;
        blinkPhase = !blinkPhase;
    }

    const uint8_t level = RGB_LED_BRIGHTNESS;
    const uint8_t blink = blinkPhase ? RGB_LED_BRIGHTNESS : 0;

    if (usbConnected)
    {
        show(blink, 0, 0);                 // status 5: red, blinking
    }
    else if (bleConnected)
    {
        show(0, 0, level);                 // status 4: blue, steady
    }
    else if (apActive && apClientConnected)
    {
        show(0, level, 0);                 // status 2: green, steady
    }
    else if (apActive)
    {
        show(0, blink, 0);                 // status 1: green, blinking
    }
    else
    {
        show(0, 0, blink);                 // status 3: blue, blinking
    }
}
