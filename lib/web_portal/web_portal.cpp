#include "web_portal.h"
#include <Update.h>
#include <WiFi.h>
#include <esp_netif.h>

namespace {
PortalConfig g_cfg = {};
WebServer g_server(80);
bool g_begun = false;
volatile bool g_on = false;
volatile uint32_t g_lastUseMs = 0;
bool g_updateAuthorized = false;

// Wi-Fi and the web server live in their own task: a phone that stops reading
// mid-response can block a send for ~10 s, which must not stall the main loop
// (buttons, CAN) or trip its watchdog. Other tasks only post requests.
enum class Request : uint8_t { None, On, Off, Toggle };
volatile Request g_request = Request::None;
constexpr uint8_t kChannel = 1;
constexpr uint8_t kMaxClients = 2;
const char *volatile g_offWhy = "";
constexpr uint32_t kTaskStack = 4096;

const char kUpdatePage[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>Firmware update</title>
<style>body{background:#000;color:#eee;font-family:-apple-system,system-ui,sans-serif;max-width:420px;margin:0 auto;padding:16px}
label{display:block;color:#888;font-size:13px;margin:16px 0 6px}
input{width:100%;box-sizing:border-box;font-size:16px;padding:10px;border-radius:10px;border:0;background:#1a1a1a;color:#eee}
button,a{display:inline-block;margin-top:16px;font-size:16px;padding:10px 18px;border-radius:10px;border:0;background:#2a6;color:#fff;text-decoration:none}
button:disabled{opacity:.5}a{background:#222;color:#aaa;margin-left:8px}
p,small{color:#aaa}small{color:#777}code{color:#ccc}
progress{width:100%;height:14px;margin-top:16px;accent-color:#2a6}#m{margin-top:12px;color:#aaa}</style></head><body>
<h2>Firmware update</h2>
<p>Running <b id="cv">…</b></p>
<form id="f"><label>Firmware file</label><input type="file" id="fw" accept=".bin" required>
<small><code>firmware.bin</code> from <code>.pio/build/&lt;env&gt;/</code>. The board restarts when done.</small><br>
<button type="submit" id="go">Upload</button><a href="/settings">Back</a></form>
<progress id="p" max="100" value="0" hidden></progress><div id="m"></div>
<script>
fetch("/version").then(r=>r.text()).then(v=>document.getElementById("cv").textContent="v"+v).catch(()=>{});
const m=document.getElementById("m"),p=document.getElementById("p"),go=document.getElementById("go");
document.getElementById("f").onsubmit=e=>{
 e.preventDefault();const file=document.getElementById("fw").files[0];if(!file)return;
 const fd=new FormData();fd.append("firmware",file,file.name);
 const x=new XMLHttpRequest();x.open("POST","/update");
 x.upload.onprogress=ev=>{if(ev.lengthComputable){p.value=ev.loaded*100/ev.total;m.textContent="Uploading "+Math.round(p.value)+"%";}};
 x.onload=()=>{if(x.status===200){p.value=100;m.textContent="Done, restarting… back in 10 s";setTimeout(()=>location.href="/",10000);}
  else{m.textContent="Failed ("+x.status+"): "+x.responseText;go.disabled=false;}};
 x.onerror=()=>{m.textContent="Connection lost during upload";go.disabled=false;};
 go.disabled=true;p.hidden=false;m.textContent="Uploading…";x.send(fd);
};
</script>
</body></html>)HTML";

bool checkAuth() {
    portalTouch();
    if (g_server.authenticate("admin", g_cfg.otaPassword)) return true;
    g_server.requestAuthentication();
    return false;
}

void handleUpdateUpload() {
    HTTPUpload &up = g_server.upload();
    portalTouch();
    if (up.status == UPLOAD_FILE_START) {
        g_updateAuthorized = g_server.authenticate("admin", g_cfg.otaPassword);
        if (!g_updateAuthorized) return;
        Serial.printf("OTA: receiving %s\n", up.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
    } else if (!g_updateAuthorized) {
        return;
    } else if (up.status == UPLOAD_FILE_WRITE) {
        if (Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
    } else if (up.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.printf("OTA: %u bytes OK\n", up.totalSize);
        } else {
            Update.printError(Serial);
        }
    } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
    }
}

void handleUpdateDone() {
    if (!g_updateAuthorized) {
        g_server.requestAuthentication();
        return;
    }
    const bool ok = !Update.hasError();
    g_server.sendHeader("Connection", "close");
    g_server.send(ok ? 200 : 500, "text/plain",
                  ok ? "Update OK, restarting...\n" : "Update FAILED, see serial log\n");
    if (ok) {
        delay(500);
        ESP.restart();
    }
}

void apNoGateway() {
    esp_netif_t *ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if (!ap) return;
    uint8_t offerRouter = 0;
    esp_netif_dhcps_stop(ap);
    esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_ROUTER_SOLICITATION_ADDRESS,
                           &offerRouter, sizeof(offerRouter));
    esp_netif_dhcps_start(ap);
}

void wifiOn() {
    if (g_on) return;
#if ESP_IDF_VERSION_MAJOR >= 5
    // Use the Wi-Fi buffer counts from custom_sdkconfig (platformio.ini) instead
    // of Arduino's 32 RX buffers, which leave Bluetooth audio without memory.
    WiFi.useStaticBuffers(true);
#endif
    // Modem sleep stays on: required for Wi-Fi and Bluetooth to share the radio.
    WiFi.mode(WIFI_AP);
    WiFi.softAP(g_cfg.ssid, g_cfg.password[0] ? g_cfg.password : nullptr, kChannel, 0,
                kMaxClients);
    apNoGateway();
    // The phone is within a metre or two: low TX power, less heat.
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    g_lastUseMs = millis();
    g_server.begin();
    g_on = true;
    Serial.printf("WiFi: on, network \"%s\" at http://%s\n", g_cfg.ssid,
                  WiFi.softAPIP().toString().c_str());
}

void wifiOff(const char *why) {
    if (!g_on) return;
    g_server.stop();
    WiFi.softAPdisconnect(false);
    WiFi.mode(WIFI_OFF);
    g_on = false;
    Serial.printf("WiFi: off (%s)\n", why);
}

void portalTask(void *) {
    for (;;) {
        const Request r = __atomic_exchange_n(&g_request, Request::None, __ATOMIC_SEQ_CST);
        if (r == Request::On || (r == Request::Toggle && !g_on)) {
            wifiOn();
        } else if (r == Request::Off || (r == Request::Toggle && g_on)) {
            wifiOff(r == Request::Off ? g_offWhy : "toggled");
        }
        if (g_on) {
            if (g_cfg.idleOffMs && millis() - g_lastUseMs > g_cfg.idleOffMs &&
                !Update.isRunning()) {
                wifiOff("unused");
            } else {
                g_server.handleClient();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(g_on ? 2 : 50));
    }
}
}  // namespace

void portalBegin(const PortalConfig &cfg) {
    g_cfg = cfg;
    g_server.on("/version", HTTP_GET, [] { g_server.send(200, "text/plain", g_cfg.version); });
    g_server.on("/update", HTTP_GET, [] {
        if (checkAuth()) g_server.send_P(200, "text/html", kUpdatePage);
    });
    g_server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
    g_server.onNotFound([] { g_server.send(404, "text/plain", "not found"); });
    g_begun = xTaskCreatePinnedToCore(portalTask, "portal", kTaskStack, nullptr, 1, nullptr,
                                      ARDUINO_RUNNING_CORE) == pdPASS;
    if (!g_begun) Serial.println("WiFi: portal task start failed");
}

void portalOn() {
    if (g_begun) g_request = Request::On;
}

void portalOff(const char *why) {
    g_offWhy = why;
    if (g_begun) g_request = Request::Off;
}

void portalToggle() {
    if (g_begun) g_request = Request::Toggle;
}

bool portalIsOn() { return g_on; }

void portalTouch() { g_lastUseMs = millis(); }

WebServer &portalServer() { return g_server; }

void portalSendJson(const String &json) {
    g_server.sendHeader("Cache-Control", "no-store");
    g_server.send(200, "application/json", json);
}
