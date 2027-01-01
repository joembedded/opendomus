// OpenDomus test node - MIT License
#pragma once
#include "UserSensors.h"

class Measurements {
public:
    bool busy() const { return mode != 0; }
    // Keep the last complete sample. An unfinished conversion is discarded.
    void cancel() { mode = 0; }
    bool silent() const { return mode == 'S'; }
    const char *read() const { return hasResult ? values : nullptr; }
    unsigned duration() const { return plan.waitMs; }
    unsigned count() const { return plan.count; }
    bool announce() const { return mode == 'R' || (mode == 'M' && duration() >= 300); }

    bool start(char command, unsigned index, unsigned repeat, size_t tagBytes) {
        plan = UserSensors::plan(index);
        if (!plan.count || plan.count > Sample::MaxValues) return false;
        mode = command;
        slot = index;
        remaining = repeat;
        bytes = tagBytes;
        beginConversion();
        return true;
    }

    // Every completed sample replaces the shared result, including silent samples.
    bool poll(int &countdown, size_t &tagBytes) {
        if (!busy() || millis() - started < duration()) return false;
        Sample result(values);
        UserSensors::finish(slot, result);
        result.complete(count());
        hasResult = true;
        tagBytes = bytes;
        countdown = mode == 'R' ? int(remaining) : -1;
        if (mode == 'R' && remaining) {
            --remaining;
            return true;
        }
        bool send = mode != 'S';
        mode = 0;
        return send;
    }

    // The next conversion in a series starts at the end of the last data CR.
    void sent() {
        if (mode == 'R') beginConversion();
    }

private:
    char values[224] = {};
    UserSensors::Plan plan{};
    bool hasResult = false;
    char mode = 0;
    unsigned slot = 0, remaining = 0;
    uint32_t started = 0;
    size_t bytes = 0;

    void beginConversion() {
        started = millis();
        UserSensors::start(slot);
    }
};
