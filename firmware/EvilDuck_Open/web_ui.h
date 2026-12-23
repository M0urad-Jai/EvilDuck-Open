#pragma once
#include <pgmspace.h>

// EvilDuck-Open control panel. API routes are implemented in EvilDuck_Open.ino.
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<meta name="theme-color" content="#151515">
<title>EvilDuck-Open</title>
<link rel="icon" href="data:,">
<style>
:root{--bg:#151515;--panel:#1e1e1e;--raised:#262626;--line:#363636;--text:#eee;--mute:#9ba1ab;--accent:#ff6a1f;--good:#3fd49b;--warn:#e9b949;--bad:#ff6b6b;--info:#6aa8ff;color-scheme:dark}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
button,input,textarea{font:inherit;color:inherit}
button{cursor:pointer}
:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
.mono,textarea,.nm{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
header{position:fixed;inset:0 auto 0 0;width:204px;z-index:5;background:linear-gradient(180deg,#191919 0%,#151515 100%);border-right:1px solid #292929;padding:14px 10px;overflow-y:auto;transition:width .22s ease,padding .22s ease;box-shadow:8px 0 24px #00000012}
.bar{display:flex;flex-direction:column;align-items:stretch;gap:18px}
.brand-row{display:flex;align-items:center;justify-content:center;gap:8px;min-width:0}
.sidebar-toggle{width:30px;height:30px;flex:none;display:inline-flex;align-items:center;justify-content:center;border:1px solid #333;border-radius:7px;background:#222;color:#ddd;font-size:17px;padding:0}
.sidebar-toggle:hover{border-color:var(--accent);color:var(--accent)}
.brand{display:flex;align-items:center;justify-content:flex-start;gap:9px;width:100%;min-width:0;overflow:hidden;font-weight:700;font-size:15px;letter-spacing:.035em;white-space:nowrap;padding:2px 2px 14px;border-bottom:1px solid #252525}
.brand-mark{width:30px;height:30px;flex:none;display:grid;place-items:center;border:1px solid #333;border-radius:8px;background:#222;color:var(--accent);font-size:17px;padding:0;line-height:1;transition:background .16s ease,border-color .16s ease}.brand-mark:hover{background:#292929;color:#ff8a50}
.brand span{color:var(--accent)}
[role=tablist]{display:flex;flex-direction:column;gap:5px;margin-top:2px}
.tab{position:relative;display:flex;align-items:center;gap:11px;width:100%;min-height:39px;text-align:left;background:transparent;border:1px solid transparent;border-radius:8px;padding:9px 10px;color:#969696;font-size:13px;font-weight:500;transition:background .16s ease,color .16s ease,border-color .16s ease}
.tab .nav-icon{width:20px;height:20px;display:grid;place-items:center;flex:none;color:currentColor}
.tab .nav-icon svg{display:block;width:16px;height:16px;stroke:currentColor;fill:none;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round}
.tab:hover{background:#242424;color:#eee;border-color:#303030}
.tab.on{color:var(--accent);background:#ff6a1f12;border-color:#ff6a1f20}.tab.on:before{content:"";position:absolute;left:-1px;top:8px;bottom:8px;width:2px;border-radius:0 3px 3px 0;background:var(--accent)}
#cConn{align-self:flex-start;margin:4px 8px}
body.sidebar-collapsed header{width:64px;padding-left:7px;padding-right:7px}
body.sidebar-collapsed main{margin-left:64px}
body.sidebar-collapsed .brand-row{justify-content:center}
body.sidebar-collapsed .brand{width:100%;justify-content:center;gap:0;padding:0 0 12px}body.sidebar-collapsed .brand>span:last-child{display:none}body.sidebar-collapsed .brand-mark{margin:0 auto}
body.sidebar-collapsed .tab{justify-content:center;gap:0;padding:8px 0;font-size:0;text-align:center}
body.sidebar-collapsed .tab .nav-icon{width:22px;height:22px;margin:0 auto}body.sidebar-collapsed .tab.on:before{left:-1px}
body.sidebar-collapsed #cConn{display:flex;align-items:center;justify-content:center;width:24px;height:24px;font-size:0;padding:0;margin:6px auto}
body.sidebar-collapsed #cConn i{margin:0}
main{max-width:1100px;margin:0 auto 0 204px;padding:24px 22px 40px;transition:margin-left .22s ease}
[hidden]{display:none!important}
.grid{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:14px}
.card{grid-column:span 6;background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:16px;min-width:0}
.s4{grid-column:span 4}.s5{grid-column:span 5}.s7{grid-column:span 7}.s8{grid-column:span 8}.s12{grid-column:span 12}
h2{font-size:15px;margin:0 0 12px}
.head{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:12px}
.head h2{margin:0}
.mute{color:var(--mute)}.sm{font-size:13px}
.chips{display:flex;gap:8px;flex-wrap:wrap}
.chip{display:inline-flex;align-items:center;gap:7px;padding:4px 11px;border:1px solid var(--line);border-radius:99px;font-size:13px;color:var(--mute)}
.chip i{width:8px;height:8px;border-radius:50%;background:#777}
.chip.good{color:var(--good)}.chip.good i{background:var(--good)}
.chip.warn{color:var(--warn)}.chip.warn i{background:var(--warn)}
.chip.bad{color:var(--bad)}.chip.bad i{background:var(--bad)}
.chip.info{color:var(--info)}.chip.info i{background:var(--info)}
dl{display:grid;grid-template-columns:auto 1fr;gap:6px 18px;margin:14px 0 0}
dt{color:var(--mute)}dd{margin:0;overflow-wrap:anywhere}
.btn{display:inline-flex;align-items:center;justify-content:center;border:1px solid var(--line);border-radius:8px;padding:8px 14px;background:var(--raised);font-weight:600;font-size:14px}
.btn:hover:not(:disabled){border-color:#666}
.btn.primary{background:var(--accent);border-color:var(--accent);color:#1a0b00}
#tUsb.mode-active{border-color:#ff38d1;color:#ff8be8;background:#ff38d11a;box-shadow:inset 0 -3px 0 #ff38d1}
#tBle.mode-active{border-color:#ff922e;color:#ffc078;background:#ff922e1a;box-shadow:inset 0 -3px 0 #ff922e}
#cTransport.mode-usb{color:#ff8be8;border-color:#ff38d166}#cTransport.mode-usb i{background:#ff38d1}
#cTransport.mode-ble{color:#ffc078;border-color:#ff922e66}#cTransport.mode-ble i{background:#ff922e}
.btn.danger{color:var(--bad)}
.btn.sm{padding:4px 10px;font-size:13px}
.btn:disabled{opacity:.4;cursor:not-allowed}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.arm{border-color:#ff6a1f55}
.arm strong{display:block;font-size:18px}
input,textarea{width:100%;background:#111;border:1px solid var(--line);border-radius:8px;padding:9px 11px}
input:focus,textarea:focus{border-color:var(--accent);outline:0}
label{display:block;margin-bottom:12px}
label>span{display:block;color:var(--mute);font-size:13px;margin-bottom:5px}
.editor-wrap{position:relative;isolation:isolate;background:#111;border:1px solid var(--line);border-radius:8px;overflow:hidden}
.editor-wrap textarea{position:relative;z-index:3;display:block;width:100%;min-height:320px;margin:0;padding:9px 11px 9px 54px;box-sizing:border-box;resize:vertical;border:0;border-radius:0;outline:0;background:transparent;color:transparent;caret-color:#f3f4f6;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:13px;font-weight:400;font-style:normal;line-height:20.8px;letter-spacing:normal;word-spacing:normal;text-indent:0;tab-size:2;white-space:pre;overflow-wrap:normal;word-break:normal;overflow:auto;scrollbar-color:#555 #111}
.editor-wrap textarea::selection{background:#526b9a88;color:transparent}
#syntaxLayer{position:absolute;z-index:1;inset:0;box-sizing:border-box;margin:0;padding:9px 11px 9px 54px;overflow:hidden;pointer-events:none;white-space:pre;overflow-wrap:normal;word-break:normal;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:13px;font-weight:400;font-style:normal;line-height:20.8px;letter-spacing:normal;word-spacing:normal;text-indent:0;tab-size:2;color:#ffffff}
#syntaxLayer .tok-cmd{color:#ffb86c;font-weight:700}#syntaxLayer .tok-comment{color:#7f9b83;font-style:italic}#syntaxLayer .tok-key{color:#8be9fd}#syntaxLayer .tok-string{color:#ffffff}#syntaxLayer .tok-duration{color:#bd93f9;font-weight:700}#syntaxLayer .tok-unknown{color:#ff6b6b;text-decoration:underline wavy #ff6b6b}
#lineHighlight{display:none;position:absolute;z-index:0;left:0;right:0;top:9px;height:20.8px;background:#ff6a1f2b;border-left:3px solid var(--accent);pointer-events:none}
#lineNumbers{position:absolute;z-index:2;left:0;top:0;bottom:0;width:42px;box-sizing:border-box;margin:0;padding:9px 7px 9px 0;overflow:hidden;border-right:1px solid #30343d;background:#151515;color:#687080;text-align:right;pointer-events:none;white-space:pre;font:400 13px/20.8px ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
.switch{position:relative;display:inline-flex;flex:none;width:48px;height:28px}.switch input{position:absolute;opacity:0;width:1px;height:1px}.switch-track{position:absolute;inset:0;border-radius:99px;background:#484848;border:1px solid #666;transition:background .18s,border-color .18s;cursor:pointer}.switch-track:before{content:"";position:absolute;width:20px;height:20px;left:3px;top:3px;border-radius:50%;background:#eee;box-shadow:0 1px 3px #0008;transition:transform .18s}.switch input:checked+.switch-track{background:var(--accent);border-color:var(--accent)}.switch input:checked+.switch-track:before{transform:translateX(20px);background:#fff}.switch input:focus-visible+.switch-track{outline:2px solid var(--accent);outline-offset:3px}
.run-progress{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap;margin:8px 0 10px;padding:9px 11px;border:1px solid #ff6a1f66;border-radius:8px;background:#ff6a1f12;font-size:13px}
.run-progress[hidden]{display:none!important}
.run-progress .line-value{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;color:var(--accent);font-weight:700}
@media(max-width:800px){.editor-wrap textarea{min-height:240px}}
.list{list-style:none;margin:0;padding:0;display:flex;flex-direction:column;gap:6px}
.item{display:flex;align-items:center;gap:8px;border:1px solid var(--line);border-radius:8px;padding:6px 6px 6px 10px}
.item.sel{border-color:var(--accent)}
.nm{flex:1;min-width:0;text-align:left;background:none;border:0;padding:4px 0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:13px}
.acts{display:flex;gap:6px}
.empty{border:1px dashed var(--line);border-radius:8px;padding:18px;text-align:center;color:var(--mute);font-size:13px}
.meta{display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap;margin:-4px 0 12px;font-size:13px}
.ok{color:var(--good)}.err{color:var(--bad)}
pre.log{height:340px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;margin:0;padding:12px;background:#0d0d0d;border:1px solid var(--line);border-radius:8px;font-size:12px;line-height:1.6}
.toast{position:fixed;right:16px;bottom:16px;max-width:min(380px,calc(100vw - 32px));padding:11px 14px;background:var(--raised);border:1px solid var(--line);border-radius:8px;z-index:9;font-size:14px}
.toast.bad{border-color:var(--bad)}
footer{max-width:1100px;min-width:0;width:auto;margin:0 auto 0 204px;padding:0 22px 24px 16px;color:var(--mute);font-size:12px;overflow-wrap:anywhere}body.sidebar-collapsed footer{margin-left:64px}
@media(max-width:700px){header{width:204px;padding:12px 10px}main{margin-left:204px;padding:18px 12px 32px}footer{margin-left:204px;padding:0 12px 24px}.card,.s4,.s5,.s7,.s8{grid-column:span 12}textarea{min-height:240px}body.sidebar-collapsed header{width:62px;padding:12px 8px}body.sidebar-collapsed main{margin-left:64px}body.sidebar-collapsed footer{margin-left:64px}}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style>
</head>
<body>
<header><div class="bar">
<div class="brand-row"><div class="brand"><button class="brand-mark" id="sidebarToggle" type="button" aria-label="Collapse sidebar" aria-expanded="true" title="Collapse sidebar">▣</button><span style="color:var(--text)">EVILDUCK-<span>OPEN</span></span></div></div>
<div role="tablist" aria-label="Sections" id="tabs">
<button class="tab on" role="tab" id="tab-dashboard" aria-controls="p-dashboard" aria-selected="true" data-t="dashboard"><span class="nav-icon"><svg viewBox="0 0 16 16"><rect x="1.5" y="1.5" width="5" height="5" rx="1"/><rect x="9.5" y="1.5" width="5" height="5" rx="1"/><rect x="1.5" y="9.5" width="5" height="5" rx="1"/><rect x="9.5" y="9.5" width="5" height="5" rx="1"/></svg></span>Overview</button>
<button class="tab" role="tab" id="tab-scripts" aria-controls="p-scripts" aria-selected="false" tabindex="-1" data-t="scripts"><span class="nav-icon"><svg viewBox="0 0 16 16"><path d="m5.5 3.5-4 4 4 4M10.5 3.5l4 4-4 4M9 2.5 7 13.5"/></svg></span>Scripts</button>
<button class="tab" role="tab" id="tab-activity" aria-controls="p-activity" aria-selected="false" tabindex="-1" data-t="activity"><span class="nav-icon"><svg viewBox="0 0 16 16"><rect x="1.5" y="1.5" width="13" height="13" rx="2"/><path d="m3.5 10 2.5-3 2.2 2 3-4 1.3 1.5"/></svg></span>Activity</button>
<button class="tab" role="tab" id="tab-settings" aria-controls="p-settings" aria-selected="false" tabindex="-1" data-t="settings"><span class="nav-icon"><svg viewBox="0 0 16 16"><path d="M6.5 1.8h3l.5 1.7 1.4.8 1.7-.3 1.1 2-1.2 1.3v1.5l1.2 1.3-1.1 2-1.7-.3-1.4.8-.5 1.7h-3L6 12.6l-1.4-.8-1.7.3-1.1-2L3 8.8V7.3L1.8 6l1.1-2 1.7.3L6 3.5z"/><circle cx="8" cy="8" r="2"/></svg></span>Settings</button>
</div>
<span class="chip" id="cConn"><i></i><b>Connecting</b></span>
</div></header>
<main>
<section id="p-dashboard" role="tabpanel" aria-labelledby="tab-dashboard">
<div class="grid">
<div class="card s7">
<div class="head"><h2>Device</h2><span class="chip" id="cState"><i></i><b>Unknown</b></span></div>
<dl>
<dt>Wi-Fi network</dt><dd id="vSsid">-</dd>
<dt>Address</dt><dd class="mono" id="vIp">-</dd>
<dt>Free storage</dt><dd id="vFree">-</dd>
<dt>Uptime</dt><dd id="vUp">-</dd>
</dl>
<p class="mute sm" style="margin:14px 0 0">LED: green is ready, yellow is armed, pulsing blue is running, red is an error. While a script is typing, the device cannot answer status requests.</p>
</div>
<!-- Execution interlock moved to Settings -->
<div class="card s12">
<div class="head"><h2>Run a script</h2><button class="btn sm" id="reload1" type="button">Reload</button></div>
<ul class="list" id="quick"><li class="empty">Loading scripts...</li></ul>
</div>
</div>
</section>

<section id="p-scripts" role="tabpanel" aria-labelledby="tab-scripts" hidden>
<div class="grid">
<div class="card s4">
<div class="head"><h2>Saved scripts</h2><button class="btn sm" id="reload2" type="button">Reload</button></div>
<label><span>Filter</span><input id="filter" type="search" placeholder="File name" autocomplete="off"></label>
<ul class="list" id="list"><li class="empty">Loading scripts...</li></ul>
</div>
<div class="card s8">
<div class="head"><h2>Editor</h2><span class="mute sm" id="edState">No file open</span></div>
<label><span>File name</span><input class="mono" id="name" maxlength="32" placeholder="my-script.txt" autocomplete="off" spellcheck="false"></label>
<label><span>Script</span><div class="editor-wrap"><div id="lineHighlight" aria-hidden="true"></div><pre id="lineNumbers" aria-hidden="true">1</pre><pre id="syntaxLayer" aria-hidden="true"></pre><textarea id="body" wrap="off" aria-label="Script editor" spellcheck="false" autocapitalize="off" autocomplete="off" placeholder="REM Describe what this script does&#10;DEFAULT_DELAY 100&#10;STRING Hello"></textarea></div></label>
<div class="run-progress" id="runProgress" hidden aria-live="polite"><span id="runProgressText">Waiting for execution telemetry…</span><span class="line-value" id="runProgressLine"></span></div>
<div class="meta"><span id="lint" class="ok">No script open</span><span id="count" class="mute">0 / 16384 bytes</span></div>
<div class="row"><button class="btn" id="newBtn" type="button">New</button><button class="btn" id="uploadBtn" type="button">Upload</button><input id="uploadInput" type="file" accept=".txt,text/plain" hidden><button class="btn" id="downloadBtn" type="button">Download</button><button class="btn primary" id="saveBtn" type="button">Save</button><button class="btn" id="runBtn" type="button" disabled>Run</button><button class="btn danger" id="stopBtn" type="button" hidden>Stop</button></div>
<p class="mute sm" style="margin:12px 0 0">Save with Ctrl+S. Run saves first, and needs the device armed. Run it only on a computer you own or are authorized to test.</p>
</div>
</div>
</section>

<section id="p-activity" role="tabpanel" aria-labelledby="tab-activity" hidden>
<div class="card">
<div class="head"><h2>Activity</h2><div class="row"><button class="btn sm" id="copyLog" type="button">Copy</button><button class="btn sm" id="clearLog" type="button">Clear</button></div></div>
<pre class="log" id="log" aria-live="polite"></pre>
</div>
</section>

<section id="p-settings" role="tabpanel" aria-labelledby="tab-settings" hidden>
<div class="grid">
<!-- Execution interlock card moved here -->
<div class="card s6 arm">
<h2>Execution interlock</h2>
<strong id="armTitle">Unknown</strong>
<p class="mute sm" id="armText" style="margin:4px 0 14px">Waiting for the device.</p>
<div class="row"><button class="btn primary" id="armBtn" type="button" disabled>Arm device</button><button class="btn" id="disarmBtn" type="button" disabled>Disarm</button></div>
<p class="mute sm" style="margin:14px 0 0">Armed stays on across runs until you disarm. The physical button arms the same latch.</p>
</div>
<div class="card s6">
<h2>Access point</h2>
<label class="ap-toggle-row" style="display:flex;align-items:center;justify-content:space-between;gap:16px;margin:4px 0 16px">
<span style="display:block;margin:0;color:var(--text);font-size:14px">Hide access point<small class="mute sm" style="display:block;margin-top:3px">When enabled, the Wi-Fi name is hidden from new scans. You can still connect by entering the SSID manually.</small></span>
<span class="switch"><input id="hideAp" type="checkbox" role="switch" aria-label="Hide access point"><span class="switch-track"></span></span>
</label>
<div class="row"><button class="btn primary" id="saveAp" type="button">Save</button><button class="btn" id="loadAp" type="button">Reload</button></div>
</div>
<div class="card s6">
<h2>Status LED</h2>
<label class="ap-toggle-row" style="display:flex;align-items:center;justify-content:space-between;gap:16px;margin:4px 0 0">
<span style="display:block;margin:0;color:var(--text);font-size:14px">Enable ESP status LED<small class="mute sm" style="display:block;margin-top:3px">Turn off the onboard RGB LED completely. This setting is saved across reboots.</small></span>
<span class="switch"><input id="ledEnabled" type="checkbox" role="switch" aria-label="Enable ESP status LED" checked><span class="switch-track"></span></span>
</label>
<p class="mute sm" id="ledHelp" style="margin:10px 0 0">Mode changes briefly pulse magenta for USB HID and orange for Bluetooth HID.</p>
</div>
<div class="card s6">
<h2>Keyboard transport</h2>
<p class="mute sm" style="margin:4px 0 14px">Choose whether keystrokes are sent over USB HID or Bluetooth HID. Cannot be changed while a script is running.</p>
<div class="row" style="margin-bottom:12px">
<button class="btn" id="tUsb" type="button">USB HID</button>
<button class="btn" id="tBle" type="button">Bluetooth HID</button>
</div>
<span class="chip" id="cTransport"><i></i><b>Unknown</b></span>
<p class="mute sm" style="margin:12px 0 0">Bluetooth requires the target to be paired with <span class="mono">EvilDuck-BT</span>. If it is not connected, BLE scripts send nothing; they never fall back to USB.</p>
</div>
</div>
</section>
</main>
<footer>Use only on systems you own or have written permission to test.</footer>
<div id="toast" class="toast" role="status" hidden></div>
<script>
'use strict';
const $=id=>document.getElementById(id);
const MAX=16384,NMAX=32,TABS=['dashboard','scripts','activity','settings'];
const CMDS=new Set(['REM','REM_BLOCK','END_REM','DEFAULT_DELAY','DEFAULTDELAY','STRING_DELAY','STRINGDELAY','DELAY','STRING','STRINGLN','ENTER','TAB','ESC','ESCAPE','SPACE','BACKSPACE','DELETE','CAPSLOCK','UP','DOWN','LEFT','RIGHT','HOME','END','PAGEUP','PAGEDOWN','F1','F2','F3','F4','F5','F6','F7','F8','F9','F10','F11','F12','GUI','WINDOWS','CTRL','CONTROL','ALT','SHIFT','HOLD','RELEASE','REPEAT']);
const NUM=new Set(['DELAY','DEFAULT_DELAY','DEFAULTDELAY','STRING_DELAY','STRINGDELAY','REPEAT']);
let scripts=[],st={online:false,armed:false,state:'unknown',transport:'usb'},loaded='',dirty=false,busy=false,polling=false,fails=0,runUntil=0,toastT,prev='',activeRunLine=0;

function log(m){const e=$('log');e.textContent+='['+new Date().toLocaleTimeString()+'] '+m+'\n';if(e.textContent.length>20000)e.textContent=e.textContent.slice(-15000);e.scrollTop=e.scrollHeight}
function toast(m,bad){const t=$('toast');t.textContent=m;t.className='toast'+(bad?' bad':'');t.hidden=false;clearTimeout(toastT);toastT=setTimeout(()=>{t.hidden=true},3500)}
function chip(id,text,kind){const e=$(id);e.className='chip '+(kind||'');e.lastElementChild.textContent=text}
function once(fn){return async(...a)=>{if(busy)return;busy=true;try{return await fn(...a)}finally{busy=false}}}
function bytes(s){return new TextEncoder().encode(s).length}
function fmtB(n){return n>1048576?(n/1048576).toFixed(1)+' MB':n>1024?(n/1024).toFixed(0)+' KB':n+' B'}
function fmtUp(s){const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?h+' h '+m+' min':m?m+' min':s+' s'}
function normName(n){n=n.trim().replace(/[\\/:*?"<>|]/g,'').replace(/\.\./g,'').replace(/\s+/g,'-').replace(/\.txt$/i,'');if(!n)return '';return n.slice(0,NMAX-4)+'.txt'}

async function api(path,opt,ms){
  const c=new AbortController(),t=setTimeout(()=>c.abort(),ms||5000);
  try{const r=await fetch(path,Object.assign({cache:'no-store',signal:c.signal},opt));const b=await r.text();if(!r.ok)throw new Error(b||'HTTP '+r.status);return b}
  catch(e){throw e.name==='AbortError'?new Error('the device did not respond'):e}
  finally{clearTimeout(t)}
}

/* ---- tabs ---- */
function go(t){
  if(!TABS.includes(t))t='dashboard';
  TABS.forEach(x=>{const b=$('tab-'+x),on=x===t;b.classList.toggle('on',on);b.setAttribute('aria-selected',on);b.tabIndex=on?0:-1;$('p-'+x).hidden=!on});
}
function nav(t){if(location.hash==='#'+t)go(t);else location.hash=t}
window.addEventListener('hashchange',()=>go(location.hash.slice(1)));

/* ---- sidebar: closed by default ---- */
const sidebarToggle=$('sidebarToggle');
function setSidebarCollapsed(collapsed){document.body.classList.toggle('sidebar-collapsed',collapsed);sidebarToggle.setAttribute('aria-expanded',String(!collapsed));sidebarToggle.setAttribute('aria-label',collapsed?'Expand sidebar':'Collapse sidebar');sidebarToggle.title=collapsed?'Expand sidebar':'Collapse sidebar';sidebarToggle.textContent='▣';document.querySelectorAll('#tabs [data-t]').forEach(b=>{b.title=b.textContent.trim()})}
sidebarToggle.addEventListener('click',()=>setSidebarCollapsed(!document.body.classList.contains('sidebar-collapsed')));
document.querySelectorAll('#tabs [data-t]').forEach(b=>{b.title=b.textContent.trim()});
/* Start collapsed every load */
setSidebarCollapsed(true);

$('tabs').addEventListener('click',e=>{const b=e.target.closest('[data-t]');if(b)nav(b.dataset.t)});
$('tabs').addEventListener('keydown',e=>{
  const i=TABS.findIndex(x=>$('tab-'+x).getAttribute('aria-selected')==='true');
  const k={ArrowDown:1,ArrowUp:-1}[e.key];
  if(k){const t=TABS[(i+k+TABS.length)%TABS.length];nav(t);$('tab-'+t).focus()}
});

/* ---- status ---- */
function render(){
  const on=st.online,run=on&&(st.running===true||Date.now()<runUntil)||Date.now()<runUntil;
  const label=!on&&!run?'Offline':run?'Running':st.state==='error'?'Error':st.armed?'Armed':'Ready';
  chip('cConn',on||run?'Online':'Offline',on||run?'good':'bad');
  chip('cState',label,label==='Offline'?'bad':run?'info':label==='Error'?'bad':st.armed?'warn':'good');
  $('armTitle').textContent=!on&&!run?'Device unreachable':st.armed?'Armed':'Locked';
  $('armText').textContent=!on&&!run?'Check the Wi-Fi connection to the device.':st.armed?'Scripts can run until you disarm.':'Arm the device to allow scripts to run.';
  const ok=on&&!run;
  $('armBtn').disabled=!ok||st.armed;$('disarmBtn').disabled=!ok||!st.armed;
  const canRun=ok&&st.armed;
  $('runBtn').hidden=run;
  $('stopBtn').hidden=!run;
  $('runBtn').disabled=!canRun||!$('name').value.trim();
  $('runBtn').title=canRun?'':'Arm the device first';
  $('stopBtn').disabled=!on||!run;
  document.querySelectorAll('.qrun').forEach(b=>{b.hidden=run;b.disabled=!canRun;b.title=canRun?'':'Arm the device first'});
  document.querySelectorAll('.qstop').forEach(b=>{b.hidden=!run;b.disabled=!on||!run});
  return label;
}
function apply(s){
  st=Object.assign({},s,{online:true});fails=0;
  updateRunProgress(s);
  if(s.running!==true)runUntil=0;
  const label=render();
  if(label!==prev){log('Device state: '+label);prev=label}
  $('vSsid').textContent=s.ssid||'-';
  $('vIp').textContent=s.ip||location.hostname;
  $('vFree').textContent=s.fsFree!=null?fmtB(s.fsFree):'-';
  $('vUp').textContent=s.uptime!=null?fmtUp(s.uptime):'-';
  const transportLabel=s.transport==='ble'?'Bluetooth HID':s.transport==='usb'?'USB HID':'Unknown';
  chip('cTransport',transportLabel,'');
  $('cTransport').classList.toggle('mode-usb',s.transport==='usb');
  $('cTransport').classList.toggle('mode-ble',s.transport==='ble');
  $('tUsb').classList.toggle('mode-active',s.transport==='usb');
  $('tBle').classList.toggle('mode-active',s.transport==='ble');
  if (typeof s.ledEnabled === 'boolean') $('ledEnabled').checked=s.ledEnabled;
  // The status JSON does not include an "online" field. A successful
  // /api/status response is what establishes st.online in apply().
  $('tUsb').disabled=!st.online||st.running===true;
  $('tBle').disabled=!st.online||st.running===true;
}
async function poll(){
  if(polling||document.hidden)return;polling=true;
  try{apply(JSON.parse(await api('/api/status',null,2500)))}
  catch(e){
    fails++;
    if(Date.now()<runUntil){render()}
    else if(fails>=2){if(st.online)log('Device offline: '+e.message);st.online=false;prev='Offline';render()}
  }finally{polling=false}
}


function updateRunProgress(s){
  const panel=$('runProgress'),hl=$('lineHighlight');
  const running=s.running===true||Date.now()<runUntil;
  const script=String(s.runningScript||'');
  const line=Number(s.currentLine||0);
  const total=Number(s.totalLines||0);
  if(!running){panel.hidden=true;hl.style.display='none';activeRunLine=0;return}
  panel.hidden=false;
  if(!line||line<1){
    $('runProgressText').textContent='Script running — waiting for firmware line telemetry';
    $('runProgressLine').textContent='Line unavailable';
    hl.style.display='none';activeRunLine=0;return;
  }
  const sameScript=!script||normName($('name').value)===normName(script)||loaded===normName(script);
  $('runProgressText').textContent=sameScript?'Currently executing':'Running '+(script||'another script')+' — open it in the editor to follow';
  $('runProgressLine').textContent='LINE '+line+(total>0?' / '+total:'');
  if(sameScript){activeRunLine=line;positionLineHighlight();}else{activeRunLine=0;hl.style.display='none'}
}
function positionLineHighlight(){
  const e=$('body'),h=$('lineHighlight');
  if(!activeRunLine){h.style.display='none';return}
  const lineHeight=parseFloat(getComputedStyle(e).lineHeight)||20.8;
  h.style.top=(9+(activeRunLine-1)*lineHeight-e.scrollTop)+'px';
  h.style.height=lineHeight+'px';h.style.display='block';
}

/* ---- script list ---- */
function btn(text,cls,fn){const b=document.createElement('button');b.type='button';b.className='btn sm '+cls;b.textContent=text;b.onclick=fn;return b}
function row(n,quick){
  const li=document.createElement('li');li.className='item'+(n===loaded?' sel':'');
  const b=document.createElement('button');b.type='button';b.className='nm';b.textContent=n;b.title='Open '+n;b.onclick=()=>openScript(n,true);
  const a=document.createElement('span');a.className='acts';
  if(quick){
    a.append(btn('Run','primary qrun',once(async()=>{if(await openScript(n,false))await runScript()})));
    a.append(btn('Stop','danger qstop',once(stopScript)));
  }else a.append(btn('Delete','danger',once(()=>delScript(n))));
  li.append(b,a);return li;
}
function empty(t){const e=document.createElement('li');e.className='empty';e.textContent=t;return e}
function renderLists(){
  const q=$('filter').value.trim().toLowerCase(),all=[...scripts].sort();
  const f=all.filter(n=>n.toLowerCase().includes(q));
  $('list').replaceChildren(...(f.length?f.map(n=>row(n,false)):[empty(q?'No script matches the filter.':'No scripts yet. Select New to write one.')]));
  $('quick').replaceChildren(...(all.length?all.map(n=>row(n,true)):[empty('No scripts yet. Open Scripts to write one.')]));
  render();
}
async function loadList(){
  try{const d=JSON.parse(await api('/api/list'));scripts=Array.isArray(d)?[...new Set(d)]:[];renderLists()}
  catch(e){toast('Could not load scripts: '+e.message,true);log('List failed: '+e.message);scripts=[];renderLists()}
}

/* ---- DuckyScript syntax highlighting ---- */
const HIGHLIGHT_CMDS=new Set(['REM','REM_BLOCK','END_REM','DEFAULT_DELAY','DEFAULTDELAY','STRING_DELAY','STRINGDELAY','DELAY','STRING','STRINGLN','ENTER','TAB','ESC','ESCAPE','SPACE','BACKSPACE','DELETE','CAPSLOCK','UP','DOWN','LEFT','RIGHT','HOME','END','PAGEUP','PAGEDOWN','F1','F2','F3','F4','F5','F6','F7','F8','F9','F10','F11','F12','GUI','WINDOWS','CTRL','CONTROL','ALT','SHIFT','HOLD','RELEASE','REPEAT']);
function escapeHtml(v){return v.replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}
function highlightScript(){
  const editor=$('body'),layer=$('syntaxLayer'),numbers=$('lineNumbers');
  if(!editor||!layer||!numbers)return;
  const lines=editor.value.split('\n');
  let inBlock=false;
  layer.innerHTML=lines.map(raw=>{
    const trimmed=raw.trim();
    if(!trimmed)return escapeHtml(raw);
    const first=trimmed.split(/\s+/,1)[0].toUpperCase();
    if(inBlock||first==='REM'||first==='REM_BLOCK'){
      if(first==='END_REM')inBlock=false;
      else if(first==='REM_BLOCK')inBlock=true;
      return '<span class="tok-comment">'+escapeHtml(raw)+'</span>';
    }
    // Tokenize the entire line rather than just its first word. This allows
    // chained commands (for example: DELAY 500 STRING Hello) to be colored.
    const tokenRe=/"(?:[^"\\]|\\.)*"|\S+/g;
    let out='',last=0,match,previousCommand='';
    while((match=tokenRe.exec(raw))!==null){
      const token=match[0],upper=token.toUpperCase(),before=raw.slice(last,match.index);
      out+=escapeHtml(before);
      let cls='';
      if(token.startsWith('"')) cls='tok-string';
      else if(previousCommand==='DELAY' && /^\d+$/.test(token)) cls='tok-duration';
      else if(HIGHLIGHT_CMDS.has(upper)) cls='tok-cmd';
      else if(match.index===raw.search(/\S/)) cls='tok-unknown';
      out+=cls?'<span class="'+cls+'">'+escapeHtml(token)+'</span>':escapeHtml(token);
      if(!token.startsWith('"')&&HIGHLIGHT_CMDS.has(upper)) previousCommand=upper;
      else if(previousCommand==='DELAY'&&/^\d+$/.test(token)) previousCommand='';
      else if(!token.startsWith('"')) previousCommand='';
      last=match.index+token.length;
    }
    return out+escapeHtml(raw.slice(last));
  }).join('\n');
  numbers.textContent=lines.map((_,i)=>String(i+1)).join('\n');
  syncEditorViewport();
}
function syncEditorViewport(){
  const editor=$('body'),layer=$('syntaxLayer');
  if(!editor||!layer)return;
  layer.scrollTop=editor.scrollTop;
  layer.scrollLeft=editor.scrollLeft;
  const numbers=$('lineNumbers');if(numbers)numbers.scrollTop=editor.scrollTop;
  positionLineHighlight();
}
/* ---- editor ---- */
function lint(t){
  const out=[];let inBlock=false;
  t.split('\n').forEach((raw,i)=>{
    const l=raw.trim(),p='Line '+(i+1)+': ';
    const u=l.toUpperCase();
    if(inBlock){if(u==='END_REM')inBlock=false;return}
    if(u==='REM_BLOCK'){inBlock=true;return}
    if(!l)return;
    const m=l.match(/^(\S+)\s*(.*)$/),c=m[1].toUpperCase(),a=m[2].trim();
    if(!CMDS.has(c)){out.push(p+'unknown command '+m[1]);return}
    if(NUM.has(c)&&!/^\d+$/.test(a))out.push(p+c+' needs a whole number');
    if(c==='STRING'&&!a)out.push(p+'STRING has no text');
  });
  return out;
}
function lintNow(){
  highlightScript();
  const t=$('body').value,n=bytes(t),issues=lint(t),l=$('lint');
  $('count').textContent=n+' / '+MAX+' bytes';$('count').className=n>MAX?'err':'mute';
  if(!loaded&&!t&&!$('name').value){l.textContent='No script open';l.className='mute'}
  else if(issues.length){l.textContent=issues.slice(0,3).join(' | ')+(issues.length>3?' (+'+(issues.length-3)+' more)':'');l.className='err'}
  else{l.textContent='Syntax OK';l.className='ok'}
}
function setDirty(d){dirty=d;$('edState').textContent=d?'Unsaved changes':loaded?'Saved: '+loaded:'No file open';render()}
async function openScript(n,show){
  if(dirty&&!confirm('Discard unsaved changes in the editor?'))return false;
  try{
    const t=await api('/api/load?name='+encodeURIComponent(n));
    $('name').value=n;$('body').value=t;loaded=n;setDirty(false);lintNow();renderLists();
    if(show)nav('scripts');
    return true;
  }catch(e){toast('Could not open '+n+': '+e.message,true);log('Open failed ('+n+'): '+e.message);return false}
}
async function saveScript(){
  const n=normName($('name').value);
  if(!n){toast('Enter a file name first.',true);$('name').focus();return false}
  const body=$('body').value;
  if(bytes(body)>MAX){toast('Script is over the '+MAX+' byte limit.',true);return false}
  if(n!==loaded&&scripts.includes(n)&&!confirm('Replace the existing script '+n+'?'))return false;
  try{
    await api('/api/save?name='+encodeURIComponent(n),{method:'POST',headers:{'Content-Type':'text/plain'},body:body});
    $('name').value=n;loaded=n;setDirty(false);log('Saved '+n);toast('Saved '+n);await loadList();return true;
  }catch(e){toast('Save failed: '+e.message,true);log('Save failed ('+n+'): '+e.message);return false}
}
function readFileAsText(file){
  return new Promise((resolve,reject)=>{
    const r=new FileReader();
    r.onload=()=>resolve(String(r.result));
    r.onerror=()=>reject(r.error||new Error('Could not read the file'));
    r.readAsText(file);
  });
}
async function uploadFile(file){
  if(dirty&&!confirm('Discard unsaved changes in the editor?'))return;
  try{
    const text=await readFileAsText(file);
    if(bytes(text)>MAX){toast('File is over the '+MAX+' byte limit.',true);return}
    $('name').value=file.name;$('body').value=text;loaded='';setDirty(true);lintNow();
    await saveScript();
  }catch(e){toast('Upload failed: '+e.message,true);log('Upload failed: '+e.message)}
}
function downloadScript(){
  const n=loaded||normName($('name').value);
  if(!n){toast('Open or save a script first.',true);return}
  const a=document.createElement('a');
  a.href='/api/download?name='+encodeURIComponent(n);a.download=n;
  document.body.appendChild(a);a.click();a.remove();
  log('Downloaded '+n);
}
async function delScript(n){
  if(!confirm('Delete '+n+' from the device?'))return;
  try{
    await api('/api/delete?name='+encodeURIComponent(n),{method:'POST'});
    log('Deleted '+n);toast('Deleted '+n);
    if(n===loaded){loaded='';$('name').value='';$('body').value='';setDirty(false);lintNow()}
    await loadList();
  }catch(e){toast('Delete failed: '+e.message,true);log('Delete failed ('+n+'): '+e.message)}
}
async function runScript(){
  const n=normName($('name').value);
  if(!n)return;
  if(!st.armed){toast('Arm the device first.',true);return}
  if(dirty&&!await saveScript())return;
  if(!confirm('Run '+n+' on the connected computer now? Continue only on a system you own or are authorized to test.'))return;
  try{
    await api('/api/run?name='+encodeURIComponent(n),{method:'POST'},8000);
    runUntil=Date.now()+120000;log('Run started: '+n);toast('Running '+n);render();
  }catch(e){toast('Run refused: '+e.message,true);log('Run refused ('+n+'): '+e.message);poll()}
}
async function stopScript(){
  try{
    await api('/api/stop',{method:'POST'},5000);
    log('Stop requested');toast('Stopping script…');
    await poll();
  }catch(e){toast('Could not stop script: '+e.message,true);log('Stop failed: '+e.message)}
}

/* ---- interlock ---- */
async function arm(){
  if(!confirm('Arm the device? It stays armed until you press Disarm. Continue only in an authorized lab.'))return;
  try{await api('/api/arm',{method:'POST'});log('Armed from the web panel');toast('Device armed');await poll()}
  catch(e){toast('Arm failed: '+e.message,true);log('Arm failed: '+e.message)}
}
async function disarm(){
  try{await api('/api/disarm',{method:'POST'});log('Disarmed from the web panel');toast('Device disarmed');await poll()}
  catch(e){toast('Disarm failed: '+e.message,true);log('Disarm failed: '+e.message)}
}

/* ---- access point (hide SSID) ---- */
async function loadAp(){
  try{
    // The firmware exposes the current AP setting through /api/status.
    const d=JSON.parse(await api('/api/status',null,4000));
    $('hideAp').checked=!!d.apHidden;
    log('Access point setting loaded: hide='+(d.apHidden?'on':'off'));
  }catch(e){toast('Could not read access point setting: '+e.message,true);log('AP load failed: '+e.message)}
}
async function loadLedSetting(){
  try{
    const d=JSON.parse(await api('/api/status',null,4000));
    $('ledEnabled').checked=d.ledEnabled!==false;
  }catch(e){toast('Could not read LED setting: '+e.message,true)}
}
async function saveLedSetting(){
  const enabled=$('ledEnabled').checked;
  try{
    await api('/api/led?enabled='+(enabled?'1':'0'),{method:'POST'},5000);
    toast(enabled?'Status LED enabled':'Status LED disabled');
    log('Status LED '+(enabled?'enabled':'disabled'));
    await poll();
  }catch(e){
    $('ledEnabled').checked=!enabled;
    toast('Could not save LED setting: '+e.message,true);
    log('LED setting failed: '+e.message);
  }
}
$('ledEnabled').addEventListener('change',once(saveLedSetting));

async function setTransport(type){
  try{
    const result=await api('/api/transport?type='+encodeURIComponent(type),{method:'POST'},5000);
    log('Keyboard transport: '+result);
    toast('Transport set to '+(result==='ble'?'Bluetooth HID':'USB HID'));
    await poll();
  }catch(e){
    toast('Could not switch transport: '+e.message,true);
    log('Transport switch failed: '+e.message);
  }
}
$('tUsb').onclick=once(()=>setTransport('usb'));
$('tBle').onclick=once(()=>setTransport('ble'));

async function saveAp(){
  const hide=$('hideAp').checked;
  try{
    // Match handleApiWifiHidden(): it expects a "hidden" query parameter.
    await api('/api/wifi/hidden?hidden='+(hide?'1':'0'),{method:'POST'},6000);
    log('Access point hide '+(hide?'enabled':'disabled'));
    toast(hide?'Access point is now hidden from new Wi-Fi scans':'Access point is now visible in Wi-Fi scans');
    await loadAp();
  }catch(e){toast('Could not save access point setting: '+e.message,true);log('AP save failed: '+e.message)}
}

/* ---- wiring ---- */
$('armBtn').onclick=once(arm);$('disarmBtn').onclick=once(disarm);
$('saveAp').onclick=once(saveAp);$('loadAp').onclick=once(loadAp);
$('saveBtn').onclick=once(saveScript);$('runBtn').onclick=once(runScript);$('stopBtn').onclick=once(stopScript);
$('uploadBtn').onclick=()=>$('uploadInput').click();
$('uploadInput').onchange=e=>{const f=e.target.files&&e.target.files[0];e.target.value='';if(f)once(uploadFile)(f)};
$('downloadBtn').onclick=downloadScript;
$('reload1').onclick=$('reload2').onclick=loadList;
$('filter').oninput=renderLists;
$('body').oninput=()=>{if(!dirty)setDirty(true);lintNow()};
$('body').onscroll=syncEditorViewport;
$('name').oninput=()=>{render();if(activeRunLine)positionLineHighlight()};
$('newBtn').onclick=()=>{
  if(dirty&&!confirm('Discard unsaved changes in the editor?'))return;
  $('name').value='new-script.txt';$('body').value='REM Describe what this script does\nDEFAULT_DELAY 100\n';
  loaded='';setDirty(true);lintNow();renderLists();$('body').focus();
};
$('clearLog').onclick=()=>{$('log').textContent=''};
$('copyLog').onclick=()=>{
  const t=$('log').textContent;
  (navigator.clipboard?navigator.clipboard.writeText(t):Promise.reject()).then(()=>toast('Log copied'),()=>{const r=document.createRange();r.selectNodeContents($('log'));const s=getSelection();s.removeAllRanges();s.addRange(r);toast('Press Ctrl+C to copy the selected log',false)});
};
document.addEventListener('keydown',e=>{
  if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='s'){e.preventDefault();if(!$('p-scripts').hidden)once(saveScript)()}
});
window.addEventListener('beforeunload',e=>{if(dirty){e.preventDefault();e.returnValue=''}});
document.addEventListener('visibilitychange',()=>{if(!document.hidden)poll()});

go(location.hash.slice(1));
log('Control panel ready.');
loadList();poll();setInterval(poll,3000);
loadAp();
</script>
</body>
</html>
)rawliteral";
