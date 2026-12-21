#include "settings.h"
#include <Preferences.h>
#include "vehicle/active_car.h"
#include "output/output.h"

// Optional build default, used as-is: #define BT_NAME "..." in include/secrets.h.
#if __has_include("secrets.h")
#include "secrets.h"
#endif

namespace {
constexpr const char *kNs = "bridge";
char g_btName[kBtNameMax + 1] = "";
char g_default[kBtNameMax + 1] = "";
char g_apName[kApNameMax + 1] = "";
uint8_t g_eq = 0;
bool g_autoPlay = false;
bool g_player = false;
bool g_showRaw = false;
uint8_t g_theme = 0;
constexpr uint8_t kDefaultLayout = 1;  // Big focus
uint8_t g_layout = kDefaultLayout;
uint8_t g_maps = 0;

// Trimmed, printable ASCII, at most maxLen chars ("" allowed).
bool cleanName(const String &in, size_t maxLen, String &out) {
    out = in;
    out.trim();
    if (out.length() > maxLen) return false;
    for (size_t i = 0; i < out.length(); ++i) {
        if (out[i] < 0x20 || out[i] > 0x7E) return false;
    }
    return true;
}

// Saves s under key ("" removes it, so the build default applies again).
bool saveString(const char *key, const String &s) {
    Preferences p;
    if (!p.begin(kNs, false)) return false;
    const bool ok = s.isEmpty() ? (!p.isKey(key) || p.remove(key)) : p.putString(key, s) > 0;
    p.end();
    return ok;
}

bool saveChoice(const char *key, uint8_t &current, uint8_t value, uint8_t count) {
    if (value >= count) return false;
    if (value == current) return true;
    Preferences p;
    if (!p.begin(kNs, false)) return false;
    const bool ok = p.putUChar(key, value) > 0;
    p.end();
    if (ok) current = value;
    return ok;
}

bool saveFlag(const char *key, bool &current, bool value) {
    if (value == current) return true;
    Preferences p;
    if (!p.begin(kNs, false)) return false;
    const bool ok = p.putBool(key, value) > 0;
    p.end();
    if (ok) current = value;
    return ok;
}
}  // namespace

void settingsBegin() {
    Preferences p;
    // Read-only open fails until the first save; defaults then apply.
    if (!p.begin(kNs, true)) return;
    p.getString("btName", g_btName, sizeof(g_btName));
    p.getString("apName", g_apName, sizeof(g_apName));
    g_eq = p.getUChar("eq", 0);
    if (g_eq >= kEqCount) g_eq = 0;
    g_autoPlay = p.getBool("autoPlay", false);
    g_player = p.getBool("player", false);
    g_showRaw = p.getBool("showRaw", false);
    g_theme = p.getUChar("theme", 0);
    if (g_theme >= kThemeCount) g_theme = 0;
    g_layout = p.getUChar("layout", kDefaultLayout);
    if (g_layout >= kLayoutCount) g_layout = kDefaultLayout;
    g_maps = p.getUChar("maps", 0);
    if (g_maps >= kMapsCount) g_maps = 0;
    p.end();
}

const char *settingsBtName() {
    if (g_btName[0]) return g_btName;
#ifdef BT_NAME
    return BT_NAME;
#endif
    if (!g_default[0]) snprintf(g_default, sizeof(g_default), "%s %s", carDeviceName(), outputKind());
    return g_default;
}

bool settingsSetBtName(const String &name) {
    String n;
    if (!cleanName(name, kBtNameMax, n)) return false;
    if (n == g_btName) return true;
    if (!saveString("btName", n)) return false;
    strlcpy(g_btName, n.c_str(), sizeof(g_btName));
    return true;
}

const char *settingsApName() {
    if (g_apName[0]) return g_apName;
#ifdef AP_SSID
    return AP_SSID;
#else
    return "Car Audio";
#endif
}

bool settingsSetApName(const String &name) {
    String n;
    if (!cleanName(name, kApNameMax, n)) return false;
    if (n == g_apName) return true;
    if (!saveString("apName", n)) return false;
    strlcpy(g_apName, n.c_str(), sizeof(g_apName));
    return true;
}

uint8_t settingsEq() { return g_eq; }

bool settingsSetEq(uint8_t preset) { return saveChoice("eq", g_eq, preset, kEqCount); }

bool settingsAutoPlay() { return g_autoPlay; }

bool settingsSetAutoPlay(bool on) { return saveFlag("autoPlay", g_autoPlay, on); }

bool settingsPlayer() { return g_player; }

bool settingsSetPlayer(bool on) { return saveFlag("player", g_player, on); }

bool settingsShowRaw() { return g_showRaw; }

bool settingsSetShowRaw(bool on) { return saveFlag("showRaw", g_showRaw, on); }

uint8_t settingsTheme() { return g_theme; }

bool settingsSetTheme(uint8_t theme) { return saveChoice("theme", g_theme, theme, kThemeCount); }

uint8_t settingsLayout() { return g_layout; }

bool settingsSetLayout(uint8_t layout) { return saveChoice("layout", g_layout, layout, kLayoutCount); }

uint8_t settingsMaps() { return g_maps; }

bool settingsSetMaps(uint8_t app) { return saveChoice("maps", g_maps, app, kMapsCount); }
