#include "can_sniffer.h"
#if DASH_SNIFFER
#include "can_id_table.h"
#include "web_portal.h"

namespace {
constexpr uint32_t kChangedWindowMs = 1000;  // highlight bytes changed this recently

CanIdTable g_table;
// The table is filled from loop() and read by the portal task.
SemaphoreHandle_t g_lock = nullptr;
// Live CAN sniffer at "/can": every seen ID with its latest bytes; bytes that
// changed in the last second are highlighted. Polls /canapi.
const char kSnifferPage[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>CAN sniffer</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{background:#000;color:#ddd;font-family:-apple-system,system-ui,sans-serif;padding:max(8px,env(safe-area-inset-top)) max(8px,env(safe-area-inset-right)) 8px max(8px,env(safe-area-inset-left))}
#t{display:flex;flex-wrap:wrap;gap:8px;align-items:center;font-size:13px;margin-bottom:8px}
#t a,#t button,#t input{background:#222;color:#ccc;border:0;border-radius:8px;padding:6px 10px;font-size:13px;text-decoration:none}
#t input{width:90px;font-family:ui-monospace,Menlo,monospace}
#t button.on{background:#2a4a7a;color:#fff}
#info{color:#777}
#bus{font:12px ui-monospace,Menlo,monospace;color:#777;margin-bottom:8px}
#bus .bad{color:#e55}
table{width:100%;border-collapse:collapse;font:13px ui-monospace,Menlo,monospace}
th{position:sticky;top:0;background:#000;color:#777;font-weight:400;text-align:left;padding:4px 6px}
td{padding:3px 6px;border-top:1px solid #151515;white-space:nowrap}
td.n{text-align:right;color:#888}
.d span{display:inline-block;width:2.3ch;margin-right:.4ch}
.d span.c{background:#7a5a10;color:#fff;border-radius:3px}
tr.old{opacity:.35}
</style></head><body>
<div id="t"><a href="/">&larr; Back</a><input id="f" placeholder="ID filter" autocapitalize="characters" autocomplete="off">
<button id="ch">changed only</button><button id="pa">pause</button><button id="rs">reset</button><span id="info"></span></div>
<div id="bus"></div>
<table><thead><tr><th>ID</th><th>Data</th><th class="n">Hz</th><th class="n">Count</th></tr></thead><tbody id="b"></tbody></table>
<script>
const b=document.getElementById("b"),info=document.getElementById("info"),f=document.getElementById("f");
let onlyCh=false,paused=false,reset=false,prev={},prevT=0;
const tog=(id,fn)=>{const el=document.getElementById(id);el.onclick=()=>{el.classList.toggle("on",fn());};};
tog("ch",()=>onlyCh=!onlyCh);
tog("pa",()=>paused=!paused);
document.getElementById("rs").onclick=()=>{reset=true;prev={};};
async function poll(){
 try{
  if(!paused||reset){
   const r=await fetch("/canapi"+(reset?"?reset=1":""),{cache:"no-store"});reset=false;
   const d=await r.json(),now=performance.now(),dt=(now-prevT)/1000,flt=f.value.trim().toUpperCase();
   let rows=[],shown=0;
   d.ids.sort((x,y)=>x[0]-y[0]);
   for(const [id,ext,hex,chg,cnt,age] of d.ids){
    const ids=id.toString(16).toUpperCase().padStart(ext?8:3,"0");
    const key=ids+(ext?"x":"");
    const hz=prev[key]!==undefined&&dt>0?Math.max(0,(cnt-prev[key])/dt):0;
    prev[key]=cnt;
    if(flt&&!ids.includes(flt))continue;
    if(onlyCh&&!chg)continue;
    let bytes="";
    for(let i=0;i<hex.length/2;i++)bytes+='<span'+(chg>>i&1?' class="c"':'')+'>'+hex.substr(i*2,2)+'</span>';
    rows.push('<tr'+(age>3000?' class="old"':'')+'><td>'+ids+'</td><td class="d">'+bytes+'</td><td class="n">'+(hz<10?hz.toFixed(1):Math.round(hz))+'</td><td class="n">'+cnt+'</td></tr>');
    shown++;
   }
   prevT=now;
   b.innerHTML=rows.join("");
   info.textContent=shown+" / "+d.ids.length+" IDs"+(d.full?" (table full)":"");
   if(d.bus){const[r,e,m]=d.bus,c=v=>v?' class="bad"':'';
    document.getElementById("bus").innerHTML='CAN <span'+c(!r)+'>'+(r?'running':'stopped')+'</span> · bus errors <span'+c(e)+'>'+e+'</span> · missed <span'+c(m)+'>'+m+'</span>';}
  }
 }catch(e){info.textContent="offline";}
 setTimeout(poll,500);
}
poll();
</script></body></html>)HTML";

// /canapi: every seen ID, bus status.
void handleCanApi() {
    WebServer &srv = portalServer();
    portalTouch();
    String j;
    xSemaphoreTake(g_lock, portMAX_DELAY);
    if (srv.hasArg("reset")) g_table.clear();
    const uint32_t now = millis();

    j.reserve(64 + g_table.size() * 48);
    j += "{\"full\":";
    j += g_table.full() ? "true" : "false";
    CanStatus st;
    if (canGetStatus(st)) {
        j += ",\"bus\":[";
        j += st.running ? "1," : "0,";
        j += st.busErrors;
        j += ',';
        j += st.missed;
        j += ']';
    }
    j += ",\"ids\":[";
    char buf[96];
    for (uint16_t i = 0; i < g_table.size(); ++i) {
        const CanIdEntry &e = g_table[i];
        uint8_t chg = 0;
        char hex[8 * 2 + 1];
        for (uint8_t b = 0; b < e.dlc; ++b) {
            snprintf(hex + b * 2, 3, "%02X", e.data[b]);
            if (e.changedMs[b] && now - e.changedMs[b] < kChangedWindowMs) chg |= 1 << b;
        }
        hex[e.dlc * 2] = 0;
        // [id, ext, data hex, changed-byte mask, count, age ms]
        snprintf(buf, sizeof(buf), "%s[%lu,%d,\"%s\",%u,%lu,%lu]", i ? "," : "",
                 (unsigned long)e.id, e.ext ? 1 : 0, hex, chg, (unsigned long)e.count,
                 (unsigned long)(now - e.lastMs));
        j += buf;
    }
    j += "]}";
    xSemaphoreGive(g_lock);
    portalSendJson(j);
}
}  // namespace

void canSnifferBegin() {
    g_lock = xSemaphoreCreateMutex();
    if (!g_lock) {
        Serial.println("!! CAN sniffer lock allocation failed");
        return;
    }
    WebServer &srv = portalServer();
    srv.on("/can", HTTP_GET, [] { portalServer().send_P(200, "text/html", kSnifferPage); });
    srv.on("/canapi", HTTP_GET, handleCanApi);
}

void canSnifferNote(const CanFrame &f, uint32_t nowMs) {
    // Never wait on the web task: skip the frame while a response is being built.
    if (!portalIsOn() || f.rtr || !g_lock || xSemaphoreTake(g_lock, 0) != pdTRUE) return;
    g_table.note(f, nowMs);
    xSemaphoreGive(g_lock);
}
#endif  // DASH_SNIFFER