#pragma once
// Any car: no buttons or dashboard values, CAN bitrate auto-detected.
// Use the `sniff` env to find the button frame of a new car with the CAN
// sniffer (Wi-Fi dashboard -> /can). See docs/adding-a-car.md.
#include "../car.h"

namespace car {
constexpr const char *kName = "Unknown car";
constexpr const char *kDeviceName = "Car";
constexpr Bus kBus = BUS_CAN;
constexpr uint32_t kBitrate = 0;  // auto-detect
constexpr Radio kRadio = RADIO_NONE;

constexpr uint32_t kButtonId = 0xFFFFFFFF;  // none
constexpr ButtonBit kButtons[] = {};
constexpr Match kButtonFault[] = {};
constexpr Field kFields[] = {};
constexpr CanFrame kBenchFrames[] = {};
}  // namespace car
