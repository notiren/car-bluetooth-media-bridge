#pragma once
// BMW F-series (F30/F31/F32/F33/F34/F36) with K-CAN2 (500 kbit/s).
// Status: UNTESTED. Button frame 0x1D6 assumed identical to the E-series
// (loopybunny lists it on both K-CAN1 and K-CAN2); check with the sniffer.
// No dashboard values yet: F-series IDs differ (e.g. speed 0x1A1, RPM 0x0A5).
#include "../car.h"
#include "mfl.h"

namespace car {
constexpr const char *kName = "BMW F-series (K-CAN2)";
constexpr const char *kDeviceName = "BMW";  // default; set per car on /settings
constexpr Bus kBus = BUS_CAN;
constexpr uint32_t kBitrate = 500000;  // K-CAN2
constexpr Radio kRadio = RADIO_NONE;

constexpr Field kFields[] = {};

constexpr CanFrame kBenchFrames[] = {
    {0x1D6, 2, false, false, {0xC0, 0x0C}},  // buttons idle
};
}  // namespace car
