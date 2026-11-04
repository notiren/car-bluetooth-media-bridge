#pragma once
// User settings stored in flash (NVS), kept across updates.
#include <Arduino.h>

constexpr size_t kBtNameMax = 31;  // Bluetooth name buffer is 32 bytes

void settingsBegin();
// Bluetooth name, used as-is: the one saved on /settings, else BT_NAME from
// secrets.h, else "<family default> Audio" (or "Buttons" for BLE keys).
const char *settingsBtName();
// Saves a new name (trimmed, 1..kBtNameMax printable chars); "" = default.
bool settingsSetBtName(const String &name);
