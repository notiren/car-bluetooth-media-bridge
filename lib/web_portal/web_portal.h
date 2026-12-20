#pragma once
// Wi-Fi access point + web server + OTA firmware update that can be switched
// on and off at runtime. Projects add their own pages via portalServer().
//
// The AP offers no default gateway, so a phone keeps mobile data for the
// internet and only reaches 192.168.4.x over this network.
//
// Built-in routes: /update (OTA, user "admin"), /version.
//
// Wi-Fi and the server run in their own task, so a stalled phone never blocks
// the caller. Route handlers run in that task: guard data shared with loop().
#include <Arduino.h>
#include <WebServer.h>

struct PortalConfig {
    const char *ssid;
    const char *password;     // "" = open network
    const char *otaPassword;  // /update, user "admin"
    const char *version;      // shown on /update
    uint32_t idleOffMs;       // Wi-Fi off after this long unused, 0 = never
};

// Registers the routes and starts the portal task; Wi-Fi stays off until
// portalOn(). On/off/toggle are requests, applied by the task within ~50 ms.
void portalBegin(const PortalConfig &cfg);
void portalOn();
void portalOff(const char *why);
void portalToggle();
bool portalIsOn();
// Call from request handlers: counts as use for the idle timer.
void portalTouch();

WebServer &portalServer();
void portalSendJson(const String &json);
