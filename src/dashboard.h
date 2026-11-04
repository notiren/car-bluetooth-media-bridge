#pragma once
// Optional Wi-Fi dashboard + OTA updates (-DENABLE_DASHBOARD=1, needs
// include/secrets.h); with 0 these functions do nothing.
//
// Wi-Fi is off at boot. Holding the Voice button for 2 s toggles it; it also
// turns off after 10 min without use. Dashboard address: http://192.168.4.1
// (/ = car values, /can = sniffer, /update = OTA).
#include "can_bus.h"
#include "car_dash.h"

#ifndef ENABLE_DASHBOARD
#define ENABLE_DASHBOARD 0
#endif

#if ENABLE_DASHBOARD
void dashboardBegin(const CarDash &dash);
void dashboardLoop();
void dashboardNoteButton(const char *name);
void dashboardToggleWifi();
bool dashboardWifiOn();
// Feed every received CAN frame (sniffer).
void dashboardNoteFrame(const CanFrame &f, uint32_t nowMs);
#else
inline void dashboardBegin(const CarDash &) {}
inline void dashboardLoop() {}
inline void dashboardNoteButton(const char *) {}
inline void dashboardToggleWifi() {}
inline bool dashboardWifiOn() { return false; }
inline void dashboardNoteFrame(const CanFrame &, uint32_t) {}
#endif
