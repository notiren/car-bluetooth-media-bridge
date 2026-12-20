#pragma once
#include "can_bus.h"

constexpr int kBusQueueDepth = 64;

void busBegin();
bool busRead(CanFrame &frame, uint32_t timeoutMs);
