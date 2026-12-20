#pragma once
// Optional Wi-Fi dashboard + OTA updates (-DENABLE_DASHBOARD=1, needs
// include/secrets.h); with 0 these functions do nothing.
//
// Wi-Fi is off at boot. Holding the Phone button for 2 s toggles it; it also
// turns off after 10 min without use. Dashboard address: http://192.168.4.1
// (/ = car values, /settings, /update = OTA, /can = sniffer if DASH_SNIFFER).
#include "can_bus.h"

#ifndef ENABLE_DASHBOARD
#define ENABLE_DASHBOARD 0
#endif

#if ENABLE_DASHBOARD
void dashboardBegin();
void dashboardLoop();
void dashboardNoteButton(const char *name);
void dashboardToggleWifi();
bool dashboardWifiOn();
// Feed every received frame to the dashboard and optional sniffer.
void dashboardNoteFrame(const CanFrame &f, uint32_t nowMs);
#else
inline void dashboardBegin() {}
inline void dashboardLoop() {}
inline void dashboardNoteButton(const char *) {}
inline void dashboardToggleWifi() {}
inline bool dashboardWifiOn() { return false; }
inline void dashboardNoteFrame(const CanFrame &, uint32_t) {}
#endif
