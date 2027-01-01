// OpenDomus 8-channel 1-Wire node - MIT License
#include "Settings.h"
#include <FlashStorage.h>
#include <string.h>

Settings settings;
static constexpr uint32_t formatId = 0x4f440001;

bool Settings::valid(size_t index, const char *value) {
    if (index >= Count || !value || strlen(value) > MaxLength) return false;
    if (index < 3) return decimal(value, index ? 16 : 255) >= 0;
    if (index == 3) return decimal(value, 255) > 0;
    if (index == 4) return decimal(value, 255) >= 0;
    for (; *value; ++value) {
        if (*value < ' ' || *value > '~' || strchr("$>@", *value)) return false;
    }
    return true;
}

uint32_t Settings::checksum(const Image &image) {
    // CRC-32 covers the format, generation and all fixed-width strings.
    uint32_t crc = 0xffffffffu;
    const auto *data = reinterpret_cast<const uint8_t *>(&image);
    for (size_t i = 0; i < offsetof(Image, checksum); ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

// Both regions are linker-reserved, independently erase-aligned flash rows.
static FlashClass &bank(unsigned index, size_t bytes) {
    alignas(256) static const uint8_t storage[2][768] = {};
    static FlashClass first(storage[0], bytes);
    static FlashClass second(storage[1], bytes);
    return index ? second : first;
}

void Settings::begin() {
    static_assert(sizeof(Image) <= 768, "Increase the flash bank size");
    current = {};
    active = 0;
    for (unsigned i = 0; i < 2; ++i) {
        Image candidate;
        bank(i, sizeof candidate).read(&candidate);
        if (candidate.magic != formatId || candidate.checksum != checksum(candidate))
            continue;
        if (current.magic == formatId &&
            int32_t(candidate.generation - current.generation) <= 0) continue;
        current = candidate;
        active = i;
    }
    static const char *const defaults[] = {"0", "3", "12", "255", "0"};
    for (size_t i = 0; i < Count; ++i) {
        char *value = current.values[i];
        if (!memchr(value, '\0', MaxLength + 1) || !valid(i, value))
            strcpy(value, i < 5 ? defaults[i] : "");
    }
}

Settings::Result Settings::write(size_t index, const char *value) {
    if (!valid(index, value)) return Invalid;
    if (!strcmp(current.values[index], value)) return Ok;
    Image next = current;
    next.magic = formatId;
    ++next.generation;
    memset(next.values[index], 0, MaxLength + 1);
    strcpy(next.values[index], value);
    next.checksum = checksum(next);

    FlashClass &dest = bank(1 - active, sizeof next);
    dest.erase();
    dest.write(&next);
    Image verify;
    dest.read(&verify);
    if (memcmp(&verify, &next, sizeof next)) return StorageError;
    current = next;
    active = 1 - active;
    return Ok;
}
