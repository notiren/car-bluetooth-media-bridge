#pragma once
// Car family schema. A family is one header in cars/<brand>/<family>.h that
// fills in the constants below (see cars/bmw/kcan.h). One family = all cars
// that send the same bus messages (e.g. kcan.h = every BMW E-series with
// K-CAN), so one firmware fits them all. The env picks it with
// -DCAR=\"<brand>/<family>.h\"; src/vehicle/active_car.cpp includes it and does the
// decoding. Guide: docs/adding-a-car.md
//
// Every car header defines, inside `namespace car`:
//   kName          shown on the dashboard, e.g. "BMW E-series (K-CAN)"
//   kDeviceName    default Bluetooth name prefix ("<name> Audio" / "<name>
//                  Buttons"); a name set on /settings replaces it as-is
//   kBus           where the buttons come from: BUS_CAN, BUS_IBUS, BUS_LIN,
//                  BUS_NONE (no buttons, audio only)
//   kBitrate       CAN bit/s (100000, 125000, 250000, 500000), 0 = auto-detect;
//                  ignored for other buses
//   kRadio         CD-changer emulation for radios without AUX: RADIO_NONE,
//                  RADIO_IBUS_CDC, RADIO_VW_CDC
//   kButtonId      ID of the steering-wheel button frame. CAN: the CAN ID.
//                  I-Bus: (source << 16) | (destination << 8) | command, with
//                  data = the bytes after the command (see cars/bmw/ibus.h)
//   kButtons[]     Btn(...) / BtnEq(...): which bits mean which button
//   kButtonFault[] frames to ignore (e.g. a fault value), may be {}
//   kFields[]      dashboard values, may be {}
//   kBenchFrames[] frames sent with -DBENCH_FAKE_CAN=1, may be {}
#include <Arduino.h>
#include "can_bus.h"

enum Button : uint8_t {
    BTN_NEXT = 0,
    BTN_PREV,
    BTN_VOL_UP,
    BTN_VOL_DOWN,
    BTN_PHONE,
    BTN_VOICE,
    BTN_COUNT
};

// A button is held when (data[byte] & mask) == value.
struct ButtonBit {
    Button button;
    uint8_t byte;
    uint8_t mask;
    uint8_t value;
};
// Button with its own bit(s): held when the bits in mask are set.
constexpr ButtonBit Btn(Button b, uint8_t byte, uint8_t mask) { return {b, byte, mask, mask}; }
// Button sent as a value: held when (data[byte] & mask) == value.
constexpr ButtonBit BtnEq(Button b, uint8_t byte, uint8_t mask, uint8_t value) {
    return {b, byte, mask, value};
}

// Frame pattern: matches when (data[byte] & mask) == value.
struct Match {
    uint8_t byte;
    uint8_t mask;
    uint8_t value;
};

// Signal byte order.
//   LE (Intel):    startBit = lowest bit, counted from byte 0 bit 0 (same as
//                  DBC "@1+" start bits).
//   BE (Motorola): startBit = first (highest) bit, counting bits in frame
//                  order from byte 0 bit 7 = 0. Note: DBC "@0+" start bits
//                  use different numbering; convert them.
enum ByteOrder : uint8_t { LE, BE };

// Custom decoder for values that don't fit one signal (e.g. a sum of two).
// Returns false if the frame is too short or the value is invalid.
using DecodeFn = bool (*)(const uint8_t *data, uint8_t dlc, float &out);

// Optional dashboard range: gauge from min to max (min == max: no gauge);
// the value shows in the warning colour below warnLow or above warnHigh
// (both 0: no warning).
struct Gauge {
    float min, max, warnLow, warnHigh;
};

// Dashboard value: out = raw * scale + offset. Raw values with all bits set
// (signals of 8+ bits) mean "not available" and are ignored.
//   {label, unit, canId, startBit, bits, order, scale, offset, decimals[, gauge[, custom]]}
struct Field {
    const char *label;
    const char *unit;
    uint32_t canId;
    uint8_t startBit;
    uint8_t bits;
    ByteOrder order;
    float scale;
    float offset;
    uint8_t decimals;
    Gauge gauge;
    DecodeFn custom;  // used instead of the signal if set
};

constexpr uint8_t kMaxFields = 12;

enum Bus : uint8_t {
    BUS_NONE,  // no buttons (audio only)
    BUS_CAN,   // CAN, listen-only
    BUS_IBUS,  // BMW I-Bus (E38/E39/E46/E53...), untested
    BUS_LIN,   // LIN steering-wheel buttons, planned
};

enum Radio : uint8_t {
    RADIO_NONE,      // radio has AUX (or audio goes elsewhere)
    RADIO_IBUS_CDC,  // BMW I-Bus CD changer, untested
    RADIO_VW_CDC,    // VW/Audi/Seat/Skoda CD changer, planned
};
