#pragma once
// Live CAN sniffer page at /can on the web portal: every seen ID with its
// latest bytes (recently changed bytes highlighted) plus the bus status.
#include "can_bus.h"

#ifndef DASH_SNIFFER
#define DASH_SNIFFER 0  // The sniff environment opts into the ~9 KB ID table.
#endif

#if DASH_SNIFFER
// Call after portalBegin().
void canSnifferBegin();
// Feed every received frame; only recorded while Wi-Fi is on.
void canSnifferNote(const CanFrame &f, uint32_t nowMs);
#endif
