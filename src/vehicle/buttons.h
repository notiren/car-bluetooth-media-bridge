#pragma once
#include <Arduino.h>
#include "active_car.h"

const char *buttonName(Button b);

// Turns the car's button frames into one press event per physical press
// (cars repeat the frame while a button is held).
class ButtonTracker {
public:
    // Feed every received frame. Returns a bitmask (1 << Button) of buttons
    // newly pressed by this frame; 0 for other frames.
    uint8_t update(const CanFrame &frame, uint32_t nowMs);

    // Call regularly: releases all buttons if no button frame has been seen
    // for a while (e.g. ignition off / bus asleep).
    void tick(uint32_t nowMs);

    uint8_t heldMask() const { return held_; }

private:
    uint8_t held_ = 0;
    uint32_t lastFrameMs_ = 0;
    uint32_t lastPressMs_[BTN_COUNT] = {};
};
