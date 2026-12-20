#pragma once

#if BENCH_FAKE_CAN
#include <Arduino.h>

void fakeCanBegin(QueueHandle_t queue);
#endif
