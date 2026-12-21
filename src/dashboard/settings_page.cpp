#include "dashboard.h"

#if ENABLE_DASHBOARD
#include "settings_page.h"
#include "output/output.h"
#include "settings.h"
#include "web_portal.h"

namespace {
const char *const kThemeNames[kThemeCount] = {"Black", "BMW orange", "BMW M", "Night red",
                                              "Green LCD", "Light", "Grey"};
static_assert(sizeof(kThemeNames) / sizeof(kThemeNames[0]) == kThemeCount, "theme count");
// Order must match the g.L<n> classes in dashboard_page.h.
const char *const kLayoutNames[kLayoutCount] = {"Grid", "Big focus", "Gauges"};
static_assert(sizeof(kLayoutNames) / sizeof(kLayoutNames[0]) == kLayoutCount, "layout count");
constexpr uint8_t kLayoutOrder[kLayoutCount] = {1, 0, 2};  // Big focus first; keep saved layout IDs.
// Order must match MAPS in dashboard_page.h.
const char *const kMapsNames[kMapsCount] = {"Off", "Apple Maps", "Google Maps", "Waze"};
static_assert(sizeof(kMapsNames) / sizeof(kMapsNames[0]) == kMapsCount, "maps count");

// /settings: names, sound, auto-play, forget phones. A new Bluetooth or Wi-Fi
// name restarts the box; the rest applies immediately.
void addSelect(String &h, const char *label, const char *name, const char *const *opts,
               uint8_t count, uint8_t sel, const uint8_t *order = nullptr) {
    h += "<label>";
    h += label;
    h += "</label><select name=\"";
    h += name;
    h += "\">";
    for (uint8_t pos = 0; pos < count; ++pos) {
        const uint8_t i = order ? order[pos] : pos;
        h += "<option value=\"";
        h += i;
        h += i == sel ? "\" selected>" : "\">";
        h += opts[i];
        h += "</option>";
    }
    h += "</select>";
}

// The hidden 0 follows the checkbox, so arg() returns 1 when ticked, else 0.
void addCheck(String &h, const char *label, const char *name, bool on) {
    h += "<label class=\"ck\"><input type=\"checkbox\" name=\"";
    h += name;
    h += on ? "\" value=\"1\" checked>" : "\" value=\"1\">";
    h += label;
    h += "</label><input type=\"hidden\" name=\"";
    h += name;
    h += "\" value=\"0\">";
}

bool saveChoice(WebServer &srv, const char *name, bool (*save)(uint8_t)) {
    if (!srv.hasArg(name)) return true;
    const String value = srv.arg(name);
    if (!value.length() || value.length() > 3) return false;
    for (size_t i = 0; i < value.length(); ++i) {
        if (value[i] < '0' || value[i] > '9') return false;
    }
    const long index = value.toInt();
    return index <= UINT8_MAX && save((uint8_t)index);
}

bool saveOptions(WebServer &srv, uint8_t feat) {
    bool ok = true;
    if ((feat & kOutEq) && srv.hasArg("eq")) {
        if (saveChoice(srv, "eq", settingsSetEq)) outputSetEq(settingsEq());
        else ok = false;
    }
    if ((feat & kOutAutoPlay) && srv.hasArg("autoplay")) {
        if (settingsSetAutoPlay(srv.arg("autoplay") == "1")) outputSetAutoPlay(settingsAutoPlay());
        else ok = false;
    }
    if ((feat & kOutPlayer) && srv.hasArg("player")) {
        if (settingsSetPlayer(srv.arg("player") == "1")) outputSetPlayer(settingsPlayer());
        else ok = false;
    }
    if (srv.hasArg("raw")) ok &= settingsSetShowRaw(srv.arg("raw") == "1");
    ok &= saveChoice(srv, "theme", settingsSetTheme);
    ok &= saveChoice(srv, "layout", settingsSetLayout);
    ok &= saveChoice(srv, "maps", settingsSetMaps);
    return ok;
}

}  // namespace

void handleSettings() {
    portalTouch();
    WebServer &srv = portalServer();
    const bool panel = srv.hasArg("panel");
    const uint8_t feat = outputFeatures();
    String msg;
    bool restart = false;
    if (srv.method() == HTTP_POST && srv.arg("do") == "forget") {
        msg = outputForgetPhones() ? "All phones forgotten. Also remove the box from the phone's "
                                     "Bluetooth list, then pair again."
                                   : "Could not forget the phones.";
    } else if (srv.method() == HTTP_POST) {
        // A name may have been saved before a later write failed.
        static const String bootBt = settingsBtName(), bootAp = settingsApName();
        if (!saveOptions(srv, feat))
            msg = "Could not save all dashboard settings.";
        else if (srv.hasArg("bt") && !settingsSetBtName(srv.arg("bt")))
            msg = "Could not save Bluetooth name. Use up to 31 plain characters.";
        else if (srv.hasArg("ap") && !settingsSetApName(srv.arg("ap")))
            msg = "Could not save Wi-Fi name. Use up to 32 plain characters.";
        else {
            restart = bootBt != settingsBtName() || bootAp != settingsApName();
            // Keep the form on the phone unless names need normalization or a restart.
            if (panel && srv.hasArg("partial") && !restart && !srv.hasArg("bt") && !srv.hasArg("ap"))
                return srv.send(204, "text/plain", "");
            msg = restart ? "Saved. Restarting&hellip; reconnect in a few seconds." : "Saved.";
        }
    }
    String h;
    h.reserve(3600);
    if (!panel) {
        h += F("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
               "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
               "<title>Settings</title></head><body style=\"margin:0;background:#000\">");
    }
    h += F("<style>"
           "main{background:#000;color:#eee;font-family:-apple-system,system-ui,sans-serif;"
           "max-width:420px;margin:0 auto;padding:16px}"
           "label{display:block;color:#888;font-size:13px;margin:16px 0 6px}"
           "input,select{width:100%;box-sizing:border-box;font-size:18px;padding:10px;border-radius:10px;"
           "border:0;background:#1a1a1a;color:#eee}::placeholder{color:#666}"
           "button,a{display:inline-block;margin-top:16px;font-size:16px;padding:12px 18px;"
           "touch-action:manipulation;min-height:44px;box-sizing:border-box;"
           "border-radius:10px;border:0;background:#2a6;color:#fff;text-decoration:none}"
           "button:active,a:active{opacity:.6}"
           "a{background:#222;color:#aaa;margin-left:8px}button.warn{background:#822}"
           ".cks{display:flex;flex-wrap:wrap;gap:8px 20px;margin-top:20px}"
           "label.ck{display:flex;align-items:center;gap:8px;margin:0;color:#ccc;font-size:16px}"
           "label.ck input{width:22px;height:22px;margin:0}"
           "small{color:#777}p{color:#aaa}hr{border:0;border-top:1px solid #222;margin:24px 0 8px}"
           "</style><main><h2>Settings</h2>");
    if (msg.length()) {
        h += "<p>";
        h += msg;
        h += "</p>";
    }
    h += F("<form method=\"post\"><label>Bluetooth name</label><input name=\"bt\" maxlength=\"31\" placeholder=\"Empty = default\" value=\"");
    h += htmlEscape(settingsBtName());
    h += F("\"><label>Wi-Fi name</label><input name=\"ap\" maxlength=\"32\" placeholder=\"Empty = default\" value=\"");
    h += htmlEscape(settingsApName());
    h += F("\">");
    if (feat & kOutEq) addSelect(h, "Sound", "eq", kEqNames, kEqCount, settingsEq());
    addSelect(h, "Dashboard layout", "layout", kLayoutNames, kLayoutCount, settingsLayout(), kLayoutOrder);
    addSelect(h, "Dashboard theme", "theme", kThemeNames, kThemeCount, settingsTheme());
    addSelect(h, "Maps button", "maps", kMapsNames, kMapsCount, settingsMaps());
    h += F("<div class=\"cks\">");
    if (feat & kOutAutoPlay) addCheck(h, "Auto-play", "autoplay", settingsAutoPlay());
    if (feat & kOutPlayer) addCheck(h, "Music player", "player", settingsPlayer());
    addCheck(h, "Raw CAN bytes", "raw", settingsShowRaw());
    h += F("</div>");
    h += F("<button>Save</button><a href=\"/\">Back</a>"
           "<a href=\"/update\">Firmware update</a></form>");
    if (feat & kOutForget) {
        h += F("<hr><form method=\"post\" onsubmit=\"return confirm('Forget all paired phones?')\">"
               "<input type=\"hidden\" name=\"do\" value=\"forget\">"
               "<button class=\"warn\">Forget all phones</button></form>");
    }
    h += F("</main>");
    if (!panel) h += F("</body></html>");
    srv.sendHeader("Cache-Control", "no-store");
    srv.send(200, "text/html", h);
    if (restart) {
        delay(500);
        ESP.restart();
    }
}
#endif  // ENABLE_DASHBOARD
