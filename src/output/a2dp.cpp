// Classic ESP32 (WROOM-32): Bluetooth A2DP sink -> I2S -> PCM5102 -> AUX.
// Buttons go back to the phone as AVRCP commands over the same connection.
#include "output.h"
#include "AudioTools.h"
#include "BluetoothA2DPSink.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "output/a2dp.cpp needs a classic ESP32: ESP32-S3/C3 have no Bluetooth Classic (A2DP)."
#endif

#ifndef I2S_BCK_PIN
#define I2S_BCK_PIN 26
#endif
#ifndef I2S_WS_PIN
#define I2S_WS_PIN 25
#endif
#ifndef I2S_DATA_PIN
#define I2S_DATA_PIN 33
#endif

namespace {
I2SStream g_i2s;
BluetoothA2DPSink g_a2dp(g_i2s);
volatile bool g_playing = false;
volatile bool g_connected = false;

void onAudioState(esp_a2d_audio_state_t state, void *) {
    g_playing = (state == ESP_A2D_AUDIO_STATE_STARTED);
}

void onConnState(esp_a2d_connection_state_t state, void *) {
    g_connected = (state == ESP_A2D_CONNECTION_STATE_CONNECTED);
    Serial.printf("A2DP: %s\n", g_connected ? "phone connected" : "disconnected");
}
}  // namespace

void outputBegin(const char *deviceName) {
    static char name[32];
    strlcpy(name, deviceName, sizeof(name));
    auto cfg = g_i2s.defaultConfig(TX_MODE);
    cfg.pin_bck = I2S_BCK_PIN;
    cfg.pin_ws = I2S_WS_PIN;
    cfg.pin_data = I2S_DATA_PIN;
    g_i2s.begin(cfg);

    g_a2dp.set_on_audio_state_changed(onAudioState);
    g_a2dp.set_on_connection_state_changed(onConnState);
    g_a2dp.set_auto_reconnect(true);
    g_a2dp.start(name);
    Serial.printf("A2DP sink started as \"%s\"\n", name);
}

bool outputConnected() { return g_connected && g_a2dp.is_connected(); }

void outputSend(Action a) {
    switch (a) {
        case Action::Next: g_a2dp.next(); break;
        case Action::Prev: g_a2dp.previous(); break;
        case Action::PlayPause:
            if (g_playing) g_a2dp.pause(); else g_a2dp.play();
            break;
        case Action::Play: g_a2dp.play(); break;
        case Action::Pause: g_a2dp.pause(); break;
    }
}

const char *outputName() { return "AVRCP"; }
const char *outputKind() { return "Audio"; }
