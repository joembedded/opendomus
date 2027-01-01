// OpenDomus 8-channel 1-Wire node - MIT License
#pragma once
#include <stddef.h>
#include <stdint.h>

// Accept only canonical unsigned decimal strings within the given range.
inline int decimal(const char *text, int maximum) {
    if (!text || !*text || (*text == '0' && text[1])) return -1;
    int value = 0;
    for (; *text; ++text) {
        if (*text < '0' || *text > '9') return -1;
        value = value * 10 + (*text - '0');
        if (value > maximum) return -1;
    }
    return value;
}

class Settings {
public:
    static constexpr size_t Count = 20;
    static constexpr size_t MaxLength = 32;
    enum Result { Ok, Invalid, StorageError };

    void begin();
    const char *read(size_t index) const {
        return index < Count ? current.values[index] : nullptr;
    }
    Result write(size_t index, const char *value);

private:
    struct Image {
        uint32_t magic;
        uint32_t generation;
        char values[Count][MaxLength + 1];
        uint32_t checksum;
    };
    Image current{};
    unsigned active = 0;
    static bool valid(size_t index, const char *value);
    static uint32_t checksum(const Image &image);
};

extern Settings settings;
