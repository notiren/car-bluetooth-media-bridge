#pragma once
// BMW I-Bus cars: E46, E39, E38, E53, E83, E85/E86 (I-Bus, 9600 8E1).
// Status: UNTESTED - I-Bus and CD-changer emulation are implemented, not yet
// tried in a car. Byte values from public I-Bus documentation, unverified.
//
// I-Bus messages are matched like CAN frames:
//   id   = (source << 16) | (destination << 8) | command
//   data = the bytes after the command
// The radio has no AUX: the CD-changer emulation (RADIO_IBUS_CDC) makes it
// switch its CD-changer input on; wire the DAC to the CD-changer audio pins.
// In CD mode the radio itself turns the steering-wheel Next/Prev
// (50 .. 68 3B 01/08) into CD-changer track commands, so they are not
// mapped here (they would skip twice). The radio's CD play/stop become
// phone play/pause.
//
// Steering wheel (MFL 0x50) -> telephone (0xC8), command 0x3B, data[0]:
//   Voice 80, + 0x10 = held, + 0x20 = released.
// The MFL does not repeat while held, so the Voice 2 s hold (Wi-Fi) does not
// work here; use the serial 'w' command or the dashboard.
#include "../car.h"

namespace car {
constexpr const char *kName = "BMW I-Bus";
constexpr const char *kDeviceName = "BMW";  // default; set per car on /settings
constexpr Bus kBus = BUS_IBUS;
constexpr uint32_t kBitrate = 0;  // unused (I-Bus is 9600 baud)
constexpr Radio kRadio = RADIO_IBUS_CDC;

constexpr uint32_t kButtonId = 0x50C83B;  // MFL -> telephone, button command
constexpr ButtonBit kButtons[] = {
    // Only the press message counts (hold/release clear it).
    BtnEq(BTN_VOICE, 0, 0xF0, 0x80),
};
constexpr Match kButtonFault[] = {};

// IKE (0x80) broadcast (0xBF): 0x18 = speed / RPM, 0x19 = temperatures.
constexpr Field kFields[] = {
    // label      unit    id        start bits order scale offset dec
    {"Speed",   "km/h", 0x80BF18, 0,  8,  LE, 2,   0,   0},
    {"RPM",     "rpm",  0x80BF18, 8,  8,  LE, 100, 0,   0},
    {"Coolant", "°C",   0x80BF19, 8,  8,  LE, 1,   0,   0},
};

constexpr CanFrame kBenchFrames[] = {
    {0x80BF18, 2, false, false, {25, 8}},  // 50 km/h, 800 rpm
    {0x80BF19, 3, false, false, {12, 90, 0}},  // 12 °C outside, 90 °C coolant
};
}  // namespace car
