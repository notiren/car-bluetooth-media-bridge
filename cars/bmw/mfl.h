#pragma once
// BMW steering-wheel buttons (MFL), shared by kcan.h and kcan2.h. Frame 0x1D6,
// 2 bytes, on K-CAN1 (E-series, 100k) and K-CAN2 (F-series, 500k).
// Sources: opendbc BMW E8x/E9x DBC (BO_ 470 SteeringButtons), BlueGenieBMW,
// llilakoblock/bmw-e87-e90-can-bt, loopybunny.co.uk/CarPC/k_can.html.
//
// Idle = C0 0C. Examples: Next E0 0C, Prev D0 0C, Vol+ C8 0C, Vol- C4 0C,
// Phone C1 0C, Voice C0 0D. byte0 == FF = steering-button fault.
#include "../car.h"

namespace car {
constexpr uint32_t kButtonId = 0x1D6;
constexpr ButtonBit kButtons[] = {
    Btn(BTN_NEXT, 0, 0x20),
    Btn(BTN_PREV, 0, 0x10),
    Btn(BTN_VOL_UP, 0, 0x08),
    Btn(BTN_VOL_DOWN, 0, 0x04),
    Btn(BTN_PHONE, 0, 0x01),
    Btn(BTN_VOICE, 1, 0x01),
};
constexpr Match kButtonFault[] = {{0, 0xFF, 0xFF}};
}  // namespace car
