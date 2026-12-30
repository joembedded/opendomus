// Application-specific measurement programs for OpenDomus - MIT License
#pragma once
#include <Arduino.h>
#include "Sample.h"
#include "UserLog.h"

// Enable only the examples wired to this board. D6 and D7 belong to the bus.
#ifndef OD_INPUTS
#define OD_INPUTS 0   // M1: analog A0 and digital D1
#endif
#ifndef OD_COUNTER
#define OD_COUNTER 0  // M2: falling edges on D2, keeps the CPU awake
#endif
#ifndef OD_DALLAS
#define OD_DALLAS 0   // M3: one externally powered DS18B20 on D3
#endif
#if OD_DALLAS
#include <OneWire.h>
#include <DallasTemperature.h>
#endif

namespace UserSensors {
constexpr unsigned DemoValues = 8;
static_assert(DemoValues >= 1 && DemoValues <= Sample::MaxValues, "Use 1 to 10 fields");
struct Plan {
    unsigned count;
    unsigned waitMs;
};

#if OD_COUNTER
static volatile uint32_t pulses = 0;
inline void onPulse() { ++pulses; }
#endif
#if OD_DALLAS
static OneWire wire(D3);
static DallasTemperature sensors(&wire);
static DeviceAddress probe;
static bool found;
#endif

inline void begin() {
#if OD_INPUTS
    analogReadResolution(12);
    pinMode(D1, INPUT_PULLUP);
#endif
#if OD_COUNTER
    pinMode(D2, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(D2), onPulse, FALLING);
#endif
#if OD_DALLAS
    sensors.begin();
    sensors.setWaitForConversion(false);
    found = sensors.getAddress(probe, 0);
#endif
}

inline bool needsClock() { return OD_COUNTER != 0; }

// Return {field count, conversion time in milliseconds}. Zero fields disables a program.
inline Plan plan(unsigned program) {
#if OD_INPUTS
    if (program == 1) return {2, 10};
#endif
#if OD_COUNTER
    if (program == 2) return {1, 10};
#endif
#if OD_DALLAS
    if (program == 3) return {1, 800};
#endif
    return {DemoValues, program == 9 ? 100u : 900u};
}

// Called once per conversion, including each step of R. Never wait here.
inline void start(unsigned program) {
    (void)program;
#if OD_DALLAS
    if (program == 3 && found) sensors.requestTemperatures();
#endif
}

// Append exactly the fields announced in plan(). The bus code adds the frame.
inline void finish(unsigned program, Sample &out) {
    (void)program;
#if OD_INPUTS
    if (program == 1) {
        out.number(analogRead(A0));
        out.number(digitalRead(D1));
        return;
    }
#endif
#if OD_COUNTER
    if (program == 2) {
        // A single aligned 32-bit read is atomic on the SAMD21.
        out.counter(pulses);
        return;
    }
#endif
#if OD_DALLAS
    if (program == 3) {
        float c = found ? sensors.getTempC(probe) : DEVICE_DISCONNECTED_C;
        if (c >= -55 && c <= 125) out.milli(lroundf(c * 1000));
        else out.text("ErrSensor");
        return;
    }
#endif
    // Default demo: three decimal places, including negative values near zero.
    for (unsigned i = 0; i < DemoValues; ++i) out.milli(random(-20000L, 100000L));
}
} // namespace UserSensors
