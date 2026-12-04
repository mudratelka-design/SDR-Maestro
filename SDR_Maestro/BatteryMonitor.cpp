//=============================================================================
// File: BatteryMonitor.cpp
// Commit: 13
// Version: 0.5.0
//=============================================================================

#include "BatteryMonitor.h"

#include <stdio.h>

#include "Config.h"
#include "Settings.h"
#include "HIDManager.h"
#include "Buzzer.h"
#include "Logger.h"

BatteryMonitor BatteryMonitorInstance;

namespace
{
    // Typical 18650 Li-ion discharge curve at light load (voltage -> %).
    struct CurvePoint
    {
        uint16_t mv;
        uint8_t  percent;
    };

    const CurvePoint CURVE[] =
    {
        { 4200, 100 },
        { 4100,  90 },
        { 4000,  80 },
        { 3920,  70 },
        { 3850,  60 },
        { 3790,  50 },
        { 3750,  40 },
        { 3710,  30 },
        { 3670,  20 },
        { 3610,  10 },
        { 3500,   5 },
        { 3300,   0 },
    };
    constexpr size_t CURVE_COUNT = sizeof(CURVE) / sizeof(CURVE[0]);

    constexpr uint8_t  HYSTERESIS_PERCENT = 5;
    constexpr uint32_t REPORT_INTERVAL_MS = 60UL * 1000UL;  // periodic refresh
    constexpr float    FILTER_ALPHA = 0.2f;                 // smoothing
    constexpr uint8_t  SETTLE_SAMPLES = 4;                  // before first alert
}

uint8_t BatteryMonitor::percentFromMillivolts(uint16_t mv)
{
    if (mv >= CURVE[0].mv)
    {
        return 100;
    }
    if (mv <= CURVE[CURVE_COUNT - 1].mv)
    {
        return 0;
    }

    for (size_t i = 1; i < CURVE_COUNT; i++)
    {
        if (mv >= CURVE[i].mv)
        {
            const CurvePoint& hi = CURVE[i - 1];
            const CurvePoint& lo = CURVE[i];
            const uint32_t span = hi.mv - lo.mv;
            const uint32_t pos = mv - lo.mv;
            return static_cast<uint8_t>(lo.percent + ((hi.percent - lo.percent) * pos + span / 2) / span);
        }
    }

    return 0;
}

void BatteryMonitor::begin()
{
    pinMode(BATTERY_ADC_PIN, INPUT);
    analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_11db);   // ~0-3.1 V range

    started = true;
    present = false;
    filteredMv = 0.0f;
    samplesTaken = 0;
    alertState = 0;
    reportedPercent = 255;
    lastSampleAt = millis() - BATTERY_SAMPLE_INTERVAL_MS;
}

void BatteryMonitor::update()
{
    if (!started || !SettingsInstance.get().batteryEnabled)
    {
        return;
    }

    const uint32_t now = millis();

    if ((now - lastSampleAt) < BATTERY_SAMPLE_INTERVAL_MS)
    {
        return;
    }
    lastSampleAt = now;

    uint32_t sum = 0;
    for (uint8_t i = 0; i < BATTERY_SAMPLES_PER_READ; i++)
    {
        sum += analogReadMilliVolts(BATTERY_ADC_PIN);
    }
    lastPinMv = static_cast<uint16_t>(sum / BATTERY_SAMPLES_PER_READ);

    const float batteryMv = lastPinMv * (SettingsInstance.get().batteryDividerX1000 / 1000.0f);

    if (samplesTaken == 0)
    {
        filteredMv = batteryMv;   // start from the first reading, not from 0
    }
    else
    {
        filteredMv += FILTER_ALPHA * (batteryMv - filteredMv);
    }

    if (samplesTaken < 255)
    {
        samplesTaken++;
    }

    const bool wasPresent = present;
    present = filteredMv >= BATTERY_PRESENT_MIN_MV;

    if (present != wasPresent)
    {
        LoggerInstance.info(present ? "Battery detected." : "No battery detected on the ADC pin.");
    }

    if (!present)
    {
        return; // nothing to report - e.g. running from USB without a cell
    }

    currentPercent = percentFromMillivolts(millivolts());

    if (samplesTaken < SETTLE_SAMPLES)
    {
        return;
    }

    checkAlerts();
    report(false);
}

void BatteryMonitor::checkAlerts()
{
    const DeviceSettings& s = SettingsInstance.get();
    const uint8_t high = s.batteryAlertHigh;
    const uint8_t low = s.batteryAlertLow;

    // Re-arm with hysteresis once charged back up.
    if (alertState >= 2 && currentPercent >= static_cast<uint16_t>(low) + HYSTERESIS_PERCENT)
    {
        alertState = 1;
    }
    if (alertState >= 1 && currentPercent >= static_cast<uint16_t>(high) + HYSTERESIS_PERCENT)
    {
        alertState = 0;
    }

    char msg[80];

    if (low > 0 && currentPercent <= low && alertState < 2)
    {
        alertState = 2;
        snprintf(msg, sizeof(msg), "Battery LOW: %u %% (%u mV).", currentPercent, millivolts());
        LoggerInstance.warning(msg);

        if (s.batteryAlertBeep)
        {
            BuzzerInstance.beepLong(3);
        }
        report(true);
    }
    else if (high > 0 && currentPercent <= high && alertState < 1)
    {
        alertState = 1;
        snprintf(msg, sizeof(msg), "Battery at %u %% (%u mV).", currentPercent, millivolts());
        LoggerInstance.warning(msg);

        if (s.batteryAlertBeep)
        {
            BuzzerInstance.beepShort(2);
            BuzzerInstance.beepLong(1);
        }
        report(true);
    }
}

void BatteryMonitor::report(bool force)
{
    const uint32_t now = millis();

    // Avoid chatter: send when the value moved by 2 % or more, on a forced
    // alert, or once a minute if it changed at all.
    const bool changed = (reportedPercent != currentPercent);
    const bool bigChange = (reportedPercent == 255) || (abs(static_cast<int>(reportedPercent) - currentPercent) >= 2);
    const bool due = changed && (now - lastReportAt) >= REPORT_INTERVAL_MS;

    if (!force && !bigChange && !due)
    {
        return;
    }

    reportedPercent = currentPercent;
    lastReportAt = now;
    HIDManagerInstance.setBatteryLevel(currentPercent);
}
