#pragma once
// The car selected with -DCAR=\"<brand>/<model>.h\" (see cars/car.h).
#include "car.h"

const char *carName();
const char *carDeviceName();
Bus carBus();
uint32_t carBitrate();  // CAN only; 0 = auto-detect
Radio carRadio();

// If f is the button frame, sets held to a bitmask (1 << Button) of the
// buttons currently pressed and returns true.
bool carDecodeButtons(const CanFrame &f, uint8_t &held);

uint8_t carFieldCount();
const Field &carField(uint8_t i);
// Decodes field i from a frame with its CAN ID; false if invalid/too short.
bool carDecodeField(uint8_t i, const CanFrame &f, float &out);

// Bench frames for -DBENCH_FAKE_CAN=1; returns how many were copied.
uint8_t carBenchFrames(CanFrame *out, uint8_t max);
