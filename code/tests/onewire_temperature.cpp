// Host tests with fixed ROM and scratchpad vectors - MIT License
#include "../arduino/xiao_samd21_1wire/Temperature.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace Temperature;
    const uint8_t rom[][8] = {
        {0x10,1,2,3,4,5,6,0x7b}, {0x28,1,2,3,4,5,6,0x9e},
        {0x26,1,2,3,4,5,6,0xe1}, {0x27,1,2,3,4,5,6,0xdc},
        {0x01,1,2,3,4,5,6,0xbd}, {0x28,1,2,3,4,5,6,0x9f}
    };
    for (unsigned i = 0; i < 6; ++i) {
        OdError failure = i == 5 ? OD_SENSOR_CHECKSUM : OD_SENSOR_TYPE;
        assert(identify(rom[i], false) == (i < 2 ? OD_OK : failure));
        assert(identify(rom[i], true) == (i == 2 || i == 3 ? OD_OK : failure));
    }

    struct Vector { Family family; uint8_t pad[9]; long milli; };
    const Vector valid[] = {
        {DS18S20, {0x23,0,0x4b,0x46,0xff,0xff,2,16,0xa0}, 17625},
        {DS18S20, {0xff,0xff,0x4b,0x46,0xff,0xff,6,16,0x2d}, -625},
        {DS18B20, {0x91,1,0x4b,0x46,0x7f,0xff,12,16,0x70}, 25063},
        {DS18B20, {0x5f,0xff,0x4b,0x46,0x1f,0xff,12,16,0xb9}, -10500},
        {TMP1826, {0x91,1,0x3c,0xff,0x70,0x80,0,0xff,0x1e}, 25063},
        {TMP1827, {0,0,0x3c,0xff,0x70,0x80,0,0xff,0xa6}, 0},
        {TMP1827, {0xff,0xff,0x3c,0xff,0xf0,0x80,0,0xff,0xa4}, -8},
        {TMP1826, {0,0x4b,0x38,0xff,0xf8,0x80,0,0xff,0xce}, 150000}
    };
    long milli = 0;
    for (auto v : valid) {
        assert(decode(v.family, v.pad, milli) == OD_OK && milli == v.milli);
        v.pad[8] ^= 1;
        assert(decode(v.family, v.pad, milli) == OD_SENSOR_CHECKSUM);
    }
    const uint8_t stuck[9] = {};
    const uint8_t badCount[] = {0x32,0,0x4b,0x46,0xff,0xff,17,16,0x0e};
    const uint8_t outOfRange[] = {0,8,0x4b,0x46,0x7f,0xff,12,16,0x39};
    const uint8_t notReady[] = {0,0,0x34,0xff,0x70,0x80,0,0xff,7};
    const uint8_t autoMode[] = {0x90,1,0x3c,0xff,0x72,0x80,0,0xff,0x5a};
    const uint8_t tooLow[] = {0x80,0xfc,0x4b,0x46,0x7f,0xff,12,16,0x1b};
    const uint8_t missing[] = {255,255,255,255,255,255,255,255,255};
    assert(decode(DS18B20, stuck, milli) == OD_INVALID_DATA);
    assert(decode(DS18S20, badCount, milli) == OD_INVALID_DATA);
    assert(decode(DS18B20, outOfRange, milli) == OD_VALUE_HIGH);
    assert(decode(DS18B20, tooLow, milli) == OD_VALUE_LOW);
    assert(decode(TMP1826, notReady, milli) == OD_TIMEOUT);
    assert(decode(TMP1827, autoMode, milli) == OD_SENSOR_CONFIG);
    assert(decode(DS18B20, missing, milli) == OD_NO_RESPONSE);
    puts("ROM, CRC and temperature tests passed.");
}
