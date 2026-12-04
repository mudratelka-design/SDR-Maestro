//=============================================================================
// File: SDR_Maestro.ino
// Commit: 12
// Version: 0.4.0
//=============================================================================
//
// Target: ESP32-S3 N16R8, Arduino IDE 2.x, ESP32 Core 3.3.x
//
// Uses ONLY libraries bundled with the ESP32 Arduino core (BLE, USB/HID,
// WiFi, WebServer, Preferences) - nothing to install from Library Manager.
// In particular, no "ESP32 BLE Keyboard": that library hasn't been updated
// since 2021 and does not compile against core 3.x, which is the single
// most commonly reported build failure for projects like this. See
// BleHidKeyboard.h for what replaced it.
//
// BOARD SETTINGS (Tools menu) - see README.md for the full explanation:
//   Board            ESP32S3 Dev Module
//   Flash Size       16MB (128Mb)              <- must not be left at 4MB
//   Flash Mode       QIO 80MHz                 <- flash is QUAD on N16R8
//   PSRAM            OPI PSRAM                 <- PSRAM is OCTAL on N16R8
//   Partition Scheme Maximum APP (8MB No OTA)
//   CPU Frequency    240MHz (WiFi/BT)
//   USB Mode         USB-OTG (TinyUSB)         <- REQUIRED for USB HID
//   Upload Mode      UART0 / Hardware CDC
//   USB CDC On Boot  Enabled (native port) / Disabled (UART bridge port)
//
// With USB Mode left at "Hardware CDC and JTAG" everything still compiles
// and runs - the USB HID half simply compiles out and all key presses go
// over BLE.
//
// Wiring: 5 rotary encoders on GPIO4-GPIO18, piezo buzzer on GPIO21,
// built-in RGB LED on GPIO48. All defined in Config.h.
//
// Key bindings: DefaultProfiles.cpp holds the compiled-in layout for each
// of the 7 profiles; edit any of them at runtime from the web config page
// (join WiFi "SDR Maestro", password "aaaaaaaa", open http://192.168.4.1/)
// for the first 5 minutes after boot.
//=============================================================================

#include <Arduino.h>

#include "App.h"

App app;

void setup()
{
    app.begin();
}

void loop()
{
    app.update();
}
