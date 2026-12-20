#pragma once
// BMW E-series with K-CAN (100 kbit/s): E9x (E90-E93), E8x (E81/E82/E87/E88),
// E6x (E60/E61/E63/E64), E7x (E70/E71/E72), E84, E89.
// Status: buttons tested (E92, E87). Dashboard values are community
// decodings for E8x/E9x; on E6x/E7x some may stay empty.
#include "../car.h"
#include "mfl.h"

namespace car {
constexpr const char *kName = "BMW E-series (K-CAN)";
constexpr const char *kDeviceName = "BMW";  // default; set per car on /settings
constexpr Bus kBus = BUS_CAN;
constexpr uint32_t kBitrate = 100000;  // K-CAN
constexpr Radio kRadio = RADIO_NONE;

// 0x349 fuel: left + right tank sensor (16 bit LE each), 1/160 litre.
inline bool decodeFuel(const uint8_t *d, uint8_t dlc, float &out) {
    if (dlc < 4) return false;
    out = (((d[1] << 8) | d[0]) + ((d[3] << 8) | d[2])) / 160.0f;
    return true;
}

constexpr Field kFields[] = {
    // label      unit    id     start bits order scale     offset dec  gauge: min max warnLow warnHigh
    {"Speed",   "km/h", 0x1B4, 0,  12, LE, 1 / 16.0f, 0,   0, {0, 260, 0, 0}},
    {"RPM",     "rpm",  0x0AA, 32, 16, LE, 0.25f,     0,   0, {0, 7000, -1, 6500}},
    {"Coolant", "°C",   0x1D0, 0,  8,  LE, 1,         -48, 0, {40, 130, -99, 110}},
    {"Outside", "°C",   0x2CA, 0,  8,  LE, 0.5f,      -40, 1, {-20, 40, 3, 99}},  // ice warning
    {"Battery", "V",    0x3B4, 0,  12, LE, 0.015f,    0,   2, {10, 16, 11.8f, 15}},
    {"Fuel",    "L",    0x349, 0,  0,  LE, 1,         0,   1, {0, 70, 8, 999}, decodeFuel},
    {"Range",   "km",   0x366, 12, 12, LE, 1,         0,   0, {0, 800, 50, 9999}},
};

constexpr CanFrame kBenchFrames[] = {
    {0x1B4, 8, false, false, {0x20, 0xC3, 0, 0, 0, 0, 0, 0}},  // 50 km/h
    {0x0AA, 8, false, false, {0, 0, 0, 0, 0x80, 0x0C, 0, 0}},  // 800 rpm
    {0x1D0, 8, false, false, {138, 0, 0, 0, 0, 0, 0, 0}},      // 90 °C
    {0x3B4, 8, false, false, {0x40, 0xF3, 0, 0, 0, 0, 0, 0}},  // 12.48 V
    {0x1D6, 2, false, false, {0xC0, 0x0C}},                    // buttons idle
};
}  // namespace car
