#include "dashboard.h"

#if ENABLE_DASHBOARD
#include <WiFi.h>
#include <mutex>
#include "can_sniffer.h"
#include "car_dash.h"
#include "dashboard_page.h"
#include "settings_page.h"
#include "output/output.h"
#include "settings.h"
#include "watchdog.h"
#include "web_portal.h"

#if !__has_include("secrets.h")
#error "include/secrets.h missing: copy include/secrets.example.h to include/secrets.h and set your passwords (or build with -DENABLE_DASHBOARD=0)."
#endif
#include "secrets.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif
#ifndef DASH_WIFI_AT_BOOT
#define DASH_WIFI_AT_BOOT 0  // 1 = Wi-Fi on at power-up (testing)
#endif
#ifndef DASH_SNIFFER
#define DASH_SNIFFER 0  // 1 = CAN sniffer page (/can), ~9 KB RAM; on in the sniff env
#endif
#if DASH_SNIFFER
#define DASH_SNIFFER_JSON "true"
#else
#define DASH_SNIFFER_JSON "false"
#endif

static_assert(sizeof(AP_PASSWORD) == 1 || sizeof(AP_PASSWORD) >= 9,
              "AP_PASSWORD must be empty (open network) or at least 8 characters");
static_assert(sizeof(OTA_PASSWORD) >= 9, "OTA_PASSWORD needs at least 8 characters");

namespace {
// Order must match the body.t<n> classes in dashboard_page.h.
constexpr uint32_t kIdleOffMs = 10UL * 60 * 1000;

struct DashboardState {
    CarDash dash;
    const char *btnName = nullptr;
    uint32_t btnMs = 0;
    uint32_t fps = 0;
};

DashboardState g_state;
std::mutex g_stateLock;

// The portal task must not hold the lock while building or sending JSON.
DashboardState snapshot() {
    std::lock_guard<std::mutex> lock(g_stateLock);
    return g_state;
}

int32_t ageOf(uint32_t stampMs, bool valid, uint32_t now) {
    return valid ? (int32_t)(now - stampMs) : -1;
}

void addNum(String &j, const char *key, float v) {
    j += ",\"";
    j += key;
    j += "\":";
    j += String(v, 2);
}

bool playerEnabled() { return (outputFeatures() & kOutPlayer) && settingsPlayer(); }

void addTrackText(String &j, const char *text) {
    j += '"';
    for (; *text; ++text) {
        if (*text == '"' || *text == '\\') j += '\\';
        j += (uint8_t)*text < 0x20 ? ' ' : *text;
    }
    j += '"';
}

void handleMedia() {
    WebServer &srv = portalServer();
    if (!playerEnabled()) return srv.send(404, "text/plain", "Player disabled");
    if (!outputConnected() || !outputNowPlaying().ready)
        return srv.send(409, "text/plain", "Phone not ready");
    const String cmd = srv.arg("cmd");
    Action action;
    if (cmd == "prev") action = Action::Prev;
    else if (cmd == "next") action = Action::Next;
    else if (cmd == "toggle") action = Action::PlayPause;
    else return srv.send(400, "text/plain", "Unknown command");
    portalTouch();
    outputSend(action);
    srv.send(204, "text/plain", "");
}

// /api: dashboard values and status. Labels, units and gauge ranges only
// with ?m=1 (the page asks once), to keep the poll small.
void handleApi() {
    const auto state = snapshot();
    const CarDash &dash = state.dash;
    const uint32_t now = millis();
    portalTouch();
    String j;
    const bool player = playerEnabled();
    j.reserve(player ? 1600 : 1200);
    j += "{\"ver\":\"" FW_VERSION "\",\"reset\":\"";
    j += resetReasonName();
    j += "\",\"resetFault\":";
    j += resetWasFault() ? "true" : "false";
    j += ",\"sniffer\":" DASH_SNIFFER_JSON ",\"clients\":";
    j += WiFi.softAPgetStationNum();
    j += ",\"phone\":";
    j += outputConnected() ? "true" : "false";
    if (player) {
        const NowPlaying track = outputNowPlaying();
        j += ",\"player\":{\"title\":";
        addTrackText(j, track.title);
        j += ",\"artist\":";
        addTrackText(j, track.artist);
        j += track.ready ? ",\"ready\":true" : ",\"ready\":false";
        j += track.playing ? ",\"playing\":true}" : ",\"playing\":false}";
    }
    j += ",\"fps\":";
    j += state.fps;
    j += ",\"canAge\":";
    j += ageOf(dash.lastFrameMs(), dash.totalFrames() > 0, now);
    j += ",\"btn\":";
    if (state.btnName) {
        j += '"';
        j += state.btnName;
        j += '"';
    } else {
        j += "null";
    }
    j += ",\"btnAge\":";
    j += ageOf(state.btnMs, state.btnName != nullptr, now);
    const bool meta = portalServer().hasArg("m");
    if (meta) {
        j += ",\"m\":1,\"maps\":";
        j += settingsMaps();
    }
    j += ",\"theme\":";
    j += settingsTheme();
    j += ",\"layout\":";
    j += settingsLayout();
    const bool raw = settingsShowRaw();
    j += raw ? ",\"raw\":true" : ",\"raw\":false";
    j += ",\"f\":[";
    for (uint8_t i = 0; i < dash.fieldCount(); ++i) {
        const Field &fd = dash.field(i);
        const DashValue &v = dash.value(i);
        if (i) j += ',';
        j += "{\"k\":";
        j += i;
        if (meta) {
            j += ",\"n\":\"";
            j += fd.label;
            j += "\",\"u\":\"";
            j += fd.unit;
            j += "\",\"d\":";
            j += fd.decimals;
            const Gauge &ga = fd.gauge;
            if (ga.max > ga.min) {
                addNum(j, "lo", ga.min);
                addNum(j, "hi", ga.max);
            }
            if (ga.warnLow != 0 || ga.warnHigh != 0) {
                addNum(j, "wl", ga.warnLow);
                addNum(j, "wh", ga.warnHigh);
            }
        }
        j += ",\"v\":";
        j += v.valid ? String(v.value, (unsigned)fd.decimals) : String("null");
        j += ",\"age\":";
        j += ageOf(v.updatedMs, v.valid, now);
        if (raw) {
            char hex[9 + 8 * 3 + 1];  // "1FFFFFFF:" + " XX" x 8
            size_t pos = snprintf(hex, sizeof(hex), "%03lX:", (unsigned long)fd.canId);
            for (uint8_t b = 0; b < v.dlc; ++b) {
                pos += snprintf(hex + pos, sizeof(hex) - pos, " %02X", v.raw[b]);
            }
            j += ",\"raw\":\"";
            j += hex;
            j += '"';
        }
        j += '}';
    }
    j += "]}";
    portalSendJson(j);
}

}  // namespace

String htmlEscape(const char *s) {
    String o;
    for (; *s; ++s) {
        switch (*s) {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '"': o += "&quot;"; break;
            default: o += *s;
        }
    }
    return o;
}

void dashboardBegin() {
    portalBegin({settingsApName(), AP_PASSWORD, OTA_PASSWORD, FW_VERSION, kIdleOffMs});
    WebServer &srv = portalServer();
    srv.on("/", HTTP_GET, [] {
        WebServer &s = portalServer();
        const String name = htmlEscape(settingsApName());
        static const char kMid[] = "\"><title>";
        s.setContentLength(strlen_P(kDashHead) + 2 * name.length() + strlen(kMid) +
                           strlen_P(kDashboardPage));
        s.send(200, "text/html", "");
        s.sendContent_P(kDashHead);
        s.sendContent(name);
        s.sendContent(kMid);
        s.sendContent(name);
        s.sendContent_P(kDashboardPage);
    });
    srv.on("/api", HTTP_GET, handleApi);
    if (outputFeatures() & kOutPlayer) srv.on("/media", HTTP_POST, handleMedia);
    srv.on("/settings", HTTP_ANY, handleSettings);
#if DASH_SNIFFER
    canSnifferBegin();
#endif
#if DASH_WIFI_AT_BOOT
    portalOn();
#else
    Serial.println("WiFi: off (hold Phone 2 s or send 'w' over serial to turn on)");
#endif
}

void dashboardToggleWifi() { portalToggle(); }

bool dashboardWifiOn() { return portalIsOn(); }

void dashboardLoop() {
    static uint32_t windowMs = 0, windowFrames = 0;
    const uint32_t now = millis();
    if (now - windowMs < 1000) return;
    std::lock_guard<std::mutex> lock(g_stateLock);
    const uint32_t total = g_state.dash.totalFrames();
    g_state.fps = (total - windowFrames) * 1000 / (now - windowMs);
    windowFrames = total;
    windowMs = now;
}

void dashboardNoteFrame(const CanFrame &f, uint32_t nowMs) {
#if DASH_SNIFFER
    canSnifferNote(f, nowMs);
#endif
    std::lock_guard<std::mutex> lock(g_stateLock);
    g_state.dash.update(f, nowMs);
}

void dashboardNoteButton(const char *name) {
    std::lock_guard<std::mutex> lock(g_stateLock);
    g_state.btnName = name;
    g_state.btnMs = millis();
}

#endif  // ENABLE_DASHBOARD
