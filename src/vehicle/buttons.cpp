#include "buttons.h"

namespace {
constexpr uint32_t kReleaseTimeoutMs = 500;  // no frame -> all released
constexpr uint32_t kMinRepressMs = 150;      // ignore bounce between frames

const char *const kNames[BTN_COUNT] = {"NEXT", "PREV", "VOL+", "VOL-", "PHONE", "VOICE"};
}  // namespace

const char *buttonName(Button b) { return b < BTN_COUNT ? kNames[b] : "?"; }

uint8_t ButtonTracker::update(const CanFrame &frame, uint32_t nowMs) {
    uint8_t now;
    if (!carDecodeButtons(frame, now)) return 0;
    lastFrameMs_ = nowMs;

    uint8_t pressed = now & ~held_;
    for (uint8_t i = 0; i < BTN_COUNT; ++i) {
        if (!(pressed & (1 << i))) continue;
        if (nowMs - lastPressMs_[i] < kMinRepressMs) {
            pressed &= ~(1 << i);
        } else {
            lastPressMs_[i] = nowMs;
        }
    }
    held_ = now;
    return pressed;
}

void ButtonTracker::tick(uint32_t nowMs) {
    if (held_ && nowMs - lastFrameMs_ > kReleaseTimeoutMs) held_ = 0;
}
