// OpenDomus test node - MIT License
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Write fields directly into the shared result, leaving room even for
// ">255D65535," plus the longest tag, CR and a terminating NUL.
class Sample {
public:
    static constexpr unsigned MaxValues = 10;
    static constexpr size_t MaxLength = 224 - 11 - 23 - 2;

    explicit Sample(char (&buffer)[224]) : data(buffer) { data[0] = 0; }

    void text(const char *field) {
        if (!valid) return;
        if (!field || count >= MaxValues) { valid = false; return; }
        size_t length = strlen(field);
        if (length + used + (count != 0) > MaxLength) { valid = false; return; }
        for (const char *p = field; *p; ++p) {
            if (*p < ' ' || *p > '~' || strchr(",@$>", *p)) { valid = false; return; }
        }
        if (count++) data[used++] = ',';
        memcpy(data + used, field, length + 1);
        used += length;
    }

    void number(long value) {
        char field[16];
        snprintf(field, sizeof field, "%ld", value);
        text(field);
    }

    void counter(uint32_t value) {
        char field[16];
        snprintf(field, sizeof field, "%lu", (unsigned long)value);
        text(field);
    }

    void milli(long value) {
        char field[16];
        unsigned long magnitude = value < 0 ? 0UL - (unsigned long)value : (unsigned long)value;
        snprintf(field, sizeof field, "%s%lu.%03lu", value < 0 ? "-" : "",
                 magnitude / 1000, magnitude % 1000);
        text(field);
    }

    // Preserve the announced field count even if the application made a mistake.
    void complete(unsigned expected) {
        if (valid && count == expected) return;
        used = count = 0;
        valid = true;
        for (unsigned i = 0; i < expected; ++i) text("Err");
    }

private:
    char *data;
    size_t used = 0;
    unsigned count = 0;
    bool valid = true;
};
