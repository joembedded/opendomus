// Application-specific X example for the OpenDomus test node - MIT License
#pragma once
#include "Settings.h"
#include "UserLog.h"
#include <stdio.h>
#include <string.h>

inline void beginActuators() {
    // Configure outputs and their initial state here.
}

inline void setServo(unsigned percent) {
    // Simulation only. No GPIO or PWM is enabled.
    logEvent("Servo 3 (simulated) set to %u%%", percent);
}

// Replace this function to define your own X protocol. The bus layer checks
// U2 before calling it. Return zero for success or a positive OD error code.
inline unsigned handleX(const char *payload, bool broadcast, char *out, size_t capacity) {
    // RAM-only servo example. No GPIO or PWM is enabled.
    static unsigned percent = 0;
    if (broadcast) return 1;
    if (*payload == ',' || *payload == ' ') ++payload;
    if (*payload < '0' || *payload > '9') return 1;
    if (*payload != '3' || (payload[1] && payload[1] != ',')) return 2;

    unsigned next = percent;
    if (payload[1] == ',') {
        int value = decimal(payload + 2, 100);
        if (value < 0) return 12;
        next = unsigned(value);
    }
    int length = snprintf(out, capacity, ",3,%u", next);
    if (length < 0 || size_t(length) >= capacity) return 12;
    if (payload[1] == ',') {
        setServo(next);
        percent = next;
    }
    return 0;
}
