// OpenDomus 8-channel 1-Wire node - MIT License
#pragma once
#include "ParallelWire.h"
#include "Temperature.h"
#include "Settings.h"
#include <stdio.h>
#include <stdlib.h>

class Measurements {
public:
    void begin() { wire.begin(); }
    bool busy() const { return mode != 0; }
    void cancel() { mode = 0; }
    const char *read() const { return values[0] ? values : nullptr; }
    unsigned count() const { return fields; }
    // Include the announcement, ROM checks, conversion and scratchpad read.
    unsigned duration() const { return waitMs + 100; }
    bool announce() const { return mode == 'R' || (mode == 'M' && duration() >= 300); }

    bool start(char command, unsigned index, unsigned repeat, size_t tagBytes) {
        if (index != 0) return false;
        mode = command;
        remaining = repeat;
        bytes = tagBytes;
        enabled = atoi(settings.read(3));
        // Keep gaps before the highest enabled channel, omit the trailing ones.
        fields = 0;
        for (unsigned mask = enabled; mask; mask >>= 1) ++fields;
        tmp = atoi(settings.read(4));
        waitMs = (enabled & ~tmp) ? 800 : 60; // Includes eight-sample TMP averaging.
        phase = Probe;
        return true;
    }

    // Return to the ODB receiver after at most one reset or one parallel byte.
    bool poll(bool maySend, int &countdown, size_t &tagBytes) {
        if (!busy()) return false;
        switch (phase) {
            case Probe:
                active = 0;
                for (unsigned i = 0; i < fields; ++i) {
                    errors[i] = OD_OK;
                    if (enabled & (1u << i)) active |= wire.line[i];
                }
                resetLines();
                phase = ReadRom;
                break;
            case ReadRom:
                wire.write(active, 0x33);
                offset = 0;
                phase = Identify;
                break;
            case Identify:
                wire.read(active, data, offset++);
                if (offset == 8) {
                    uint32_t high = wire.releasedHigh();
                    for (unsigned i = 0; i < fields; ++i) {
                        if (!(active & wire.line[i])) continue;
                        errors[i] = (high & wire.line[i])
                            ? Temperature::identify(data[i], tmp & (1u << i)) : OD_LINE_LOW;
                        if (errors[i] != OD_OK) active &= ~wire.line[i];
                        family[i] = data[i][0];
                    }
                    phase = ResetConvert;
                }
                break;
            case ResetConvert:
                resetLines();
                phase = SelectConvert;
                break;
            case SelectConvert:
                wire.write(active, 0xcc); // Skip ROM, one device per wire.
                phase = Convert;
                break;
            case Convert:
                wire.write(active, 0x44);
                started = millis();
                phase = Wait;
                break;
            case Wait:
                // Leave SDQ released for the entire conversion, even on mixed boards.
                if (millis() - started < waitMs) break;
                resetLines();
                phase = SelectRead;
                break;
            case SelectRead:
                wire.write(active, 0xcc);
                phase = ReadScratchpad;
                break;
            case ReadScratchpad:
                wire.write(active, 0xbe);
                offset = 0;
                phase = Collect;
                break;
            case Collect:
                wire.read(active, data, offset++);
                if (offset == 9) {
                    publish();
                    if (mode == 'S') cancel();
                    phase = Ready;
                }
                break;
            case Ready:
                if (!maySend) break;
                tagBytes = bytes;
                countdown = mode == 'R' ? int(remaining) : -1;
                if (!remaining) cancel();
                return true;
        }
        return false;
    }

    void sent() {
        if (mode == 'R') {
            --remaining;
            phase = Probe;
        }
    }

private:
    static constexpr unsigned Count = ParallelWire::Count;
    enum Phase { Probe, ReadRom, Identify, ResetConvert, SelectConvert, Convert,
                 Wait, SelectRead, ReadScratchpad, Collect, Ready } phase;
    ParallelWire wire;
    uint32_t active, started;
    uint8_t enabled, tmp, family[Count], data[Count][9];
    unsigned offset, remaining, waitMs, fields;
    OdError errors[Count];
    char mode = 0;
    size_t bytes;
    char values[Count * 8] = {}; // At most "-55.000" or "150.000" plus comma or NUL.

    // Keep the first failure on each wire until this sample is published.
    void resetLines() {
        uint32_t stuckLow;
        uint32_t present = wire.reset(active, stuckLow);
        uint32_t lost = active & ~present;
        for (unsigned i = 0; i < fields; ++i) {
            if (lost & wire.line[i])
                errors[i] = (stuckLow & wire.line[i]) ? OD_LINE_LOW : OD_NO_RESPONSE;
        }
        active = present;
    }

    // Replace the previous complete sample only after the final byte arrived.
    void publish() {
        char *p = values;
        uint32_t high = wire.releasedHigh();
        for (unsigned i = 0; i < fields; ++i) {
            if (i) *p++ = ',';
            if (!(enabled & (1u << i))) continue;
            long milli = 0;
            if (errors[i] == OD_OK)
                errors[i] = (high & wire.line[i])
                    ? Temperature::decode(family[i], data[i], milli) : OD_LINE_LOW;
            if (errors[i] == OD_OK) {
                long magnitude = labs(milli);
                p += sprintf(p, "%s%ld.%03ld", milli < 0 ? "-" : "",
                             magnitude / 1000, magnitude % 1000);
            } else {
                p += sprintf(p, "Err%u", unsigned(errors[i]));
            }
        }
    }
};
