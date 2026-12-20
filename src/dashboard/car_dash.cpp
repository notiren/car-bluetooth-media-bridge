#include "car_dash.h"

void CarDash::update(const CanFrame &frame, uint32_t nowMs) {
    ++totalFrames_;
    lastFrameMs_ = nowMs;
    if (frame.extended || frame.rtr) return;

    for (uint8_t i = 0; i < fieldCount(); ++i) {
        if (field(i).canId != frame.id) continue;
        DashValue &v = values_[i];
        v.dlc = frame.dlc;
        memcpy(v.raw, frame.data, frame.dlc);
        float out;
        if (carDecodeField(i, frame, out)) {
            v.value = out;
            v.valid = true;
            v.updatedMs = nowMs;
        }
    }
}
