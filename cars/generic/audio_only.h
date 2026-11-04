#pragma once
// Any car without steering-wheel buttons: Bluetooth audio only, no CAN
// wiring needed. Control the music from the phone. Wi-Fi (dashboard/OTA)
// starts at boot and turns off after 10 min idle.
#include "../car.h"

namespace car {
constexpr const char *kName = "Audio only";
constexpr const char *kDeviceName = "Car";
constexpr Bus kBus = BUS_NONE;
constexpr uint32_t kBitrate = 0;  // unused
constexpr Radio kRadio = RADIO_NONE;

constexpr uint32_t kButtonId = 0xFFFFFFFF;  // none
constexpr ButtonBit kButtons[] = {};
constexpr Match kButtonFault[] = {};
constexpr Field kFields[] = {};
constexpr CanFrame kBenchFrames[] = {};
}  // namespace car
