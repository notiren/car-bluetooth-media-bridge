#pragma once
#include <stdint.h>

// Feed a debounced press, then the held state until release or bus timeout.
class ButtonHold {
public:
    enum Event { None, Tap, Hold, Repeat, Release, ReleasedAtThreshold };

    explicit ButtonHold(uint32_t thresholdMs, uint32_t repeatMs = 0)
        : thresholdMs_(thresholdMs), repeatMs_(repeatMs) {}

    bool active() const { return active_; }
    void cancel() { active_ = false; }

    void press(uint32_t now) {
        active_ = true;
        held_ = false;
        since_ = now;
    }

    Event update(bool down, uint32_t now) {
        if (!active_) return None;
        if (!down) {
            active_ = false;
            if (held_) return Release;
            // A release frame can arrive just as the hold timer expires.
            return now - since_ < thresholdMs_ ? Tap : ReleasedAtThreshold;
        }
        const uint32_t delay = held_ ? repeatMs_ : thresholdMs_;
        if (!delay || now - since_ < delay) return None;
        const Event event = held_ ? Repeat : Hold;
        held_ = true;
        since_ = now;
        return event;
    }

private:
    const uint32_t thresholdMs_;
    const uint32_t repeatMs_;
    uint32_t since_ = 0;
    bool active_ = false;
    bool held_ = false;
};
