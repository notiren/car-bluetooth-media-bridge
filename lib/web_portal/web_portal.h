#pragma once
// Wi-Fi access point + web server + OTA firmware update that can be switched
// on and off at runtime. Projects add their own pages via portalServer().
//
// The AP offers no default gateway, so a phone keeps mobile data for the
// internet and only reaches 192.168.4.x over this network.
//
// Built-in routes: /update (OTA, user "admin"), /version.
#include <Arduino.h>
#include <WebServer.h>

struct PortalConfig {
    const char *ssid;
    const char *password;     // "" = open network
    const char *otaPassword;  // /update, user "admin"
    const char *version;      // shown on /update
    uint32_t idleOffMs;       // Wi-Fi off after this long unused, 0 = never
};

// Registers the routes; Wi-Fi stays off until portalOn().
void portalBegin(const PortalConfig &cfg);
void portalOn();
void portalOff(const char *why);
void portalToggle();
bool portalIsOn();
// Call from request handlers: counts as use for the idle timer.
void portalTouch();
void portalLoop();

WebServer &portalServer();
void portalSendJson(const String &json);
