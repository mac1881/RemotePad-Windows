#pragma once
#include <Arduino.h>
const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>RemotePad v9</title><style>
*{box-sizing:border-box}body{margin:auto;max-width:620px;padding:16px;background:#101827;color:#eef4ff;font:16px system-ui}
h1{margin:8px 0}p{color:#a5b4cc;margin:6px 0 12px}.panel{background:#1b283d;border:1px solid #344762;border-radius:16px;padding:12px;margin:12px 0}
.pad{height:230px;display:grid;place-items:center;text-align:center;touch-action:none;user-select:none;background:#253650;border-radius:12px;color:#c5d5ed}
.row{display:flex;gap:8px;margin:8px 0}button{flex:1;background:#2b405e;color:#fff;border:1px solid #4a6082;border-radius:12px;padding:14px 6px;font:15px system-ui;touch-action:manipulation;user-select:none}
button:active{background:#40658c}.scroll{touch-action:none}label{display:block;margin:9px 0;color:#c5d5ed}input[type=range]{width:100%}
/* Keep long presses on controls from selecting text or opening iOS callouts. */
button,button *, .pad, .pad *, #screen{
 -webkit-user-select:none;user-select:none;-webkit-touch-callout:none;
 -webkit-user-drag:none;
}
textarea{width:100%;background:#101827;color:white;border:1px solid #4a6082;border-radius:10px;padding:10px;font:16px system-ui}
#status{font-size:14px;color:#e9b65d}#status.online{color:#64dca1}summary{cursor:pointer;color:#c5d5ed}
.keyboard{display:grid;gap:5px;user-select:none;-webkit-user-select:none}
.kbrow{display:flex;gap:4px;justify-content:center}
.kbrow button{min-width:0;flex:var(--w) 1 0;padding:12px 1px;border-radius:7px;font-size:clamp(10px,2.7vw,16px);touch-action:manipulation;overflow:hidden}
.kbrow button.special{background:#354765;color:#d2e3fa}
.kbrow button.active,.kbrow button.special.active{background:#3279b7;border-color:#86c5ff}
.kbrow button:active{background:#5085b8}
#kbmsg{font-size:13px;color:#a5b4cc;min-height:18px}
select,input[type=text]{background:#101827;color:#eef4ff;border:1px solid #4a6082;border-radius:8px;padding:9px;font:15px system-ui;max-width:100%}
.viewport{overflow:auto;max-height:65vh;border-radius:10px;background:#101827;overscroll-behavior:contain}
#screen{display:none;width:100%;max-width:none;user-select:none;-webkit-user-drag:none;touch-action:none}
.shortcut{display:flex;gap:6px;margin:6px 0}.shortcut button:first-child{flex:1}
.checks{display:flex;flex-wrap:wrap;gap:10px}.checks label{margin:4px 0}
body.light{background:#eef3f9;color:#17263a;color-scheme:light}
body.light .panel{background:#fff;border-color:#c9d5e3}
body.light p,body.light label,body.light summary,body.light #kbmsg{color:#41546c}
body.light .pad,body.light .viewport{background:#dce7f3;color:#263e58}
body.light button{background:#e0eafa;color:#18304d;border-color:#a8bbd3}
body.light button.active,body.light button:active{background:#9cc7f4}
button.locked,body.light button.locked{background:#276e56;color:white;border-color:#63c99c}
body.light .kbrow button.special{background:#d6e4f5;color:#18304d}
body.light select,body.light input[type=text],body.light textarea{background:#fff;color:#17263a;border-color:#a8bbd3}
.toolbar{display:flex;align-items:center;justify-content:space-between;gap:8px}
.toolbar button{flex:0 0 auto;padding:8px 12px}
#pcStats{font-variant-numeric:tabular-nums;line-height:1.6}
</style></head><body>
<div class="toolbar"><h1>RemotePad <small>v9</small></h1><div style="display:flex;gap:6px"><button id="langToggle" type="button">Türkçe</button><button id="theme">Light theme</button></div></div><div id="status">Waiting for Windows</div>
<div class="panel"><h2 style="margin:4px 0">PC screen</h2>
<button id="viewButton" style="width:100%" disabled>Start screen preview</button>
<p id="viewStatus">Waiting for the Windows receiver.</p>
<div class="row"><select id="pointMode" aria-label="Screen action">
<option value="CLICK">Click</option><option value="RIGHT">Right click</option>
<option value="DRAG">Drag</option><option value="PAN">Pan screen</option></select>
<select id="zoom" aria-label="Zoom"><option value="1">1×</option><option value="1.5">1.5×</option>
<option value="2">2×</option><option value="3">3×</option></select></div>
<label>Wi-Fi image quality <select id="quality"><option value="eco">Economy</option>
<option value="balanced" selected>Balanced</option><option value="clear">High</option></select></label>
<div class="viewport" id="viewport"><img id="screen" alt="PC screen preview" draggable="false"></div>
</div>
<div class="panel"><div class="pad" id="pad">One finger: move mouse<br>Two fingers: scroll vertically or horizontally</div>
<div class="row"><button data-c="LEFT">Left click</button><button data-c="RIGHT">Right click</button></div>
<div class="row"><button data-c="DOUBLE">Double click</button><button data-c="MIDDLE">Middle click</button></div>
<button id="dragLock" style="width:100%">Enable drag lock</button>
<p>When enabled, use the touchpad to drag. Disable it when finished.</p>
<div class="row"><button class="scroll" data-scroll="1">▲ Up</button><button class="scroll" data-scroll="-1">▼ Down</button></div>
<div class="row"><button class="scroll" data-hscroll="-1">◀ Scroll left</button><button class="scroll" data-hscroll="1">Scroll right ▶</button></div>
<p>Scroll with two fingers or hold a scroll button. Speed 5 is the fastest.</p>
<label>Scroll speed <span id="sv"></span></label><input id="speed" type="range" min="1" max="5" value="4">
<label>Mouse sensitivity <span id="mv"></span></label><input id="sens" type="range" min="1" max="5" value="3"></div>
<div class="panel"><h2 style="margin:4px 0">Window controls</h2>
<p>Applies to the active window on the PC.</p>
<div class="row"><button data-window="MAX">Maximize</button><button data-window="MIN">Minimize</button><button data-window="RESTORE">Restore</button></div>
<div class="row"><button data-window="LEFT">Snap left</button><button data-window="RIGHT">Snap right</button></div></div>
<div class="panel"><details><summary>Keyboard shortcuts</summary>
<div class="row"><button data-c="ALT_TAB">Alt + Tab</button><button data-c="WIN_D">Desktop</button><button data-c="WIN_E">File Explorer</button></div>
<div class="row"><button data-c="CTRL_L">Ctrl + L</button><button data-c="ESC">Esc</button><button data-c="ENTER">Enter</button><button data-c="TAB">Tab</button></div>
</details></div>
<div class="panel"><details><summary>Text input</summary>
<p>Select the text field on your PC first.</p><textarea id="text" rows="3" placeholder="Type text..."></textarea>
<button id="sendText" style="width:100%;margin-top:8px">Send text to PC</button>
<div class="row"><button id="clipCopy">Copy to PC clipboard</button><button id="clipPaste">Paste on PC</button></div>
<p>Paste copied phone text into the field. Clipboard limit: 240 UTF-8 bytes.</p>
</details></div>
<div class="panel"><details id="statsPanel"><summary>PC status panel</summary>
<p id="pcStats">Stats are measured when this panel opens.</p></details></div>
<div class="panel"><details><summary>Create a macro</summary>
<p>Create buttons that run saved shortcuts in sequence.</p>
<input id="macroName" type="text" maxlength="28" placeholder="Macro name">
<select id="macroStep"></select><button id="addStep">Add step</button>
<p id="stepList">No steps</p><button id="saveMacro">Save macro</button>
<div id="macros"></div></details></div>
<div class="panel"><h2 style="margin:4px 0">Custom shortcuts</h2><div id="presets"></div>
<details><summary>Add shortcut</summary>
<label>Name <input id="presetName" type="text" maxlength="28" placeholder="Example: Copy"></label>
<label>Type <select id="presetType"><option value="key">Key combination</option><option value="app">App</option></select></label>
<div class="checks" id="presetMods"><label><input type="checkbox" value="1"> Ctrl</label>
<label><input type="checkbox" value="2"> Alt</label><label><input type="checkbox" value="4"> Shift</label>
<label><input type="checkbox" value="8"> Win</label></div>
<label>Key / app <select id="presetKey"></select></label>
<button id="savePreset" style="width:100%">Save</button></details></div>
<div class="panel" style="padding:8px"><h2 style="margin:4px 0">PC keyboard</h2>
<p style="font-size:13px">Tap Ctrl, Alt, Win, or Shift, then tap another key. Landscape mode may be easier.</p>
<div id="keyboard" class="keyboard"></div><div id="kbmsg" aria-live="polite"></div>
<details style="margin-top:8px"><summary>Numeric keypad</summary><div id="numpad" class="keyboard" style="margin-top:6px"></div></details>
</div>
<script>
const token='__TOKEN__', $=id=>document.getElementById(id), pad=$('pad');
function isControlTarget(target){
 return target instanceof Element && !!target.closest('button, .pad, #screen');
}
for(const eventName of ['selectstart','contextmenu']){
 document.addEventListener(eventName,e=>{if(isControlTarget(e.target))e.preventDefault()});
}
const pointers=new Map(); let multi=false, dx=0,dy=0,scroll=0,hscroll=0,scrollPixels=0, busy=false, online=false;
let screenAvailable=false, viewing=false, viewGeneration=0, frameBusy=false, screenUrl='';
let viewKind='',fastBase='',fastTimer=0,fastDeadline=0,fastDirect=false,frameCount=0,frameSince=0,frameRate=0;
const queue=[]; let lastCenter=0;
let lockOn=false,lockTimer=0;
function dropLock(notify=false){
 if(!lockOn)return;
 lockOn=false;clearTimeout(lockTimer);
 $('dragLock').classList.remove('locked');$('dragLock').textContent='Enable drag lock';
 if(notify){
  const body=new URLSearchParams({token,c:'RELEASE',dx:'0',dy:'0',text:''});
  try{navigator.sendBeacon('/cmd',body)}catch(e){}
 }
}
function keepLock(){
 if(!lockOn||document.hidden)return;
 if(!queue.some(item=>item.c==='KEEPHOLD'))enqueue('KEEPHOLD');
 lockTimer=setTimeout(keepLock,1000);
}
$('dragLock').onclick=()=>{
 if(lockOn){dropLock(false);enqueue('RELEASE');return}
 if(!enqueue('HOLD'))return;
 lockOn=true;$('dragLock').classList.add('locked');
 $('dragLock').textContent='Disable drag lock';
 lockTimer=setTimeout(keepLock,1000);
};
function unlockBeforeAction(){
 if(lockOn){dropLock(false);enqueue('RELEASE')}
}
document.querySelectorAll('[data-window]').forEach(b=>b.onclick=()=>{
 unlockBeforeAction();enqueue('WINDOW',0,0,b.dataset.window);
});
let pumpTimer=0,lastSent=-1000;
function schedulePump(){
 if(!online||busy||pumpTimer||document.hidden)return;
 if(!queue.length&&!scroll&&!hscroll&&Math.abs(dx)<1&&Math.abs(dy)<1)return;
 pumpTimer=setTimeout(pump,Math.max(0,16-(performance.now()-lastSent)));
}
function flushMotion(){
 while((Math.abs(dx)>=1||Math.abs(dy)>=1)&&queue.length<95){
  const x=clamp(Math.trunc(dx),160),y=clamp(Math.trunc(dy),160);
  dx-=x;dy-=y;queue.push({c:'MOVE',x,y,text:''});
 }
}
async function pump(){
 pumpTimer=0;if(!online||busy||document.hidden)return;
 let item=queue.shift();
 if(!item&&scroll){const s=clamp(scroll,32);scroll-=s;item={c:'SCROLL',x:s,y:0,text:''}}
 if(!item&&hscroll){const s=clamp(hscroll,32);hscroll-=s;item={c:'HSCROLL',x:s,y:0,text:''}}
 if(!item&&(Math.abs(dx)>=1||Math.abs(dy)>=1)){
  const x=clamp(Math.trunc(dx),160),y=clamp(Math.trunc(dy),160);
  dx-=x;dy-=y;item={c:'MOVE',x,y,text:''};
 }
 if(!item)return;
 if(item.c==='WAIT'){busy=true;setTimeout(()=>{busy=false;schedulePump()},item.ms);return}
 busy=true;lastSent=performance.now();
 try{await post(item)}catch(e){
  queue.length=0;dx=dy=scroll=hscroll=0;dropLock(true);$('status').textContent='Connection is slow or lost';$('status').className='';
 }finally{busy=false;schedulePump()}
}
function settings(){ $('sv').textContent=$('speed').value+'/5'; $('mv').textContent=$('sens').value+'/5';
  try{localStorage.setItem('rpScrollV5',$('speed').value);localStorage.setItem('rpSens',$('sens').value)}catch(e){} }
try{ $('speed').value=localStorage.getItem('rpScrollV5')||4; $('sens').value=localStorage.getItem('rpSens')||3 }catch(e){$('speed').value=4}
$('speed').oninput=settings; $('sens').oninput=settings; settings();
function enqueue(c,x=0,y=0,text=''){
 if(!online||queue.length>=100)return false;
 if(c!=='POINT'&&c!=='KEEPHOLD')flushMotion();
 if(queue.length>=100)return false;
 queue.push({c,x,y,text});schedulePump();return true
}
async function timedFetch(url,options={}){
 const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),2000);
 try{return await fetch(url,{...options,signal:ctrl.signal})}finally{clearTimeout(timer)}
}
async function post(item){const body=new URLSearchParams({token,c:item.c,dx:String(item.x),dy:String(item.y),text:item.text});
 const r=await timedFetch('/cmd',{method:'POST',body,cache:'no-store'}); if(!r.ok)throw Error(r.status); }
const clamp=(x,n)=>Math.max(-n,Math.min(n,x));
function addScroll(n,horizontal=false){
 if(!online||!n)return;
 if(horizontal){
  if(hscroll&&Math.sign(hscroll)!==Math.sign(n))hscroll=0;
  hscroll=clamp(hscroll+n,128);
 }else{
  if(scroll&&Math.sign(scroll)!==Math.sign(n))scroll=0;
  scroll=clamp(scroll+n,128);
 }
 schedulePump();
}
let healthTimer=0,healthBusy=false;
async function health(){
 if(healthBusy)return;
 if(document.hidden){clearTimeout(healthTimer);healthTimer=setTimeout(health,5000);return}
 healthBusy=true;
 try{const r=await timedFetch('/health?token='+encodeURIComponent(token),{cache:'no-store'}); const d=await r.json(); online=!!d.pc;
 screenAvailable=!!d.screen;updateViewAvailability();
 $('status').textContent=online?'● Windows connected':'● Waiting for Windows receiver'; $('status').className=online?'online':'';
 if(!online){queue.length=0;dx=dy=scroll=hscroll=0;dropLock(true)}}catch(e){online=false;screenAvailable=false;queue.length=0;dx=dy=scroll=hscroll=0;dropLock(true);updateViewAvailability();$('status').textContent='ESP32 is not connected';$('status').className=''}
 finally{healthBusy=false;clearTimeout(healthTimer);healthTimer=setTimeout(health,online?5000:1800)}
}
health();
function viewBody(on){return new URLSearchParams({token,on:on?'1':'0'})}
function stopView(){
 if(!viewing)return;
 finishPoint(false);
 const wasUsb=viewKind==='usb';
 viewing=false;viewGeneration++;
 viewKind='';clearTimeout(fastTimer);clearTimeout(fastDeadline);
 $('screen').onload=null;$('screen').onerror=null;
 if(wasUsb)navigator.sendBeacon('/view',viewBody(false));
 $('viewButton').textContent='Start screen preview';
 $('screen').style.display='none';$('screen').removeAttribute('src');
 if(screenUrl){URL.revokeObjectURL(screenUrl);screenUrl=''}
}
function updateViewAvailability(){
 $('viewButton').disabled=!screenAvailable;
 if(!screenAvailable){stopView();$('viewStatus').textContent='Start the Windows receiver with --screen.'}
 else if(!viewing)$('viewStatus').textContent='Screen sharing is off.';
}
async function pollFrame(){
 if(!viewing||viewKind!=='usb'||frameBusy)return;
 const generation=viewGeneration;frameBusy=true;
 try{
  const r=await fetch('/frame?token='+encodeURIComponent(token)+'&t='+Date.now(),{cache:'no-store'});
  if(r.status===204){if(viewing)$('viewStatus').textContent='Waiting for the first frame…';return}
  if(!r.ok)throw Error(r.status);
  const blob=await r.blob();
  if(!viewing||viewKind!=='usb'||generation!==viewGeneration)return;
  const next=URL.createObjectURL(blob);
  $('screen').src=next;$('screen').style.display='block';
  if(screenUrl)URL.revokeObjectURL(screenUrl);screenUrl=next;
  $('viewStatus').textContent='Preview is on · frames refresh periodically.';
 }catch(e){if(viewing)$('viewStatus').textContent='Waiting for screen frame…'}finally{frameBusy=false}
}
async function beginUsb(generation){
 if(!viewing||generation!==viewGeneration)return;
 viewKind='usb';clearTimeout(fastTimer);clearTimeout(fastDeadline);
 $('screen').onload=null;$('screen').onerror=null;$('screen').removeAttribute('src');
 try{
  const r=await fetch('/view',{method:'POST',body:viewBody(true)});
  if(!r.ok)throw Error(r.status);
  if(!viewing||generation!==viewGeneration){navigator.sendBeacon('/view',viewBody(false));return}
  $('viewStatus').textContent='Waiting for USB preview…';pollFrame();
 }catch(e){if(generation===viewGeneration){stopView();$('viewStatus').textContent='Could not start preview.'}}
}
function fastFrame(generation){
 if(!viewing||viewKind!=='fast'||generation!==viewGeneration)return;
 const img=$('screen');
 const fallback=()=>{
  if(!viewing||viewKind!=='fast'||generation!==viewGeneration)return;
  if(fastDirect){stopView();updateViewAvailability();$('viewStatus').textContent='Screen connection lost. Start the preview again.'}
  else beginUsb(generation);
 };
 img.onload=()=>{
  clearTimeout(fastDeadline);
  if(!viewing||viewKind!=='fast'||generation!==viewGeneration)return;
  img.style.display='block';
  const now=performance.now();if(!frameSince)frameSince=now;frameCount++;
  if(now-frameSince>=1000){frameRate=Math.round(frameCount*1000/(now-frameSince));frameCount=0;frameSince=now}
  $('viewStatus').textContent=(fastDirect?'Direct Wi-Fi':'Wi-Fi')+' preview · '+(frameRate||'…')+' fps';
  const delay=(fastDirect?{eco:65,balanced:30,clear:45}:{eco:350,balanced:200,clear:140})[$('quality').value]||200;
  fastTimer=setTimeout(()=>fastFrame(generation),delay);
 };
 img.onerror=fallback;clearTimeout(fastDeadline);fastDeadline=setTimeout(fallback,3500);
 img.src=fastBase+'&q='+encodeURIComponent($('quality').value)+'&t='+Date.now();
}
$('viewButton').onclick=async()=>{
 if(viewing){stopView();updateViewAvailability();return}
 viewing=true;const generation=++viewGeneration;viewKind='starting';
 $('viewButton').textContent='Stop screen preview';$('viewStatus').textContent='Connecting…';
 try{
  const r=await fetch('/streamcfg?token='+encodeURIComponent(token),{cache:'no-store'});
  const cfg=await r.json();
  if(!viewing||generation!==viewGeneration)return;
  if(cfg.fast && /^\d{1,3}(\.\d{1,3}){3}$/.test(cfg.host) &&
     Number.isInteger(cfg.port) && /^[A-Za-z0-9_-]{32,64}$/.test(cfg.key)){
   viewKind='fast';fastDirect=!!cfg.direct;frameCount=frameSince=frameRate=0;
   fastBase=fastDirect?('/frame?key='+encodeURIComponent(cfg.key)):('http://'+cfg.host+':'+cfg.port+'/frame?key='+cfg.key);
   fastFrame(generation);return;
  }
 }catch(e){}
 if(viewing&&generation===viewGeneration)beginUsb(generation);
};
setInterval(pollFrame,3000);
window.addEventListener('pagehide',stopView);
document.addEventListener('visibilitychange',()=>{
 if(document.hidden){stopView();dropLock(true);updateViewAvailability();queue.length=0;dx=dy=scroll=hscroll=0}
 else health();
});
let activePoint=null,dragKeep=0,lastPointSend=0;
const screenEl=$('screen'), viewport=$('viewport');
function pointAt(e){
 const r=screenEl.getBoundingClientRect();
 return {x:Math.round(Math.max(0,Math.min(1,(e.clientX-r.left)/r.width))*10000),
         y:Math.round(Math.max(0,Math.min(1,(e.clientY-r.top)/r.height))*10000)};
}
function sendPoint(mode,p){
 if(!online)return;
 if(mode==='MOVE'){
  const last=queue[queue.length-1];
  if(last&&last.c==='POINT'&&last.text==='MOVE'){last.x=p.x;last.y=p.y;return}
  if(queue.length>80)return;
 }
 if(mode==='UP'){
  for(let i=queue.length-1;i>=0;i--)if(queue[i].c==='POINT'&&queue[i].text==='MOVE')queue.splice(i,1);
  queue.push({c:'POINT',x:p.x,y:p.y,text:mode});schedulePump();return;
 }
 enqueue('POINT',p.x,p.y,mode);
}
function finishPoint(allowClick){
 if(!activePoint)return;
 const a=activePoint;activePoint=null;clearInterval(dragKeep);
 if(a.mode==='DRAG')sendPoint('UP',a.pos);
 else if(allowClick&&!a.moved)sendPoint(a.mode,a.pos);
}
$('pointMode').onchange=()=>{
 finishPoint(false);
 screenEl.style.touchAction=$('pointMode').value==='PAN'?'pan-x pan-y':'none';
};
$('zoom').onchange=()=>{
 finishPoint(false);
 const old=screenEl.getBoundingClientRect().width||viewport.clientWidth;
 const cx=(viewport.scrollLeft+viewport.clientWidth/2)/old;
 const cy=(viewport.scrollTop+viewport.clientHeight/2)/old;
 screenEl.style.width=(Number($('zoom').value)*100)+'%';
 const width=screenEl.getBoundingClientRect().width;
 viewport.scrollLeft=Math.max(0,cx*width-viewport.clientWidth/2);
 viewport.scrollTop=Math.max(0,cy*width-viewport.clientHeight/2);
};
screenEl.onpointerdown=e=>{
 const mode=$('pointMode').value;
 if(!viewing||mode==='PAN'||activePoint||!online)return;
 unlockBeforeAction();
 e.preventDefault();screenEl.setPointerCapture(e.pointerId);
 const pos=pointAt(e);
 activePoint={id:e.pointerId,mode,pos,startX:e.clientX,startY:e.clientY,moved:false};
 if(mode==='DRAG'){sendPoint('DOWN',pos);dragKeep=setInterval(()=>{
  if(activePoint&&activePoint.mode==='DRAG')sendPoint('MOVE',activePoint.pos);
 },800)}
};
screenEl.onpointermove=e=>{
 const a=activePoint;if(!a||a.id!==e.pointerId)return;
 a.pos=pointAt(e);
 if(Math.hypot(e.clientX-a.startX,e.clientY-a.startY)>12)a.moved=true;
 if(a.mode==='DRAG'&&performance.now()-lastPointSend>70){
  lastPointSend=performance.now();sendPoint('MOVE',a.pos);
 }
};
screenEl.onpointerup=e=>{if(activePoint&&activePoint.id===e.pointerId){
 activePoint.pos=pointAt(e);finishPoint(true);
}};
screenEl.onpointercancel=screenEl.onlostpointercapture=e=>{
 if(activePoint&&activePoint.id===e.pointerId)finishPoint(false);
};
function center(){let a=[...pointers.values()];return a.reduce((s,p)=>s+p.y,0)/a.length}
let lastCenterX=0,gestureX=0,gestureY=0,gestureAxis='';
function centerX(){let a=[...pointers.values()];return a.reduce((s,p)=>s+p.x,0)/a.length}
pad.addEventListener('pointerdown',e=>{e.preventDefault();if(pointers.size>=2)return;
 pointers.set(e.pointerId,{x:e.clientX,y:e.clientY});pad.setPointerCapture(e.pointerId);
 if(pointers.size===2){multi=true;lastCenter=center();lastCenterX=centerX();scrollPixels=0;gestureX=gestureY=0;gestureAxis=''} });
pad.addEventListener('pointermove',e=>{if(!pointers.has(e.pointerId))return;
 let p=pointers.get(e.pointerId),ox=p.x,oy=p.y;p.x=e.clientX;p.y=e.clientY;
 if(pointers.size===2){
  let cy=center(),cx=centerX(),deltaY=cy-lastCenter,deltaX=cx-lastCenterX;
  lastCenter=cy;lastCenterX=cx;
  if(!gestureAxis){
   gestureX+=deltaX;gestureY+=deltaY;
   if(Math.max(Math.abs(gestureX),Math.abs(gestureY))<10)return;
   gestureAxis=Math.abs(gestureX)>Math.abs(gestureY)*1.3?'H':'V';
   deltaX=gestureX;deltaY=gestureY;
  }
  const delta=gestureAxis==='H'?-deltaX:deltaY;
  if(delta && scrollPixels && Math.sign(delta)!==Math.sign(scrollPixels))scrollPixels=0;
  scrollPixels+=delta;
  let steps=Math.trunc(scrollPixels/12);
  if(steps){const gain=[1,2,4,7,12][Number($('speed').value)-1];
   addScroll(steps*gain,gestureAxis==='H');scrollPixels-=steps*12}}
 else if(!multi){let scale=Number($('sens').value)*0.55;dx=clamp(dx+(p.x-ox)*scale,1200);dy=clamp(dy+(p.y-oy)*scale,1200);schedulePump()} });
function end(e){pointers.delete(e.pointerId);if(!pointers.size){multi=false;scrollPixels=0}}
for(const ev of ['pointerup','pointercancel','lostpointercapture'])pad.addEventListener(ev,end);
document.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>{
 unlockBeforeAction();enqueue(b.dataset.c);
});
document.querySelectorAll('[data-scroll],[data-hscroll]').forEach(b=>{let timer,repeat;
 const horizontal=b.dataset.hscroll!==undefined;
 const fire=()=>addScroll(Number(horizontal?b.dataset.hscroll:b.dataset.scroll)*[1,2,4,6,10][Number($('speed').value)-1],horizontal);
 const stop=()=>{clearTimeout(timer);clearInterval(repeat)};
 b.onpointerdown=e=>{e.preventDefault();stop();b.setPointerCapture(e.pointerId);fire();timer=setTimeout(()=>{fire();repeat=setInterval(fire,90)},200)};
 b.onpointerup=stop;b.onpointercancel=stop;b.onlostpointercapture=stop;
 b.onkeydown=e=>{if((e.key==='Enter'||e.key===' ')&&!e.repeat){e.preventDefault();fire()}};
});
$('sendText').onclick=()=>{let t=$('text').value;if(!t)return;
 let bytes=new TextEncoder().encode(t);if(bytes.length>240){alert('Text is limited to 240 UTF-8 bytes.');return}
 if(/[\u0000-\u001f\u007f]/.test(t)){alert('Enter a single line of text.');return}
 enqueue('TEXT',0,0,btoa(String.fromCharCode(...bytes))); };
// Key definitions contain a label, an identifier and a relative width.
const S=(label,id,w=1)=>[label,'@'+id,w], M=(label,id,w=1)=>[label,'!'+id,w];
const chars=s=>Array.from(s,c=>[c,c,1]);
const rows=[
 [S('Esc','ESC'),...Array.from({length:12},(_,i)=>S('F'+(i+1),'F'+(i+1)))],
 [...chars('1234567890-='),S('⌫','BACKSPACE',1.7)],
 [S('Tab','TAB',1.5),...chars('qwertyuiop[]')],
 [M('Caps','CAPS',1.6),...chars("asdfghjkl;'"),S('↵','ENTER',1.5)],
 [M('Shift','SHIFT',1.8),...chars('zxcvbnm,./'),M('Shift','SHIFT',1.8)],
 [M('Ctrl','CTRL',1.3),M('Win','WIN'),M('Alt','ALT'),S('Space','SPACE',5),M('Alt','ALT'),M('Ctrl','CTRL',1.3)],
 [S('Ins','INSERT'),S('Del','DELETE'),S('Home','HOME'),S('End','END'),S('Pg↑','PAGEUP'),S('Pg↓','PAGEDOWN')],
 [S('←','LEFT'),S('↑','UP'),S('↓','DOWN'),S('→','RIGHT'),S('PrtSc','PRINTSCREEN'),S('Pause','PAUSE')],
 [M('Symbols','SYMBOLS',2),S('Start','WINKEY'),S('Menu','APPS'),S('Num','NUMLOCK'),S('Scroll','SCROLLLOCK'),S('Grave','GRAVE')]
];
const nums=[
 [S('Num','NUMLOCK'),['/','/'],['*','*'],['-','-']],
 [...chars('789'),['+','+']], [...chars('456'),S('Enter','ENTER')],
 [...chars('123'),S('Enter','ENTER')], [...chars('0.'),S('Del','DELETE')]
];
const mods={CTRL:1,ALT:2,SHIFT:4,WIN:8}; let mask=0,caps=false,symbols=false;
const shifted={'1':'!','2':'@','3':'#','4':'$','5':'%','6':'^','7':'&','8':'*','9':'(','0':')',
 '-':'_','=':'+','.':'>',',':'<','\x60':'~','[':'{',']':'}','\\':'|',';':':',"'":'"','/':'?'};
const symRows=['!@#$%^&*()','[]{}\\|;:',"'\"/?_+~\x60"];
function labelFor(id,label){
 if(id[0]==='@'||id[0]==='!')return label;
 if((mask&4)&&shifted[id])return shifted[id];
 if(/[a-z]/i.test(id)&&(caps!==!!(mask&4)))return id.toUpperCase();
 return label;
}
function renderKeys(){
 const make=(container,data)=>{container.replaceChildren();
  for(const row of data){const line=document.createElement('div');line.className='kbrow';
   for(const [label,id,w=1] of row){const b=document.createElement('button');b.type='button';
    b.style.setProperty('--w',w);b.textContent=labelFor(id,label);
    if(id[0]==='@'||id[0]==='!')b.classList.add('special');
    if(id==='!CAPS'&&caps||id==='!SYMBOLS'&&symbols||id[0]==='!'&&(mask&mods[id.slice(1)]))b.classList.add('active');
    let delay,repeat,repeated=false;
    const stop=()=>{clearTimeout(delay);clearInterval(repeat)};
    if(['@BACKSPACE','@LEFT','@RIGHT','@UP','@DOWN','@DELETE'].includes(id)){
     b.onpointerdown=e=>{stop();repeated=false;if(mask||!online)return;
      b.setPointerCapture(e.pointerId);
      delay=setTimeout(()=>{repeated=true;press(id);repeat=setInterval(()=>{
       if(!b.isConnected||!online){stop();return}press(id)
      },90)},450)};
     b.onpointerup=stop;b.onpointercancel=stop;b.onlostpointercapture=stop;
    }
    b.onclick=()=>{if(repeated){repeated=false;return}press(id)};line.appendChild(b);
   }container.appendChild(line);
  }
 };
 if(symbols){const sr=[rows[0],...[...symRows].map(s=>chars(s)),...rows.slice(5)];make($('keyboard'),sr)}
 else make($('keyboard'),rows);
 make($('numpad'),nums);
 $('kbmsg').textContent=[...Object.keys(mods).filter(k=>mask&mods[k]),...(caps?['Caps']:[])].join(' + ')||'Ready';
}
function press(id){
 if(id[0]==='!'){let m=id.slice(1);
  if(m==='CAPS')caps=!caps;else if(m==='SYMBOLS')symbols=!symbols;else if(mods[m])mask^=mods[m];
  renderKeys();return;
 }
 if(!online){$('kbmsg').textContent='Connect to Windows first.';return}
 let ok=false;
 if(id[0]==='@'){
  let key=id.slice(1);
  if(key==='SPACE' && mask===0)ok=enqueue('TEXT',0,0,'IA==');
  else ok=enqueue('KBD',mask,0,key);
 }else if(mask&11){
  let key=id.toUpperCase();
  const punct={'-':'MINUS','=':'EQUAL',';':'SEMICOLON',"'":'QUOTE',',':'COMMA','.':'PERIOD','/':'SLASH','\x60':'GRAVE','[':'LBRACKET',']':'RBRACKET','\\':'BACKSLASH'};
  const base=Object.keys(shifted).find(k=>shifted[k]===id);
  let km=mask;if(base){key=base.toUpperCase();km|=4}
  key=punct[key]||key;
  if(/^[A-Z0-9_]+$/.test(key))ok=enqueue('KBD',km,0,key);
  else {$('kbmsg').textContent='This character is not supported in shortcut mode.';return}
 }else{
  let out=labelFor(id,id);
  const bytes=new TextEncoder().encode(out);ok=enqueue('TEXT',0,0,btoa(String.fromCharCode(...bytes)));
 }
 if(ok){if(mask){mask=0;renderKeys()}}else $('kbmsg').textContent='Could not send command.';
}
renderKeys();
const appNames={NOTEPAD:'Notepad',CALC:'Calculator',EXPLORER:'File Explorer',SETTINGS:'Settings'};
const appChoices={...appNames,...Object.fromEntries(Array.from({length:8},(_,i)=>['APP'+(i+1),'App '+(i+1)]))};
const presetKeys=[...Array.from('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'),
 ...Array.from({length:12},(_,i)=>'F'+(i+1)),
 'TAB','ENTER','ESC','SPACE','BACKSPACE','DELETE','INSERT','HOME','END','PAGEUP','PAGEDOWN',
 'LEFT','RIGHT','UP','DOWN','PRINTSCREEN'];
const initialPresets=[
 {name:'Copy',kind:'key',key:'C',mask:1},{name:'Paste',kind:'key',key:'V',mask:1},
 {name:'Desktop',kind:'key',key:'D',mask:8},
 ...Object.entries(appNames).map(([key,name])=>({name,kind:'app',key,mask:0}))
];
let presets=initialPresets.slice();
function validPreset(p){
 return p&&typeof p.name==='string'&&p.name.length>0&&p.name.length<=28&&
  (p.kind==='app'?Object.prototype.hasOwnProperty.call(appChoices,p.key):
   p.kind==='key'&&presetKeys.includes(p.key)&&Number.isInteger(p.mask)&&p.mask>=0&&p.mask<=15);
}
try{const saved=JSON.parse(localStorage.getItem('rpPresetsV6'));
 if(Array.isArray(saved))presets=saved.filter(validPreset).slice(0,20);
}catch(e){}
function savePresets(){try{localStorage.setItem('rpPresetsV6',JSON.stringify(presets))}catch(e){}}
function showPresets(){
 const list=$('presets');list.replaceChildren();
 presets.forEach((p,i)=>{
  const row=document.createElement('div');row.className='shortcut';
  const run=document.createElement('button');run.textContent=p.name;
  run.onclick=()=>{if(p.kind==='app')enqueue('APP',0,0,p.key);else enqueue('KBD',p.mask,0,p.key)};
  const del=document.createElement('button');del.textContent='Delete';del.onclick=()=>{presets.splice(i,1);savePresets();showPresets()};
  row.append(run,del);list.appendChild(row);
 });
 fillMacroSteps();
}
function fillPresetKeys(){
 const app=$('presetType').value==='app', sel=$('presetKey');
 sel.replaceChildren();
 for(const [key,label] of (app?Object.entries(appChoices):presetKeys.map(k=>[k,k]))){
  const o=document.createElement('option');o.value=key;o.textContent=label;sel.appendChild(o);
 }
 $('presetMods').style.display=app?'none':'flex';
}
$('presetType').onchange=fillPresetKeys;
$('savePreset').onclick=()=>{
 const name=$('presetName').value.trim(),kind=$('presetType').value,key=$('presetKey').value;
 const mask=[...$('presetMods').querySelectorAll('input:checked')].reduce((n,e)=>n|Number(e.value),0);
 const p={name,kind,key,mask:kind==='app'?0:mask};
 if(!validPreset(p)||presets.length>=20){alert('Enter a name. You can add up to 20 shortcuts.');return}
 presets.push(p);savePresets();showPresets();$('presetName').value='';
};
fillPresetKeys();showPresets();
// Optional controls do no polling while closed.
let light=false;
try{light=localStorage.getItem('rpTheme')==='light'}catch(e){}
function applyTheme(){
 document.body.classList.toggle('light',light);
 $('theme').textContent=light?'Dark theme':'Light theme';
 try{localStorage.setItem('rpTheme',light?'light':'dark')}catch(e){}
}
$('theme').onclick=()=>{light=!light;applyTheme()};applyTheme();
try{const q=localStorage.getItem('rpQuality');if(['eco','balanced','clear'].includes(q))$('quality').value=q}catch(e){}
$('quality').onchange=()=>{try{localStorage.setItem('rpQuality',$('quality').value)}catch(e){}};
function sendClip(paste){
 const bytes=new TextEncoder().encode($('text').value);
 if(!bytes.length)return;
 if(bytes.length>240||bytes.includes(0)){alert('Clipboard text must be under 240 UTF-8 bytes and cannot contain a null character.');return}
 enqueue(paste?'PASTE':'CLIP',0,0,btoa(String.fromCharCode(...bytes)));
}
$('clipCopy').onclick=()=>sendClip(false);
$('clipPaste').onclick=()=>sendClip(true);
let statsTimer=0,statsBusy=false;
async function statsLoop(){
 clearTimeout(statsTimer);
 if(statsBusy||!$('statsPanel').open||document.hidden)return;
 statsBusy=true;
 try{
  if(!online){$('pcStats').textContent='Waiting for Windows connection.';return}
  enqueue('STATS');
  await new Promise(resolve=>setTimeout(resolve,400));
  if(!$('statsPanel').open||document.hidden)return;
  const r=await timedFetch('/stats?token='+encodeURIComponent(token),{cache:'no-store'}), d=await r.json();
  if(!Array.isArray(d.values)){$('pcStats').textContent='Waiting for stats.';return}
  const [cpu,ram,disk,bat]=d.values;
  $('pcStats').textContent='CPU '+(cpu<0?'measuring':cpu+'%')+' · RAM '+ram+'% · Disk '+disk+'% · Pil '+(bat<0?'n/a':bat+'%');
 }catch(e){$('pcStats').textContent='Could not read stats.'}
 finally{statsBusy=false;if($('statsPanel').open&&!document.hidden)statsTimer=setTimeout(statsLoop,5000)}
}
$('statsPanel').ontoggle=()=>{clearTimeout(statsTimer);if($('statsPanel').open)statsLoop()};
document.addEventListener('visibilitychange',()=>{clearTimeout(statsTimer);if(!document.hidden)statsLoop()});
const action=(c,key='',mask=0)=>({c,key,mask});
function runAction(a){
 if(a.c==='KBD')return enqueue('KBD',a.mask,0,a.key);
 if(a.c==='APP')return enqueue('APP',0,0,a.key);
 return enqueue(a.c);
}
let macroDraft=[],macros=[];
try{const data=JSON.parse(localStorage.getItem('rpMacrosV7'));
 if(Array.isArray(data))macros=data.filter(m=>m&&typeof m.name==='string'&&m.name.length>0&&m.name.length<=28&&
  Array.isArray(m.steps)&&m.steps.length>0&&m.steps.length<=5&&m.steps.every(validPreset)).slice(0,8);
}catch(e){}
function fillMacroSteps(){
 const box=$('macroStep');box.replaceChildren();
 presets.forEach((p,i)=>{const o=document.createElement('option');o.value=i;o.textContent=p.name;box.appendChild(o)});
}
function saveMacros(){try{localStorage.setItem('rpMacrosV7',JSON.stringify(macros))}catch(e){}}
function showMacros(){
 const box=$('macros');box.replaceChildren();
 macros.forEach((m,i)=>{
  const row=document.createElement('div');row.className='shortcut';
  const run=document.createElement('button');run.textContent=m.name;
  run.onclick=()=>{
   if(!online||queue.length>80)return;
   m.steps.forEach((p,j)=>{
    if(j)queue.push({c:'WAIT',ms:450});
    runAction(p.kind==='app'?action('APP',p.key):action('KBD',p.key,p.mask));
   });schedulePump();
  };
  const del=document.createElement('button');del.textContent='Delete';del.onclick=()=>{macros.splice(i,1);saveMacros();showMacros()};
  row.append(run,del);box.appendChild(row);
 });
}
$('addStep').onclick=()=>{
 const p=presets[Number($('macroStep').value)];
 if(!p||macroDraft.length>=5)return;
 macroDraft.push({...p});$('stepList').textContent=macroDraft.map(s=>s.name).join(' → ');
};
$('saveMacro').onclick=()=>{
 const name=$('macroName').value.trim();
 if(!name||name.length>28||!macroDraft.length||macros.length>=8){alert('Enter a name and add at least one step.');return}
 macros.push({name,steps:macroDraft.slice()});macroDraft=[];$('macroName').value='';
 $('stepList').textContent='No steps';saveMacros();showMacros();
};
fillMacroSteps();showMacros();

const uiTranslations={"Light theme":"Açık tema","Dark theme":"Koyu tema","Waiting for Windows":"Windows bekleniyor","PC screen":"PC ekranı","Start screen preview":"Önizlemeyi aç","Stop screen preview":"Önizlemeyi kapat","Waiting for the Windows receiver.":"Windows alıcısı bekleniyor.","Screen action":"Ekran işlemi","Click":"Tıkla","Right click":"Sağ tık","Drag":"Sürükle","Pan screen":"Ekranı kaydır","Zoom":"Yakınlaştırma","Wi-Fi image quality":"Wi-Fi görüntü kalitesi","Economy":"Ekonomik","Balanced":"Dengeli","High":"Yüksek","PC screen preview":"PC ekranı önizlemesi","One finger: move mouse":"Tek parmak: fareyi hareket ettir","Two fingers: scroll vertically or horizontally":"İki parmak: dikey veya yatay kaydır","Left click":"Sol tık","Double click":"Çift tık","Middle click":"Orta tık","Enable drag lock":"Sürükleme kilidini aç","Disable drag lock":"Sürükleme kilidini kapat","When enabled, use the touchpad to drag. Disable it when finished.":"Kilidi açınca dokunmatik alanla taşı. Bitince kilidi kapat.","▲ Up":"▲ Yukarı","▼ Down":"▼ Aşağı","◀ Scroll left":"◀ Sola kaydır","Scroll right ▶":"Sağa kaydır ▶","Scroll speed":"Kaydırma hızı","Mouse sensitivity":"Fare hassasiyeti","Window controls":"Pencere kontrolleri","Maximize":"Büyüt","Minimize":"Küçült","Restore":"Geri yükle","Snap left":"Sola yasla","Snap right":"Sağa yasla","Keyboard shortcuts":"Klavye kısayolları","Desktop":"Masaüstü","File Explorer":"Dosya Gezgini","Text input":"Metin girişi","Select the text field on your PC first.":"PC'de yazılacak alanı önce seç.","Type text...":"Metni yaz...","Copy to PC clipboard":"PC panosuna kopyala","Paste on PC":"PC’ye yapıştır","Create a macro":"Makro oluştur","Create buttons that run saved shortcuts in sequence.":"Kaydedilmiş kısayolları sırayla çalıştıran düğmeler oluştur.","Macro name":"Makro adı","Add step":"Adım ekle","No steps":"Adım yok","Save macro":"Makroyu kaydet","Custom shortcuts":"Özel kısayollar","Add shortcut":"Kısayol ekle","Name":"Ad","Type":"Tür","Key combination":"Tuş kombinasyonu","App":"Uygulama","Key / app":"Tuş / uygulama","Numeric keypad":"Sayısal tuş takımı","Connection is slow or lost":"Bağlantı yavaş veya kesildi","Windows connected":"Windows bağlı","Waiting for Windows receiver":"Windows alıcısı bekleniyor","ESP32 is not connected":"ESP32 bağlantısı yok","Start the Windows receiver with --screen.":"Windows alıcısını --screen seçeneğiyle başlat.","Screen sharing is off.":"Ekran paylaşımı kapalı.","Waiting for the first frame…":"İlk görüntü bekleniyor…","Preview is on · frames refresh periodically.":"Önizleme açık · görüntü belirli aralıklarla yenilenir.","Waiting for screen frame…":"Ekran görüntüsü bekleniyor…","Waiting for USB preview…":"USB önizlemesi bekleniyor…","Could not start preview.":"Önizleme başlatılamadı.","Wi-Fi screen connection lost.":"Wi-Fi görüntü bağlantısı kesildi.","Direct Wi-Fi preview · ":"Doğrudan Wi-Fi önizlemesi · ","fps":"görüntü/sn","Connecting…":"Bağlanıyor…","Text is limited to 240 UTF-8 bytes.":"Metin en fazla 240 UTF-8 bayt olabilir.","Enter a single line of text.":"Tek satır metin gir.","Space":"Boşluk","Symbols":"Semboller","Start":"Başlat","Menu":"Menü","Ready":"Hazır","Connect to Windows first.":"Önce Windows bağlantısını kur.","This character is not supported in shortcut mode.":"Bu karakter kısayol modunda desteklenmiyor.","Could not send command.":"Komut gönderilemedi.","Notepad":"Not Defteri","Calculator":"Hesap Makinesi","Settings":"Ayarlar","Copy":"Kopyala","Paste":"Yapıştır","Enter a name. You can add up to 20 shortcuts.":"Bir ad gir. En fazla 20 kısayol ekleyebilirsin.","Waiting for Windows connection.":"Windows bağlantısı bekleniyor.","Waiting for stats.":"Ölçüm bekleniyor.","measuring":"ölçülüyor","n/a":"yok","Could not read stats.":"Ölçüm alınamadı.","Enter a name and add at least one step.":"Bir ad gir ve en az bir adım ekle.","Unicode":"Türkçe","Screenshot":"Ekran görüntüsü","Screen frame":"Görüntü","fast":"hizli","Connection":"Bağlantı","Could not read mouse position.":"Fare konumu okunamadı.","Could not set mouse position.":"Fare konumu ayarlanamadı.","Could not create clipboard window.":"Pano penceresi oluşturulamadı.","Windows clipboard is busy.":"Windows panosu kullanımda.","Could not allocate clipboard memory.":"Pano belleği ayrılamadı.","Could not access clipboard memory.":"Pano belleği açılamadı.","Could not write to the Windows clipboard.":"Windows panosuna yazılamadı.","Windows rejected the key event.":"Windows tuş olayını kabul etmedi.","Invalid modifier key.":"Geçersiz değiştirici tuş.","Unknown key.":"Bilinmeyen tuş.","Windows did not accept the complete text.":"Windows metni tam olarak gönderemedi.","Unknown window action.":"Bilinmeyen pencere işlemi.","Unknown mouse action.":"Bilinmeyen fare işlemi.","Invalid screen coordinates.":"Ekran koordinatı geçersiz.","Could not read apps.json.":"apps.json okunamadı."," requires a valid .exe path in apps.json.":" için apps.json dosyasında geçerli .exe yolu gerekli.","Text is too long.":"Metin çok uzun.","Only single-line text is supported.":"Yalnızca tek satır desteklenir.","Screenshot is too large.":"Screenshot çok büyük.","Incomplete screen frame received.":"Screen frame eksik gönderildi.","Could not send screen preview:":"Ekran önizlemesi gönderilemedi:","Use the PC local IPv4 address for the stream.":"Stream için bilgisayarın yerel IPv4 adresini kullan.","Usage: py -3 remote_pad.py COM5 --screen":"Kullanım: py -3 remote_pad.py COM5 --screen","Direct Wi-Fi: py -3 remote_pad.py --lan-host 192.168.1.20 --screen":"Doğrudan Wi-Fi: py -3 remote_pad.py --lan-host 192.168.1.20 --screen","Available ports:":"Görülen portlar:","for example COM5":"örneğin COM5","Enable screen sharing":"Ekran paylaşımını aç","IPv4 address of the Windows mobile hotspot":"Windows mobil etkin noktasının IPv4 adresi","PC local IPv4 address for direct connection":"Doğrudan bağlantı için PC'nin yerel IPv4 adresi"," cannot be used together with a COM port or --stream-host.":" ile COM veya --stream-host birlikte kullanılmaz."," requires --screen.":" için --screen gerekli.","Invalid port.":"Geçersiz port.","Install Pillow first: py -3 -m pip install --upgrade pillow":"Önce Pillow kur: py -3 -m pip install --upgrade pillow","Starting RemotePad v9. Press Ctrl+C or move the mouse to the top-left corner to stop.":"RemotePad v9 açılıyor. Durdurmak için Ctrl+C veya fareyi sol üst köşeye taşı.","Screen sharing:":"Ekran paylaşımı:","enabled (starts from phone)":"etkin (telefondan başlar)","disabled":"kapalı","Could not start direct connection:":"Doğrudan bağlantı başlatılamadı:","Wi-Fi screen server:":"Wi-Fi görüntü sunucusu:","Could not start Wi-Fi screen stream; using USB preview:":"Wi-Fi görüntüsü açılamadı, USB önizlemesi kullanılacak:","Port is open. Connect your phone to the RemotePad Wi-Fi network.":"Port açık. Telefonda RemotePad Wi-Fi ağına bağlan.","Could not process command:":"Komut işlenemedi:","Serial port error. Check the COM number and close any serial monitors:":"Seri port hatası. COM numarasını ve açık seri monitörleri kontrol et:","Use the PC local IPv4 address.":"PC'nin yerel IPv4 adresini kullan.","Screen capture: MSS":"Görüntü yakalama: MSS","Screen capture: Pillow. Install mss for potentially higher FPS.":"Screen frame yakalama: Pillow. Daha yüksek FPS için mss kurulabilir.","Direct connection: ":"Doğrudan bağlantı: ","Open this link only on your own phone. Press Ctrl+C to stop.":"Bu bağlantıyı yalnızca kendi telefonunda aç. Durdurmak için Ctrl+C.","Set your own Wi-Fi password here before flashing.":"V1'de kullandigin kendi Wi-Fi sifreni buraya yazabilirsin.","Optional Windows mobile hotspot credentials for faster screen streaming.":"Daha fast goruntu icin Windows mobil etkin noktasinin bilgileri.","Leave these blank to use USB preview and the RemotePad access point.":"Bos birakirsan USB onizlemesi ve RemotePad agi calisir.","Two buffers for JPEG preview. Frames are not written to persistent storage.":"JPEG önizlemesi için iki tampon. Screen frameler kalıcı belleğe yazılmaz.","Scroll with two fingers or hold a scroll button. Speed 5 is the fastest.":"İki parmakla kaydır veya kaydırma düğmesini basılı tut. 5 en hızlı ayardır.","Paste copied phone text into the field. Clipboard limit: 240 UTF-8 bytes.":"Telefonda kopyaladığın metni alana yapıştır. Pano sınırı: 240 UTF-8 bayt.","Stats are measured when this panel opens.":"Panel açıldığında ölçüm yapılır.","Example: Copy":"Örnek: Kopyala","Tap Ctrl, Alt, Win, or Shift, then tap another key. Landscape mode may be easier.":"Ctrl, Alt, Win veya Shift tuşuna, ardından başka bir tuşa dokun. Yatay ekran daha rahat olabilir.","Clipboard text must be under 240 UTF-8 bytes and cannot contain a null character.":"Pano metni 240 UTF-8 bayt sınırını aşamaz ve boş karakter içeremez.","Screen connection lost. Start the preview again.":"Screen frame bağlantısı kesildi. Önizlemeyi yeniden aç.","preview":"önizleme","open":"aç","Send text to PC":"PC'ye yaz","PC status paneli":"PC durum paneli","PC keyboard":"PC klavyesi","Save":"Kaydet","Delete":"Sil","Direct Wi-Fi preview ·":"Doğrudan Wi-Fi önizlemesi ·","Start preview again.":"Önizlemeyi yeniden aç.","Screen connection lost. ":"Ekran bağlantısı kesildi. ","Applies to the active window on the PC.":"PC’de etkin pencereye uygulanır.","CPU ":"CPU ","RemotePad stopped.":"RemotePad durduruldu."};
let uiLanguage=localStorage.getItem('rpLanguage')==='tr'?'tr':'en';
function translateTree(rootNode=document.body){const walker=document.createTreeWalker(rootNode,NodeFilter.SHOW_TEXT);const nodes=[];while(walker.nextNode())nodes.push(walker.currentNode);for(const node of nodes){if(!node.parentElement||node.parentElement.closest('script,style'))continue;let value=node.data;const entries=Object.entries(uiTranslations).sort((a,b)=>b[0].length-a[0].length);for(const [en,tr] of entries){const from=uiLanguage==='tr'?en:tr;const to=uiLanguage==='tr'?tr:en;if(from&&value.includes(from))value=value.split(from).join(to)}if(value!==node.data)node.data=value;}for(const el of rootNode.querySelectorAll?.('[placeholder],[aria-label],[title]')||[]){for(const attr of ['placeholder','aria-label','title']){const value=el.getAttribute(attr);if(!value)continue;const en=uiTranslations[value];if(uiLanguage==='tr'&&en)el.setAttribute(attr,en);else if(uiLanguage==='en'){const tr=Object.keys(uiTranslations).find(k=>uiTranslations[k]===value);if(tr)el.setAttribute(attr,tr)}}}}
function setUiLanguage(language){uiLanguage=language;localStorage.setItem('rpLanguage',language);document.documentElement.lang=language;translateTree();$('langToggle').textContent=language==='tr'?'English':'Türkçe';}
$('langToggle').onclick=()=>setUiLanguage(uiLanguage==='en'?'tr':'en');
const languageObserver=new MutationObserver(records=>{for(const record of records){if(record.type==='characterData')translateTree(record.target.parentElement||document.body);else for(const node of record.addedNodes)if(node.nodeType===1)translateTree(node);}});
languageObserver.observe(document.body,{subtree:true,childList:true,characterData:true});setUiLanguage(uiLanguage);
</script></body></html>
)HTML";
