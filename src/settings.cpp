#include "settings.h"
#include <Preferences.h>
#include "active_car.h"
#include "output/output.h"

// Optional build default, used as-is: #define BT_NAME "..." in include/secrets.h.
#if __has_include("secrets.h")
#include "secrets.h"
#endif

namespace {
constexpr const char *kNs = "bridge";
char g_btName[kBtNameMax + 1] = "";
char g_default[kBtNameMax + 1] = "";
}  // namespace

void settingsBegin() {
    Preferences p;
    p.begin(kNs, true);
    p.getString("btName", g_btName, sizeof(g_btName));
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
    String n = name;
    n.trim();
    if (n.length() > kBtNameMax) return false;
    for (size_t i = 0; i < n.length(); ++i) {
        if (n[i] < 0x20 || n[i] > 0x7E) return false;
    }
    Preferences p;
    if (!p.begin(kNs, false)) return false;
    const bool ok = n.isEmpty() ? (p.remove("btName"), true) : p.putString("btName", n) > 0;
    p.end();
    if (ok) strlcpy(g_btName, n.c_str(), sizeof(g_btName));
    return ok;
}
