#pragma once
// VW group MQB (Golf 7 2013+, Audi A3 8V, Seat Leon 5F, Skoda Octavia 3).
// Infotainment CAN 500 kbit/s, at the radio Quadlock or the J533 gateway.
// Status: UNTESTED (docs/car-research.md). Dashboard IDs are from opendbc
// and may only be on the powertrain CAN; check with the sniffer.
// Not mapped: the volume thumbwheel (key 0x12, byte 2 = 0x01 up / 0x0F down)
// needs two bytes matched at once.
#include "../car.h"

namespace car {
constexpr const char *kName = "VW MQB";
constexpr const char *kDeviceName = "VW";  // default; set per car on /settings
constexpr Bus kBus = BUS_CAN;
constexpr uint32_t kBitrate = 500000;
constexpr Radio kRadio = RADIO_NONE;

// 0x5BF MFL_Tasten_Kon_01: byte 0 = key code, 0x00 = none.
constexpr uint32_t kButtonId = 0x5BF;
constexpr ButtonBit kButtons[] = {
    BtnEq(BTN_NEXT, 0, 0xFF, 0x15),
    BtnEq(BTN_PREV, 0, 0xFF, 0x16),
    BtnEq(BTN_VOL_UP, 0, 0xFF, 0x10),
    BtnEq(BTN_VOL_DOWN, 0, 0xFF, 0x11),
    BtnEq(BTN_PHONE, 0, 0xFF, 0x1C),
    BtnEq(BTN_VOICE, 0, 0xFF, 0x19),
};
constexpr Match kButtonFault[] = {};

constexpr Field kFields[] = {
    // label      unit    id     start bits order scale  offset dec
    {"Speed",   "km/h", 0x0FD, 32, 16, LE, 0.01f,  0,   0, {0, 260, 0, 0}},  // ESP_21
    {"RPM",     "rpm",  0x0A8, 48, 16, LE, 0.25f,  0,   0, {0, 7000, -1, 6500}},  // Motor_12
    {"Coolant", "°C",   0x640, 24, 8,  LE, 0.75f,  -48, 0, {40, 130, -99, 110}},  // Motor_07
    {"Outside", "°C",   0x6B7, 56, 8,  LE, 0.5f,   -50, 1, {-20, 40, 3, 99}},  // Kombi_02
    {"Fuel",    "L",    0x6B7, 40, 7,  LE, 1,      0,   0, {0, 60, 8, 999}},  // Kombi_02
};

constexpr CanFrame kBenchFrames[] = {
    {0x5BF, 8, false, false, {0x00, 0, 0, 0x11, 0xFF, 0xFF, 0xFF, 0xFF}},  // idle
};
}  // namespace car
