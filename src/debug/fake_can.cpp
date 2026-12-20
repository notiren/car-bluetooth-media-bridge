#include "fake_can.h"

#if BENCH_FAKE_CAN
#include CAR

namespace {
#if BENCH_FAKE_PRESS_MS > 0
struct Press {
    uint8_t byte0, byte1;
    uint16_t durationMs;
};

constexpr Press kSequence[] = {
    {0x20, 0, 150}, {0x10, 0, 150},    // Next, Previous
    {0x20, 0, 2500}, {0x10, 0, 2500},  // Seek forward, rewind (including refresh)
    {0, 0x01, 150}, {0, 0x01, 150},    // Voice twice: toggle playback and restore it
};

void simulateButtons(CanFrame &frame, uint32_t now) {
    if (car::kButtonId != 0x1D6 || frame.id != car::kButtonId || frame.dlc < 2) return;
    static uint32_t releasedAt = now;
    static size_t step = 0;
    const uint32_t elapsed = now - releasedAt;
    if (elapsed < BENCH_FAKE_PRESS_MS) return;
    const Press &press = kSequence[step];
    if (elapsed - BENCH_FAKE_PRESS_MS >= press.durationMs) {
        releasedAt = now;
        step = (step + 1) % (sizeof(kSequence) / sizeof(kSequence[0]));
        return;
    }
    frame.data[0] |= press.byte0;
    frame.data[1] |= press.byte1;
}
#endif

void fakeCanTask(void *arg) {
    const auto queue = static_cast<QueueHandle_t>(arg);
    for (;;) {
        for (CanFrame frame : car::kBenchFrames) {
#if BENCH_FAKE_PRESS_MS > 0
            simulateButtons(frame, millis());
#endif
            xQueueSend(queue, &frame, 0);
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
}  // namespace

void fakeCanBegin(QueueHandle_t queue) {
    Serial.println("CAN: fake frames (BENCH_FAKE_CAN)");
    if (xTaskCreate(fakeCanTask, "fakecan", 4096, queue, 2, nullptr) != pdPASS)
        Serial.println("!! Fake CAN task start failed");
}
#endif
