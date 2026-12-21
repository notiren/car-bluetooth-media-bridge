#pragma once
#include <Arduino.h>

// Poll /api every two seconds, with a player-only /media poll in between.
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
#s a,#prefs button{touch-action:manipulation}
#s a:active,#prefs button:active{opacity:.6}
#s #settings{padding:6px 12px;font-size:13px}
#prefs{position:fixed;inset:0;width:100%;height:100%;max-width:none;max-height:none;border:0;background:#000;color:#eee;padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
#notice{padding:16px}#notice button{padding:12px 18px;margin-right:12px}
#player:not([hidden]){display:flex;align-items:center;gap:6px;margin-top:8px;padding:6px 8px 6px 12px;border-radius:14px;background:var(--card)}
#track{flex:1;min-width:0;text-align:left;font:inherit;color:inherit;background:none;border:0}
#track>*{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
@media (prefers-reduced-motion:no-preference){
#titleText{display:inline-block}
#title.scroll{text-overflow:clip}
#title.scroll #titleText{animation:slide var(--duration) linear infinite alternate}
@keyframes slide{0%,15%{transform:translateX(0)}85%,100%{transform:translateX(var(--shift))}}}
#artist{color:var(--lab);font-size:13px}
#transport{display:flex;gap:6px}
#transport button{border:0;border-radius:10px;background:var(--btn);color:var(--fg);font:600 14px system-ui;min-width:44px;height:44px;padding:0 8px}
#transport button:disabled{opacity:.4}#player #toggle{min-width:64px;background:var(--fg);color:var(--bg)}
#g.music{min-height:0}
.L1+#player #title{font-size:clamp(16px,min(5vw,5vh),28px)}
.L1+#player #artist{font-size:clamp(13px,3.5vh,18px)}
@media (orientation:landscape){
#g.music .c:not(.big){padding:3px 8px}
#g.music .c:not(.big) .v{font-size:min(5.7vw,8vh)}
#g.music .wide{grid-column:span 2}}
.bad{color:var(--bad)!important}
.c.w .v,.c.w .v small{color:var(--bad)}.c.w .ga{stroke:var(--bad)}.c.w text{fill:var(--bad)}
.L1{grid-auto-flow:dense}.L1 .big{order:-1;grid-column:span 2;grid-row:span 2}
.L1 .big .v{font-size:min(16vw,28vh)}.L1 .c:not(.big) .v{font-size:min(5.7vw,9.1vh)}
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
<div id="track"><strong id="title"><span id="titleText"></span></strong><span id="artist"></span></div>
<div id="transport">
<button data-cmd="prev" aria-label="Previous track" disabled>Prev</button>
<button id="toggle" data-cmd="toggle" disabled>Play</button>
<button data-cmd="next" aria-label="Next track" disabled>Next</button>
</div>
</section>
<div id="s"><div class="row"><span>Wi-Fi <b id="net">–</b></span><span>Phone <b id="ph">–</b></span><span>CAN <b id="can">–</b></span><span>Reset <b id="rst">–</b></span></div>
<div class="bar"><span id="ver"></span><span class="sp"></span><a id="mp" hidden>maps</a><a href="/can" id="snl" hidden>sniffer</a><a id="settings" href="/settings">settings</a></div></div>
<dialog id="prefs" aria-label="Settings"><div id="notice"><button id="back">Back</button><span id="message">Loading settings...</span></div><div id="formHost"></div></dialog>
<script>
const STALE=3000,g=document.getElementById("g"),$=i=>document.getElementById(i),ARC="M21.7 78.3A40 40 0 1 1 78.3 78.3";
const MAPS=["","maps://","comgooglemaps://","waze://"];
let M=null,L=-1,F=0,cards={};
try{F=localStorage.focus||0;}catch(e){}
function theme(n){n=+n||0;const h=document.documentElement;if(h.dataset.t==n)return;h.dataset.t=n;h.className="t"+n;
try{localStorage.theme=n;}catch(e){}
document.querySelector('meta[name="theme-color"]').content=getComputedStyle(h).getPropertyValue("--bg").trim();}
try{theme(localStorage.theme);}catch(e){}
function build(){g.innerHTML="";g.className="L"+L;cards={};
for(const m of M){const c=document.createElement("div"),gz=L==2&&m.hi>m.lo;c.className="c st";
c.innerHTML='<div class="l">'+m.n+'</div>'+(gz?'<svg viewBox="0 4 100 86"><path class="tr" d="'+ARC+'" pathLength="100"/><path class="ga" d="'+ARC+'" pathLength="100" stroke-dasharray="0 100"/><text y="60" x="50" font-size="22">–</text><text class="u" y="78" x="50" font-size="10">'+m.u+'</text></svg>':'<div class="v">–</div>')+'<div class="r" hidden></div>';
if(L==1)c.onclick=()=>selectFocus(m.k);
g.appendChild(c);cards[m.k]={c:c,m:m,v:c.querySelector(".v"),t:c.querySelector("text"),a:c.querySelector(".ga"),r:c.querySelector(".r")};}
updateFocus();}
function selectFocus(key){F=key;try{localStorage.focus=F;}catch(e){}updateFocus();}
function updateFocus(){
if(L!=1||!M.length)return;
const key=cards[F]?F:M[0].k;
g.classList.toggle("music",!$("player").hidden);
let small=0;
for(const k in cards){
const c=cards[k].c;c.classList.toggle("big",k==key);
c.classList.toggle("wide",M.length==7&&k!=key&&++small>4);}}
function show(k,txt,stale,num,raw){const o=cards[k];if(!o)return;const m=o.m;
if(o.t){o.t.textContent=txt;const p=num===null?0:Math.max(0,Math.min(1,(num-m.lo)/(m.hi-m.lo)));o.a.setAttribute("stroke-dasharray",(p*100).toFixed(1)+" 100");}
else o.v.innerHTML=txt+(m.u?"<small>"+m.u+"</small>":"");
o.c.classList.toggle("st",stale);o.c.classList.toggle("w",num!==null&&m.wl!==undefined&&(num<m.wl||num>m.wh));
o.r.hidden=raw===undefined;if(raw!==undefined)o.r.textContent=raw||"no frame";}
let sending=false,ready=false,playing=false,commandAt=null;
function controls(){for(const b of $("transport").querySelectorAll("button"))b.disabled=sending||!ready;}
function playback(on){playing=on;$("toggle").textContent=on?"Pause":"Play";}
function fitTitle(){
const title=$("title"),extra=$("titleText").offsetWidth-title.clientWidth;
title.classList.toggle("scroll",extra>0);
if(extra>0){
title.style.setProperty("--shift",-extra+"px");
title.style.setProperty("--duration",Math.max(4,extra/24)+"s");}}
if(window.ResizeObserver)new ResizeObserver(fitTitle).observe($("title"));
else window.addEventListener("resize",fitTitle);
function player(d,requestedAt){
const ph=$("ph");ph.textContent=d.phone?"connected":"waiting";ph.classList.toggle("bad",!d.phone);
const p=d.player;ready=!!(p&&p.ready&&d.phone);
if($("player").hidden===!!p){$("player").hidden=!p;updateFocus();}
const title=!p?"":!d.phone?"No phone connected":p.title||"Now playing";
if($("titleText").textContent!==title){
$("title").classList.remove("scroll");
$("titleText").textContent=title;
fitTitle();}
$("artist").textContent=p&&d.phone?p.artist:"";
// Ignore pre-command polls and allow up to four seconds for playback status to settle.
if(!ready||commandAt===null||(requestedAt>=commandAt&&(p.playing===playing||requestedAt-commandAt>=4000))){
commandAt=null;playback(ready&&p.playing);}
controls();}
$("transport").onclick=async e=>{
let cmd=e.target.dataset.cmd;if(!cmd||sending||!ready)return;
const toggle=cmd==="toggle",previous=playing;
if(toggle){cmd=playing?"pause":"play";commandAt=performance.now();playback(!playing);}
sending=true;controls();
try{const r=await fetch("/media",{method:"POST",body:new URLSearchParams({cmd})});if(!r.ok)throw Error();}
catch(e){if(toggle){commandAt=null;playback(ready&&previous);}
$("artist").textContent="Control unavailable";ready=false;}
finally{sending=false;controls();setTimeout(()=>poll(true),300);}};
function maps(app){const mp=$("mp");mp.hidden=!MAPS[app];if(MAPS[app])mp.href=MAPS[app];}
function render(d,requestedAt){
theme(d.theme);
player(d,requestedAt);
if(d.m){maps(d.maps);
M=d.f.map(f=>({k:f.k,n:f.n,u:f.u,d:f.d,lo:f.lo,hi:f.hi,wl:f.wl,wh:f.wh}));}
if(M&&(d.m||d.layout!=L)){L=d.layout;build();}
for(const f of d.f){const m=cards[f.k]&&cards[f.k].m;if(!m)continue;
show(f.k,f.v===null?"–":f.v.toFixed(m.d),f.age<0||f.age>STALE,f.v,d.raw?f.raw:undefined);}
$("snl").hidden=!d.sniffer;$("ver").textContent="v"+d.ver;const rs=$("rst");rs.textContent=d.reset;rs.classList.toggle("bad",d.resetFault);const net=$("net");net.textContent="connected";net.classList.remove("bad");
const can=$("can");const ca=d.canAge<0||d.canAge>2000;
can.textContent=ca?"none":d.fps+"/s";can.classList.toggle("bad",ca);}
const prefs=$("prefs"),panel=$("formHost").attachShadow({mode:"open"});
let loading=false,saving=false,refresh=false;
function changes(form){
const body=new URLSearchParams();
for(const el of form.elements){
if(!el.name||el.type==="hidden")continue;
if(el.type==="checkbox"){
if(el.checked!==el.defaultChecked)body.set(el.name,el.checked?"1":"0");
}else if(el.options?!el.selectedOptions[0].defaultSelected:el.value!==el.defaultValue){
body.set(el.name,el.value);}}
return body;}
function saved(form){
const button=form.querySelector("button");
button.textContent="Saved ✓";
clearTimeout(button.timer);button.timer=setTimeout(()=>button.textContent="Save",1500);}
async function settings(form){
if(loading)return;
const partial=form&&!form.elements.namedItem("do");
const body=partial?changes(form):form?new URLSearchParams(new FormData(form)):null;
if(partial&&!body.toString()){saved(form);return;}
loading=true;saving=!!form;
const ac=new AbortController(),timer=setTimeout(()=>ac.abort(),8000);
if(form){
panel.querySelector("p")?.remove();
for(const el of panel.querySelectorAll("input,select,button"))el.disabled=true;
clearTimeout(form.querySelector("button").timer);
form.querySelector("button").textContent="Saving...";}
try{
const options={signal:ac.signal,cache:"no-store"};
if(form){options.method="POST";options.body=body;}
const r=await fetch("/settings?panel=1"+(partial?"&partial=1":""),options);
if(!r.ok)throw Error();
if(partial&&r.status===204){
for(const el of form.elements){
if(!body.has(el.name)||el.type==="hidden")continue;
if(el.type==="checkbox")el.defaultChecked=el.checked;
else if(el.options)for(const opt of el.options)opt.defaultSelected=opt.value===body.get(el.name);}
if(body.has("maps"))maps(body.get("maps"));
for(const el of panel.querySelectorAll("input,select,button"))el.disabled=false;
saved(form);return;}
if(partial)refresh=true;
const html=await r.text();
if(!html.endsWith("</main>"))throw Error();
panel.innerHTML=html;
panel.querySelector('a[href="/"]').onclick=closeSettings;
$("notice").hidden=true;prefs.scrollTop=0;
}catch(e){
if(partial)refresh=true;
panel.replaceChildren();$("notice").hidden=false;
$("message").textContent=form?"Save not confirmed. Reopen Settings to check.":"Settings unavailable. Reopen to retry.";
}finally{clearTimeout(timer);loading=saving=false;}}
panel.addEventListener("submit",e=>{if(e.defaultPrevented)return;e.preventDefault();settings(e.target);});
if(prefs.showModal)$("settings").onclick=e=>{
e.preventDefault();prefs.showModal();pending?.abort();pending=null;
if(!panel.firstChild){$("message").textContent="Loading settings...";settings();}};
$("back").onclick=prefs.oncancel=closeSettings;
function closeSettings(e){
e.preventDefault();if(saving)return;
prefs.close();
for(const f of panel.querySelectorAll("form"))f.reset();
panel.querySelector("p")?.remove();
poll();}
let pending=null;
async function poll(onlyPlayer=false){
if(pending||prefs.open)return;
if(onlyPlayer&&(document.hidden||$("player").hidden||sending||loading||!M||refresh))return;
const ac=pending=new AbortController();const t=setTimeout(()=>ac.abort(),onlyPlayer?900:3000);
const requestedAt=performance.now();
try{const first=!M,meta=first||refresh;
const r=await fetch(onlyPlayer?"/media":meta?"/api?m=1":"/api",{cache:"no-store",signal:ac.signal});
if(!r.ok)throw Error();
const data=await r.json();if(pending!==ac)return;
if(onlyPlayer){player(data,requestedAt);return;}
render(data,requestedAt);if(meta)refresh=false;
if(first&&prefs.showModal&&!panel.firstChild)settings();}
catch(e){if(onlyPlayer||pending!==ac)return;const n=$("net");n.textContent="offline";n.classList.add("bad");
ready=false;controls();
for(const k in cards)cards[k].c.classList.add("st");}
finally{clearTimeout(t);if(pending===ac)pending=null;}}
let playerTick=true;
setInterval(()=>{poll(playerTick);playerTick=!playerTick;},1000);poll();
</script></body></html>)HTML";
