#pragma once
#include <Arduino.h>
#include "vehicle/active_car.h"

// Latest dashboard values, decoded with the car's field table. Raw bytes
// are kept so the dashboard can show them next to each value.

struct DashValue {
    float value = 0;
    bool valid = false;
    uint32_t updatedMs = 0;
    uint8_t dlc = 0;
    uint8_t raw[8] = {};
};

class CarDash {
public:
    // Feed every received frame.
    void update(const CanFrame &frame, uint32_t nowMs);

    uint8_t fieldCount() const { return carFieldCount(); }
    const Field &field(uint8_t i) const { return carField(i); }
    const DashValue &value(uint8_t i) const { return values_[i]; }

    uint32_t totalFrames() const { return totalFrames_; }
    uint32_t lastFrameMs() const { return lastFrameMs_; }

private:
    DashValue values_[kMaxFields];
    uint32_t totalFrames_ = 0;
    uint32_t lastFrameMs_ = 0;
};
