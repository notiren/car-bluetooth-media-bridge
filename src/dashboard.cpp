#include "dashboard.h"

#if ENABLE_DASHBOARD
#include <WiFi.h>
#include "can_sniffer.h"
#include "dashboard_page.h"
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

static_assert(sizeof(AP_PASSWORD) == 1 || sizeof(AP_PASSWORD) >= 9,
              "AP_PASSWORD must be empty (open network) or at least 8 characters");
static_assert(sizeof(OTA_PASSWORD) >= 9, "OTA_PASSWORD needs at least 8 characters");

namespace {
constexpr uint32_t kIdleOffMs = 10UL * 60 * 1000;

const CarDash *g_dash = nullptr;

const char *g_btnName = nullptr;
uint32_t g_btnMs = 0;

uint32_t g_fpsWindowMs = 0;
uint32_t g_fpsWindowFrames = 0;
uint32_t g_fps = 0;

int32_t ageOf(uint32_t stampMs, bool valid, uint32_t now) {
    return valid ? (int32_t)(now - stampMs) : -1;
}

// /api: dashboard values and status.
void handleApi() {
    const uint32_t now = millis();
    portalTouch();
    String j;
    j.reserve(1200);
    j += "{\"car\":\"";
    j += carName();
    j += "\",\"ver\":\"" FW_VERSION "\",\"net\":\"" AP_SSID "\",\"reset\":\"";
    j += resetReasonName();
    j += "\",\"resetFault\":";
    j += resetWasFault() ? "true" : "false";
    j += ",\"clients\":";
    j += WiFi.softAPgetStationNum();
    j += ",\"phone\":";
    j += outputConnected() ? "true" : "false";
    j += ",\"fps\":";
    j += g_fps;
    j += ",\"canAge\":";
    j += ageOf(g_dash->lastFrameMs(), g_dash->totalFrames() > 0, now);
    j += ",\"btn\":";
    if (g_btnName) {
        j += '"';
        j += g_btnName;
        j += '"';
    } else {
        j += "null";
    }
    j += ",\"btnAge\":";
    j += ageOf(g_btnMs, g_btnName != nullptr, now);
    j += ",\"f\":[";
    for (uint8_t i = 0; i < g_dash->fieldCount(); ++i) {
        const Field &fd = g_dash->field(i);
        const DashValue &v = g_dash->value(i);
        char id[9], raw[8 * 3 + 1] = "";
        snprintf(id, sizeof(id), "%03lX", (unsigned long)fd.canId);
        size_t pos = 0;
        for (uint8_t b = 0; b < v.dlc; ++b) {
            pos += snprintf(raw + pos, sizeof(raw) - pos, b ? " %02X" : "%02X", v.raw[b]);
        }
        if (i) j += ',';
        j += "{\"k\":";
        j += i;
        j += ",\"n\":\"";
        j += fd.label;
        j += "\",\"u\":\"";
        j += fd.unit;
        j += "\",\"d\":";
        j += fd.decimals;
        j += ",\"id\":\"";
        j += id;
        j += "\",\"v\":";
        j += v.valid ? String(v.value, (unsigned)fd.decimals) : String("null");
        j += ",\"age\":";
        j += ageOf(v.updatedMs, v.valid, now);
        j += ",\"raw\":\"";
        j += raw;
        j += "\"}";
    }
    j += "]}";
    portalSendJson(j);
}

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

// /settings: Bluetooth name. Saving restarts the box so Bluetooth uses it.
void handleSettings() {
    portalTouch();
    WebServer &srv = portalServer();
    String msg;
    bool restart = false;
    if (srv.method() == HTTP_POST) {
        if (settingsSetBtName(srv.arg("bt"))) {
            msg = "Saved. Restarting&hellip; reconnect the phone in a few seconds.";
            restart = true;
        } else {
            msg = "Invalid name: up to 31 plain characters (no accents or emoji).";
        }
    }
    String h;
    h.reserve(1400);
    h += F("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
           "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
           "<title>Settings</title><style>"
           "body{background:#000;color:#eee;font-family:-apple-system,system-ui,sans-serif;"
           "max-width:420px;margin:0 auto;padding:16px}"
           "label{display:block;color:#888;font-size:13px;margin:16px 0 6px}"
           "input{width:100%;box-sizing:border-box;font-size:18px;padding:10px;border-radius:10px;"
           "border:0;background:#1a1a1a;color:#eee}"
           "button,a{display:inline-block;margin-top:16px;font-size:16px;padding:10px 18px;"
           "border-radius:10px;border:0;background:#2a6;color:#fff;text-decoration:none}"
           "a{background:#222;color:#aaa;margin-left:8px}small{color:#777}p{color:#aaa}"
           "</style></head><body><h2>Settings</h2>");
    if (msg.length()) {
        h += "<p>";
        h += msg;
        h += "</p>";
    }
    h += F("<form method=\"post\"><label>Bluetooth name</label><input name=\"bt\" maxlength=\"31\" value=\"");
    h += htmlEscape(settingsBtName());
    h += F("\"><small>Shown on the phone exactly as typed. Empty = default. Car: ");
    h += htmlEscape(carName());
    h += F("</small><br><button>Save</button><a href=\"/\">Back</a></form></body></html>");
    srv.send(200, "text/html", h);
    if (restart) {
        delay(500);
        ESP.restart();
    }
}
}  // namespace

void dashboardBegin(const CarDash &dash) {
    g_dash = &dash;
    portalBegin({AP_SSID, AP_PASSWORD, OTA_PASSWORD, FW_VERSION, kIdleOffMs});
    WebServer &srv = portalServer();
    srv.on("/", HTTP_GET, [] { portalServer().send_P(200, "text/html", kDashboardPage); });
    srv.on("/api", HTTP_GET, handleApi);
    srv.on("/settings", HTTP_ANY, handleSettings);
    canSnifferBegin();
#if DASH_WIFI_AT_BOOT
    portalOn();
#else
    Serial.println("WiFi: off (hold Voice 2 s to turn on)");
#endif
}

void dashboardToggleWifi() {
    if (g_dash) portalToggle();
}

bool dashboardWifiOn() { return portalIsOn(); }

void dashboardLoop() {
    if (!g_dash) return;
    const uint32_t now = millis();
    if (now - g_fpsWindowMs >= 1000) {
        const uint32_t total = g_dash->totalFrames();
        g_fps = (total - g_fpsWindowFrames) * 1000 / (now - g_fpsWindowMs);
        g_fpsWindowFrames = total;
        g_fpsWindowMs = now;
    }
    portalLoop();
}

void dashboardNoteFrame(const CanFrame &f, uint32_t nowMs) { canSnifferNote(f, nowMs); }

void dashboardNoteButton(const char *name) {
    g_btnName = name;
    g_btnMs = millis();
}

#endif  // ENABLE_DASHBOARD
