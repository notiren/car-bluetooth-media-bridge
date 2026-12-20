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

constexpr size_t kApNameMax = 32;  // Wi-Fi SSID limit
// Wi-Fi network name: the one saved on /settings, else AP_SSID from secrets.h.
// The password always comes from secrets.h.
const char *settingsApName();
// Same rules as settingsSetBtName (1..kApNameMax chars); "" = default.
bool settingsSetApName(const String &name);

// Sound preset index (see kEqNames in output/output.h).
uint8_t settingsEq();
bool settingsSetEq(uint8_t preset);

// Send Play when a phone connects.
bool settingsAutoPlay();
bool settingsSetAutoPlay(bool on);

bool settingsPlayer();
bool settingsSetPlayer(bool on);

// Dashboard colour theme (see kThemeNames in dashboard/settings_page.cpp).
constexpr uint8_t kThemeCount = 7;
uint8_t settingsTheme();
bool settingsSetTheme(uint8_t theme);

// Dashboard layout (see kLayoutNames in dashboard/settings_page.cpp).
constexpr uint8_t kLayoutCount = 3;
uint8_t settingsLayout();
bool settingsSetLayout(uint8_t layout);

// Maps app opened by the dashboard's maps button (see kMapsNames in
// dashboard/settings_page.cpp); 0 = no button.
constexpr uint8_t kMapsCount = 4;
uint8_t settingsMaps();
bool settingsSetMaps(uint8_t app);

// Show each dashboard card's raw CAN bytes.
bool settingsShowRaw();
bool settingsSetShowRaw(bool on);
