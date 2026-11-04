#pragma once
#include <Arduino.h>

// Single-page dashboard served at "/". Polls /api a few times per second.
// Add to the iPhone home screen (Share -> Add to Home Screen) to open it
// full-screen like an app.
static const char kDashboardPage[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="Dash">
<meta name="theme-color" content="#000000">
<title>Dashboard</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
html,body{height:100%;background:#000;color:#eee;font-family:-apple-system,system-ui,sans-serif;-webkit-user-select:none;user-select:none}
body{display:flex;flex-direction:column;padding:max(8px,env(safe-area-inset-top)) max(8px,env(safe-area-inset-right)) max(6px,env(safe-area-inset-bottom)) max(8px,env(safe-area-inset-left))}
#g{flex:1;display:grid;grid-template-columns:repeat(4,minmax(0,1fr));grid-auto-rows:1fr;gap:8px}
@media (orientation:portrait){#g{grid-template-columns:repeat(2,minmax(0,1fr))}}
.c{background:#111;border-radius:14px;padding:8px 12px;display:flex;flex-direction:column;justify-content:space-between;min-height:0;min-width:0;overflow:hidden;transition:opacity .3s}
.c.st{opacity:.35}
.l{font-size:13px;color:#888;text-transform:uppercase;letter-spacing:.06em}
.v{font-size:min(7vw,12vh);font-weight:600;font-variant-numeric:tabular-nums;line-height:1.05;white-space:nowrap}
@media (orientation:portrait){.v{font-size:min(9vw,6vh)}}
.v small{font-size:.35em;color:#888;font-weight:400;margin-left:4px}
.r{font:11px ui-monospace,Menlo,monospace;color:#6a6;display:none;white-space:nowrap;overflow:hidden}
body.raw .r{display:block}
#s{display:flex;flex-wrap:wrap;gap:4px 14px;font-size:12px;color:#777;padding-top:6px;align-items:center}
#s b{font-weight:500;color:#aaa;font-variant-numeric:tabular-nums}
#can{display:inline-block;min-width:6ch}
#s .sp{flex:1}
#s button,#s a{text-decoration:none;background:#222;color:#aaa;border:0;border-radius:8px;padding:4px 10px;font-size:12px}
.bad{color:#e55!important}
</style></head><body>
<div id="g"></div>
<div id="s"><span>Wi-Fi <b id="net">–</b></span><span>Phone <b id="ph">–</b></span><span>CAN <b id="can">–</b></span><span>Reset <b id="rst">–</b></span><span class="sp"></span><span id="ver"></span><a href="/settings">settings</a><a href="/can">sniffer</a><a href="/update">update</a><button id="rb">raw</button></div>
<script>
const STALE=3000,g=document.getElementById("g"),cards={};
let btnCard=null;
function card(key,label){const c=document.createElement("div");c.className="c st";
c.innerHTML='<div class="l">'+label+'</div><div class="v">–</div><div class="r"></div>';g.appendChild(c);
return cards[key]={c:c,v:c.querySelector(".v"),r:c.querySelector(".r")};}
function show(k,txt,unit,stale,raw){const o=cards[k];o.v.innerHTML=txt+(unit?"<small>"+unit+"</small>":"");
o.c.classList.toggle("st",stale);if(raw!==undefined)o.r.textContent=raw;}
function render(d){
for(const f of d.f){if(!cards[f.k])card(f.k,f.n||f.k);
const stale=f.age<0||f.age>STALE;const txt=f.v===null?"–":f.v.toFixed(f.d);
show(f.k,txt,f.u,stale,"0x"+f.id+": "+(f.raw||"no frame"));}
if(!btnCard)btnCard=card("btn","Last button");
show("btn",d.btn||"–","",d.btnAge<0||d.btnAge>10000,d.btnAge<0?"":(d.btnAge/1000).toFixed(1)+" s ago");
document.title=d.car;document.getElementById("ver").textContent=d.car+" v"+d.ver;const rs=document.getElementById("rst");rs.textContent=d.reset;rs.classList.toggle("bad",d.resetFault);const net=document.getElementById("net");net.textContent="connected";net.classList.remove("bad");
const ph=document.getElementById("ph");ph.textContent=d.phone?"connected":"waiting";ph.classList.toggle("bad",!d.phone);
const can=document.getElementById("can");const ca=d.canAge<0||d.canAge>2000;
can.textContent=ca?"none":d.fps+"/s";can.classList.toggle("bad",ca);}
let busy=false;
async function poll(){if(busy)return;busy=true;const ac=new AbortController();const t=setTimeout(()=>ac.abort(),1500);
try{const r=await fetch("/api",{cache:"no-store",signal:ac.signal});render(await r.json());}
catch(e){const n=document.getElementById("net");n.textContent="offline";n.classList.add("bad");
for(const k in cards)cards[k].c.classList.add("st");}
finally{clearTimeout(t);busy=false;}}
setInterval(poll,250);poll();
document.getElementById("rb").onclick=()=>document.body.classList.toggle("raw");
let wl=null;async function wake(){try{if(navigator.wakeLock&&!wl){wl=await navigator.wakeLock.request("screen");wl.onrelease=()=>wl=null;}}catch(e){}}
document.addEventListener("visibilitychange",()=>{if(document.visibilityState==="visible")wake();});
document.addEventListener("click",wake);wake();
</script></body></html>)HTML";
