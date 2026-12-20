// Feasycom FSC-BT1026x Bluetooth audio module (e.g. FSC-BT1026D), controlled
// over UART with Feasycom AT commands. The module plays the audio itself
// (its own DAC -> AUX), so this works on any ESP32, including the C3.
// Wiring: UART TX/RX, RESET and SYS_CTRL pins below; power-on in powerOn().
// Commands end with CR LF; replies are "OK"/"ERROR"; events are
// "+NAME=param,..." lines (+A2DPSTAT, +PLAYSTAT, +TRACKINFO, +HFPSTAT, ...).
#include "output.h"

#ifndef FSC_TX_PIN
#define FSC_TX_PIN 7  // ESP32 TX -> module BT_RX
#endif
#ifndef FSC_RX_PIN
#define FSC_RX_PIN 6  // ESP32 RX <- module BT_TX
#endif
#ifndef FSC_RESET_PIN
#define FSC_RESET_PIN 10
#endif
#ifndef FSC_SYSCTRL_PIN
#define FSC_SYSCTRL_PIN 3
#endif
#ifndef FSC_BAUD
#define FSC_BAUD 115200
#endif

namespace {
HardwareSerial &g_fsc = Serial1;
volatile bool g_connected = false;
volatile bool g_playing = false;

const char *kA2dpStates[] = {"unsupported", "standby", "connecting", "connected", "streaming"};
const char *kCallStates[] = {"unsupported", "standby", "connecting", "connected",
                             "outgoing call", "incoming call", "active call"};

void send(const char *cmd) {
    g_fsc.print(cmd);
    g_fsc.print("\r\n");
}

// Returns the text after "prefix" if line starts with it, else nullptr.
const char *after(const char *line, const char *prefix) {
    size_t n = strlen(prefix);
    return strncmp(line, prefix, n) == 0 ? line + n : nullptr;
}

void handleLine(const char *line) {
    const char *p;
    if ((p = after(line, "+A2DPSTAT="))) {
        int s = atoi(p);
        bool connected = s >= 3;
        if (connected != g_connected)
            Serial.printf("FSC: phone %s\n", connected ? "connected" : "disconnected");
        g_connected = connected;
        if (s < 4) g_playing = false;
        if (s >= 0 && s <= 4) Serial.printf("FSC: A2DP %s\n", kA2dpStates[s]);
    } else if ((p = after(line, "+PLAYSTAT="))) {
        g_playing = atoi(p) == 1;
    } else if ((p = after(line, "+TRACKINFO="))) {
        Serial.printf("FSC: track %s\n", p);  // title,artist,album
    } else if ((p = after(line, "+HFPSTAT="))) {
        int s = atoi(p);
        if (s >= 0 && s <= 6) Serial.printf("FSC: HFP %s\n", kCallStates[s]);
    } else if ((p = after(line, "+HFPCID="))) {
        Serial.printf("FSC: call %s\n", p);
    }
}

// Reads lines; returns true if "expect" was seen before timeoutMs.
bool readUntil(const char *expect, uint32_t timeoutMs, char *reply = nullptr, size_t replyLen = 0) {
    static char buf[160];
    size_t n = 0;
    uint32_t start = millis();
    while (millis() - start < timeoutMs) {
        while (g_fsc.available()) {
            char c = (char)g_fsc.read();
            if (c != '\r' && c != '\n') {
                if (n < sizeof(buf) - 1) buf[n++] = c;
                continue;
            }
            if (!n) continue;
            buf[n] = 0;
            n = 0;
            if (reply && after(buf, "+")) strlcpy(reply, buf, replyLen);
            if (strcmp(buf, expect) == 0) return true;
            if (strcmp(buf, "ERROR") == 0) return false;
            handleLine(buf);
        }
        delay(5);
    }
    return false;
}

void rxTask(void *) {
    char buf[160];
    size_t n = 0;
    for (;;) {
        while (g_fsc.available()) {
            char c = (char)g_fsc.read();
            if (c == '\r' || c == '\n') {
                if (n) {
                    buf[n] = 0;
                    handleLine(buf);
                    n = 0;
                }
            } else if (n < sizeof(buf) - 1) {
                buf[n++] = c;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// Datasheet: SYS_CTRL low >= 100 ms after power-up, then high >= 100 ms.
void powerOn() {
    pinMode(FSC_RESET_PIN, INPUT);  // released: the module has a pull-up
    pinMode(FSC_SYSCTRL_PIN, OUTPUT);
    digitalWrite(FSC_SYSCTRL_PIN, LOW);
    delay(150);
    digitalWrite(FSC_SYSCTRL_PIN, HIGH);
    delay(150);
}

bool waitReady() {
    for (int i = 0; i < 20; i++) {
        send("AT");
        if (readUntil("OK", 250)) return true;
    }
    return false;
}
}  // namespace

void outputBegin(const char *deviceName) {
    char name[32];
    strlcpy(name, deviceName, sizeof(name));

    g_fsc.begin(FSC_BAUD, SERIAL_8N1, FSC_RX_PIN, FSC_TX_PIN);
    powerOn();
    if (!waitReady()) {
        Serial.println("FSC: module not responding (check wiring / power)");
    } else {
        // Only write the name when it differs (it's stored in module flash).
        char reply[64] = "";
        send("AT+NAME");
        readUntil("OK", 500, reply, sizeof(reply));
        if (strcmp(reply + (after(reply, "+NAME=") ? 6 : 0), name) != 0) {
            char cmd[48];
            snprintf(cmd, sizeof(cmd), "AT+NAME=%s,0", name);  // ,0 = no MAC suffix
            send(cmd);
            readUntil("OK", 500);
        }
        send("AT+AVRCPCFG=1");  // track info on change, no progress events
        readUntil("OK", 500);
        send("AT+STAT");
        readUntil("OK", 500);
        Serial.printf("FSC: started as \"%s\"\n", name);
    }
    xTaskCreate(rxTask, "fsc_rx", 3072, nullptr, 1, nullptr);
}

void outputLoop(uint32_t) {}
bool outputConnected() { return g_connected; }

void outputSend(Action a) {
    switch (a) {
        case Action::Next: send("AT+FORWARD"); break;
        case Action::Prev: send("AT+BACKWARD"); break;
        case Action::PlayPause: send("AT+PLAYPAUSE"); break;
        // The module only has a toggle: use it when the state differs.
        case Action::Play: if (!g_playing) send("AT+PLAYPAUSE"); break;
        case Action::Pause: if (g_playing) send("AT+PLAYPAUSE"); break;
    }
}

const char *outputName() { return "FSC AT"; }
const char *outputKind() { return "Audio"; }

uint8_t outputFeatures() { return 0; }
void outputSeek(bool, bool) {}
void outputSetEq(uint8_t) {}
void outputSetAutoPlay(bool) {}
void outputSetPlayer(bool) {}
NowPlaying outputNowPlaying() { return {}; }
bool outputForgetPhones() { return false; }
