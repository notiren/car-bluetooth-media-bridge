#pragma once
// VW group PQ35/PQ46/PQ25 (Golf 5/6, Jetta 5/6, Passat B6/B7/CC, Touran,
// Tiguan, Scirocco, Caddy 2K, Eos; probably Polo 6R, Ibiza 6J, Fabia 2).
// Comfort/infotainment CAN 100 kbit/s, at the radio Quadlock A9 (CAN-H) /
// A10 (CAN-L). Radio with AUX: RCD310, RNS510 (Quadlock B1 L, B7 R, B2 GND).
// Status: UNTESTED (docs/car-research.md). Some late PQ cars send the MQB
// frame 0x5BF instead; use cars/vw/mqb.h with kBitrate 100000 then.
#include "../car.h"

namespace car {
constexpr const char *kName = "VW PQ";
constexpr const char *kDeviceName = "VW";  // default; set per car on /settings
constexpr Bus kBus = BUS_CAN;
constexpr uint32_t kBitrate = 100000;
constexpr Radio kRadio = RADIO_NONE;

// 0x5C1 MFL_Tasten: byte 0 = key code, 0x00 = none. Repeats while held.
constexpr uint32_t kButtonId = 0x5C1;
constexpr ButtonBit kButtons[] = {
    BtnEq(BTN_NEXT, 0, 0xFF, 0x02),
    BtnEq(BTN_PREV, 0, 0xFF, 0x03),
    BtnEq(BTN_VOL_UP, 0, 0xFF, 0x06),
    BtnEq(BTN_VOL_DOWN, 0, 0xFF, 0x07),
    BtnEq(BTN_PHONE, 0, 0xFF, 0x1A),
    BtnEq(BTN_VOICE, 0, 0xFF, 0x2A),
};
constexpr Match kButtonFault[] = {{0, 0xFF, 0xF0}};  // init frame

constexpr Field kFields[] = {
    // label      unit    id     start bits order scale       offset dec
    {"Speed",   "km/h", 0x351, 8,  16, LE, 1 / 200.0f,  0,   0, {0, 260, 0, 0}},  // or /100?
    {"RPM",     "rpm",  0x353, 8,  16, LE, 0.25f,       0,   0, {0, 7000, -1, 6500}},
    {"Coolant", "°C",   0x353, 24, 8,  LE, 0.75f,       -48, 0, {40, 130, -99, 110}},
    {"Battery", "V",    0x571, 0,  8,  LE, 0.05f,       5,   2, {10, 16, 11.8f, 15}},
};

constexpr CanFrame kBenchFrames[] = {
    {0x351, 8, false, false, {0, 0x10, 0x27, 0, 0, 0, 0, 0}},    // 50 km/h
    {0x353, 8, false, false, {0, 0x80, 0x0C, 184, 0, 0, 0, 0}},  // 800 rpm, 90 °C
    {0x571, 6, false, false, {150, 0, 0, 0, 0, 0}},              // 12.5 V
    {0x5C1, 4, false, false, {0x00, 0, 0, 0}},                   // buttons idle
};
}  // namespace car
