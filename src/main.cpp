// Steering-wheel buttons from the car's bus (CAN listen-only, or I-Bus) -> phone.
// The car is chosen with -DCAR (cars/<brand>/<family>.h), the phone link by
// the output (src/output/); both are picked per env in platformio.ini.
//
// Buttons: Next / Prev = next / previous track, Phone = Play/Pause.
// Voice acts on release: short press = Play/Pause, hold 2 s = Wi-Fi on/off.
// Volume stays with the factory radio.
#include <Arduino.h>
#include "buttons.h"
#include "can_bus.h"
#include "ibus.h"
#include "car_dash.h"
#include "dashboard.h"
#include "output/output.h"
#include "radio/radio.h"
#include "settings.h"
#include "active_car.h"
#include "watchdog.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

static constexpr uint32_t kVoiceHoldMs = 2000;

static ButtonTracker g_buttons;
static CarDash g_dash;
static bool g_voicePending = false;
static uint32_t g_voiceDownMs = 0;

// CAN is read in its own task so Bluetooth and Wi-Fi work in loop() cannot
// make the controller's small receive buffer overflow.
static QueueHandle_t g_canQueue = nullptr;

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

#if BENCH_FAKE_CAN
// Bench test without a car: the car's kBenchFrames instead of CAN.
static void fakeCanTask(void *) {
    CanFrame frames[16];
    for (;;) {
        const uint8_t n = carBenchFrames(frames, 16);
        for (uint8_t i = 0; i < n; ++i) xQueueSend(g_canQueue, &frames[i], 0);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
#endif

// Sends an action to the phone; label is shown on serial and the dashboard.
static void sendAction(const char *label, Action a) {
    dashboardNoteButton(label);
    if (!outputConnected()) {
        Serial.printf("%s (no phone connected)\n", label);
        return;
    }
    outputSend(a);
    Serial.printf("%s -> %s\n", label, outputName());
}

static void runAction(Button b) {
    switch (b) {
        case BTN_NEXT: sendAction(buttonName(b), Action::Next); break;
        case BTN_PREV: sendAction(buttonName(b), Action::Prev); break;
        case BTN_PHONE:
        case BTN_VOICE: sendAction(buttonName(b), Action::PlayPause); break;
        default: break;  // volume stays with the radio
    }
}

static void handlePress(Button b, uint32_t now) {
    if (b == BTN_VOICE) {  // decided on release or after the hold time
        g_voicePending = true;
        g_voiceDownMs = now;
        return;
    }
    runAction(b);
}

static void voiceHoldCheck(uint32_t now) {
    if (!g_voicePending) return;
    const bool held = g_buttons.heldMask() & (1 << BTN_VOICE);
    if (held && now - g_voiceDownMs >= kVoiceHoldMs) {
        g_voicePending = false;
        dashboardToggleWifi();
        dashboardNoteButton(dashboardWifiOn() ? "WIFI ON" : "WIFI OFF");
    } else if (!held) {
        g_voicePending = false;
        runAction(BTN_VOICE);
    }
}

// Bench test over the serial monitor: n/p/t = Next/Previous/Play-Pause,
// w = Wi-Fi on/off.
static void serialCommands() {
    if (!Serial.available()) return;
    switch (Serial.read()) {
        case 'n': runAction(BTN_NEXT); break;
        case 'p': runAction(BTN_PREV); break;
        case 't': runAction(BTN_PHONE); break;
        case 'w': dashboardToggleWifi(); break;
        default: break;
    }
}

static void startCan() {
    if (carBitrate() == 0) {
        Serial.println("CAN: auto-detecting bitrate (listen-only)");
        xTaskCreate(canTask, "can", 4096, nullptr, 2, nullptr);
    } else if (canBegin(carBitrate())) {
        Serial.printf("CAN: %s @ %lu bit/s listen-only\n", canBackendName(),
                      (unsigned long)carBitrate());
        xTaskCreate(canTask, "can", 4096, nullptr, 2, nullptr);
    } else {
        Serial.println("!! CAN init failed");
    }
}

static void startIbus() {
    if (ibusBegin(IBUS_RX_PIN, IBUS_TX_PIN)) {
        Serial.printf("I-Bus: 9600 8E1 on RX %d / TX %d\n", IBUS_RX_PIN, IBUS_TX_PIN);
        xTaskCreate(ibusTask, "ibusrx", 4096, nullptr, 2, nullptr);
    } else {
        Serial.println("!! I-Bus init failed");
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.printf("Firmware v" FW_VERSION ", car %s\n", carName());
    Serial.printf("Reset: %s\n", resetReasonName());
    watchdogBegin();
    settingsBegin();
    Serial.printf("Bluetooth name: %s\n", settingsBtName());
    outputBegin(settingsBtName());

    g_canQueue = xQueueCreate(64, sizeof(CanFrame));
    radioBegin(carRadio(), sendAction);
#if BENCH_FAKE_CAN
    Serial.println("CAN: fake frames (BENCH_FAKE_CAN)");
    xTaskCreate(fakeCanTask, "fakecan", 4096, nullptr, 2, nullptr);
#else
    switch (carBus()) {
        case BUS_NONE: Serial.println("Bus: none (audio only)"); break;
        case BUS_CAN: startCan(); break;
        case BUS_IBUS: startIbus(); break;
        case BUS_LIN: Serial.println("!! Bus: LIN not implemented yet"); break;
    }
#endif
    dashboardBegin(g_dash);
}

void loop() {
    watchdogFeed();
    CanFrame f;
    // Wait briefly for the first frame, then drain what is queued (bounded so
    // Wi-Fi/web work still runs on a busy bus).
    TickType_t wait = pdMS_TO_TICKS(10);
    for (int n = 0; n < 64 && xQueueReceive(g_canQueue, &f, wait) == pdTRUE; ++n) {
        wait = 0;
        const uint32_t now = millis();
        const uint8_t pressed = g_buttons.update(f, now);
        for (uint8_t i = 0; i < BTN_COUNT; ++i) {
            if (pressed & (1 << i)) handlePress((Button)i, now);
        }
        g_dash.update(f, now);
        dashboardNoteFrame(f, now);
    }
    const uint32_t now = millis();
    g_buttons.tick(now);
    voiceHoldCheck(now);
    serialCommands();
    radioLoop();
    dashboardLoop();
}
