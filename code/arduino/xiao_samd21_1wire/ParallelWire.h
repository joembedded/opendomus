// Standard-speed 1-Wire on eight independent XIAO SAMD21 pins - MIT License
#pragma once
#include <Arduino.h>

class ParallelWire {
public:
    static constexpr unsigned Count = 8;
    uint32_t line[Count];

    void begin() {
        // OW1..OW8 are all on PORTA. The output latch stays LOW. Changing
        // direction drives LOW or releases all selected wires in one cycle.
        const uint8_t pins[] = {D1, D2, D3, D4, D10, D9, D8, D5};
        for (unsigned i = 0; i < Count; ++i) {
            pinMode(pins[i], INPUT);
            line[i] = digitalPinToBitMask(pins[i]);
            PORT->Group[PORTA].OUTCLR.reg = line[i];
        }
        delay(3); // Allow bus-powered TMP devices to initialize.
    }

    // Sample released lines separately from the expected LOW presence pulse.
    uint32_t reset(uint32_t mask, uint32_t &stuckLow) {
        auto &port = PORT->Group[PORTA];
        stuckLow = mask & ~port.IN.reg;
        mask &= ~stuckLow;
        noInterrupts();
        port.DIRSET.reg = mask;
        delayMicroseconds(500); // TMP182x requires 480..560 us.
        port.DIRCLR.reg = mask;
        delayMicroseconds(70);
        uint32_t present = mask & ~port.IN.reg;
        interrupts();
        delayMicroseconds(415);
        stuckLow |= mask & ~port.IN.reg;
        return present & ~stuckLow;
    }

    uint32_t releasedHigh() const { return PORT->Group[PORTA].IN.reg; }

    void write(uint32_t mask, uint8_t value) {
        auto &port = PORT->Group[PORTA];
        for (unsigned bit = 1; bit <= 128; bit <<= 1) {
            bool one = value & bit;
            noInterrupts();
            port.DIRSET.reg = mask;
            delayMicroseconds(one ? 6 : 65);
            port.DIRCLR.reg = mask;
            interrupts();
            delayMicroseconds(one ? 74 : 15);
        }
    }

    void read(uint32_t mask, uint8_t data[Count][9], unsigned offset) {
        auto &port = PORT->Group[PORTA];
        for (unsigned i = 0; i < Count; ++i) data[i][offset] = 0;
        for (unsigned bit = 1; bit <= 128; bit <<= 1) {
            noInterrupts();
            port.DIRSET.reg = mask;
            delayMicroseconds(3);
            port.DIRCLR.reg = mask;
            delayMicroseconds(10);
            uint32_t high = port.IN.reg & mask;
            interrupts();
            for (unsigned i = 0; i < Count; ++i)
                if (high & line[i]) data[i][offset] |= bit;
            delayMicroseconds(62);
        }
    }
};
