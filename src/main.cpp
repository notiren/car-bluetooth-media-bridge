// Steering-wheel buttons from the car's bus (CAN listen-only, or I-Bus) -> phone.
// The car is chosen with -DCAR (cars/<brand>/<family>.h), the phone link by
// the output (src/output/); both are picked per env in platformio.ini.
//
// Next / Prev: tap to skip, hold to seek on AVRCP. Voice = Play/Pause.
// Phone: hold 2 s = Wi-Fi on/off, short presses ignored.
// Volume stays with the factory radio.
#include <Arduino.h>
#include "dashboard/dashboard.h"
#include "debug/diagnostics.h"
#include "output/output.h"
#include "radio/radio.h"
#include "settings.h"
#include "vehicle/active_car.h"
#include "vehicle/bus.h"
#include "vehicle/button_hold.h"
#include "vehicle/buttons.h"
#include "watchdog.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

static ButtonTracker g_buttons;
static ButtonHold g_phoneHold(2000);
static ButtonHold g_trackHold(750, 1500);  // AVRCP held keys time out after 2 s
static Button g_trackButton = BTN_COUNT;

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
        case BTN_VOICE: sendAction(buttonName(b), Action::PlayPause); break;
        default: break;  // volume stays with the radio
    }
}

static void handlePress(Button b, uint32_t now) {
    if ((b == BTN_NEXT || b == BTN_PREV) && (outputFeatures() & kOutSeek) && outputConnected()) {
        if (!g_trackHold.active()) {
            g_trackButton = b;
            g_trackHold.press(now);
        }
        return;
    }
    if (b == BTN_PHONE) {
        g_phoneHold.press(now);
        return;
    }
    runAction(b);
}

static void checkHolds(uint32_t now) {
    const uint8_t held = g_buttons.heldMask();
    const auto phone = g_phoneHold.update(held & (1 << BTN_PHONE), now);
    if (phone == ButtonHold::Hold || phone == ButtonHold::ReleasedAtThreshold) {
        const bool wasOn = dashboardWifiOn();
        dashboardToggleWifi();
        dashboardNoteButton(wasOn ? "WIFI OFF" : "WIFI ON");
    }
    if (!g_trackHold.active()) return;
    if (!outputConnected()) {
        g_trackHold.cancel();
        return;
    }
    const bool forward = g_trackButton == BTN_NEXT;
    switch (g_trackHold.update(held & (1 << g_trackButton), now)) {
        case ButtonHold::Tap: runAction(g_trackButton); break;
        case ButtonHold::Hold:
            dashboardNoteButton(forward ? "FAST FORWARD" : "REWIND");
            [[fallthrough]];
        case ButtonHold::Repeat: outputSeek(forward, true); break;
        case ButtonHold::Release: outputSeek(forward, false); break;
        case ButtonHold::ReleasedAtThreshold:
        case ButtonHold::None: break;
    }
}

// Bench test over the serial monitor: n/p/t = Next/Previous/Play-Pause,
// w = Wi-Fi on/off.
static void serialCommands() {
    if (!Serial.available()) return;
    const char command = Serial.read();
    switch (command) {
        case 'n': runAction(BTN_NEXT); break;
        case 'p': runAction(BTN_PREV); break;
        case 't': runAction(BTN_VOICE); break;
        case 'w': dashboardToggleWifi(); break;
#if ENABLE_DIAGNOSTICS
        default: diagnosticsCommand(command); break;
#endif
    }
}

void setup() {
    Serial.begin(115200);
#if ENABLE_DIAGNOSTICS
    diagnosticsBegin();
#endif
    delay(500);
    Serial.printf("Firmware v" FW_VERSION ", car %s\n", carName());
    Serial.printf("Reset: %s\n", resetReasonName());
    watchdogBegin();
    settingsBegin();
    Serial.printf("Bluetooth name: %s\n", settingsBtName());
#if ENABLE_DASHBOARD
    outputSetPlayer(settingsPlayer());
#endif
    outputBegin(settingsBtName());
    outputSetEq(settingsEq());
    outputSetAutoPlay(settingsAutoPlay());

    radioBegin(carRadio(), sendAction);
    busBegin();
    dashboardBegin();
}

void loop() {
    watchdogFeed();
    CanFrame f;
    // Wait briefly for the first frame, then drain what is queued (bounded so
    // Wi-Fi/web work still runs on a busy bus).
    for (int n = 0; n < kBusQueueDepth && busRead(f, n == 0 ? 10 : 0); ++n) {
        const uint32_t now = millis();
        const uint8_t before = g_buttons.heldMask();
        const uint8_t pressed = g_buttons.update(f, now);
        // Process releases before another press in the same batch of CAN frames.
        if (before != g_buttons.heldMask()) checkHolds(now);
        for (uint8_t i = 0; i < BTN_COUNT; ++i) {
            if (pressed & (1 << i)) handlePress((Button)i, now);
        }
        dashboardNoteFrame(f, now);
    }
    const uint32_t now = millis();
    outputLoop(now);
    g_buttons.tick(now);
    checkHolds(now);
    serialCommands();
    radioLoop();
    dashboardLoop();
#if ENABLE_DIAGNOSTICS
    diagnosticsLoop();
#endif
}
