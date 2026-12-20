// BMW I-Bus CD-changer emulation: the radio sees a CD changer (0x18), so
// "CD" mode switches on its CD-changer audio input (wire the DAC there) and
// its play / stop / track commands become phone actions. In CD mode the
// radio also turns the steering-wheel Next/Prev into these track commands.
//
// The radio polls the changer about every 20 s ("68 03 18 01"); the changer
// answers "18 04 FF 02 00" and announces itself with "18 04 FF 02 01" at
// start-up or when the polls stop. Byte values from public I-Bus
// documentation (see radio.h), not yet tested in a car.
#include "ibus_cdc.h"

namespace {
constexpr uint8_t kCdc = 0x18;
constexpr uint8_t kRad = 0x68;
constexpr uint8_t kAll = 0xFF;

constexpr uint8_t kCmdPoll = 0x01;
constexpr uint8_t kCmdDeviceStatus = 0x02;  // 00 = present, 01 = announce
constexpr uint8_t kCmdRequest = 0x38;
constexpr uint8_t kCmdStatus = 0x39;

enum Request : uint8_t {
    REQ_STATUS = 0x00,
    REQ_STOP = 0x01,
    REQ_PAUSE = 0x02,
    REQ_PLAY = 0x03,
    REQ_TRACK_ALT = 0x05,  // track change on some radios
    REQ_DISC = 0x06,
    REQ_TRACK = 0x0A,      // param 00 = next, 01 = previous
};

enum State : uint8_t { ST_STOP = 0x00, ST_PAUSE = 0x01, ST_PLAYING = 0x02 };
constexpr uint8_t kFnNotPlaying = 0x02;
constexpr uint8_t kFnPlaying = 0x09;
constexpr uint8_t kFnPause = 0x0C;

constexpr uint32_t kAnnounceAfterMs = 30000;  // no poll this long -> announce

// State is changed only in the I-Bus receive task; radioLoop() runs the
// queued phone actions in the main loop.
uint8_t g_state = ST_STOP;
uint8_t g_disc = 1;
volatile uint32_t g_lastPollMs = 0;
volatile bool g_announce = true;
uint32_t g_lastAnnounceMs = 0;
QueueHandle_t g_actions = nullptr;

void queueAction(Action a) {
    if (g_actions) xQueueSend(g_actions, &a, 0);
}

void sendDeviceStatus(uint8_t value) {
    const uint8_t d[] = {kCmdDeviceStatus, value};
    ibusSend(kCdc, kAll, d, sizeof(d));
}

void sendStatus() {
    const uint8_t fn = g_state == ST_PLAYING ? kFnPlaying
                       : g_state == ST_PAUSE ? kFnPause
                                             : kFnNotPlaying;
    // status, function, errors, discs present (bit per disc), -, disc, track
    const uint8_t d[] = {kCmdStatus, g_state, fn, 0x00, 0x3F, 0x00, g_disc, 0x01};
    ibusSend(kCdc, kRad, d, sizeof(d));
}

void setState(uint8_t s) {
    if (s == ST_PLAYING && g_state != ST_PLAYING) queueAction(Action::Play);
    if (s != ST_PLAYING && g_state == ST_PLAYING) queueAction(Action::Pause);
    g_state = s;
}

const char *label(Action a) {
    switch (a) {
        case Action::Next: return "CD NEXT";
        case Action::Prev: return "CD PREV";
        case Action::Play: return "CD PLAY";
        case Action::Pause: return "CD STOP";
        default: return "CD";
    }
}
}  // namespace

void ibusCdcBegin() {
    if (!g_actions) g_actions = xQueueCreate(8, sizeof(Action));
    if (!g_actions) Serial.println("!! CD-changer action queue allocation failed");
    g_announce = true;
}

void ibusCdcOnMessage(const IbusMessage &m) {
    if (m.len == 0) return;
    if (m.src == kRad && m.dst == kAll && m.data[0] == kCmdDeviceStatus) {
        g_announce = true;  // radio (re)started: introduce ourselves again
        return;
    }
    if (m.src != kRad || m.dst != kCdc) return;
    if (m.data[0] == kCmdPoll) {
        g_lastPollMs = millis();
        sendDeviceStatus(0x00);
        return;
    }
    if (m.data[0] != kCmdRequest || m.len < 2) return;
    const uint8_t param = m.len >= 3 ? m.data[2] : 0;
    switch (m.data[1]) {
        case REQ_STOP: setState(ST_STOP); break;
        case REQ_PAUSE: setState(ST_PAUSE); break;
        case REQ_PLAY: setState(ST_PLAYING); break;
        case REQ_TRACK:
        case REQ_TRACK_ALT: queueAction(param == 0 ? Action::Next : Action::Prev); break;
        case REQ_DISC:
            if (param >= 1 && param <= 6) g_disc = param;
            break;
        default: break;  // status, seek, scan, random: just report
    }
    sendStatus();
}

void ibusCdcLoop(RadioActionFn onAction) {
    const uint32_t now = millis();
    const bool noPolls = now - g_lastPollMs > kAnnounceAfterMs;
    if (g_announce || (noPolls && now - g_lastAnnounceMs > kAnnounceAfterMs)) {
        g_announce = false;
        g_lastAnnounceMs = now;
        sendDeviceStatus(0x01);
    }
    Action a;
    while (g_actions && xQueueReceive(g_actions, &a, 0) == pdTRUE) onAction(label(a), a);
}
