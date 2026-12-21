// Classic ESP32 (WROOM-32): Bluetooth A2DP sink -> I2S -> PCM5102 -> AUX.
// Buttons go back to the phone as AVRCP commands over the same connection.
#include "output.h"
#include "reconnect.h"
#include <Preferences.h>
#include <mutex>
#include "eq_stream.h"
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
using Address = PhoneReconnect::Address;
PhoneReconnect g_retry;
std::mutex g_phoneLock;
bool g_ready = false;
bool g_loaded = false;
bool g_dirty = false;

Address addressOf(const esp_bd_addr_t bda) {
    Address address;
    memcpy(address.data(), bda, address.size());
    return address;
}

void loadPhones() {
    PhoneReconnect::History saved{};
    Preferences p;
    if (p.begin("connected_bda", true)) {
        // Migrate the single address saved by ESP32-A2DP.
        if (p.getBytesLength("recent") == sizeof(saved))
            p.getBytes("recent", saved.data(), sizeof(saved));
        else if (p.getBytesLength("last_bda") == saved[0].size())
            p.getBytes("last_bda", saved[0].data(), saved[0].size());
        p.end();
    }

    esp_bd_addr_t bonds[CONFIG_BT_SMP_MAX_BONDS];
    int count = CONFIG_BT_SMP_MAX_BONDS;
    if (esp_bt_gap_get_bond_device_list(&count, bonds) != ESP_OK) return;
    for (const auto &phone : saved) {
        for (int i = 0; i < count; ++i) {
            if (phone == addressOf(bonds[i])) g_retry.append(phone);
        }
    }
    for (int i = 0; i < count; ++i) g_retry.append(addressOf(bonds[i]));
    g_dirty = g_retry.history() != saved;
}

bool savePhones() {
    Preferences p;
    if (!p.begin("connected_bda", false)) return false;
    const auto &phones = g_retry.history();
    const bool ok = p.putBytes("recent", phones.data(), sizeof(phones)) == sizeof(phones);
    if (ok && p.isKey("last_bda")) p.remove("last_bda");
    p.end();
    return ok;
}

constexpr uint8_t kTrackFields = ESP_AVRC_MD_ATTR_TITLE | ESP_AVRC_MD_ATTR_ARTIST;
std::mutex g_trackLock;
NowPlaying g_track{};
bool g_hasPlaybackStatus = false;
bool g_statusPending = false;
uint32_t g_lastStatusRequest = 0;
bool g_player = false;

void clearTrackLocked() {
    g_track = {};
    g_hasPlaybackStatus = false;
    g_statusPending = false;
    g_lastStatusRequest = 0;
}

void onPlaybackStatus(esp_avrc_playback_stat_t status, bool response = false) {
    std::lock_guard<std::mutex> lock(g_trackLock);
    // A newer notification or stream transition supersedes an outstanding query.
    if (!g_track.ready || (response && !g_statusPending)) return;
    g_statusPending = false;
    g_hasPlaybackStatus = status != ESP_AVRC_PLAYBACK_ERROR;
    g_track.playing = status == ESP_AVRC_PLAYBACK_PLAYING ||
                      status == ESP_AVRC_PLAYBACK_FWD_SEEK || status == ESP_AVRC_PLAYBACK_REV_SEEK;
}

void onMetadata(uint8_t id, const uint8_t *text) {
    std::lock_guard<std::mutex> lock(g_trackLock);
    if (!g_player || !g_track.ready || !text) return;
    const char *value = reinterpret_cast<const char *>(text);
    if (id == ESP_AVRC_MD_ATTR_TITLE) strlcpy(g_track.title, value, sizeof(g_track.title));
    if (id == ESP_AVRC_MD_ATTR_ARTIST) strlcpy(g_track.artist, value, sizeof(g_track.artist));
}

class BridgeSink : public BluetoothA2DPSink {
   public:
    using BluetoothA2DPSink::BluetoothA2DPSink;

   protected:
    void app_rc_ct_callback(esp_avrc_ct_cb_event_t event, esp_avrc_ct_cb_param_t *param) override {
        if (event == ESP_AVRC_CT_PLAY_STATUS_RSP_EVT) {
            onPlaybackStatus(param->play_status_rsp.play_status, true);
            return;
        }
        BluetoothA2DPSink::app_rc_ct_callback(event, param);
    }

    void av_new_track() override {
        {
            std::lock_guard<std::mutex> lock(g_trackLock);
            g_track.title[0] = g_track.artist[0] = 0;
            // An empty mask would request all attributes, even with the player off.
            set_avrc_metadata_attribute_mask(g_player ? kTrackFields : ESP_AVRC_MD_ATTR_TITLE);
        }
        BluetoothA2DPSink::av_new_track();
    }

    // The public state callback omits the peer and the disconnect reason.
    void av_hdl_a2d_evt(uint16_t event, void *param) override {
        BluetoothA2DPSink::av_hdl_a2d_evt(event, param);
        const auto &data = *static_cast<esp_a2d_cb_param_t *>(param);
        if (event == ESP_A2D_PROF_STATE_EVT && data.a2d_prof_stat.init_state == ESP_A2D_INIT_SUCCESS) {
            std::lock_guard<std::mutex> lock(g_phoneLock);
            g_ready = true;
            g_retry.start(millis());
        } else if (event == ESP_A2D_CONNECTION_STATE_EVT) {
            const auto &link = data.conn_stat;
            const Address phone = addressOf(link.remote_bda);
            std::lock_guard<std::mutex> lock(g_phoneLock);
            switch (link.state) {
                case ESP_A2D_CONNECTION_STATE_CONNECTING: g_retry.connecting(phone); break;
                case ESP_A2D_CONNECTION_STATE_CONNECTED:
                    if (g_retry.connected(phone)) g_dirty = true;
                    break;
                case ESP_A2D_CONNECTION_STATE_DISCONNECTED:
                    g_retry.disconnected(phone, link.disc_rsn == ESP_A2D_DISC_RSN_NORMAL, millis());
                    break;
                default: break;
            }
        }
    }
};

// Built on first use: as globals they could be constructed before
// audio-tools' allocator (static init order) and crash at boot.
struct Audio {
    I2SStream i2s;
    EqStream eq{i2s};
    BridgeSink a2dp{eq};
};

Audio &audio() {
    static Audio a;
    return a;
}

volatile bool g_playing = false;
volatile bool g_connected = false;
volatile bool g_autoPlay = false;
TimerHandle_t g_autoPlayTimer = nullptr;

// Phones usually don't resume by themselves after reconnecting: wait until
// AVRCP has settled, then press Play unless music already runs.
void autoPlayFire(TimerHandle_t) {
    if (g_autoPlay && g_connected && !g_playing) {
        Serial.println("A2DP: auto-play");
        audio().a2dp.play();
    }
}

void onAvrcConnected(bool connected) {
    {
        std::lock_guard<std::mutex> lock(g_trackLock);
        if (!connected) clearTrackLocked();
        g_track.ready = connected;
    }
    if (connected && g_autoPlay && g_autoPlayTimer) xTimerStart(g_autoPlayTimer, 0);
}

void onAudioState(esp_a2d_audio_state_t state, void *) {
    std::lock_guard<std::mutex> lock(g_trackLock);
    const bool started = state == ESP_A2D_AUDIO_STATE_STARTED;
    if (started != g_playing) {
        g_hasPlaybackStatus = false;
        g_statusPending = false;
        g_playing = started;
    }
}

void onConnState(esp_a2d_connection_state_t state, void *) {
    static const char *const kNames[] = {"disconnected", "connecting", "phone connected",
                                         "disconnecting"};
    g_connected = (state == ESP_A2D_CONNECTION_STATE_CONNECTED);
    if (state == ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
        std::lock_guard<std::mutex> lock(g_trackLock);
        g_playing = false;
        clearTrackLocked();
    }
    Serial.printf("A2DP: %s\n", state < 4 ? kNames[state] : "?");
}
}  // namespace

void outputBegin(const char *deviceName) {
    static char name[32];
    strlcpy(name, deviceName, sizeof(name));
    auto &out = audio();
    auto cfg = out.i2s.defaultConfig(TX_MODE);
    cfg.pin_bck = I2S_BCK_PIN;
    cfg.pin_ws = I2S_WS_PIN;
    cfg.pin_data = I2S_DATA_PIN;
    cfg.buffer_count = 6;
    out.i2s.begin(cfg);

    out.a2dp.set_on_audio_state_changed(onAudioState);
    out.a2dp.set_on_connection_state_changed(onConnState);
    out.a2dp.set_avrc_connection_state_callback(onAvrcConnected);
    out.a2dp.set_avrc_rn_playstatus_callback([](esp_avrc_playback_stat_t s) { onPlaybackStatus(s); });
    out.a2dp.set_avrc_metadata_callback(onMetadata);
    g_autoPlayTimer = xTimerCreate("autoplay", pdMS_TO_TICKS(1500), pdFALSE, nullptr, autoPlayFire);
    out.a2dp.set_auto_reconnect(false);  // outputLoop owns retries across multiple phones
    // Arduino would start the controller in dual mode (BLE + Classic). A2DP only
    // needs Classic; returning the BLE controller memory leaves Wi-Fi enough
    // heap to work alongside Bluetooth.
    if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_IDLE) {
        esp_bt_controller_mem_release(ESP_BT_MODE_BLE);
        esp_bt_controller_config_t bt = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
        bt.mode = ESP_BT_MODE_CLASSIC_BT;
        if (esp_bt_controller_init(&bt) != ESP_OK ||
            esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT) != ESP_OK) {
            Serial.println("BT: Classic-only start failed");
        }
    }
    out.a2dp.start(name);
    Serial.printf("A2DP sink started as \"%s\"\n", name);
}

void outputLoop(uint32_t now) {
    std::unique_lock<std::mutex> lock(g_phoneLock, std::try_to_lock);
    if (!lock || !g_ready) return;
    if (!g_loaded) {
        loadPhones();
        g_loaded = true;
    }
    if (g_dirty) {
        if (!savePhones()) Serial.println("A2DP: could not save phone order");
        g_dirty = false;
    }
    if (g_connected) return;
    auto expired = g_retry.expired(now);
    if (expired != Address{}) {
        esp_a2d_sink_disconnect(expired.data());
        return;
    }
    auto phone = g_retry.dial(now);
    if (phone != Address{} && !audio().a2dp.connect_to(phone.data()))
        g_retry.disconnected(phone, false, now);
}

bool outputConnected() { return g_connected && audio().a2dp.is_connected(); }

void outputSend(Action a) {
    switch (a) {
        case Action::Next: audio().a2dp.next(); break;
        case Action::Prev: audio().a2dp.previous(); break;
        case Action::PlayPause:
            if (g_playing) audio().a2dp.pause(); else audio().a2dp.play();
            break;
        case Action::Play: audio().a2dp.play(); break;
        case Action::Pause: audio().a2dp.pause(); break;
    }
}

const char *outputName() { return "AVRCP"; }
const char *outputKind() { return "Audio"; }

uint8_t outputFeatures() { return kOutEq | kOutAutoPlay | kOutForget | kOutPlayer | kOutSeek; }

void outputSeek(bool forward, bool pressed) {
    // The library's fast_forward()/rewind() send a 100 ms tap, not a held key.
    const auto key = forward ? ESP_AVRC_PT_CMD_FAST_FORWARD : ESP_AVRC_PT_CMD_REWIND;
    const auto state = pressed ? ESP_AVRC_PT_CMD_STATE_PRESSED : ESP_AVRC_PT_CMD_STATE_RELEASED;
    if (esp_avrc_ct_send_passthrough_cmd(pressed ? 5 : 6, key, state) != ESP_OK)
        Serial.println("AVRCP: seek command failed");
}

void outputSetPlayer(bool on) {
    std::lock_guard<std::mutex> lock(g_trackLock);
    if (on == g_player) return;
    g_player = on;
    g_track.title[0] = g_track.artist[0] = 0;
    if (on && g_track.ready) esp_avrc_ct_send_metadata_cmd(APP_RC_CT_TL_GET_META_DATA, kTrackFields);
}

NowPlaying outputNowPlaying() {
    std::unique_lock<std::mutex> lock(g_trackLock);
    NowPlaying track = g_track;
    if (!g_hasPlaybackStatus) track.playing = g_playing;
    // Paused phones can stream silence. Confirm a disagreement instead of
    // treating every active stream as music or trusting a missed notification.
    const uint32_t now = millis();
    if (track.ready && track.playing != g_playing && now - g_lastStatusRequest >= 3000) {
        g_lastStatusRequest = now;
        g_statusPending = true;
        lock.unlock();
        if (esp_avrc_ct_send_get_play_status_cmd(7) != ESP_OK) {
            lock.lock();
            g_statusPending = false;
        }
    }
    return track;
}

void outputSetEq(uint8_t preset) { audio().eq.setPreset(preset); }

void outputSetAutoPlay(bool on) { g_autoPlay = on; }

bool outputForgetPhones() {
    std::lock_guard<std::mutex> lock(g_phoneLock);
    auto active = g_retry.active();
    g_retry = {};
    g_loaded = true;
    g_dirty = false;
    if (active != Address{}) esp_a2d_sink_disconnect(active.data());
    const bool cleared = savePhones();
    const int n = esp_bt_gap_get_bond_device_num();
    if (n <= 0) return cleared && n == 0;
    esp_bd_addr_t *list = new esp_bd_addr_t[n];
    int count = n;
    bool ok = esp_bt_gap_get_bond_device_list(&count, list) == ESP_OK;
    for (int i = 0; ok && i < count; ++i) ok = esp_bt_gap_remove_bond_device(list[i]) == ESP_OK;
    delete[] list;
    Serial.printf("A2DP: forgot %d phone(s)\n", count);
    return ok && cleared;
}
