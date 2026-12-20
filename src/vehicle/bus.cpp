#include "bus.h"
#include "active_car.h"
#include "debug/fake_can.h"
#include "ibus.h"
#include "radio/radio.h"
#include "watchdog.h"

// CAN is read in its own task so Bluetooth and Wi-Fi work in loop() cannot
// make the controller's small receive buffer overflow.
static QueueHandle_t g_canQueue = nullptr;

#if !BENCH_FAKE_CAN
static void canTask(void *) {
    watchdogWatchThisTask();
    if (carBitrate() == 0) {  // unknown car: find the bitrate first
        uint32_t rate;
        while ((rate = canBeginAuto(300)) == 0) {
            watchdogFeed();
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        Serial.printf("CAN: detected %lu bit/s\n", (unsigned long)rate);
    }
    CanFrame f;
    for (;;) {
        watchdogFeed();
        if (canRead(f, 5)) xQueueSend(g_canQueue, &f, 0);
    }
}

#ifndef IBUS_RX_PIN
#define IBUS_RX_PIN 16
#endif
#ifndef IBUS_TX_PIN
#define IBUS_TX_PIN 17
#endif

// I-Bus messages go to the radio emulation and, as CanFrames, to the same
// button/dashboard path as CAN: id = src<<16 | dst<<8 | command,
// data = the bytes after the command.
static void ibusTask(void *) {
    watchdogWatchThisTask();
    IbusMessage m;
    for (;;) {
        watchdogFeed();
        if (!ibusRead(m, 5)) continue;
        radioOnIbus(m);
        if (m.len == 0) continue;
        CanFrame f{};
        f.id = (uint32_t)m.src << 16 | (uint32_t)m.dst << 8 | m.data[0];
        f.dlc = m.len - 1 > 8 ? 8 : m.len - 1;
        memcpy(f.data, m.data + 1, f.dlc);
        xQueueSend(g_canQueue, &f, 0);
    }
}
#endif

bool busRead(CanFrame &frame, uint32_t timeoutMs) {
    const TickType_t wait = pdMS_TO_TICKS(timeoutMs);
    if (g_canQueue) return xQueueReceive(g_canQueue, &frame, wait) == pdTRUE;
    if (wait) vTaskDelay(wait);
    return false;
}

void busBegin() {
#if !BENCH_FAKE_CAN
    if (carBus() == BUS_NONE) {
        Serial.println("Bus: none (audio only)");
        return;
    }
#endif
    g_canQueue = xQueueCreate(kBusQueueDepth, sizeof(CanFrame));
    if (!g_canQueue) {
        Serial.println("!! Bus queue allocation failed");
        return;
    }
#if BENCH_FAKE_CAN
    fakeCanBegin(g_canQueue);
#else
    if (carBus() == BUS_CAN) {
        const uint32_t rate = carBitrate();
        if (!rate) {
            Serial.println("CAN: auto-detecting bitrate (listen-only)");
        } else if (!canBegin(rate)) {
            Serial.println("!! CAN init failed");
            return;
        } else {
            Serial.printf("CAN: %s @ %lu bit/s listen-only\n", canBackendName(), (unsigned long)rate);
        }
        if (xTaskCreate(canTask, "can", 4096, nullptr, 2, nullptr) != pdPASS) {
            canEnd();
            Serial.println("!! CAN task start failed");
        }
    } else if (carBus() == BUS_IBUS) {
        if (!ibusBegin(IBUS_RX_PIN, IBUS_TX_PIN) ||
            xTaskCreate(ibusTask, "ibusrx", 4096, nullptr, 2, nullptr) != pdPASS) {
            Serial.println("!! I-Bus init failed");
            return;
        }
        Serial.printf("I-Bus: 9600 8E1 on RX %d / TX %d\n", IBUS_RX_PIN, IBUS_TX_PIN);
    } else {
        Serial.println("!! Bus: LIN not implemented yet");
    }
#endif
}
