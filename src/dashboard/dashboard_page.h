#pragma once
#include <Arduino.h>

// Single-page dashboard served at "/". Polls /api every two seconds; layout and
// theme come from /settings.
// Add to the iPhone home screen (Share -> Add to Home Screen) to open it
// full-screen like an app.
// Sent as kDashHead + name + "\"><title>" + name + kDashboardPage, so the
// home-screen and tab names follow the Wi-Fi name from Settings.
static const char kDashHead[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="theme-color" content="#000000">
<meta name="apple-mobile-web-app-title" content=")HTML";
static const char kDashboardPage[] PROGMEM = R"HTML(</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
html,body{height:100%;background:var(--bg);color:var(--fg);font-family:-apple-system,system-ui,sans-serif;-webkit-user-select:none;user-select:none}
body{display:flex;flex-direction:column;padding:max(8px,env(safe-area-inset-top)) max(8px,env(safe-area-inset-right)) max(6px,env(safe-area-inset-bottom)) max(8px,env(safe-area-inset-left))}
#g{flex:1;display:grid;grid-template-columns:repeat(4,minmax(0,1fr));grid-auto-rows:1fr;gap:8px}
@media (orientation:portrait){#g{grid-template-columns:repeat(2,minmax(0,1fr))}}
.c{background:var(--card);border-radius:14px;padding:8px 12px;display:flex;flex-direction:column;justify-content:space-between;min-height:0;min-width:0;overflow:hidden;transition:opacity .3s}
.c.st{opacity:.35}
.l{font-size:13px;color:var(--lab);text-transform:uppercase;letter-spacing:.06em}
.v{font-size:min(7vw,12vh);font-weight:600;font-variant-numeric:tabular-nums;line-height:1.05;white-space:nowrap}
@media (orientation:portrait){.v{font-size:min(9vw,6vh)}}
.r{font:11px ui-monospace,Menlo,monospace;color:var(--raw);white-space:nowrap;overflow:hidden}
.v small{font-size:.35em;color:var(--lab);font-weight:400;margin-left:4px}
#s{font-size:12px;color:var(--st);padding-top:6px}
#s .row{display:flex;flex-wrap:wrap;justify-content:space-between;gap:2px 12px}
#s .row span{white-space:nowrap}
#s .bar{display:flex;align-items:center;gap:8px;margin-top:4px}
#s .bar .sp{flex:1}
#s b{font-weight:500;color:var(--sv);font-variant-numeric:tabular-nums}
#s a{text-decoration:none;background:var(--btn);color:var(--sv);border:0;border-radius:8px;padding:4px 10px;font-size:12px}
#player:not([hidden]){display:flex;align-items:center;gap:6px;margin-top:8px;padding:6px 8px 6px 12px;border-radius:14px;background:var(--card)}
#track{flex:1;min-width:0}#track>*{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#artist{color:var(--lab);font-size:13px}
#player button{border:0;border-radius:10px;background:var(--btn);color:var(--fg);font:600 14px system-ui;min-width:44px;height:44px;padding:0 8px}
#player button:disabled{opacity:.4}#player #toggle{min-width:64px;background:var(--fg);color:var(--bg)}
.bad{color:var(--bad)!important}
.c.w .v,.c.w .v small{color:var(--bad)}.c.w .ga{stroke:var(--bad)}.c.w text{fill:var(--bad)}
.L1{grid-auto-flow:dense}.L1 .big{order:-1;grid-column:span 2;grid-row:span 2}
.L1 .big .v{font-size:min(16vw,28vh)}.L1 .c:not(.big) .v{font-size:min(5vw,8vh)}
@media (orientation:portrait){.L1 .big .v{font-size:min(22vw,14vh)}}
.L2 .c{padding:6px 8px}.L2 svg{flex:1;min-height:0;width:100%}
.L2 .tr,.L2 .ga{fill:none;stroke-width:8;stroke-linecap:round}.L2 .tr{stroke:var(--btn)}.L2 .ga{stroke:var(--fg);transition:stroke-dasharray .4s}
.L2 text{fill:var(--fg);text-anchor:middle;font-weight:600;font-variant-numeric:tabular-nums}.L2 text.u{fill:var(--lab);font-weight:400}

:root{--bg:#000;--card:#111;--fg:#eee;--lab:#888;--st:#777;--sv:#aaa;--btn:#222;--raw:#6a6;--bad:#e55}
.t1{--bg:#000;--card:#120c04;--fg:#ff9a1f;--lab:#a8681c;--st:#8a5618;--sv:#ffb04a;--btn:#24180a;--raw:#c77a1a;--bad:#ff3b30}
.t2{--bg:#04060c;--card:#0c1426;--fg:#f2f5fa;--lab:#4f8fe0;--st:#6b7a94;--sv:#9ec3ff;--btn:#13203a;--raw:#4f8fe0;--bad:#e8322e}
.t3{--bg:#000;--card:#0c0000;--fg:#d02020;--lab:#801414;--st:#701010;--sv:#b01818;--btn:#1c0505;--raw:#901414;--bad:#ffb000}
.t4{--bg:#020a04;--card:#061608;--fg:#4dff7a;--lab:#2a9a48;--st:#238040;--sv:#3ad065;--btn:#0b2412;--raw:#3ad065;--bad:#ff5a3a}
.t5{--bg:#ececf0;--card:#fff;--fg:#111;--lab:#666;--st:#666;--sv:#333;--btn:#dcdce2;--raw:#2a7a3a;--bad:#d22}
.t6{--bg:#000;--card:#0b0b0b;--fg:#9a9a9a;--lab:#555;--st:#4a4a4a;--sv:#777;--btn:#161616;--raw:#5a5a5a;--bad:#a44}
</style></head><body>
<div id="g"></div>
<section id="player" hidden aria-label="Music player">
<div id="track"><strong id="title"></strong><span id="artist"></span></div>
<button data-cmd="prev" aria-label="Previous track" disabled>Prev</button>
<button id="toggle" data-cmd="toggle" disabled>Play</button>
<button data-cmd="next" aria-label="Next track" disabled>Next</button>
</section>
<div id="s"><div class="row"><span>Wi-Fi <b id="net">–</b></span><span>Phone <b id="ph">–</b></span><span>CAN <b id="can">–</b></span><span>Reset <b id="rst">–</b></span></div>
<div class="bar"><span id="ver"></span><span class="sp"></span><a id="mp" hidden>maps</a><a href="/can" id="snl" hidden>sniffer</a><a href="/settings">settings</a></div></div>
<script>
const STALE=3000,g=document.getElementById("g"),$=i=>document.getElementById(i),ARC="M21.7 78.3A40 40 0 1 1 78.3 78.3";
const MAPS=["","maps://","comgooglemaps://","waze://"];
let M=null,L=-1,F=0,cards={};
try{F=+localStorage.focus||0;}catch(e){}
function theme(n){n=+n||0;const h=document.documentElement;if(h.dataset.t==n)return;h.dataset.t=n;h.className="t"+n;
try{localStorage.theme=n;}catch(e){}
document.querySelector('meta[name="theme-color"]').content=getComputedStyle(h).getPropertyValue("--bg").trim();}
try{theme(localStorage.theme);}catch(e){}
function build(){g.innerHTML="";g.className="L"+L;cards={};const all=M.concat([{k:"btn",n:"Last button"}]);
for(const m of all){const c=document.createElement("div"),gz=L==2&&m.hi>m.lo;c.className="c st";
c.innerHTML='<div class="l">'+m.n+'</div>'+(gz?'<svg viewBox="0 4 100 86"><path class="tr" d="'+ARC+'" pathLength="100"/><path class="ga" d="'+ARC+'" pathLength="100" stroke-dasharray="0 100"/><text y="60" x="50" font-size="22">–</text><text class="u" y="78" x="50" font-size="10">'+m.u+'</text></svg>':'<div class="v">–</div>')+'<div class="r" hidden></div>';
c.onclick=()=>{F=m.k;try{localStorage.focus=F;}catch(e){}focus();};
g.appendChild(c);cards[m.k]={c:c,m:m,v:c.querySelector(".v"),t:c.querySelector("text"),a:c.querySelector(".ga"),r:c.querySelector(".r")};}
focus();}
function focus(){if(!cards[F])F=0;for(const k in cards)cards[k].c.classList.toggle("big",L==1&&k==F);}
function show(k,txt,stale,num,raw){const o=cards[k];if(!o)return;const m=o.m;
if(o.t){o.t.textContent=txt;const p=num===null?0:Math.max(0,Math.min(1,(num-m.lo)/(m.hi-m.lo)));o.a.setAttribute("stroke-dasharray",(p*100).toFixed(1)+" 100");}
else o.v.innerHTML=txt+(m.u?"<small>"+m.u+"</small>":"");
o.c.classList.toggle("st",stale);o.c.classList.toggle("w",num!==null&&m.wl!==undefined&&(num<m.wl||num>m.wh));
o.r.hidden=raw===undefined;if(raw!==undefined)o.r.textContent=raw||"no frame";}
let sending=false,ready=false;
function controls(){for(const b of $("player").querySelectorAll("button"))b.disabled=sending||!ready;}
function player(d){
const p=d.player;ready=!!(p&&p.ready&&d.phone);$("player").hidden=!p;
$("title").textContent=!p?"":!d.phone?"No phone connected":p.title||"Now playing";
$("artist").textContent=p&&d.phone?p.artist:"";
$("toggle").textContent=p&&p.playing?"Pause":"Play";controls();}
$("player").onclick=async e=>{
const cmd=e.target.dataset.cmd;if(!cmd||sending||!ready)return;
sending=true;controls();
try{const r=await fetch("/media",{method:"POST",body:new URLSearchParams({cmd})});if(!r.ok)throw Error();}
catch(e){$("artist").textContent="Control unavailable";ready=false;}
finally{sending=false;controls();setTimeout(poll,300);}};
function render(d){
theme(d.theme);
player(d);
if(d.m){const mp=$("mp");mp.hidden=!MAPS[d.maps];if(MAPS[d.maps])mp.href=MAPS[d.maps];L=-1;}
if(d.m)M=d.f.map(f=>({k:f.k,n:f.n,u:f.u,d:f.d,lo:f.lo,hi:f.hi,wl:f.wl,wh:f.wh}));
if(M&&(d.layout!=L||!cards.btn)){L=d.layout;build();}
for(const f of d.f){const m=cards[f.k]&&cards[f.k].m;if(!m)continue;
show(f.k,f.v===null?"–":f.v.toFixed(m.d),f.age<0||f.age>STALE,f.v,d.raw?f.raw:undefined);}
show("btn",d.btn||"–",d.btnAge<0||d.btnAge>10000,null);
$("snl").hidden=!d.sniffer;$("ver").textContent="v"+d.ver;const rs=$("rst");rs.textContent=d.reset;rs.classList.toggle("bad",d.resetFault);const net=$("net");net.textContent="connected";net.classList.remove("bad");
const ph=$("ph");ph.textContent=d.phone?"connected":"waiting";ph.classList.toggle("bad",!d.phone);
const can=$("can");const ca=d.canAge<0||d.canAge>2000;
can.textContent=ca?"none":d.fps+"/s";can.classList.toggle("bad",ca);}
let busy=false;
async function poll(){if(busy)return;busy=true;const ac=new AbortController();const t=setTimeout(()=>ac.abort(),3000);
try{const r=await fetch(M?"/api":"/api?m=1",{cache:"no-store",signal:ac.signal});render(await r.json());}
catch(e){const n=$("net");n.textContent="offline";n.classList.add("bad");
ready=false;controls();
for(const k in cards)cards[k].c.classList.add("st");}
finally{clearTimeout(t);busy=false;}}
setInterval(poll,2000);poll();
let wl=null;async function wake(){try{if(navigator.wakeLock&&!wl){wl=await navigator.wakeLock.request("screen");wl.onrelease=()=>wl=null;}}catch(e){}}
document.addEventListener("visibilitychange",()=>{if(document.visibilityState==="visible")wake();});
document.addEventListener("click",wake);wake();
</script></body></html>)HTML";
