// Application-specific X example for the OpenDomus test node - MIT License
#pragma once
#include "Settings.h"
#include "UserLog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

inline void beginActuators() {
    // Configure outputs and their initial state here.
}

inline void setServo(unsigned percent) {
    // Simulation only. No GPIO or PWM is enabled.
    logEvent("Servo 3 (simulated) set to %u%%", percent);
}

// Return 0 for an X reply, XSilent for no reply, or an OD error number.
// bytes is zero without a tag. Any supplied tag has already been verified.
constexpr unsigned XSilent = ~0u;
inline unsigned handleX(size_t bytes, const char *payload, bool broadcast,
                        char *out, size_t capacity) {
    // All three examples are RAM-only. Check each policy before any action.
    static unsigned led = 0, servo1 = 0, servo3 = 0;
    const char *value = nullptr;
    const char *prefix;
    unsigned *state;
    unsigned maximum = 100;
    if (!strncmp(payload, "LED", 3)) {
        prefix = "LED=";
        state = &led;
        maximum = 1;
        payload += 3;
    } else if (!strncmp(payload, "Servo1", 6)) {
        if (bytes < size_t(atoi(settings.read(1)))) return 11;
        prefix = "Servo1=";
        state = &servo1;
        payload += 6;
    } else {
        // Preserve the original protected channel 3 and its short syntax.
        if (broadcast) return 1;
        if (*payload == ',' || *payload == ' ') ++payload;
        if (*payload < '0' || *payload > '9') return 1;
        if (*payload != '3' || (payload[1] && payload[1] != ',')) return 2;
        if (!bytes || bytes < size_t(atoi(settings.read(2)))) return 11;
        prefix = ",3,";
        state = &servo3;
        ++payload;
    }
    if (*payload) {
        if (*payload != (state == &servo3 ? ',' : '=')) return 12;
        value = payload + 1;
    }
    int next = value ? decimal(value, maximum) : int(*state);
    if (next < 0) return 12;
    int length = snprintf(out, capacity, "%s%d", prefix, next);
    if (length < 0 || size_t(length) >= capacity) return 12;
    if (value) {
        *state = unsigned(next);
        if (state == &servo3) setServo(*state);
        else logEvent("%s%d (simulated, B2S %u)", prefix, next, unsigned(bytes));
    }
    return broadcast ? XSilent : 0;
}
