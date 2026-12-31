// Weboberflaeche. Steht komplett in dieser Datei, damit das Geraet ohne Internet auskommt.
#pragma once
const char OBERFLAECHE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0c0d13"><link rel="icon" href="data:,"><title>LeskaLight DMX</title>
<style>
:root{color-scheme:dark;--bg:#0c0d13;--karte:#171923;--el:#242837;--rand:#2f3447;--text:#f0f1f7;--leise:#a4abc0;--akz:#ffbf3f;--aufakz:#1d1400;--rot:#ff6a5c;--r:1rem}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--text);font:16px/1.45 system-ui,-apple-system,"Segoe UI",sans-serif;padding-bottom:calc(5.2rem + env(safe-area-inset-bottom))}
button,input,select{font:inherit;color:inherit}
.kopf{position:sticky;top:0;z-index:3;background:var(--bg);padding:.6rem 1rem}
.kopf>div{max-width:72rem;margin:0 auto;display:flex;align-items:center;gap:.7rem}
h1{font-size:1.05rem;font-weight:650;margin:0;flex:1}h2{font-size:1.05rem;font-weight:650;margin:0}h3{font-size:.95rem;font-weight:600;margin:1rem 0 .4rem}
p{margin:.25rem 0 .7rem}.leise{color:var(--leise);font-size:.9rem}.fehler{color:var(--rot)}
main{max-width:72rem;margin:0 auto;padding:0 1rem}
.spalten{display:grid;gap:.8rem}.spalten>div{display:grid;gap:.8rem;align-content:start;min-width:0}
.karte{background:var(--karte);border-radius:var(--r);padding:1rem;min-width:0}
.titel{display:flex;align-items:center;gap:.6rem;margin-bottom:.7rem}.titel h2{flex:1}
button{background:var(--el);border:1px solid transparent;border-radius:.75rem;padding:.55rem 1rem;min-height:2.75rem;cursor:pointer}
button:hover{border-color:var(--leise)}:focus-visible{outline:2px solid var(--akz);outline-offset:2px}
button.haupt{background:var(--akz);color:var(--aufakz);font-weight:650}
button.klein{padding:.3rem .75rem;min-height:2.75rem;min-width:2.75rem}
button.weg{color:var(--rot)}button:disabled{opacity:.4;cursor:default}
.rot[aria-pressed=true]{background:var(--rot);color:#2a0500;font-weight:700}
.reihe{display:flex;flex-wrap:wrap;gap:.5rem;align-items:center}
.seg{display:grid;grid-auto-flow:column;grid-auto-columns:1fr;background:var(--bg);border-radius:.85rem;padding:.2rem;gap:.2rem}
.seg button{background:none;padding:.4rem .3rem;border-radius:.68rem;color:var(--leise)}
.seg button[aria-pressed=true]{background:var(--el);color:var(--text);font-weight:600;box-shadow:inset 0 0 0 1px var(--rand)}
.chips{display:flex;flex-wrap:wrap;gap:.45rem}
.chip{display:inline-flex;align-items:center;gap:.5rem;padding:.4rem .85rem;border-radius:2rem;font-size:.95rem}
.chip[aria-pressed=true],.lampe[aria-pressed=true]{border-color:var(--akz);box-shadow:inset 0 0 0 1px var(--akz)}
.muster{display:inline-flex;border-radius:50%;overflow:hidden;width:1.15rem;height:1.15rem}.muster i{flex:1}
.zeile{display:grid;gap:.4rem;margin:.9rem 0}.zeile:first-of-type{margin-top:0}.zeile:last-child{margin-bottom:0}
.zeile>span,.regler>span{display:flex;justify-content:space-between;color:var(--leise);font-size:.9rem}.regler output{color:var(--text);font-variant-numeric:tabular-nums}
.regler{display:block;margin:.7rem 0}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:2.75rem;margin:0;background:none;cursor:pointer}
input[type=range]::-webkit-slider-runnable-track{height:1.5rem;border-radius:.75rem;background:linear-gradient(90deg,var(--akz) var(--v,0%),var(--el) var(--v,0%))}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:1.5rem;height:1.5rem;border-radius:50%;background:#fff;border:.28rem solid var(--akz)}
input[type=range]::-moz-range-track{height:1.5rem;border-radius:.75rem;background:var(--el)}input[type=range]::-moz-range-progress{height:1.5rem;border-radius:.75rem;background:var(--akz)}
input[type=range]::-moz-range-thumb{width:1rem;height:1rem;border-radius:50%;background:#fff;border:.28rem solid var(--akz)}
#buehne{cursor:grab;touch-action:pan-y;display:block;width:100%;aspect-ratio:16/9;border-radius:var(--r);background:#050609}
.jetzt{display:flex;flex-wrap:wrap;align-items:center;gap:.8rem;margin-top:.8rem}.jetzt>div{flex:1 1 14rem;min-width:0;min-height:3rem}.jetzt button{flex:1 0 auto}.jetzt b{display:block;font-size:1.25rem;line-height:1.25;overflow-wrap:anywhere}
.tasten{display:grid;grid-template-columns:1fr 1fr;gap:.6rem;margin-top:.8rem}.tasten button{min-height:3.6rem;font-weight:600;touch-action:none;user-select:none;-webkit-user-select:none}.tasten button.an{background:#fff;color:#111}
#puls{width:.8rem;height:.8rem;border-radius:50%;background:var(--akz);flex:none}
.tempo{display:flex;align-items:center;gap:.8rem}.tempo b{font-size:2rem;line-height:1;font-variant-numeric:tabular-nums}.tempo button:last-child{flex:1;min-height:3.6rem;font-weight:600;touch-action:manipulation}
.pegel{height:.5rem;border-radius:.25rem;background:var(--el);overflow:hidden;margin:.6rem 0 .3rem}.pegel i{display:block;height:100%;width:0;background:var(--akz)}
nav{position:fixed;bottom:0;left:0;right:0;z-index:3;background:var(--karte);padding:.35rem 1rem calc(.35rem + env(safe-area-inset-bottom));display:flex;justify-content:center;gap:.4rem}
nav button{flex:1;max-width:13rem;background:none;color:var(--leise);display:flex;flex-direction:column;align-items:center;gap:.15rem;padding:.35rem;font-size:.88rem}
nav button[aria-current]{color:var(--text);background:var(--el);font-weight:600}nav svg{width:1.4rem;height:1.4rem;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.lampen{display:grid;grid-template-columns:repeat(auto-fill,minmax(7.4rem,1fr));gap:.5rem;margin-top:.7rem}
.lampe{display:flex;flex-direction:column;align-items:center;gap:.35rem;padding:.7rem .3rem;font-size:.9rem}
.licht{width:2.2rem;height:2.2rem;border-radius:50%;background:#090a0e;border:1px solid #454c63}
.farben{display:flex;flex-wrap:wrap;gap:.5rem;margin:.6rem 0}
.farben button{width:2.75rem;height:2.75rem;min-width:0;padding:0;border-radius:50%;border:2px solid #ffffff30}
.farben input{width:4.5rem;height:2.75rem;padding:.2rem;background:var(--el);border:0;border-radius:.75rem}
#pad{position:relative;width:100%;aspect-ratio:3/2;background:linear-gradient(var(--rand),var(--rand)) 50% 0/1px 100% no-repeat,linear-gradient(var(--rand),var(--rand)) 0 50%/100% 1px no-repeat,var(--bg);border-radius:.85rem;touch-action:none;cursor:crosshair}
#pad i{position:absolute;width:1.9rem;height:1.9rem;margin:-.95rem;border-radius:50%;background:#fff;border:.32rem solid var(--akz);pointer-events:none}
.liste{list-style:none;margin:.4rem 0 0;padding:0}
.liste li{display:flex;flex-wrap:wrap;align-items:center;gap:.4rem;padding:.7rem 0;border-top:1px solid var(--rand)}
.liste li>div:first-child{flex:1 1 11rem;min-width:0;overflow-wrap:anywhere}
.adr{font-variant-numeric:tabular-nums;font-weight:600;color:var(--text)}
#band{position:relative;height:1.5rem;background:var(--bg);border-radius:.5rem;overflow:hidden;margin:.6rem 0 .2rem}
#band i{position:absolute;top:0;bottom:0;background:var(--akz);border-right:1px solid var(--bg)}#band i.doppelt{background:var(--rot)}
dialog{background:var(--karte);color:var(--text);border:1px solid var(--rand);border-radius:1.3rem;width:min(42rem,calc(100vw - 1.5rem));max-height:88vh;padding:1.2rem}
dialog::backdrop{background:#000b}
label.ein{display:block;margin:.7rem 0}label.ein>span{display:block;color:var(--leise);font-size:.9rem;margin-bottom:.25rem}
label.haken{display:flex;gap:.7rem;align-items:center;min-height:2.75rem;cursor:pointer}label.haken input{width:1.35rem;height:1.35rem;accent-color:var(--akz)}
input:not([type]),input[type=number],select{width:100%;background:var(--bg);border:1px solid var(--rand);border-radius:.75rem;padding:.5rem .7rem;min-height:2.75rem}
.drei{display:grid;grid-template-columns:repeat(3,1fr);gap:.8rem}.zwei{display:grid;grid-template-columns:1fr 1fr;gap:.8rem}
.ch{display:grid;grid-template-columns:1.6rem minmax(0,1fr) repeat(3,3.7rem) 2.75rem;gap:.35rem;align-items:center;margin:.3rem 0;font-size:.92rem}
.ch input{padding:.4rem;min-width:0}.ch.kopfz{color:var(--leise);font-size:.85rem}
.unten{display:flex;flex-wrap:wrap;gap:.6rem;margin-top:1.1rem}.unten .weg{margin-left:auto}
dl{display:grid;grid-template-columns:max-content 1fr;gap:.6rem 1.2rem;margin:0}dt{color:var(--leise)}dd{margin:0;overflow-wrap:anywhere}
details summary{cursor:pointer;min-height:2.75rem;display:flex;align-items:center;color:var(--leise)}
#hinweis{position:fixed;left:50%;bottom:calc(5.4rem + env(safe-area-inset-bottom));transform:translateX(-50%);background:var(--text);color:#111;padding:.6rem 1rem;border-radius:.75rem;max-width:90vw;z-index:5}
@media(max-width:30rem){.ch{grid-template-columns:1.2rem minmax(0,1fr) repeat(3,2.9rem) 2.75rem;gap:.2rem}.ch input{padding:.25rem}}
@media(min-width:60rem){.spalten{grid-template-columns:1.15fr 1fr}.spalten>div:first-child{position:sticky;top:4rem;align-self:start}}
input[type=number]{appearance:textfield;-moz-appearance:textfield}input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0}
.regler:last-child{margin-bottom:0}.regler input{display:block}
details summary::before{content:'›';font-size:1.4rem;margin-right:.6rem;transition:transform .15s}details[open] summary::before{transform:rotate(90deg)}details summary::-webkit-details-marker{display:none}
</style></head><body>
<div class="kopf"><div><i id="puls" aria-hidden="true"></i><h1>LeskaLight</h1><span id="netz" class="fehler" role="status"></span><button id="bo" class="rot klein" aria-pressed="false">Blackout</button></div></div>
<main id="main"></main><nav aria-label="Bereiche"></nav><dialog id="dlg"></dialog><div id="hinweis" role="status" hidden></div>
<script>
'use strict';
const $=s=>document.querySelector(s);
function h(tag,a,...kinder){const e=document.createElement(tag);for(const k in a||{}){const v=a[k];if(k.startsWith('on'))e.addEventListener(k.slice(2),v);else if(k==='value'||k==='checked'||k==='disabled'||k==='selected')e[k]=v;else if(v!=null&&v!==false)e.setAttribute(k,v===true?'':v)}e.append(...kinder.flat(9).filter(x=>x!=null&&x!==false));return e}
const kopie=o=>JSON.parse(JSON.stringify(o));
const FKT={pan:'Pan (drehen)',pan_fine:'Pan fein',tilt:'Tilt (neigen)',tilt_fine:'Tilt fein',speed:'Motor-Tempo (fester Wert)',dimmer:'Dimmer',strobe:'Strobe',red:'Rot',green:'Grün',blue:'Blau',white:'Weiß',amber:'Amber',uv:'UV',rotation:'Rotation (Motor)',fog:'Nebel',effect:'Eingebauter Effekt',effect_speed:'Effekt-Tempo',sparkle:'Funkeln',fixed:'Fester Wert'};
const ROLLE={mover:'Mover (bewegter Kopf)',wash:'Wash (Flächenlicht)',strobe:'Strobe',effect:'Effekt',pixel:'Pixel (LED-Streifen)',fog:'Nebel'};
const ch=s=>s.split(' ').map(f=>({f}));
const VORLAGEN=[['RGB, 3 Kanäle','wash','red green blue'],['RGBW, 4 Kanäle','wash','red green blue white'],['Dimmer + RGB, 4 Kanäle','wash','dimmer red green blue'],['RGBWA + UV, 6 Kanäle','wash','red green blue white amber uv'],['Nur Dimmer, 1 Kanal','wash','dimmer'],['Moving Head, 11 Kanäle','mover','pan pan_fine tilt tilt_fine speed dimmer strobe red green blue white'],['WLED-Streifen (über WLAN)','pixel',null],['Nebelmaschine, 1 Kanal','fog','fog']];
const FARBEN=[['Weiß',1,1,1],['Rot',1,0,0],['Orange',1,.35,0],['Amber',1,.5,0],['Gelb',1,.85,0],['Grün',0,1,0],['Cyan',0,1,1],['Blau',0,0,1],['Violett',.45,0,1],['Magenta',1,0,.7]];
let rig=null,st=null,show=null,seite='show',teil='patch',wahl=new Set();
const EFFEKT={none:'Ohne',run_up:'Lauflicht hoch',run_down:'Lauflicht runter',meteor:'Meteor',fire:'Feuer',rainbow:'Regenbogen',vu:'Pegel',vu_rainbow:'Pegel bunt'};
const LEER={fx:'none',fxSec:2,sparkle:0,dim:0,r:0,g:0,b:0,uv:0,strobe:0,rot:0,pan:0,tilt:0};
const TEILE={silence:'Pause',calm:'Ruhig',groove:'Groove',build:'Aufbau',drop:'Drop'};

const typ=f=>rig.types.find(t=>t.id===f.type);
const wled=f=>!!typ(f).wled;
const kanaele=f=>wled(f)?[]:typ(f).modes[f.mode||0].channels;
const kann=(f,fkt)=>wled(f)?['red','green','blue'].includes(fkt):kanaele(f).some(c=>c.f===fkt);
const farbig=f=>['red','green','blue','white','amber'].some(x=>kann(f,x));
const ende=f=>f.address+kanaele(f).length-1;
const lage=id=>st&&st.out.find(x=>x.id===id)||{id,...LEER};

async function api(pfad,daten){
  const o={cache:'no-store',signal:AbortSignal.timeout(8000)};
  if(daten!==undefined){o.method='POST';o.headers={'Content-Type':'application/json','X-LeskaLight':'1'};o.body=JSON.stringify(daten)}
  let r;try{r=await fetch('/api/'+pfad,o)}catch(e){$('#netz').textContent='Keine Verbindung';throw new Error('Das Gerät antwortet nicht')}
  $('#netz').textContent='';
  const j=await r.json();if(!r.ok)throw new Error(j.error||'Fehler '+r.status);return j}
let hinweisUhr;function melde(t){const e=$('#hinweis');e.textContent=t;e.hidden=false;clearTimeout(hinweisUhr);hinweisUhr=setTimeout(()=>e.hidden=true,3500)}

// Live-Werte sammeln und immer nur eine Anfrage gleichzeitig schicken, damit Regler fluessig bleiben
let offen=[],laeuft=false,zuletzt=0;
function sende(d){const v=offen[offen.length-1];
  if(v&&v.ids&&d.ids&&v.ids.join()===d.ids.join())Object.assign(v,d);
  else if(v&&v.set&&d.set)Object.assign(v.set,d.set);else offen.push(d);pumpe()}
async function pumpe(){if(laeuft)return;laeuft=true;
  while(offen.length){try{await api('live',offen.shift())}catch(e){offen=[];melde(e.message)}zuletzt=Date.now()}laeuft=false}
function setze(werte){
  const ids=[...wahl];if(!ids.length)return;
  if(st.mode!=='manual'){if(st.mode!=='auto')st.out.forEach(x=>Object.assign(x,LEER));st.mode='manual'}
  for(const x of st.out)if(wahl.has(x.id))Object.assign(x,werte);
  sende({ids,...werte});malLampen()}
function stelle(d){Object.assign(st.set,d);sende({set:d});frisch()}
function modus(m){st.mode=m;if(m==='off')st.out.forEach(x=>Object.assign(x,LEER));sende({mode:m});frisch()}

// Zustand laufend holen. Eigene Eingaben haben Vorrang, bis sie angekommen sind.
const alsZustand=a=>({id:a[0],dim:a[1],r:a[2],g:a[3],b:a[4],uv:a[5],strobe:a[6],rot:a[7],pan:a[8],tilt:a[9],fx:a[10]||'none',fxSec:a[11]||2,sparkle:a[12]||0});
async function hole(){
  const t0=Date.now(),l=await api('live');if(show&&l.set.show!==show.name){show=await api('show');setTimeout(zeige)}if(zuletzt>t0||laeuft||offen.length)return;
  l.out=l.out.map(alsZustand);l.um=performance.now();st=l}
async function runde(){
  if(!document.hidden&&rig&&!laeuft&&Date.now()-zuletzt>250){try{await hole();frisch()}catch(e){}}
  setTimeout(runde,seite==='setup'?2500:st&&st.mode==='manual'?700:140)}

// ---------- Buehne ----------
// Räumliche Ansicht. Meter: x nach rechts, y nach oben, z nach vorne zum Publikum. Ziehen dreht die Ansicht.
// Eigener Raum im Rig: room {box:[xmin,xmax,Hoehe,hinten,vorne], view:[x,y,z,Abstand,Drehung,Neigung], lines:[[Punkt,Punkt,...]]}. Lichterketten: path [Punkt,Punkt,...]
const bild={},NORM={box:[-3.2,3.2,3,-1.6,5],view:[0,1.25,0,9,.18,.2]},raum=()=>({...NORM,...(rig&&rig.room)}),START={dreh:undefined,hoch:undefined,zoom:1,x:0,y:0},kam={...START};
// Lampen mit eigenen Pixeln stehen als senkrechte LED-Leiste auf einem Brett am Boden
// Eigene Punkte je Farbe, zum Beispiel beim Hellball 3: Die Farben mischen sich nicht
const getrennt=t=>t.separate??t.id==='hellball-3';
const pixel=f=>{const t=typ(f);if(!t||wled(f))return 0;const k=(t.modes[f.mode||0]||t.modes[0]).channels.find(k=>k.f==='effect_speed');return k?k.leds||60:0};
// Ohne eigene Position: bewegte Koepfe links und rechts auf dem Tisch, Effekte in der Mitte, Leisten aussen, WLED an der Wand
const TISCH={h:.55,z:-1};
// Punkt auf einer Kette, die zwischen ihren Haken leicht durchhaengt. u von 0 bis 1
function bogen(w){const l=w.slice(1).map((p,i)=>Math.hypot(...p.map((v,k)=>v-w[i][k]))),ganz=l.reduce((a,b)=>a+b,0)||1;
  return u=>{let s=u*ganz,i=0;while(i<l.length-1&&s>l[i])s-=l[i++];const t=Math.min(1,s/(l[i]||1)),p=w[i].map((v,k)=>v+(w[i+1][k]-v)*t);p[1]-=.07*l[i]*Math.sin(Math.PI*t);return p}}
function platz(f){if(f.pos)return f.pos;if(f.path)return f.path[0];const l=rig.fixtures;
  if(wled(f))return[0,2.75-.33*l.filter(wled).indexOf(f),-1.5];
  const s=l.filter(pixel),p=s.indexOf(f);if(p>=0)return[(p%2?1:-1)*(2.25+.5*(p>>1)),0,-.55];
  const m=l.filter(x=>!wled(x)&&!pixel(x)),e=m.filter(x=>typ(x).role==='effect'),k=m.filter(x=>!e.includes(x)),r=[...k.slice(0,k.length>>1),...e,...k.slice(k.length>>1)],n=r.length;
  return[n>1?+(-1.5+3*r.indexOf(f)/(n-1)).toFixed(2):0,TISCH.h+.2,TISCH.z]}
// Bild der Leiste nachrechnen, so wie die Lampe selbst animiert. px[0] ist unten.
function leiste(b,z,n,dt,ph){
  const x=b.px=b.px&&b.px.length===n?b.px:Array.from({length:n},()=>[0,0,0]),an=st.blackout?0:z.dim,c=[z.r*an,z.g*an,z.b*an],hsv=h=>[0,2,4].map(o=>Math.max(0,Math.min(1,Math.abs((h*6+o)%6-3)-1))),e=an>0?z.fx:'none';
  b.lauf=(b.lauf||0)+dt/Math.max(.05,z.fxSec)*(e==='meteor'?2*n:n);let s=Math.min(2*n,Math.floor(b.lauf));b.lauf-=s;
  if(e==='run_up')while(s--){x.pop();x.unshift(c)}
  else if(e==='run_down')while(s--){x.shift();x.push(c)}
  else if(e==='meteor')while(s--){b.ort=((b.ort||0)+1)%(2*n);for(let i=0;i<n;i++)if(Math.random()>.4)x[i]=x[i].map(v=>v*.75);for(let i=0;i<n/6;i++)if(b.ort-i>=0&&b.ort-i<n)x[b.ort-i]=c}
  else if(e==='rainbow'){b.ton=((b.ton||0)+dt/Math.max(.05,z.fxSec))%1;for(let i=0;i<n;i++)x[i]=hsv((b.ton+i*5/256)%1)}
  else if(e==='fire'){const w=b.warm=b.warm||Array(n).fill(0);for(let i=0;i<n;i++)w[i]=Math.max(0,w[i]-Math.random()*.045);for(let i=n-1;i>1;i--)w[i]=(w[i-1]+2*w[i-2])/3;if(Math.random()<.5){const i=Math.floor(Math.random()*7);w[i]=Math.min(1,w[i]+.65)}for(let i=0;i<n;i++)x[i]=[Math.min(1,w[i]*3),Math.max(0,Math.min(1,w[i]*3-1)),Math.max(0,w[i]*3-2)]}
  else if(e==='vu'||e==='vu_rainbow'){const h=n*Math.min(1,(.35+.6*st.energy)*(.45+.55*Math.exp(-3*ph)));for(let i=0;i<n;i++)x[i]=i>h?[0,0,0]:e==='vu'?c:hsv(.05+.9*i/n)}
  else x.fill(c);
  const f=an>0?z.sparkle*n*.04:0;return x.map(v=>Math.random()<f/n*3?[1,1,1]:v)}
function css(z){const m=Math.max(z.r,z.g,z.b,z.uv),d=st.blackout?0:z.dim;if(!d||!m)return'#090a0e';const k=.25+.75*d,f=x=>Math.round(255*Math.min(1,x)*k);return`rgb(${f(z.r+.4*z.uv)},${f(z.g)},${f(z.b+.9*z.uv)})`}
// Ein Finger dreht, zwei Finger zoomen und schieben, Doppeltipp setzt zurueck. Mausrad zoomt auch.
function buehne(){
  const c=h('canvas',{id:'buehne',role:'img','aria-label':'Räumliche Vorschau: So leuchten die Lampen gerade'}),F=new Map();let tipp=0,weg=0;
  const lage2=()=>{const[a,b]=[...F.values()],r=c.getBoundingClientRect();return{x:(a.x+b.x)/2-r.left-r.width/2,y:(a.y+b.y)/2-r.top-r.height*.52,d:Math.hypot(a.x-b.x,a.y-b.y)||1}};
  const zoome=(f,x,y)=>{const n=Math.max(.6,Math.min(8,kam.zoom*f));f=n/kam.zoom;kam.zoom=n;kam.x=x-(x-kam.x)*f;kam.y=y-(y-kam.y)*f};
  c.onpointerdown=e=>{c.setPointerCapture(e.pointerId);F.set(e.pointerId,{x:e.clientX,y:e.clientY});if(F.size===1)weg=0;else weg=99};
  c.onpointermove=e=>{const p=F.get(e.pointerId);if(!p)return;
    if(F.size===2){const v=lage2();p.x=e.clientX;p.y=e.clientY;const n=lage2();kam.x+=n.x-v.x;kam.y+=n.y-v.y;zoome(n.d/v.d,n.x,n.y);return}
    const dx=e.clientX-p.x,dy=e.clientY-p.y;p.x=e.clientX;p.y=e.clientY;weg+=Math.abs(dx)+Math.abs(dy);if(F.size>1)return;
    kam.dreh-=dx*.008;kam.hoch=Math.max(-.05,Math.min(1.35,kam.hoch+dy*.006))};
  c.onpointerup=e=>{if(!F.delete(e.pointerId)||F.size||weg>8)return;const t=Date.now();if(t-tipp<350){Object.assign(kam,START);tipp=0}else tipp=t};
  c.onpointercancel=e=>F.delete(e.pointerId);
  c.addEventListener('wheel',e=>{e.preventDefault();const r=c.getBoundingClientRect();zoome(Math.exp(-e.deltaY*.0015),e.clientX-r.left-r.width/2,e.clientY-r.top-r.height*.52)},{passive:false});return c}
function male(){
  requestAnimationFrame(male);if(!st||!rig||document.hidden)return;
  const schlag=st.beat+(performance.now()-st.um)/60000*st.bpm,ph=schlag-Math.floor(schlag),an=st.mode==='auto'||st.music;
  $('#puls').style.opacity=an?.25+.75*Math.exp(-4*ph):.25;
  const c=$('#buehne');if(!c)return;
  const dpr=Math.min(2,devicePixelRatio||1),W=Math.round(c.clientWidth*dpr),H=Math.round(c.clientHeight*dpr);if(c.width!==W||c.height!==H){c.width=W;c.height=H}
  const R=raum(),[x0,x1,yo,zh,zv]=R.box,[mx,my,mz,weit,dreh,hoch=.2]=R.view;kam.dreh??=dreh;kam.hoch??=hoch;
  const g=c.getContext('2d'),sy=Math.sin(kam.dreh),cy=Math.cos(kam.dreh),sp=Math.sin(kam.hoch),cp=Math.cos(kam.hoch),brenn=Math.min(H*1.75,W*1.25)*kam.zoom;
  const P=([x,y,z])=>{x-=mx;y-=my;z-=mz;const a=x*cy-z*sy,t=x*sy+z*cy,u=y*cp-t*sp,w=Math.max(.5,weit-(y*sp+t*cp));return[W/2+kam.x*dpr+a/w*brenn,H*.52+kam.y*dpr-u/w*brenn,brenn/w]};
  g.globalCompositeOperation='source-over';g.fillStyle='#050609';g.fillRect(0,0,W,H);
  const linie=(p,q)=>{const a=P(p),b=P(q);g.moveTo(a[0],a[1]);g.lineTo(b[0],b[1])};
  g.strokeStyle='#1c2030';g.lineWidth=dpr;g.beginPath();
  {const v=Math.min(3,zv);for(let x=Math.ceil(x0);x<=x1;x++)linie([x,0,zh],[x,0,v]);for(let z=zh;z<=v+.1;z+=.92)linie([Math.ceil(x0),0,z],[Math.floor(x1),0,z])}g.stroke();
  g.strokeStyle='#2a3044';g.beginPath();for(const x of[x0,x1])linie([x,0,zh],[x,yo,zh]);linie([x0,yo,zh],[x1,yo,zh]);linie([x0,0,zh],[x1,0,zh]);for(const l of R.lines||[])l.forEach((p,i)=>i&&linie(l[i-1],p));g.stroke();
  // Tisch fuer alles, was keine eigene Position hat
  const flaeche=(ecken,fuell)=>{g.fillStyle=fuell;g.beginPath();ecken.forEach((e,i)=>{const p=P(e);i?g.lineTo(p[0],p[1]):g.moveTo(p[0],p[1])});g.closePath();g.fill()};
  if(rig.fixtures.some(f=>!f.pos&&!f.hanging&&!wled(f)&&!pixel(f)&&typ(f).role!=='fog')){const a=1.8,o=TISCH.h,v=TISCH.z+.3,u=TISCH.z-.3;
    if(sy>0)flaeche([[-a,.1,u],[-a,.1,v],[-a,o,v],[-a,o,u]],'#1b1512');else flaeche([[a,.1,u],[a,.1,v],[a,o,v],[a,o,u]],'#1b1512');
    flaeche([[-a,.1,v],[a,.1,v],[a,o,v],[-a,o,v]],'#2a1d15');flaeche([[-a,o,u],[a,o,u],[a,o,v],[-a,o,v]],'#3d3f48')}
  const dt=Math.min(.1,(performance.now()-(male.um||0))/1000);male.um=performance.now();
  for(const f of rig.fixtures){
    if(typ(f).role==='fog')continue;
    const z=lage(f.id),b=bild[f.id]=bild[f.id]||{...z};for(const x in LEER)b[x]+=((z[x]||0)-b[x])*(x==='pan'||x==='tilt'?.18:.3);
    const o=platz(f),d=st.blackout?0:Math.min(1,b.dim),[X,Y,M]=P(o),um=f.hanging?-1:1;
    let nur=-1;const farbe=a=>`rgba(${[b.r+.4*b.uv,b.g,b.b+.9*b.uv].map((v,i)=>nur<0||nur===i?Math.round(255*Math.min(1,v)):0).join()},${a})`;
    // Strahl bis zur Wand, Decke oder zum Boden
    const strahl=(v,kraft,breit)=>{let L=8;[[x1,x0],[yo,0],[zv,zh]].forEach(([p,m],i)=>{if(Math.abs(v[i])>1e-3){const t=((v[i]>0?p:m)-o[i])/v[i];if(t>.05&&t<L)L=t}});
      const e=o.map((q,i)=>q+v[i]*L),[ex,ey,em]=P(e),dx=ex-X,dy=ey-Y,l=Math.hypot(dx,dy)||1,nx=-dy/l,ny=dx/l,r1=.035*M,r2=breit*L*em,fl=g.createLinearGradient(X,Y,ex,ey);
      fl.addColorStop(0,farbe(kraft));fl.addColorStop(1,farbe(kraft*.18));g.fillStyle=fl;g.beginPath();g.moveTo(X+nx*r1,Y+ny*r1);g.lineTo(ex+nx*r2,ey+ny*r2);g.lineTo(ex-nx*r2,ey-ny*r2);g.lineTo(X-nx*r1,Y-ny*r1);g.fill();
      const s=g.createRadialGradient(ex,ey,0,ex,ey,r2*1.5);s.addColorStop(0,farbe(kraft*.8));s.addColorStop(1,farbe(0));g.fillStyle=s;g.fillRect(ex-r2*1.5,ey-r2*1.5,r2*3,r2*3)};
    g.globalCompositeOperation='lighter';
    const n=pixel(f);
    if(n){
      // Brett mit eingelassener Leiste. Haengend geht es von der Position nach unten.
      const hoch=1.25,unten=f.hanging?o[1]-hoch:o[1],bb=.13,x=leiste(b,z,n,dt,ph),py=i=>unten+.06+(hoch-.2)*i/(n-1),q=[0,0,0];
      g.globalCompositeOperation='source-over';flaeche([[o[0]-bb,unten,o[2]],[o[0]+bb,unten,o[2]],[o[0]+bb,unten+hoch,o[2]],[o[0]-bb,unten+hoch,o[2]]],'#3a2a1c');
      g.globalCompositeOperation='lighter';
      const pkt=x.map((c,i)=>[...P([o[0],py(i),o[2]+.01]),c.map(v=>Math.round(255*Math.min(1,v)))]);x.forEach(c=>c.forEach((v,i)=>q[i]+=v/n));
      for(const[br,al]of[[.34,.1],[.12,.22],[.035,1]]){g.lineCap='butt';g.lineWidth=br*M;for(let i=0;i<n-1;i++){const c=pkt[i][3];if(c[0]+c[1]+c[2]<6)continue;g.strokeStyle=`rgba(${c},${al})`;g.beginPath();g.moveTo(pkt[i][0],pkt[i][1]);g.lineTo(pkt[i+1][0],pkt[i+1][1]);g.stroke()}}
      // Schein auf dem Boden davor
      if(!f.hanging&&o[1]<.3&&q[0]+q[1]+q[2]>.02){const[bx,by,bm]=P([o[0],0,o[2]+.3]),R=.6*bm,w=g.createRadialGradient(0,0,0,0,0,R),c=q.map(v=>Math.round(255*Math.min(1,v)));w.addColorStop(0,`rgba(${c},.4)`);w.addColorStop(1,`rgba(${c},0)`);g.save();g.translate(bx,by);g.scale(1,Math.max(.15,Math.abs(sp)+.12));g.fillStyle=w;g.beginPath();g.arc(0,0,R,0,7);g.fill();g.restore()}
      g.globalCompositeOperation='source-over';
      if(seite==='hand'&&wahl.has(f.id)){g.strokeStyle='#ffbf3f';g.lineWidth=2*dpr;const e=[[-1,0],[1,0],[1,1],[-1,1]].map(([k,l])=>P([o[0]+k*(bb+.04),unten+l*hoch,o[2]]));g.beginPath();e.forEach((p,i)=>i?g.lineTo(p[0],p[1]):g.moveTo(p[0],p[1]));g.closePath();g.stroke()}
      continue}
    if(wled(f)){
      // Lichterkette: haengt in zwei Boegen durch, einzelne Lichter glitzern
      const N=f.path?80:48,weg=f.path&&bogen(f.path);g.strokeStyle='#ffffff14';g.lineWidth=.012*M;g.beginPath();
      const pk=i=>{const u=i/(N-1),s=Math.sin(Math.PI*(u*2%1));return P(weg?weg(u):[o[0]-2.6+5.2*u,o[1]-.22*s,o[2]])};
      for(let i=0;i<N;i++){const q=pk(i);i?g.lineTo(q[0],q[1]):g.moveTo(q[0],q[1])}g.stroke();
      if(d>.01)for(let i=0;i<N;i++){const q=pk(i),t=performance.now()/520+i*.37+f.id*5.3,k=Math.sin(Math.floor(t)*12.9898+i*78.233)*43758.5453,hell=k-Math.floor(k)<.18?1-(t%1):0,r=(.03+.03*hell)*q[2];
        g.fillStyle=farbe(.18*d);g.beginPath();g.arc(q[0],q[1],r*2.6,0,7);g.fill();g.fillStyle=hell>.05?`rgba(255,255,255,${(.4+.6*hell)*d})`:farbe(.9*d);g.beginPath();g.arc(q[0],q[1],r*.7,0,7);g.fill()}}
    else if(d>.01){
      if(kann(f,'pan')||kann(f,'tilt')){const p=b.pan*Math.PI/180,t=b.tilt*Math.PI/180;strahl([Math.sin(t)*Math.sin(p),um*Math.cos(t),Math.sin(t)*Math.cos(p)],.75*d,.045)}
      else if(kann(f,'rotation')){b.w=(b.w||0)+b.rot*.05;for(let i=0;i<10;i++){const a=b.w+i*Math.PI/5,n=i%2?.55:1.05;if(getrennt(typ(f))){nur=i%3;if([b.r,b.g,b.b][nur]<.05)continue}strahl([Math.sin(n)*Math.sin(a),um*Math.cos(n),Math.sin(n)*Math.cos(a)],.4*d,.018)}nur=-1}
      const r=.45*M,v=g.createRadialGradient(X,Y,0,X,Y,r);v.addColorStop(0,farbe(d));v.addColorStop(1,farbe(0));g.fillStyle=v;g.fillRect(X-r,Y-r,2*r,2*r)}
    g.globalCompositeOperation='source-over';
    if(!wled(f)){g.fillStyle=d>.01?'#fff':'#454c63';g.beginPath();g.arc(X,Y,.06*M,0,7);g.fill()}
    if(seite==='hand'&&wahl.has(f.id)){g.strokeStyle='#ffbf3f';g.lineWidth=2*dpr;g.beginPath();g.arc(X,Y,.17*M,0,7);g.stroke()}}}

// ---------- Bausteine ----------
const seg=(name,werte,holt,tut)=>{const e=h('div',{class:'seg',role:'group','aria-label':name},werte.map(([w,t])=>h('button',{onclick:()=>tut(w)},t)));beob(()=>[...e.children].forEach((b,i)=>b.setAttribute('aria-pressed',werte[i][0]===holt())));return e};
let beobachter=[];const beob=f=>{beobachter.push(f);f()},frisch=()=>{if(st){$('#bo').setAttribute('aria-pressed',st.blackout);beobachter.forEach(f=>f())}};
const txt=(e,t)=>{if(e.textContent!==t)e.textContent=t};
function schieber(name,min,max,step,wert,zeig,tut,attr){
  const o=h('output'),i=h('input',{type:'range',min,max,step,value:wert,...attr}),mal=()=>{txt(o,zeig(+i.value));i.style.setProperty('--v',(i.value-min)/(max-min)*100+'%')};
  i.oninput=()=>{mal();tut(+i.value)};i.setze=v=>{if(document.activeElement===i&&i.matches(':active'))return;if(+i.value!==v){i.value=v}mal()};mal();
  const e=h('label',{class:'regler'},h('span',{},name,o),i);e.regler=i;return e}
const prozent=v=>Math.round(v*100)+' %';
function masterRegler(){const m=schieber('Gesamthelligkeit',0,1,.01,st.set.master,prozent,v=>{st.set.master=v;sende({set:{master:v}})});beob(()=>m.regler.setze(st.set.master));return m}
const karte=(titel,...k)=>h('section',{class:'karte'},titel&&h('div',{class:'titel'},h('h2',{},titel)),k);
const zeile=(name,e)=>h('div',{class:'zeile'},h('span',{},name),e);

// ---------- Show ----------
function taste(name,bump){
  let uhr;const e=h('button',{},name),an=()=>{if(uhr)return;e.classList.add('an');sende({bump});uhr=setInterval(()=>sende({bump}),700)},aus=()=>{if(!uhr)return;clearInterval(uhr);uhr=0;e.classList.remove('an');sende({bump:''})};
  e.addEventListener('pointerdown',ev=>{e.setPointerCapture(ev.pointerId);an()});for(const x of['pointerup','pointercancel','lostpointercapture','blur'])e.addEventListener(x,aus);
  e.addEventListener('keydown',ev=>{if((ev.key===' '||ev.key==='Enter')&&!ev.repeat){ev.preventDefault();an()}});e.addEventListener('keyup',aus);e.addEventListener('contextmenu',ev=>ev.preventDefault());return e}
function showSeite(){
  const name=h('b'),info=h('span',{class:'leise'}),lied=h('div',{class:'leise'}),knopf=h('button',{class:'haupt',onclick:()=>modus(st.mode==='auto'?'off':'auto')}),next=h('button',{onclick:()=>sende({next:true})},'Nächster Look');
  beob(()=>{const a=st.mode==='auto';txt(name,a?st.cue||'Show startet':st.mode==='test'?'Testablauf läuft':st.mode==='manual'?'Handbetrieb':'Show ist aus');txt(info,a?TEILE[st.part]+' · '+st.pal:'');txt(lied,st.ma&&st.title?'♪ '+st.title+(st.artist?', '+st.artist:''):'');txt(knopf,a?'Stoppen':'Show starten');knopf.className=a?'':'haupt';next.disabled=!a});
  const looks=Object.entries(TEILE).map(([k,t])=>[h('h3',{},t),h('div',{class:'chips'},show.sections[k].map(i=>{const c=show.cues[i],b=h('button',{class:'chip',onclick:()=>{st.cue=c;st.mode='auto';sende({cue:c});frisch()}},c);beob(()=>b.setAttribute('aria-pressed',st.mode==='auto'&&st.cue===c));return b}))]);
  const farben=[['','Automatisch',null],...show.palettes.map(p=>[p.name,p.name,p.colors])].map(([w,t,f])=>{const b=h('button',{class:'chip',onclick:()=>stelle({palette:w})},(f||!w)&&h('span',{class:'muster',hidden:!f},(f||['','','']).map(x=>h('i',{style:'background:'+x}))),h('span',{},t));beob(()=>{b.setAttribute('aria-pressed',st.set.palette===w);if(!w){const m=b.firstChild;m.hidden=!st.album;(st.cover||[]).forEach((x,i)=>{m.children[i].style.background=x});txt(b.lastChild,st.album?'Album-Cover':'Automatisch')}});return b});
  // Energie: Der Regler zeigt, was gilt. Bei Automatisch wandert er nach dem Verstellen von selbst zurueck
  const kraft=schieber('Ruhig bis voll',0,1,.01,st.eNow,prozent,v=>{st.eNow=v;kraft.um=Date.now();sende({set:{level:v}})}),kraftText=h('p',{class:'leise'});
  beob(()=>{if(Date.now()-(kraft.um||0)>1000)kraft.regler.setze(st.eNow);txt(kraftText,'Die Automatik '+(st.set.energy==='auto'?'steht bei ':'stünde bei ')+prozent(st.eAuto)+(st.set.energy==='auto'&&Math.abs(st.eNow-st.eAuto)>.02?', der Regler wandert dorthin zurück':'')+'.')});
  const bpm=h('b'),hoert=h('p',{class:'leise',role:'status'}),balken=h('i'),frei=h('button',{class:'klein',onclick:()=>{st.locked=false;sende({free:true});frisch()}},'Tempo lösen');
  beob(()=>{txt(bpm,String(Math.round(st.bpm)));balken.style.width=(st.music||st.mic?Math.min(100,st.level*100):0)+'%';frei.hidden=!st.locked||!st.mic;
    txt(hoert,st.src==='ma'?(st.maBeat?'Music Assistant gibt den Takt vor.':'Music Assistant liefert die Energie. Der Takt kommt '+(st.music?'vom Mikrofon.':'vom getippten Tempo.')):st.set.source==='tempo'?'Die Show läuft nach dem getippten Tempo.':st.music?'Mikrofon hört die Musik und gibt den Takt vor.':st.mic?'Mikrofon ist da, erkennt aber noch keinen klaren Takt. Bis dahin gilt das Tempo.':'Kein Mikrofon gefunden. Tippe den Takt der Musik mit, viermal genügt.')});
  const lead=schieber('Licht früher oder später',-200,200,5,st.set.lead,v=>v===0?'0 ms':Math.abs(v)+(v>0?' ms früher':' ms später'),v=>{st.set.lead=v;sende({set:{lead:v}})}),blitz=h('input',{type:'checkbox',onchange:e=>stelle({strobe:e.target.checked})}),nebel=h('input',{type:'checkbox',onchange:e=>stelle({fog:e.target.checked})}),hatNebel=rig.fixtures.some(f=>kann(f,'fog'));
  beob(()=>{lead.regler.setze(st.set.lead);blitz.checked=st.set.strobe;nebel.checked=st.set.fog});
  return h('div',{class:'spalten'},h('div',{},h('section',{class:'karte'},buehne(),h('div',{class:'jetzt'},h('div',{},name,info,lied),next,knopf),masterRegler(),h('div',{class:'tasten'},taste('Blitz halten','flash'),taste('Strobe halten','strobe'),hatNebel&&h('button',{onclick:()=>sende({smoke:3})},'Nebel, 3 Sekunden')))),
    h('div',{},karte('Stil',show.shows.length>1&&zeile('Show',h('div',{class:'chips'},show.shows.map(n=>{const b=h('button',{class:'chip',onclick:async()=>{try{await api('live',{show:n});show=await api('show');await hole();zeige()}catch(e){melde(e.message)}}},n);beob(()=>b.setAttribute('aria-pressed',st.set.show===n));return b}))),zeile('Energie',seg('Energie',[['auto','Automatisch'],['fixed','Fest']],()=>st.set.energy,w=>stelle({energy:w}))),kraft,kraftText,
        zeile('Look wechseln',seg('Look wechseln',[[16,'Oft'],[32,'Normal'],[64,'Selten'],[0,'Halten']],()=>st.set.change,w=>stelle({change:w}))),zeile('Farben',h('div',{class:'chips'},farben))),
      karte('Takt',h('div',{class:'tempo'},h('div',{},bpm,h('div',{class:'leise'},'BPM')),frei,h('button',{onpointerdown:()=>sende({tap:true}),onkeydown:e=>{if((e.key===' '||e.key==='Enter')&&!e.repeat)sende({tap:true})}},'Im Takt tippen')),
        h('div',{class:'pegel','aria-hidden':'true'},balken),hoert,seg('Quelle',[['auto','Auto'],['ma','Musik-Server'],['mic','Mikrofon'],['tempo','Tempo']],()=>st.set.source,w=>stelle({source:w})),
        h('details',{},h('summary',{},'Feinabstimmung'),lead,h('label',{class:'haken'},blitz,'Strobe erlauben (blitzt im Takt)'),hatNebel&&h('label',{class:'haken'},nebel,'Nebel beim Drop'))),
      karte('Looks',h('p',{class:'leise'},'Antippen startet einen Look sofort. Danach wählt die Automatik weiter, außer bei „Halten“.'),looks)))}

// ---------- Hand ----------
function malLampen(){document.querySelectorAll('.lampe').forEach(e=>{const id=+e.dataset.id,c=css(lage(id)),l=e.querySelector('.licht');e.setAttribute('aria-pressed',wahl.has(id));l.style.background=c;l.style.boxShadow=c==='#090a0e'?'none':'0 0 1rem '+c})}
let punkt=()=>{};
function handSeite(){
  const alle=rig.fixtures,aus=alle.filter(f=>wahl.has(f.id)),z=aus.length?lage(aus[0].id):LEER,hat=x=>aus.some(f=>kann(f,x)),R={};
  const gruppen=[['Alle',alle],...Object.keys(ROLLE).map(r=>[ROLLE[r].split(' ')[0],alle.filter(f=>typ(f).role===r)])].filter((g,i)=>g[1].length&&(!i||g[1].length<alle.length));
  const status=h('span',{class:'leise'}),test=h('button',{class:'klein',onclick:()=>modus(st.mode==='test'?'off':'test')});
  beob(()=>{txt(status,{auto:'Die Show läuft. Sobald du etwas einstellst, übernimmst du von Hand.',test:'Der Testablauf läuft.',manual:'Du steuerst von Hand.',off:'Alles ist aus.'}[st.mode]);txt(test,st.mode==='test'?'Test stoppen':'Testablauf');malLampen()});
  const links=h('div',{},h('section',{class:'karte'},buehne(),masterRegler(),h('div',{class:'reihe'},h('div',{style:'flex:1 1 12rem'},status),test,h('button',{class:'klein',onclick:()=>{modus('off');zeige()}},'Alles aus'))));
  if(!alle.length)return h('div',{class:'spalten'},links,h('div',{},karte('Noch keine Fixtures',h('p',{},'Lege deine Lampen unter „Setup“ an.'))));
  const reg=(n,feld,min=0,max=1)=>{const g=max>1,e=schieber(n,min,max,g?1:.01,z[feld],v=>g?Math.round(v)+'°':prozent(v),v=>{setze({[feld]:v});if(g)punkt()});R[feld]=e.regler;return e};
  const farbe=(r,g,b)=>{const w={r,g,b};if(!lage(aus[0].id).dim){w.dim=1;R.dim.setze(1)}setze(w)};
  const rechts=[karte('Fixtures',h('div',{class:'chips'},gruppen.map(([n,l])=>h('button',{class:'chip','aria-pressed':l.length===wahl.size&&l.every(f=>wahl.has(f.id))?'true':'false',onclick:()=>{const s=l.length===wahl.size&&l.every(f=>wahl.has(f.id));wahl=new Set(s?[]:l.map(f=>f.id));zeige()}},n))),
    h('div',{class:'lampen'},alle.map(f=>h('button',{class:'lampe','data-id':f.id,onclick:()=>{wahl.has(f.id)?wahl.delete(f.id):wahl.add(f.id);zeige()}},h('span',{class:'licht'}),f.name))))];
  if(!aus.length)rechts.push(h('p',{class:'leise'},'Tippe die Fixtures an, die du einstellen willst.'));
  else{
    const hex='#'+[z.r,z.g,z.b].map(x=>Math.round(x*255).toString(16).padStart(2,'0')).join('');
    rechts.push(karte('Licht',reg('Dimmer','dim'),aus.some(farbig)&&h('div',{class:'farben'},FARBEN.map(([n,r,g,b])=>h('button',{'aria-label':n,title:n,style:`background:rgb(${r*255},${g*255},${b*255})`,onclick:()=>farbe(r,g,b)})),
      h('input',{type:'color','aria-label':'Eigene Farbe',value:hex,oninput:e=>{const v=e.target.value;farbe(...[1,3,5].map(i=>parseInt(v.substr(i,2),16)/255))}})),hat('uv')&&reg('UV','uv'),hat('strobe')&&reg('Strobe','strobe'),hat('rotation')&&reg('Rotation','rot')));
    if(hat('effect')){const f=aus.find(f=>kann(f,'effect')),geht=['none',...kanaele(f).flatMap(c=>Object.keys(c.effects||{}))];
      rechts.push(karte('Effekt der Lampe',h('div',{class:'chips'},Object.keys(EFFEKT).filter(k=>geht.includes(k)).map(k=>h('button',{class:'chip','aria-pressed':String(z.fx===k),onclick:()=>{const w={fx:k};if(k!=='none'&&!lage(aus[0].id).dim)Object.assign(w,{dim:1,r:1,g:1,b:1});setze(w);zeige()}},EFFEKT[k]))),
        z.fx!=='none'&&z.fx!=='fire'&&!z.fx.startsWith('vu')&&schieber('Dauer eines Durchlaufs',.3,10,.1,z.fxSec,v=>(+v).toFixed(1).replace('.',',')+' s',v=>setze({fxSec:v})),hat('sparkle')&&reg('Funkeln','sparkle')))}
    if(hat('pan')||hat('tilt')){
      const PX=180,TX=85,p=h('i'),pad=h('div',{id:'pad','aria-hidden':'true'},p),setzeLage=(pan,tilt)=>{setze({pan,tilt});R.pan.setze(pan);R.tilt.setze(tilt);punkt()};
      punkt=()=>{const l=lage(aus[0].id),q=(x,m)=>Math.max(0,Math.min(100,50+x/m*50));p.style.left=q(l.pan,PX)+'%';p.style.top=q(-l.tilt,TX)+'%'};
      const zieh=e=>{if(e.type==='pointermove'&&!pad.hasPointerCapture(e.pointerId))return;if(e.type==='pointerdown')pad.setPointerCapture(e.pointerId);
        const r=pad.getBoundingClientRect(),q=x=>Math.max(-1,Math.min(1,x));setzeLage(Math.round(q((e.clientX-r.left)/r.width*2-1)*PX),Math.round(-q((e.clientY-r.top)/r.height*2-1)*TX))};
      pad.addEventListener('pointerdown',zieh);pad.addEventListener('pointermove',zieh);
      rechts.push(h('section',{class:'karte'},h('div',{class:'titel'},h('h2',{},'Position'),h('button',{class:'klein',onclick:ausrichten},'Nullpunkt'),h('button',{class:'klein',onclick:()=>setzeLage(0,0)},'Zur Mitte')),pad,reg('Pan','pan',-PX,PX),reg('Tilt','tilt',-TX,TX)));punkt()}}
  return h('div',{class:'spalten'},links,h('div',{},rechts))}

// ---------- Patch ----------
function konflikt(f,l=rig.fixtures){return wled(f)?null:l.find(g=>g.id!==f.id&&!wled(g)&&g.address<=ende(f)&&ende(g)>=f.address)}
const gleich=(f,g)=>f.address===g.address&&f.type===g.type&&(f.mode||0)===(g.mode||0);
function frei(n){const dmx=rig.fixtures.filter(f=>!wled(f)),letzte=Math.max(0,...dmx.map(ende));if(letzte+n<=512)return letzte+1;
  for(let a=1;a+n<=513;a++)if(!dmx.some(f=>f.address<a+n&&ende(f)>=a))return a;return 1}
async function speichere(neu,feld){try{await api('rig',neu);rig=neu;await hole();zeige();return true}catch(e){if(feld)feld.textContent=e.message;else melde(e.message);return false}}
function finde(f){sende({find:f.id});melde(f.name+' blinkt 5 Sekunden weiß')}
function patch(){
  const l=rig.fixtures,schieb=async(i,d)=>{const n=kopie(rig);[n.fixtures[i],n.fixtures[i+d]]=[n.fixtures[i+d],n.fixtures[i]];await speichere(n)};
  return h('section',{class:'karte'},[h('div',{class:'titel'},h('h2',{},'Fixtures im Patch'),l.some(dreht)&&h('button',{onclick:ausrichten},'Köpfe ausrichten'),h('button',{class:'haupt',disabled:!rig.types.length||l.length>=32,onclick:neuesFixture},'Hinzufügen')),
    h('p',{class:'leise'},'Reihenfolge wie sie von links nach rechts stehen. Danach verteilen sich Wellen und Fächer.'),
    h('div',{id:'band',role:'img','aria-label':'Belegte DMX-Adressen'},l.filter(f=>!wled(f)).map(f=>{const k=konflikt(f);return h('i',{class:k&&!gleich(f,k)?'doppelt':null,style:`left:${(f.address-1)/5.12}%;width:${kanaele(f).length/5.12}%`,title:f.name})})),
    h('div',{class:'reihe leise',style:'justify-content:space-between'},h('span',{},'1'),h('span',{},'512')),
    h('ul',{class:'liste'},l.map((f,i)=>{const k=konflikt(f);return h('li',{},
      h('div',{},h('div',{},f.name),h('div',{class:'leise'},h('span',{class:'adr'},wled(f)?f.host+', LED '+(f.start||1)+' bis '+((f.start||1)+f.leds-1):f.address+(ende(f)>f.address?' bis '+ende(f):'')),' · '+typ(f).name),
        k&&h('div',{class:gleich(f,k)?'leise':'fehler'},gleich(f,k)?'Gleiche Adresse wie '+k.name+', beide machen dasselbe':'Adressen überschneiden sich mit '+k.name)),
      h('button',{class:'klein',disabled:!i,'aria-label':f.name+' nach links',onclick:()=>schieb(i,-1)},'↑'),
      h('button',{class:'klein',disabled:i===l.length-1,'aria-label':f.name+' nach rechts',onclick:()=>schieb(i,1)},'↓'),
      typ(f).role!=='fog'&&h('button',{class:'klein',onclick:()=>finde(f)},'Finden'),h('button',{class:'klein',onclick:()=>fixture(f)},'Ändern'))}))])}
function dialog(titel,inhalt,sichern,mehr){
  const d=$('#dlg'),fehl=h('p',{class:'fehler',role:'alert'});
  d.replaceChildren(h('form',{onsubmit:async e=>{e.preventDefault();if(await sichern(fehl))d.close()}},h('h2',{},titel),inhalt,fehl,
    h('div',{class:'unten'},h('button',{class:'haupt'},'Speichern'),h('button',{type:'button',onclick:()=>d.close()},'Abbrechen'),mehr&&mehr(fehl))));
  if(!d.open)d.showModal()}
const feld=(name,e)=>h('label',{class:'ein'},h('span',{},name),e);
const zahl=(v,min,max)=>h('input',{type:'number',value:v,min,max,step:1,required:true,inputmode:'numeric'});
function typwahl(f){const t=h('select',{},rig.types.map(x=>h('option',{value:x.id,selected:x.id===f.type},x.name))),m=h('select',{});
  const fuelle=()=>m.replaceChildren(...(rig.types.find(x=>x.id===t.value).modes||[]).map((x,i)=>h('option',{value:i,selected:i===(f.mode||0)&&t.value===f.type},x.name||x.channels.length+' Kanäle')));
  fuelle();return{t,m,fuelle}}
const vonTyp=t=>rig.types.find(x=>x.id===t.value);
function wledFelder(f){const host=h('input',{value:f.host||'',placeholder:'192.168.1.60',inputmode:'decimal',pattern:'\\d+\\.\\d+\\.\\d+\\.\\d+',title:'IP-Adresse, zum Beispiel 192.168.1.60'}),leds=zahl(f.leds||60,1,1000),start=zahl(f.start||1,1,3000);
  return{host,leds,start,e:h('div',{},h('div',{class:'drei'},feld('IP-Adresse',host),feld('Erste LED',start),feld('Anzahl LEDs',leds)),h('p',{class:'leise'},'Hängen mehrere Ketten an einem Controller, lege je Kette ein Fixture an. Die zweite Kette beginnt nach der letzten LED der ersten.'))}}
function neuesFixture(){
  const f={type:rig.types[0].id,mode:0},{t,m,fuelle}=typwahl(f),name=h('input',{value:rig.types[0].name,maxlength:30,required:true}),zahlE=zahl(1,1,32-rig.fixtures.length),adr=zahl(1,1,512),w=wledFelder({});
  const laenge=()=>vonTyp(t).wled?0:vonTyp(t).modes[m.value].channels.length,vorschlag=()=>{adr.value=frei(laenge()*(+zahlE.value||1))};
  const dmx=h('div',{},feld('Modus, wie am Gerät eingestellt',m),h('div',{class:'zwei'},feld('Anzahl',zahlE),feld('Erste DMX-Adresse',adr)),h('p',{class:'leise'},'Bei mehreren folgen die Adressen direkt aufeinander. Stelle sie genauso an den Lampen ein.'));
  const passe=()=>{const x=!!vonTyp(t).wled;dmx.hidden=x;w.e.hidden=!x;w.host.required=x};
  t.onchange=()=>{fuelle();name.value=vonTyp(t).name;passe();vorschlag()};m.onchange=zahlE.onchange=vorschlag;passe();vorschlag();
  dialog('Fixture hinzufügen',[feld('Fixture Type',t),dmx,w.e,feld('Name',name)],
    async fehl=>{const n=kopie(rig),x=!!vonTyp(t).wled,z=x?1:+zahlE.value;let id=Math.max(0,...n.fixtures.map(x=>x.id));
      for(let i=0;i<z;i++){const g={id:++id,name:name.value.trim()+(z>1?' '+(i+1):''),type:t.value};n.fixtures.push(x?{...g,host:w.host.value.trim(),start:+w.start.value,leds:+w.leds.value}:{...g,mode:+m.value,address:+adr.value+i*laenge()})}return speichere(n,fehl)})}
const komma=(v,min,max)=>h('input',{type:'number',value:v,min,max,step:.1,required:true,inputmode:'decimal'});
function fixture(f){
  const{t,m,fuelle}=typwahl(f),name=h('input',{value:f.name,maxlength:30,required:true}),adr=zahl(f.address||1,1,512),w=wledFelder(f),p=platz(f);
  const pi=h('input',{type:'checkbox',checked:!!f.panInvert}),ti=h('input',{type:'checkbox',checked:!!f.tiltInvert}),po=zahl(f.panOffset||0,-540,540),to=zahl(f.tiltOffset||0,-540,540),ha=h('input',{type:'checkbox',checked:!!f.hanging});
  const xyz=[komma(p[0],-10,10),komma(p[1],0,10),komma(p[2],-10,10)],dmx=h('div',{class:'zwei'},feld('Modus',m),feld('DMX-Adresse',adr));
  const lagek=h('div',{},h('h3',{},'Ausrichtung'),h('p',{class:'leise'},'Ziel: Pan 0° zeigt nach vorne, Tilt 0° senkrecht nach oben.'),
    h('div',{class:'zwei'},feld('Pan verschieben (Grad)',po),feld('Tilt verschieben (Grad)',to),h('label',{class:'haken'},pi,'Pan umkehren'),h('label',{class:'haken'},ti,'Tilt umkehren')));
  const passe=()=>{const x=vonTyp(t);dmx.hidden=!!x.wled;w.e.hidden=!x.wled;w.host.required=!!x.wled;lagek.hidden=!!x.wled||!x.modes[m.value].channels.some(c=>c.f==='pan'||c.f==='tilt')};
  t.onchange=()=>{fuelle();passe()};m.onchange=passe;passe();
  dialog(f.name,[feld('Name',name),feld('Fixture Type',t),dmx,w.e,lagek,
      h('details',{},h('summary',{},'Platz in der 3D-Ansicht'),h('div',{class:'drei'},feld('Rechts (m)',xyz[0]),feld('Höhe (m)',xyz[1]),feld('Nach vorne (m)',xyz[2])),h('label',{class:'haken'},ha,'Hängt kopfüber'))],
    async fehl=>{const n=kopie(rig),x=n.fixtures.find(y=>y.id===f.id),o=xyz.map(e=>+e.value);Object.assign(x,{name:name.value.trim(),type:t.value});
      if(vonTyp(t).wled)Object.assign(x,{host:w.host.value.trim(),start:+w.start.value,leds:+w.leds.value});else Object.assign(x,{mode:+m.value,address:+adr.value,panInvert:pi.checked,tiltInvert:ti.checked,panOffset:+po.value,tiltOffset:+to.value});
      if(o.some((v,i)=>v!==p[i]))x.pos=o;x.hanging=ha.checked;return speichere(n,fehl)},
    fehl=>h('button',{type:'button',class:'weg',onclick:async()=>{const n=kopie(rig);n.fixtures=n.fixtures.filter(y=>y.id!==f.id);wahl.delete(f.id);if(await speichere(n,fehl))$('#dlg').close()}},'Entfernen'))}

// ---------- Koepfe ausrichten ----------
// Faehrt zwei Motorstellungen an und fragt, wohin die Koepfe zeigen. Daraus folgen Nullpunkt und Drehsinn.
const dreht=f=>!wled(f)&&kann(f,'pan')&&kann(f,'tilt');
function nullpunkt(a,b){                                     // a, b: Richtung bei Motorstellung 0 und 90 Grad, 0 = vorne, 90 = rechts
  const d=((b-a)%360+360)%360;if(d!==90&&d!==270)return null;
  const s=d===90?1:-1,hinten=Math.abs(a)===180;return{panInvert:s<0,tiltInvert:hinten,panOffset:hinten?0:-s*a}}
function ausrichten(){
  const d=$('#dlg'),l=rig.fixtures.filter(dreht),vorher=st.mode,A=[{},{}],WO=[[0,'Vorne'],[-90,'Links'],[90,'Rechts'],[180,'Hinten']];let neu=null;
  st.mode='manual';
  const licht={dim:1,r:1,g:1,b:1,strobe:0},fahr=roh=>l.forEach(f=>sende({ids:[f.id],...licht,pan:(f.panInvert?-1:1)*(roh-(f.panOffset||0)),tilt:f.tiltInvert?-50:50}));
  d.addEventListener('close',()=>{modus(vorher==='auto'?'auto':'off');zeige()},{once:true});
  const zu=h('button',{type:'button',onclick:()=>d.close()},'Abbrechen');
  const frage=n=>{const a=A[n],reihe=(name,ids)=>h('div',{class:'ein'},h('span',{class:'leise'},name),h('div',{class:'seg',role:'group','aria-label':name},WO.map(([w,t])=>h('button',{type:'button','aria-pressed':String(ids.every(i=>a[i]===w)),onclick:()=>{ids.forEach(i=>a[i]=w);frage(n)}},t))));
    d.replaceChildren(h('h2',{},'Köpfe ausrichten, Schritt '+(n+1)+' von 2'),h('p',{},'Warte, bis alle stillstehen. Wohin leuchten sie, wenn du davor stehst und sie ansiehst? Vorne heißt zu dir, hinten zur Wand.'),
      reihe('Alle gleich',l.map(f=>f.id)),l.length>1&&h('details',{open:l.some(f=>a[f.id]!==a[l[0].id])},h('summary',{},'Einzeln angeben'),l.map(f=>reihe(f.name,[f.id]))),
      h('div',{class:'unten'},h('button',{type:'button',class:'haupt',disabled:l.some(f=>a[f.id]===undefined),onclick:()=>n?fertig():los(1)},'Weiter'),zu))};
  const los=n=>{fahr(n*90);frage(n)};
  const fertig=async()=>{
    neu=kopie(rig);const schief=[];
    for(const f of l){const w=nullpunkt(A[0][f.id],A[1][f.id]);if(w)Object.assign(neu.fixtures.find(x=>x.id===f.id),w);else schief.push(f.name)}
    const nochmal=h('button',{type:'button',onclick:()=>{A[0]={};A[1]={};los(0)}},'Noch einmal');
    if(schief.length){d.replaceChildren(h('h2',{},'Das passt nicht zusammen'),h('p',{},schief.join(', ')+': Zwischen den beiden Schritten dreht sich ein Kopf um eine Vierteldrehung.'),h('div',{class:'unten'},nochmal,zu));return}
    if(!await speichere(neu))return;
    l.forEach((f,i)=>l[i]=neu.fixtures.find(x=>x.id===f.id));l.forEach(f=>sende({ids:[f.id],...licht,pan:0,tilt:50}));
    d.replaceChildren(h('h2',{},'Gespeichert'),h('p',{},'Jetzt müssen alle zu dir nach vorne leuchten.'),h('div',{class:'unten'},h('button',{type:'button',class:'haupt',onclick:()=>d.close()},'Stimmt'),nochmal))};
  los(0);if(!d.open)d.showModal()}

// ---------- Fixture Types ----------
function types(){return h('section',{class:'karte'},[h('div',{class:'titel'},h('h2',{},'Fixture Types'),h('button',{class:'haupt',onclick:neuerTyp},'Neu')),
  h('p',{class:'leise'},'Vorlagen für Lampenmodelle. Sie sagen, welcher DMX-Kanal was macht.'),
  h('ul',{class:'liste'},rig.types.map(t=>{const n=rig.fixtures.filter(f=>f.type===t.id).length;return h('li',{},h('div',{},h('div',{},t.name),h('div',{class:'leise'},(t.wled?'WLAN':t.modes.map(m=>m.channels.length).join(' oder ')+(t.modes.some(m=>m.channels.length>1)?' Kanäle':' Kanal'))+' · '+(n?n+' im Patch':'nicht benutzt'))),
    h('button',{class:'klein',onclick:()=>typBearbeiten(t,false)},'Ändern'))}))])}
function neuerTyp(){
  const s=h('select',{},VORLAGEN.map((v,i)=>h('option',{value:'v'+i},v[0])),rig.types.map((t,i)=>h('option',{value:'t'+i},'Kopie von '+t.name)));
  dialog('Neuer Fixture Type',[feld('Womit anfangen?',s),h('p',{class:'leise'},'Danach kannst du alles anpassen.')],async()=>{
    const i=+s.value.slice(1);let t;
    if(s.value[0]==='t'){t=kopie(rig.types[i]);t.name+=' Kopie'}else{const v=VORLAGEN[i];t=v[2]?{name:'',role:v[1],modes:[{name:'',channels:ch(v[2])}]}:{name:'WLED-Lichterkette',role:v[1],wled:true};if(v[1]==='mover'){t.pan=540;t.tilt=180}}
    t.id="t"+Date.now().toString(36);typBearbeiten(t,true);return false})}
function typBearbeiten(orig,neu){
  const t=kopie(orig),benutzt=rig.fixtures.filter(f=>f.type===t.id);if(t.wled)t.modes=[];const umzug=t.modes.map((_,i)=>i);
  const name=h('input',{value:t.name,maxlength:40,required:true,placeholder:'Hersteller und Modell'}),rolle=h('select',{},Object.entries(ROLLE).map(([k,v])=>h('option',{value:k,selected:k===t.role},v)));
  const pan=zahl(t.pan||0,0,1080),tilt=zahl(t.tilt||0,0,1080),bereich=h('div',{class:'zwei'},feld('Pan-Bereich gesamt (Grad)',pan),feld('Tilt-Bereich gesamt (Grad)',tilt)),einzeln=h('input',{type:'checkbox',checked:getrennt(t)}),box=h('div');
  const byte=(c,k,d,l)=>{const e=zahl(c[k]??d,0,255);e.setAttribute('aria-label',l);e.oninput=()=>{c[k]=+e.value};return e};
  const mal=()=>{bereich.hidden=!t.modes.some(m=>m.channels.some(c=>c.f==='pan'||c.f==='tilt'));
    box.replaceChildren(...[...t.modes.map((m,mi)=>h('section',{},h('h3',{},'Modus '+(mi+1)+', '+m.channels.length+' Kanäle'),
      feld('Name des Modus',h('input',{value:m.name||'',maxlength:30,placeholder:'wie am Gerät',oninput:e=>{m.name=e.target.value}})),
      h('div',{class:'ch kopfz'},h('span',{},'Nr.'),h('span',{},'Funktion'),h('span',{},'Aus'),h('span',{},'Von'),h('span',{},'Bis')),
      m.channels.map((c,i)=>{const fest=c.f==='fixed'||c.f==='speed'||c.f==='effect'||c.leds,lagek=/^(pan|tilt)/.test(c.f);return h('div',{class:'ch'},h('span',{},i+1),
        h('select',{'aria-label':'Funktion Kanal '+(i+1),onchange:e=>{m.channels[i]={f:e.target.value};mal()}},Object.entries(FKT).filter(([k])=>k!=='effect'||c.f===k).map(([k,v])=>h('option',{value:k,selected:k===c.f},v))),
        lagek?h('span'):byte(c,'off',0,'Kanal '+(i+1)+' Wert bei Aus'),fest||lagek?h('span'):byte(c,'min',0,'Kanal '+(i+1)+' von'),fest||lagek?h('span'):byte(c,'max',255,'Kanal '+(i+1)+' bis'),
        h('button',{type:'button',class:'klein weg',disabled:m.channels.length<2,'aria-label':'Kanal '+(i+1)+' löschen',onclick:()=>{m.channels.splice(i,1);mal()}},'×'))}),
      h('div',{class:'reihe'},h('button',{type:'button',class:'klein',disabled:m.channels.length>=32,onclick:()=>{m.channels.push({f:'fixed'});mal()}},'Kanal anhängen'),
        t.modes.length>1&&h('button',{type:'button',class:'klein weg',disabled:benutzt.some(f=>umzug[mi]===(f.mode||0)),onclick:()=>{t.modes.splice(mi,1);umzug.splice(mi,1);mal()}},'Modus löschen')))),
      !t.wled&&h('p',{},h('button',{type:'button',class:'klein',disabled:t.modes.length>=8,onclick:()=>{t.modes.push(kopie(t.modes[t.modes.length-1]));t.modes[t.modes.length-1].name='';umzug.push(-1);mal()}},'Weiteren Modus anlegen'))].filter(Boolean))};
  mal();
  dialog(neu?'Neuer Fixture Type':t.name,[feld('Name',name),feld('Rolle in der Show',rolle),bereich,!t.wled&&h('label',{class:'haken'},einzeln,'Eigene Punkte je Farbe, Farben mischen sich nicht'),box,
    !t.wled&&h('p',{class:'leise'},'„Aus“ ist der Wert, wenn die Funktion nicht benutzt wird. „Von“ und „Bis“ stehen in der Anleitung, zum Beispiel Strobe von 10 bis 255.')],
    async fehl=>{if(t.wled)delete t.modes;t.name=name.value.trim();t.role=rolle.value;t.pan=+pan.value;t.tilt=+tilt.value;if(einzeln.checked||t.id==='hellball-3')t.separate=einzeln.checked;else delete t.separate;for(const m of t.modes||[])if(!(m.name||'').trim())m.name=m.channels.length+' Kanäle';
      const n=kopie(rig);if(neu)n.types.push(t);else{n.types=n.types.map(x=>x.id===t.id?t:x);for(const f of n.fixtures)if(f.type===t.id&&!t.wled)f.mode=umzug.indexOf(f.mode||0)}return speichere(n,fehl)},
    neu?null:fehl=>h('button',{type:'button',class:'weg',disabled:!!benutzt.length,title:benutzt.length?'Wird im Patch benutzt':null,onclick:async()=>{const n=kopie(rig);n.types=n.types.filter(x=>x.id!==t.id);if(await speichere(n,fehl))$('#dlg').close()}},'Löschen'));
  $('#dlg').scrollTop=0}

// ---------- Geraet ----------
function geraet(){const dl=h('dl'),k=karte('Gerät',dl);
  const lade=async()=>{if(!dl.isConnected&&dl.childNodes.length)return;try{const s=await api('status'),m=Math.floor(s.uptime/60);
    dl.replaceChildren(...[['Version',s.version],['Update',s.update],s.updateReady&&['Installieren','In Home Assistant auf Installieren tippen oder Pin 14 kurz mit GND verbinden'],['WLAN',s.wifi?s.wifi+', '+s.rssi+' dBm':'nicht verbunden'],['IP-Adresse',s.ip],['Mikrofon',st.mic?'gefunden, '+(st.music?'hört Musik':'keine Musik erkannt'):'nicht gefunden (Ruhespannung '+st.volts.toFixed(2).replace('.',',')+' V)'],['Läuft seit',m<60?m+' Minuten':Math.floor(m/60)+' Stunden '+m%60+' Minuten'],['DMX-Pakete',s.packets.toLocaleString('de')]].filter(Boolean).flatMap(([a,b])=>[h('dt',{},a),h('dd',{},b)]))}catch(e){}setTimeout(lade,3000)};lade();return k}
const SETUP={patch,types,geraet};
const setupSeite=()=>h('div',{style:'display:grid;gap:.8rem;max-width:46rem;margin:0 auto'},seg('Setup',[['patch','Patch'],['types','Fixture Types'],['geraet','Gerät']],()=>teil,w=>{teil=w;zeige()}),SETUP[teil]());

const SEITEN={show:['Show',showSeite,'M12 21V11M12 11 5 3h14zM8 21h8'],hand:['Von Hand',handSeite,'M6 4v16M12 4v16M18 4v16M4 9h4M10 15h4M16 8h4'],setup:['Setup',setupSeite,'M4 7h10M18 7h2M4 17h2M10 17h10M16 5v4M8 15v4']};
function zeige(){
  const y=scrollY;$('nav').replaceChildren(...Object.entries(SEITEN).map(([k,[n,,pfad]])=>{const b=h('button',{'aria-current':k===seite?'page':null,onclick:()=>{seite=k;zeige();scrollTo(0,0)}});b.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+pfad+'"/></svg>';b.append(n);return b}));
  if(!rig||!st)return;beobachter=[];$('#main').replaceChildren(SEITEN[seite][1]());frisch();scrollTo(0,y)}
$('#bo').onclick=()=>{if(!st)return;st.blackout=!st.blackout;sende({blackout:st.blackout});frisch()};
async function start(){try{rig=await api('rig');show=await api('show');await hole();if(!st)throw 0;wahl=new Set(rig.fixtures.filter(f=>typ(f).role==='mover').map(f=>f.id));zeige()}catch(e){$('#main').replaceChildren(h('p',{class:'karte'},'Das Gerät antwortet nicht. Ich versuche es weiter.'));setTimeout(start,2000)}}
zeige();start();runde();male();
</script></body></html>)HTML";
