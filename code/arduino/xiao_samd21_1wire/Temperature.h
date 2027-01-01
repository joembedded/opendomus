// DS18S20, DS18B20 and TMP1826/27 scratchpad decoding - MIT License
#pragma once
#include <stdint.h>
#include <opendomus_errors.h>

namespace Temperature {
enum Family : uint8_t { DS18S20 = 0x10, DS18B20 = 0x28, TMP1826 = 0x26, TMP1827 = 0x27 };

// Reflected Dallas CRC-8, including the transmitted CRC byte.
inline OdError checkBlock(const uint8_t *data, unsigned length) {
    uint8_t crc = 0, any = 0, all = 0xff;
    for (unsigned i = 0; i < length; ++i) {
        any |= data[i];
        all &= data[i];
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0x8c : 0);
    }
    if (all == 0xff) return OD_NO_RESPONSE;
    if (!any) return OD_INVALID_DATA; // All zeros also have a zero CRC.
    return crc ? OD_SENSOR_CHECKSUM : OD_OK;
}

inline OdError identify(const uint8_t rom[8], bool tmp) {
    OdError error = checkBlock(rom, 8);
    if (error != OD_OK) return error;
    bool matches = tmp ? (rom[0] == TMP1826 || rom[0] == TMP1827)
                       : (rom[0] == DS18S20 || rom[0] == DS18B20);
    return matches ? OD_OK : OD_SENSOR_TYPE;
}

inline OdError decode(uint8_t family, const uint8_t data[9], long &milli) {
    OdError error = checkBlock(data, 9);
    if (error != OD_OK) return error;
    long raw = int16_t(data[0] | (uint16_t(data[1]) << 8));
    long scale = 16;
    long maximum = 125;
    switch (family) {
        case DS18S20:
            // Drop the half-degree bit before applying COUNT_REMAIN.
            if (data[7] != 16 || data[6] > data[7]) return OD_INVALID_DATA;
            raw = (raw & ~1L) * 8 + 12 - data[6];
            break;
        case DS18B20: {
            unsigned resolution = (data[4] >> 5) & 3;
            raw &= ~((1L << (3 - resolution)) - 1); // Undefined low bits.
            break;
        }
        case TMP1826:
        case TMP1827:
            if (data[4] & 7) return OD_SENSOR_CONFIG; // One-shot only.
            if (!(data[2] & 0x08)) return OD_TIMEOUT;
            if (data[4] & 0x80) scale = 128; // TEMP_FMT
            maximum = 150;
            break;
        default: return OD_SENSOR_TYPE;
    }
    if (raw < -55 * scale) return OD_VALUE_LOW;
    if (raw > maximum * scale) return OD_VALUE_HIGH;
    milli = (raw * 1000 + (raw < 0 ? -scale : scale) / 2) / scale;
    return OD_OK;
}
} // namespace Temperature
