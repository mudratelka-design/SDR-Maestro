//=============================================================================
// File: BatteryMonitor.h
// Commit: 13
// Version: 0.5.0
//=============================================================================
//
// Measures the 18650 cell through a 2 x 100k divider on GPIO1 (see
// Config.h for wiring), turns the voltage into a percentage, reports it
// over Bluetooth (BLE Battery Service - the PC / phone shows it next to the
// device) and over USB, and raises alerts at two levels (default 50 % and
// 15 %): an immediate Bluetooth battery notification plus a buzzer pattern.
//
// Alerts use hysteresis (5 %), so a level that hovers around 50 % does not
// beep again and again; they re-arm once the cell is charged back up.
//=============================================================================

#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include <Arduino.h>

class BatteryMonitor
{
public:
    void begin();
    void update();

    bool isPresent() const { return present; }   // a cell is connected
    uint16_t millivolts() const { return static_cast<uint16_t>(filteredMv + 0.5f); }
    uint8_t percent() const { return currentPercent; }
    uint16_t rawPinMillivolts() const { return lastPinMv; }

    static uint8_t percentFromMillivolts(uint16_t mv);

private:
    bool     started = false;
    bool     present = false;
    float    filteredMv = 0.0f;
    uint16_t lastPinMv = 0;
    uint8_t  currentPercent = 100;
    uint8_t  reportedPercent = 255;   // last value sent to the host
    uint32_t lastSampleAt = 0;
    uint32_t lastReportAt = 0;
    uint8_t  alertState = 0;          // 0 none, 1 first warning, 2 second
    uint8_t  samplesTaken = 0;

    void checkAlerts();
    void report(bool force);
};

extern BatteryMonitor BatteryMonitorInstance;

#endif
