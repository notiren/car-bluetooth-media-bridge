// Generic decoder for the car data in cars/<brand>/<family>.h.
#include "active_car.h"

#ifndef CAR
#error "No car selected: add -DCAR=\\\"<brand>/<family>.h\\\" to the env's build_flags"
#endif
#include CAR

namespace {
constexpr size_t kFieldCount = sizeof(car::kFields) / sizeof(Field);
static_assert(kFieldCount <= kMaxFields, "too many fields (kMaxFields)");

bool matches(const CanFrame &f, uint8_t byte, uint8_t mask, uint8_t value) {
    return byte < f.dlc && (f.data[byte] & mask) == value;
}

uint32_t readSignal(const uint8_t *d, uint8_t startBit, uint8_t bits, ByteOrder order) {
    uint32_t raw = 0;
    for (uint8_t i = 0; i < bits; ++i) {
        const uint8_t pos = startBit + i;
        if (order == LE) {
            raw |= (uint32_t)((d[pos / 8] >> (pos % 8)) & 1) << i;
        } else {
            raw = (raw << 1) | ((d[pos / 8] >> (7 - pos % 8)) & 1);
        }
    }
    return raw;
}
}  // namespace

const char *carName() { return car::kName; }
const char *carDeviceName() { return car::kDeviceName; }
Bus carBus() { return car::kBus; }
uint32_t carBitrate() { return car::kBitrate; }
Radio carRadio() { return car::kRadio; }

bool carDecodeButtons(const CanFrame &f, uint8_t &held) {
    if (f.id != car::kButtonId || f.extended || f.rtr || f.dlc == 0) return false;
    for (const Match &m : car::kButtonFault) {
        if (matches(f, m.byte, m.mask, m.value)) return false;  // keep last state
    }
    held = 0;
    for (const ButtonBit &b : car::kButtons) {
        if (matches(f, b.byte, b.mask, b.value)) held |= 1 << b.button;
    }
    return true;
}

uint8_t carFieldCount() { return kFieldCount; }

const Field &carField(uint8_t i) { return car::kFields[i]; }

bool carDecodeField(uint8_t i, const CanFrame &f, float &out) {
    const Field &fd = car::kFields[i];
    if (fd.custom) return fd.custom(f.data, f.dlc, out);
    if (fd.bits == 0 || fd.bits > 32 || fd.startBit + fd.bits > f.dlc * 8) return false;
    const uint32_t raw = readSignal(f.data, fd.startBit, fd.bits, fd.order);
    const uint32_t allOnes = fd.bits == 32 ? 0xFFFFFFFFu : (1u << fd.bits) - 1;
    if (fd.bits >= 8 && raw == allOnes) return false;
    out = raw * fd.scale + fd.offset;
    return true;
}

uint8_t carBenchFrames(CanFrame *out, uint8_t max) {
    uint8_t n = 0;
    for (const CanFrame &f : car::kBenchFrames) {
        if (n < max) out[n++] = f;
    }
    return n;
}
