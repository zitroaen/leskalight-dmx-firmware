// Lichtpult fuer Home Assistant und als App auf dem Home-Bildschirm. Braucht nur "ruf(nachricht)" zum Server.
import {macheBuehne} from './buehne.js';
import {macheMusik,STIL} from './musik.js';
const TEILE={calm:'Ruhig',groove:'Groove',build:'Aufbau',drop:'Drop'};
const h=(tag,a,...k)=>{const e=document.createElement(tag);for(const[n,v]of Object.entries(a||{}))n.startsWith('on')?e.addEventListener(n.slice(2),v):v!=null&&v!==false&&e.setAttribute(n,v===true?'':v);e.append(...k.flat(9).filter(x=>x!=null&&x!==false));return e};
const svg=d=>{const s=document.createElementNS('http://www.w3.org/2000/svg','svg'),p=document.createElementNS('http://www.w3.org/2000/svg','path');s.setAttribute('viewBox','0 0 24 24');s.setAttribute('aria-hidden','true');p.setAttribute('d',d);s.append(p);return s};
const ZEICHEN={vor:'M6 5v14l9-7zM16.5 5h2.5v14h-2.5z',zurueck:'M18 5v14l-9-7zM5 5h2.5v14H5z',spiel:'M7 4.5v15l12.5-7.5z',pause:'M6.5 5h4v14h-4zM13.500 5h4v14h-4z',voll:'M4 4h6v2H6v4H4zM14 4h6v6h-2V6h-4zM4 14h2v4h4v2H4zM18 14h2v6h-6v-2h4z',note:'M9 4v10.600A3.500 3.500 0 1 0 11 17.700V8h7V4z',lampe:'M9 21h6v-1.500H9zM12 2a7 7 0 0 0-4 12.700V17.500h8v-2.800A7 7 0 0 0 12 2zM14 13.700V15.500h-4v-1.800a5 5 0 1 1 4 0z',tv:'M3 5h18v12H3zM5 7v8h14V7zM8 19h8v2H8z',menue:'M4 6h16v2H4zM4 11h16v2H4zM4 16h16v2H4z'};
const zeit=s=>s==null||s<0?'':Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0');
const CSS=`
:host{--bg:#0c0d13;--karte:#171923;--el:#262a3a;--rand:#363c52;--text:#f0f1f7;--leise:#a9b0c5;--akz:#ffbf3f;--rot:#ff5b4d;
 display:block;position:relative;height:100vh;height:100dvh;background:var(--bg);color:var(--text);font:16px/1.35 system-ui,-apple-system,"Segoe UI",sans-serif;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}[hidden]{display:none!important}
button{font:inherit;color:inherit;background:var(--el);border:0;border-radius:.8rem;min-height:3rem;padding:.4rem .8rem;cursor:pointer;touch-action:manipulation}
button:active{filter:brightness(1.35)}button:disabled{opacity:.4}:focus-visible{outline:2px solid var(--akz);outline-offset:2px}
svg{width:1.6rem;height:1.6rem;fill:currentColor;display:block;margin:auto}
.pult{height:100%;display:grid;gap:.7rem;padding:calc(.7rem + env(safe-area-inset-top)) calc(.7rem + env(safe-area-inset-right)) calc(.7rem + env(safe-area-inset-bottom)) calc(.7rem + env(safe-area-inset-left));
 grid-template-columns:minmax(0,1.25fr) minmax(0,1fr) 5.2rem 5.2rem;grid-template-rows:minmax(0,1fr) auto;grid-template-areas:"buehne tasten licht musik" "lied tasten licht musik"}
.buehne{grid-area:buehne;position:relative;min-height:0;border-radius:1rem;overflow:hidden;background:#050609}
.buehne canvas{position:absolute;inset:0;width:100%;height:100%;touch-action:none;display:block}
.oben{position:absolute;top:.7rem;left:.9rem;right:.7rem;display:flex;align-items:flex-start;gap:.5rem;pointer-events:none}.oben>div{flex:1;min-width:0;text-shadow:0 1px 6px #000}.oben button{pointer-events:auto;min-width:3rem;padding:.3rem;background:#262a3acc}
.oben b{display:block;font-size:1.5rem;line-height:1.15}.leise{color:var(--leise);font-size:.95rem}
.fehler{position:absolute;left:.9rem;bottom:.8rem;color:var(--rot);font-weight:600;text-shadow:0 1px 4px #000}
.lied{grid-area:lied;background:var(--karte);border-radius:1rem;padding:.8rem;display:grid;grid-template-columns:auto minmax(0,1fr);gap:.3rem .9rem;align-items:center}
.lied img{width:5.4rem;height:5.4rem;border-radius:.6rem;object-fit:cover;background:var(--el);display:block}
.lied b{display:block;font-size:1.2rem;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.lied .leise{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.lauf{display:flex;gap:.6rem;align-items:center;font-variant-numeric:tabular-nums;margin-top:.3rem}.lauf>div{flex:1;height:.4rem;border-radius:.2rem;background:var(--el);overflow:hidden}.lauf i{display:block;height:100%;background:var(--akz);width:0}
.knoepfe{grid-column:1/-1;display:flex;gap:.5rem;margin-top:.5rem}.knoepfe button{flex:1;min-height:3.4rem}
.tasten{grid-area:tasten;min-height:0;display:flex;flex-direction:column;gap:.7rem}
.pads{display:grid;grid-template-columns:repeat(3,1fr);gap:.6rem}.pads button{min-height:5rem;font-weight:700;font-size:1.05rem;touch-action:none}
.pads small{display:block;font-weight:400;font-size:.82rem;color:var(--leise)}.pads .an{background:#fff;color:#111}.pads .an small{color:#333}
.dunkel[aria-pressed=true]{background:var(--rot);color:#250300}.dunkel[aria-pressed=true] small{color:#4d0a04}
.wahl[aria-pressed=true]{box-shadow:inset 0 0 0 2px var(--akz);background:#3a3320}
.tempo{grid-column:span 2}.mitnebel .tempo{grid-column:auto}.show.start{background:var(--akz);color:#1d1400}.show.start small{color:inherit}.dunkel{color:#ff8c81;box-shadow:inset 0 0 0 2px #ff5b4d80}
.tempo b{font-size:1.7rem;line-height:1;font-variant-numeric:tabular-nums;display:block}.tempo.schlag{box-shadow:inset 0 0 0 2px var(--akz)}
.energie{background:var(--karte);border-radius:1rem;padding:.55rem .7rem .7rem}.ezeile{display:flex;align-items:center;gap:.8rem}.ezeile>span{font-size:.9rem;color:var(--leise)}.ewert{flex:1;min-width:0}.ewert .leise{font-size:.88rem;font-variant-numeric:tabular-nums}.ewert b{font-variant-numeric:tabular-nums}.energie:has(.ab) .ewert b{color:var(--akz)}.ezeile+.ezeile{margin-top:.35rem}.ezeile .seg{flex:none}.ezeile .seg button{min-height:2.8rem;padding:.3rem .9rem}
.ebahn{position:relative;flex:1;height:3.2rem;touch-action:none;cursor:pointer;--g:2.6rem;--a:.5;--n:.5;border-radius:1rem}.ebahn i{position:absolute;pointer-events:none}.spur{left:0;right:0;top:50%;height:.9rem;margin-top:-.45rem;border-radius:1rem;background:linear-gradient(90deg,#2d5bd1,#26a69a 32%,#e0b13a 62%,#ff6a2b 82%,#ff3355)}
.ebahn .strich{left:calc(var(--g)/2 + (100% - var(--g))*var(--a));top:.15rem;bottom:.15rem;width:.28rem;margin-left:-.14rem;border-radius:1rem;background:#fff;box-shadow:0 0 0 .14rem #0b0c12;transition:left .3s linear}.ebahn .griff{left:calc((100% - var(--g))*var(--n));top:50%;width:var(--g);height:var(--g);margin-top:calc(var(--g)/-2);box-sizing:border-box;border-radius:50%;border:.28rem solid #f4f5fb;background:#0b0c1266;box-shadow:0 .2rem .8rem #000a;transition:left .3s linear}.ebahn.zieht .griff{transition:none}.ebahn.ab .griff{border-color:var(--akz)}@media(max-width:40rem){.ezeile .seg button{padding:.3rem .5rem;font-size:.9rem}}
.fern[hidden]{display:none}.fern button{display:flex;align-items:center;justify-content:center;gap:.6rem;min-height:3.4rem;color:var(--text)}.fern svg{width:1.4rem;margin:0;flex:none}.seg{display:grid;grid-auto-flow:column;grid-auto-columns:1fr;gap:.35rem}.seg button{color:var(--leise);padding:.3rem}.seg button[aria-pressed=true]{color:var(--text);font-weight:650}
.looks{flex:1;min-height:0;overflow-y:auto;background:var(--karte);border-radius:1rem;padding:.7rem;overscroll-behavior:contain;-webkit-overflow-scrolling:touch}
h2{font-size:.92rem;font-weight:600;color:var(--leise);margin:.9rem 0 .4rem}h2:first-child{margin-top:0}
.gitter{display:grid;grid-template-columns:repeat(auto-fill,minmax(7.6rem,1fr));gap:.45rem}.gitter button{padding:.35rem .5rem;font-size:.95rem;line-height:1.2;min-height:3.1rem}
.farbe{display:flex;align-items:center;gap:.5rem;text-align:left}.farbe span{display:flex;width:1.3rem;height:1.3rem;border-radius:50%;overflow:hidden;flex:none}.farbe i{flex:1}
.fader{display:flex;flex-direction:column;gap:.45rem;align-items:center;min-height:0}.fader>span{font-size:.9rem;color:var(--leise)}.fader>b{font-variant-numeric:tabular-nums}
.bahn{flex:1;width:100%;min-height:8rem;border-radius:1rem;background:var(--karte);position:relative;overflow:hidden;touch-action:none;cursor:ns-resize}
.bahn i{position:absolute;left:0;right:0;bottom:0;height:0;background:linear-gradient(0deg,#b97f12,var(--akz))}.bahn::after{content:"";position:absolute;left:18%;right:18%;height:.35rem;border-radius:.2rem;background:#fff;bottom:calc(var(--w,0%) * .97 + .1rem)}
.text{position:absolute;inset:0;display:flex;flex-direction:column;justify-content:center;align-items:center;text-align:center;gap:.5em;padding:4.5rem 1.5rem 1.5rem;background:linear-gradient(#05060900,#050609b0 25%,#050609b0);pointer-events:none;overflow:hidden;font-size:clamp(1.2rem,3.4vw,2.6rem);line-height:1.2;font-weight:650;text-shadow:0 2px 12px #000}
.text div{color:#b4bace;transition:color .2s;text-wrap:balance}.text .jetzt{color:#fff;font-size:1.3em}.text .weg{color:#8a90a5}.text.glatt{display:block;overflow-y:auto;pointer-events:auto;white-space:pre-wrap;font-size:1.25rem;font-weight:500;line-height:1.6;-webkit-overflow-scrolling:touch}
.text .balken{width:min(22rem,60%);height:.5rem;border-radius:.3rem;background:#ffffff30;overflow:hidden}.text .balken i{display:block;height:100%;background:var(--akz)}
.pult.karaoke{grid-template-columns:minmax(0,1fr);grid-template-rows:minmax(0,1fr) auto;grid-template-areas:"buehne" "lied"}.karaoke .tasten,.karaoke .fader{display:none}.karaoke .text{font-size:clamp(1.5rem,5.4vw,4.4rem)}
.musik i{background:linear-gradient(0deg,#1f6f8a,#54c7ec)}.licht{grid-area:licht}.musik{grid-area:musik}
dialog{border:0;border-radius:1.2rem;background:var(--karte);color:var(--text);width:min(44rem,94vw);max-height:92vh;overflow:auto;padding:1.2rem}dialog::backdrop{background:#000a}
.tv .kopf{display:flex;justify-content:space-between;align-items:center;gap:1rem;margin-bottom:.8rem}.tv .kopf b{font-size:1.4rem}.tv h2{margin:1.1rem 0 .5rem}.tv .stark{background:var(--akz);color:#1d1400;font-weight:600}.tv small{display:block;color:var(--leise)}.tv .stark.ruhig{background:var(--el);color:var(--text)}.tv>.stark{width:100%;min-height:3.6rem}.tv .rot{color:#ff8c81;margin:.7rem 0 0}.tv .neu{display:flex;align-items:center;justify-content:space-between;gap:1rem;background:var(--el);border-radius:.8rem;padding:.7rem 1rem;margin-top:.8rem}.tv .neu b{font-size:1.3rem}.tv input[type=range]{width:100%;height:2.6rem;margin:0;accent-color:var(--akz)}.drei{display:grid;grid-template-columns:repeat(3,1fr);gap:0 .8rem;margin-top:.8rem}.tv .drei .wahl{margin-top:.25rem;height:3rem}.tv .drei input{height:3rem;min-width:0;box-sizing:border-box;-webkit-appearance:none;appearance:none;color-scheme:dark}.tv input:disabled{opacity:.4}@media(max-width:40rem){.drei{grid-template-columns:1fr}}.tv input[type=text],.tv .drei input{width:100%;font:inherit;color:inherit;background:var(--bg);border:1px solid var(--rand);border-radius:.7rem;padding:.7rem .8rem;margin:.25rem 0 .9rem;-webkit-user-select:text;user-select:text}.tv .neben+div{margin-top:.8rem}.tv .zahl{display:flex;justify-content:space-between}.neben{display:grid;grid-template-columns:1fr 1fr;gap:0 1.2rem}.tv .neben .gitter{grid-template-columns:repeat(3,1fr)}@media(max-width:40rem){.neben{grid-template-columns:1fr}}
.tv>.leise{margin:1.2rem 0 .8rem}.tv .gitter{grid-template-columns:repeat(auto-fill,minmax(8.5rem,1fr))}
@media(max-width:62rem),(orientation:portrait){.pult{grid-template-columns:minmax(0,1fr) 4.6rem 4.6rem;grid-template-rows:minmax(9rem,32%) auto minmax(0,1fr);grid-template-areas:"buehne buehne buehne" "lied lied lied" "tasten licht musik"}}
@media(max-width:40rem){.pult{gap:.5rem;grid-template-columns:minmax(0,1fr) 3.2rem 3.2rem}.pads{grid-template-columns:repeat(2,1fr)}.tempo{grid-column:auto}.mitnebel .tempo{grid-column:span 2}.pads button{min-height:3.8rem;font-size:.95rem}.lied img{width:3.6rem;height:3.6rem}.knoepfe{flex-wrap:wrap}.knoepfe button{padding:.3rem;font-size:.9rem;flex:1 1 28%}.fader{font-size:.8rem}}
@media(max-height:46rem) and (orientation:landscape){.pads button{min-height:4rem}.lied img{width:4rem;height:4rem}}
`;
class Lichtpult extends HTMLElement{
  constructor(){super();this.attachShadow({mode:'open'});this.st=null;this.beob=[];this.offen=[];this.sendet=false;this.zuletzt=0}
  // In Home Assistant kommt "hass" von aussen, in der App setzt app.html "ruf" selbst
  set hass(w){this._hass=w;if(!this.ruf)this.ruf=n=>this._hass.callWS(n);this.beginne()}
  set narrow(w){this._schmal=w;if(this.menue)this.menue.hidden=!this._hass}
  // Home Assistant kann hass setzen, bevor dieses Element bekannt ist. Dann den Wert noch einmal durch den Setter schicken.
  connectedCallback(){this.da=true;for(const n of['narrow','hass'])if(Object.hasOwn(this,n)){const w=this[n];delete this[n];this[n]=w}if(this.ruf)this.beginne();if(this.st){this.b&&this.b.starte();this.runde()}
    const wach=async()=>{try{if(!document.hidden)this.sperre=await navigator.wakeLock.request('screen')}catch(e){}};wach();this.wach=wach;document.addEventListener('visibilitychange',wach)}
  disconnectedCallback(){this.da=false;document.removeEventListener('visibilitychange',this.wach);this.sperre&&this.sperre.release().catch(()=>0)}
  async beginne(){if(this.begonnen)return;this.begonnen=true;
    this.shadowRoot.append(h('style',{},CSS+STIL),this.wurzel=h('div',{class:'pult'},h('div',{class:'buehne'},this.netz=h('div',{class:'fehler',role:'status'},'Verbinde …'))));
    while(this.da!==false){try{const d=await this.ruf({type:'leskalight/live',all:true});this.rig=d.rig;this.show=d.show;this.nimm(d);this.baue();let g=false;try{g=localStorage.getItem('leskalight_gast')==='1'}catch(e){}if(g)this.musikseite(true);break}catch(e){this.netz.textContent=e.message||'Keine Verbindung';await new Promise(r=>setTimeout(r,2000))}}
    this.runde()}
  nimm(d){const s=d.live,LEER=a=>({id:a[0],dim:a[1],r:a[2],g:a[3],b:a[4],uv:a[5],strobe:a[6],rot:a[7],pan:a[8],tilt:a[9],fx:a[10]||'none',fxSec:a[11]||2,sparkle:a[12]||0});
    s.out=s.out.map(LEER);s.um=performance.now();this.st=s;this.mu=d.music;this.tv=d.tv||{};this.muUm=performance.now();if(this.b)this.b.zeige(this.rig,s)}
  async runde(){const nr=this.nr=(this.nr||0)+1;let n=0;
    while(this.da&&nr===this.nr){
      if(!document.hidden&&!this.sendet&&!this.offen.length&&Date.now()-this.zuletzt>250){const t0=Date.now();
        try{const alles=n++%80===79,d=await this.ruf({type:'leskalight/live',all:alles});
          if(alles&&(JSON.stringify(d.rig)!==JSON.stringify(this.rig)||d.show.name!==this.show.name)){this.rig=d.rig;this.show=d.show;this.nimm(d);this.baue()}
          else if(this.zuletzt<=t0){this.nimm(d);this.frisch()}
          this.netz.textContent=''}catch(e){this.netz.textContent=e.message||'Keine Verbindung';await new Promise(r=>setTimeout(r,1200))}}
      await new Promise(r=>setTimeout(r,110))}}
  sende(d){const v=this.offen.at(-1);v&&v.set&&d.set&&Object.keys(d).length===1?Object.assign(v.set,d.set):this.offen.push(d);this.pumpe()}
  async pumpe(){if(this.sendet)return;this.sendet=true;while(this.offen.length){try{await this.ruf({type:'leskalight/send',data:this.offen.shift()})}catch(e){this.offen=[];this.netz.textContent=e.message}this.zuletzt=Date.now()}this.sendet=false}
  async spiele(action,value){try{await this.ruf({type:'leskalight/music',action,...(value===undefined?{}:{value})})}catch(e){this.netz.textContent=e.message;setTimeout(()=>this.netz.textContent='',3000)}}
  setze(o){Object.assign(this.st.set,o);this.sende({set:o});this.frisch()}
  frisch(){this.beob.forEach(f=>f())}
  schau(f){this.beob.push(f);f()}
  // Songtext: die laufende Zeile gross, davor und danach je ein bis zwei
  async singe(){const m=this.mu,t=this.text;
    if(!this.singt||!m||!m.karaoke){t.hidden=true;if(this.singt&&(!m||m.state!=='playing'&&!m.karaoke)&&this.textKey){this.textKey=null}return}
    t.hidden=false;if(this.textKey!==m.lyrics){this.textKey=m.lyrics;this.zeilen=null;t.replaceChildren();try{const d=await this.ruf({type:'leskalight/lyrics'});if(d.key!==this.textKey)return void(this.textKey=null);this.zeilen=d}catch(e){this.textKey=null;return}this.textStand=null}
    const d=this.zeilen;if(!d)return;t.classList.toggle('glatt',!d.lines.length);
    if(!d.lines.length){if(this.textStand!=='glatt'){this.textStand='glatt';t.textContent=d.plain||''}return}
    const p=(m.elapsed||0)*1000+(m.state==='playing'?performance.now()-this.muUm:0)+250,L=d.lines;let i=-1;while(i+1<L.length&&L[i+1][0]<=p)i++;
    // Vor dem Einsatz und in Pausen ab vier Sekunden zaehlt ein Balken herunter
    const leer=i<0||!L[i][1],n=L.findIndex((z,j)=>j>i&&z[1]),wartet=leer&&n>=0&&L[n][0]-(i<0?0:L[i][0])>4000;
    if(this.textStand!==i+'|'+wartet){this.textStand=i+'|'+wartet;const vor=L.slice(0,Math.max(0,i)).filter(z=>z[1]).slice(-1),nach=L.slice(i+1).filter(z=>z[1]).slice(0,2);
      t.replaceChildren(...vor.map(z=>h('div',{class:'weg'},z[1])),leer?wartet?h('div',{class:'balken'},this.balken=h('i')):'':h('div',{class:'jetzt'},L[i][1]),...nach.map(z=>h('div',{},z[1])))}
    if(wartet){const a=i<0?0:L[i][0];this.balken.style.width=Math.max(0,100-(p-a)/(L[n][0]-a)*100)+'%'}}
  halte(name,klein,bump){let uhr;const e=h('button',{},name,h('small',{},klein)),an=()=>{if(uhr)return;e.classList.add('an');this.sende({bump,hold:1500});uhr=setInterval(()=>this.sende({bump,hold:1500}),600)},aus=()=>{if(!uhr)return;clearInterval(uhr);uhr=0;e.classList.remove('an');this.sende({bump:''})};
    e.addEventListener('pointerdown',v=>{e.setPointerCapture(v.pointerId);an()});for(const x of['pointerup','pointercancel','lostpointercapture','blur'])e.addEventListener(x,aus);
    e.addEventListener('keydown',v=>{if((v.key===' '||v.key==='Enter')&&!v.repeat){v.preventDefault();an()}});e.addEventListener('keyup',aus);e.addEventListener('contextmenu',v=>v.preventDefault());return e}
  fader(klasse,name,lies,tu){let zieht=false,ziel=0;const zahl=h('b'),i=h('i'),bahn=h('div',{class:'bahn',role:'slider',tabindex:0,'aria-label':name,'aria-orientation':'vertical','aria-valuemin':0,'aria-valuemax':100},i),
      mal=v=>{const p=v==null?0:v;bahn.style.setProperty('--w',p+'%');i.style.height=p+'%';zahl.textContent=v==null?'–':p+' %';bahn.setAttribute('aria-valuenow',p)},
      stelle=v=>{ziel=Math.max(0,Math.min(100,Math.round(v)));mal(ziel);tu(ziel)},nach=e=>{const r=bahn.getBoundingClientRect();stelle((r.bottom-e.clientY)/r.height*104-2)};
    bahn.addEventListener('pointerdown',e=>{if(lies()==null)return;zieht=true;bahn.setPointerCapture(e.pointerId);nach(e)});bahn.addEventListener('pointermove',e=>zieht&&nach(e));
    for(const x of['pointerup','pointercancel','lostpointercapture'])bahn.addEventListener(x,()=>{if(zieht){zieht=false;bahn.ruhe=Date.now()}});
    bahn.addEventListener('keydown',e=>{const d={ArrowUp:5,ArrowDown:-5}[e.key];if(d&&lies()!=null){e.preventDefault();stelle(lies()+d)}});
    this.schau(()=>{if(!zieht&&Date.now()-(bahn.ruhe||0)>1500)mal(lies())});return h('div',{class:'fader '+klasse},h('span',{},name),bahn,zahl)}
  // Energie von ruhig bis voll. Der Strich zeigt den Wert der Automatik, der Knopf den, der gilt.
  // Bei Automatisch wandert der Knopf nach dem Verschieben langsam zum Strich zurueck, das rechnet das Geraet.
  energie(S){let zieht=false,um=0,zuletzt=-1;const griff=h('i',{class:'griff'}),strich=h('i',{class:'strich'}),spur=h('i',{class:'spur'}),wert=h('b'),text=h('div',{class:'leise'}),
      bahn=h('div',{class:'ebahn',role:'slider',tabindex:0,'aria-label':'Energie','aria-valuemin':0,'aria-valuemax':100},spur,strich,griff),pz=v=>Math.round(v*100)+' %',
      wahl=[['auto','Automatisch'],['fixed','Fest']].map(([w,t])=>h('button',{class:'wahl',onclick:()=>{um=0;const s=S();if(w==='auto')s.eNow=s.eAuto;this.setze({energy:w})}},t)),
      stelle=v=>{v=Math.max(0,Math.min(1,Math.round(v*100)/100));um=Date.now();S().eNow=v;mal();if(v!==zuletzt)this.sende({set:{level:v}});zuletzt=v},
      nach=e=>{const r=bahn.getBoundingClientRect(),g=griff.offsetWidth;stelle((e.clientX-r.left-g/2)/(r.width-g))},
      mal=()=>{const s=S(),auto=s.set.energy==='auto',a=s.eAuto??.5,n=s.eNow??a,ab=Math.abs(n-a)>.02;bahn.style.setProperty('--a',a);bahn.style.setProperty('--n',n);bahn.classList.toggle('ab',ab);bahn.setAttribute('aria-valuenow',Math.round(n*100));
        wahl.forEach((b,i)=>b.setAttribute('aria-pressed',auto===!i));wert.textContent=pz(n);text.textContent='Automatik '+pz(a)};
    bahn.addEventListener('pointerdown',e=>{zieht=true;zuletzt=-1;bahn.classList.add('zieht');bahn.setPointerCapture(e.pointerId);nach(e)});bahn.addEventListener('pointermove',e=>zieht&&nach(e));
    for(const x of['pointerup','pointercancel','lostpointercapture'])bahn.addEventListener(x,()=>{if(zieht){zieht=false;um=Date.now();bahn.classList.remove('zieht');mal()}});
    bahn.addEventListener('keydown',e=>{const d={ArrowRight:.05,ArrowUp:.05,ArrowLeft:-.05,ArrowDown:-.05}[e.key];if(d){e.preventDefault();stelle((S().eNow??.5)+d)}});
    this.schau(()=>{if(!zieht&&Date.now()-um>700)mal()});
    return h('div',{class:'energie'},h('div',{class:'ezeile'},h('div',{class:'ewert'},h('div',{},'Energie ',wert),text),h('div',{class:'seg'},wahl)),h('div',{class:'ezeile'},h('span',{},'Ruhig'),bahn,h('span',{},'Voll')))}
  // Musik suchen und wuenschen, auf Wunsch nur fuer Gaeste
  musikseite(zeigen){
    if(!this.wunsch){this.wunsch=macheMusik({h,svg,zeit,ZEICHEN,ruf:n=>this.ruf(n),zurueck:()=>this.musikseite(false),spiele:(a,v)=>this.ruf({type:'leskalight/music',action:a,...(v===undefined?{}:{value:v})})});this.shadowRoot.append(this.wunsch.element)}
    this.wunsch.zeige(zeigen);this.wurzel.style.visibility=zeigen?'hidden':''}
  // Zimmerlampen aus Home Assistant, die in den Farben der Show mitleuchten
  raumlicht(){
    const d=h('dialog',{class:'tv','aria-label':'Raumlicht'}),an=h('button',{class:'stark'}),zahl=h('span'),hell=h('input',{type:'range',min:5,max:100,step:5,'aria-label':'Helligkeit'}),liste=h('div'),fehl=h('p',{class:'rot',role:'alert',hidden:true});let s=null,uhr;
    const frage=async set=>{try{s=await this.ruf({type:'leskalight/room',...(set?{set}:{})});fehl.hidden=true}catch(e){fehl.textContent=e.message;fehl.hidden=false}mal()};
    const mal=()=>{if(!s)return;const e=s.set;an.textContent=e.an?'Raumlicht ausschalten':'Raumlicht mitleuchten lassen';an.disabled=!e.an&&!e.lampen.length;an.classList.toggle('ruhig',e.an);if(document.activeElement!==hell||!uhr)hell.value=e.helligkeit;zahl.textContent=e.helligkeit+' %';
      const r={};for(const l of s.lights)(r[l.area||'Ohne Raum']=r[l.area||'Ohne Raum']||[]).push(l);
      liste.replaceChildren(...Object.entries(r).sort((a,b)=>b[1].some(l=>e.lampen.includes(l.id))-a[1].some(l=>e.lampen.includes(l.id))).map(([n,ls])=>h('div',{},h('h2',{},n),h('div',{class:'gitter'},ls.map(l=>h('button',{class:'wahl','aria-pressed':String(e.lampen.includes(l.id)),onclick:()=>{e.lampen=e.lampen.includes(l.id)?e.lampen.filter(x=>x!==l.id):[...e.lampen,l.id];mal();frage({lampen:e.lampen})}},l.name,(!l.ok||l.color===false)&&h('small',{},l.ok?'nur Warmweiß':'nicht erreichbar')))))))};
    an.addEventListener('click',()=>{if(s){s.set.an=!s.set.an;mal();frage({an:s.set.an})}});
    hell.addEventListener('input',()=>{const v=+hell.value;if(s)s.set.helligkeit=v;zahl.textContent=v+' %';clearTimeout(uhr);uhr=setTimeout(()=>{uhr=0;frage({helligkeit:v})},400)});
    d.append(h('div',{class:'kopf'},h('div',{},h('b',{},'Raumlicht'),h('div',{class:'leise'},'Blendet bei jedem neuen Look in dessen Farben über')),h('button',{onclick:()=>d.close()},'Fertig')),an,fehl,h('h2',{class:'zahl'},'Helligkeit',zahl),hell,liste);
    d.addEventListener('close',()=>d.remove());d.addEventListener('click',e=>{if(e.target===d)d.close()});this.shadowRoot.append(d);d.showModal();frage()}
  // Fernseher: starten, Anzeige waehlen, koppeln
  fernseher(){
    const d=h('dialog',{class:'tv','aria-label':'Fernseher'}),kopf=h('div',{class:'leise'}),start=h('button',{class:'stark'}),fehl=h('p',{class:'rot',role:'alert'}),neu=h('div'),hand=h('div',{class:'leise'}),weg=h('button',{onclick:()=>frage({forget:true})},'Kopplung aufheben');let s=null,offen=true;
    const wahl=(name,feld,werte)=>h('div',{},h('h2',{},name),h('div',{class:'gitter'},werte.map(([w,t])=>{const b=h('button',{class:'wahl',onclick:()=>{if(s)s.set[feld]=w;mal();frage({set:{[feld]:w}})}},t);teile.push(()=>b.setAttribute('aria-pressed',!!s&&s.set[feld]===w));return b}))),teile=[];
    // Staerke: beim Ziehen hoechstens viermal je Sekunde senden
    const prozent=h('span'),balken=h('input',{type:'range',min:10,max:100,step:5,'aria-label':'Stärke'}),regler=h('div',{},h('h2',{class:'zahl'},'Stärke',prozent),balken);let uhr,zieht=0;
    balken.addEventListener('input',()=>{const v=+balken.value;zieht=Date.now();if(s)s.set.staerke=v;prozent.textContent=v+' %';clearTimeout(uhr);uhr=setTimeout(()=>frage({set:{staerke:v}}),200)});
    teile.push(()=>{if(s&&Date.now()-zieht>1500){balken.value=s.set.staerke;prozent.textContent=s.set.staerke+' %'}});
    const uhrtest=h('button',{style:'width:100%',onclick:()=>frage({preview_clock:true})});teile.push(()=>{uhrtest.disabled=!s||!s.online;uhrtest.textContent=s&&!s.online?'Erst den Fernseher starten':'Auf dem Fernseher testen'});
    // Schriftzug nach dem Songtext
    const sek=h('span'),lang=h('input',{type:'range',min:3,max:30,step:1,'aria-label':'Anzeigedauer'}),ein=h('button',{class:'wahl',onclick:()=>{if(s){s.set.schluss=!s.set.schluss;mal();frage({set:{schluss:s.set.schluss}})}}}),
      zeile=(name,feld)=>{const e=h('input',{type:'text',maxlength:60,'aria-label':name,placeholder:name});let u;e.addEventListener('keydown',v=>{v.stopPropagation();if(v.key==='Enter')e.blur()});e.addEventListener('input',()=>{const w=e.value;if(s)s.set[feld]=w;clearTimeout(u);u=setTimeout(async()=>{const n=u;await frage({set:{[feld]:w}});if(u===n)u=0},500)});teile.push(()=>{if(s&&!u&&this.shadowRoot.activeElement!==e)e.value=s.set[feld]||''});return h('label',{},h('span',{class:'leise'},name),e)};
    // Zeitpunkt fuer die riesige Uhr: Datum (leer = jeden Tag), Uhrzeit und Text
    const setze=n=>{if(s)Object.assign(s.set,n);mal();frage({set:n})},tag=h('input',{type:'date','aria-label':'Datum'}),um=h('input',{type:'time','aria-label':'Uhrzeit'}),taeglich=h('button',{class:'wahl',style:'width:100%',onclick:()=>{if(!s)return;const heute=new Date();setze({moment_datum:s.set.moment_datum?'':heute.getFullYear()+'-'+String(heute.getMonth()+1).padStart(2,'0')+'-'+String(heute.getDate()).padStart(2,'0')})}},'Jeden Tag'),wann=h('div',{class:'leise'});
    [[tag,'moment_datum'],[um,'moment_zeit']].forEach(([e,f])=>{e.addEventListener('keydown',v=>v.stopPropagation());e.addEventListener('change',()=>{if(e.value)setze({[f]:e.value.slice(0,10)})})});
    const moment=h('div',{},h('div',{class:'drei'},h('label',{},h('span',{class:'leise'},'Datum'),tag),h('label',{},h('span',{class:'leise'},'Uhrzeit'),um),h('div',{},h('span',{class:'leise'},'Wiederholen'),taeglich)),zeile('Text ab diesem Zeitpunkt','moment_text'),wahl('Danach stehen lassen','moment_nachher',[[1,'1 Minute'],[3,'3 Minuten'],[5,'5 Minuten'],[10,'10 Minuten'],[15,'15 Minuten'],[30,'30 Minuten']]),h('div',{style:'height:.9rem'}),uhrtest,wann);
    teile.push(()=>{if(!s)return;const S=s.set,akt=this.shadowRoot.activeElement;moment.hidden=!S.mitternacht;if(akt!==tag)tag.value=S.moment_datum||'';if(akt!==um)um.value=S.moment_zeit;tag.disabled=!S.moment_datum;taeglich.setAttribute('aria-pressed',!S.moment_datum);
      const z=new Date((S.moment_datum||'2026-06-15')+'T'+S.moment_zeit),ab=new Date(z-S.mitternacht*6e4),vorbei=S.moment_datum&&Date.now()-z>S.moment_nachher*6e4;wann.className=vorbei?'rot':'leise';
      wann.textContent=vorbei?'Dieser Zeitpunkt ist schon vorbei.':'Erscheint '+(S.moment_datum?'am '+ab.toLocaleDateString('de-DE',{weekday:'long',day:'numeric',month:'long',year:'numeric'}):'jeden Tag')+' um '+ab.toLocaleTimeString('de-DE',{hour:'2-digit',minute:'2-digit'})+' Uhr und bleibt bis '+new Date(+z+S.moment_nachher*6e4).toLocaleTimeString('de-DE',{hour:'2-digit',minute:'2-digit'})+' Uhr.'});
    let uhr2,zog=0;lang.addEventListener('input',()=>{const v=+lang.value;zog=Date.now();if(s)s.set.schluss_dauer=v;sek.textContent='höchstens '+v+' Sekunden';clearTimeout(uhr2);uhr2=setTimeout(()=>frage({set:{schluss_dauer:v}}),250)});
    const mehr=h('div',{},h('div',{class:'neben'},zeile('Kleine Zeile','schluss_klein'),zeile('Schriftzug','schluss_gross')),h('div',{class:'zahl leise'},'Anzeigedauer',sek),lang),
      schluss=h('div',{},h('h2',{},'Schriftzug nach dem Songtext'),h('div',{class:'neben'},ein,h('button',{onclick:()=>frage({preview:true})},'Auf dem Fernseher testen')),mehr);
    teile.push(()=>{if(!s)return;ein.textContent=s.set.schluss?'Eingeschaltet':'Ausgeschaltet';ein.setAttribute('aria-pressed',!!s.set.schluss);mehr.hidden=!s.set.schluss;if(Date.now()-zog>1500){lang.value=s.set.schluss_dauer;sek.textContent='höchstens '+s.set.schluss_dauer+' Sekunden'}});
    const mal=()=>{teile.forEach(f=>f());if(!s)return;kopf.textContent=s.starting?'Startet, das kann bis zu einer Minute dauern …':s.online?'Läuft auf dem Fernseher':'Läuft gerade nicht';
      start.hidden=!s.control;start.disabled=s.starting;start.textContent=s.online?'Auf dem Fernseher beenden':s.starting?'Startet …':'Auf dem Fernseher starten';start.onclick=()=>{const w=!s.online;if(w)s.starting=true;mal();frage({run:w})};
      fehl.textContent=s.error||'';fehl.hidden=!s.error;weg.hidden=!s.paired;
      const c=s.waiting.join();if(neu.dataset.c!==c){neu.dataset.c=c;neu.replaceChildren(...s.waiting.map(x=>h('div',{class:'neu'},h('span',{},'Zeigt der Fernseher den Code ',h('b',{},x),'?'),h('button',{class:'stark',onclick:()=>frage({allow:x})},'Verbinden'))))}
      hand.replaceChildren(s.control?'Von Hand geht es auch: ':'Zum Starten vom iPad den Fernseher einmal in Home Assistant unter „Geräte & Dienste“ als „LG webOS TV“ einrichten. Von Hand geht es sofort: ','Im Browser des Fernsehers ',h('b',{},s.url.replace('http://','')),' öffnen.')};
    const frage=async n=>{try{s=await this.ruf({type:'leskalight/tv',...n})}catch(e){if(s){s.starting=false;s.error=e.message}else kopf.textContent=e.message}mal()};
    d.append(h('div',{class:'kopf'},h('div',{},h('b',{},'Fernseher'),kopf),h('button',{'aria-label':'Schließen',onclick:()=>d.close()},'Fertig')),start,fehl,neu,
      wahl('Anzeige','inhalt',[['auto','Automatisch'],['cover','Cover'],['karaoke','Karaoke'],['visual','Nur Visualisierung'],['uhr','Große Uhr']]),wahl('Kleine Uhr unten rechts','uhr',[[true,'An'],[false,'Aus']]),wahl('Riesige Uhr zum Countdown','mitternacht',[[0,'Aus'],[1,'1 Min. vorher'],[2,'2 Min. vorher'],[5,'5 Min. vorher'],[10,'10 Min. vorher']]),moment,
      wahl('Visualisierung','visual',[['wechsel','Im Wechsel'],['spektrum','Spektrum'],['wellen','Wellen'],['kreis','Kreis'],['nebel','Farbnebel'],['aus','Aus']]),regler,
      h('div',{class:'neben'},wahl('Bewegung','bewegung',[['ruhig','Ruhig'],['normal','Normal'],['wild','Wild']]),wahl('Karaoke-Schrift','schrift',[['klein','Klein'],['normal','Normal'],['gross','Groß']])),
      wahl('Farben','farben',[['lampen','Wie die Lampen'],['cover','Vom Cover'],['bunt','Bunt']]),schluss,hand,weg);
    d.addEventListener('close',()=>{offen=false;d.remove()});d.addEventListener('click',e=>{if(e.target===d)d.close()});this.shadowRoot.append(d);d.showModal();
    (async()=>{while(offen&&this.da){await frage({});await new Promise(r=>setTimeout(r,1500))}})()}
  baue(){
    this.beob=[];const S=()=>this.st,M=()=>this.mu;let vorRuhe=32;
    this.b=macheBuehne(this.shadowRoot);this.b.zeige(this.rig,this.st);
    const cue=h('b'),info=h('div',{class:'leise'}),puls=h('i',{id:'puls',hidden:true});
    this.schau(()=>{const s=S(),a=s.mode==='auto';cue.textContent=s.blackout?'Blackout':a?s.cue||'Show startet':s.mode==='manual'?'Handbetrieb':s.mode==='test'?'Testablauf':'Show ist aus';info.textContent=a?({silence:'Pause',...TEILE}[s.part]||'')+' · '+s.pal:''});
    const voll=h('button',{'aria-label':'Vollbild',onclick:()=>{const d=document,e=d.fullscreenElement||d.webkitFullscreenElement;e?(d.exitFullscreen||d.webkitExitFullscreen).call(d):(this.requestFullscreen||this.webkitRequestFullscreen).call(this)}},svg(ZEICHEN.voll));
    voll.hidden=!(this.requestFullscreen||this.webkitRequestFullscreen)||navigator.standalone||matchMedia('(display-mode:standalone)').matches;
    this.menue=h('button',{'aria-label':'Menü von Home Assistant',hidden:!this._hass,onclick:()=>this.dispatchEvent(new Event('hass-toggle-menu',{bubbles:true,composed:true}))},svg(ZEICHEN.menue));
    this.netz=h('div',{class:'fehler',role:'status'});
    // Musik
    const bild=h('img',{alt:'',onclick:()=>this.musikseite(true)}),titel=h('b'),wer=h('div',{class:'leise'}),kommt=h('div',{class:'leise'}),lauf=h('i'),ist=h('span',{class:'leise'}),soll=h('span',{class:'leise'}),spiel=h('button',{'aria-label':'Abspielen oder Pause',onclick:()=>this.spiele('play_pause')}),
      fade=h('button',{class:'wahl',onclick:()=>{const w=!M().crossfade;M().crossfade=w;this.frisch();this.spiele('crossfade',w)}},'Übergänge'),
      sing=h('button',{class:'wahl',onclick:()=>{this.singt=!this.singt;this.wurzel.classList.toggle('karaoke',this.singt);this.frisch()}},'Karaoke'),
      musik=[h('button',{'aria-label':'Voriger Titel',onclick:()=>this.spiele('previous')},svg(ZEICHEN.zurueck)),spiel,h('button',{'aria-label':'Nächster Titel',onclick:()=>this.spiele('next')},svg(ZEICHEN.vor)),fade,sing];
    let zeichen;this.schau(()=>{const m=M(),l=m&&m.state==='playing';titel.textContent=m&&m.title||'Keine Musik';wer.textContent=m?[m.artist,m.player].filter(Boolean).join(' · '):'Starte Musik in Music Assistant';kommt.textContent=m&&m.next?'Danach: '+m.next:'';
      const u=m&&m.image||'';if(bild.dataset.u!==u){bild.dataset.u=u;u?bild.src=u:bild.removeAttribute('src')}
      if(zeichen!==l){zeichen=l;spiel.replaceChildren(svg(l?ZEICHEN.pause:ZEICHEN.spiel))}
      const e=m&&m.elapsed!=null?m.elapsed+(l?(performance.now()-this.muUm)/1000:0):null,d=m&&m.duration;ist.textContent=zeit(e);soll.textContent=zeit(d);lauf.style.width=d&&e!=null?Math.min(100,e/d*100)+'%':0;
      musik.forEach(b=>b.disabled=!m);fade.hidden=!m||m.crossfade==null;sing.hidden=!m||!m.karaoke;sing.setAttribute('aria-pressed',this.singt);fade.setAttribute('aria-pressed',!!(m&&m.crossfade))});
    // Tasten
    const dunkel=h('button',{class:'dunkel',onclick:()=>{S().blackout=!S().blackout;this.sende({blackout:S().blackout});this.frisch()}},'Blackout',h('small',{},'alles dunkel'));this.schau(()=>dunkel.setAttribute('aria-pressed',S().blackout));
    const bpm=h('b'),tippe=h('button',{class:'tempo'},bpm,h('small',{},'im Takt tippen'));tippe.addEventListener('pointerdown',()=>this.sende({tap:true}));tippe.addEventListener('keydown',e=>{if(e.key==='Enter'&&!e.repeat)this.sende({tap:true})});this.schau(()=>{bpm.textContent=Math.round(S().bpm)});
    const ruhig=()=>S().cue==='Ruhe'&&S().set.change===0,ruhe=h('button',{class:'wahl',onclick:()=>{if(ruhig()){S().cue='';this.sende({set:{change:vorRuhe}});this.sende({next:true});S().set.change=vorRuhe}else{vorRuhe=S().set.change||32;S().cue='Ruhe';S().set.change=0;this.sende({cue:'Ruhe'});this.sende({set:{change:0}})}this.frisch()}},'Ruhe',h('small',{},'für Ansagen'));this.schau(()=>ruhe.setAttribute('aria-pressed',ruhig()));
    const steht=h('button',{class:'wahl',onclick:()=>this.setze({change:S().set.change?0:32})},'Halten',h('small',{},'Look bleibt'));this.schau(()=>steht.setAttribute('aria-pressed',S().set.change===0&&!ruhig()));
    const weiter=h('button',{onclick:()=>this.sende({next:true})},'Nächster Look',h('small',{},'auf dem Schlag'));this.schau(()=>weiter.disabled=S().mode!=='auto');
    const laeuft=()=>S().mode==='auto',lauft=h('small'),show=h('button',{class:'show',onclick:()=>{const m=laeuft()?'off':'auto';S().mode=m;this.sende({mode:m});this.frisch()}},h('span'),lauft);this.schau(()=>{show.firstChild.textContent=laeuft()?'Show stoppen':'Show starten';lauft.textContent=laeuft()?'Musik läuft weiter':'Automatik an';show.classList.toggle('start',!laeuft())});
    const nebel=this.rig.types.some(t=>t.role==='fog'&&this.rig.fixtures.some(f=>f.type===t.id))&&h('button',{onclick:()=>this.sende({smoke:3})},'Nebel',h('small',{},'3 Sekunden'));
    // Spontan auf den Fernseher, nur sichtbar, wenn er laeuft. Noch ein Tipp blendet wieder aus
    const fern=h('div',{class:'seg fern',role:'group','aria-label':'Kurz auf den Fernseher'},[['text','Schriftzug zeigen'],['uhr','Uhr zeigen']].map(([w,t])=>{const b=h('button',{class:'wahl',onclick:async()=>{this.tv.zeig=this.tv.zeig===w?'':w;this.frisch();try{await this.ruf({type:'leskalight/tv',show:w})}catch(e){this.netz.textContent=e.message;setTimeout(()=>this.netz.textContent='',4000)}}},svg(ZEICHEN.tv),t);this.schau(()=>b.setAttribute('aria-pressed',this.tv.zeig===w));return b}));
    this.schau(()=>fern.hidden=!this.tv.online);
    const energie=this.energie(S);
    const look=c=>{const b=h('button',{class:'wahl',onclick:()=>{S().cue=c;S().mode='auto';this.sende({cue:c});this.frisch()}},c);this.schau(()=>b.setAttribute('aria-pressed',S().mode==='auto'&&S().cue===c));return b};
    const drin=new Set(Object.values(this.show.sections).flat()),extra=this.show.cues.filter((c,i)=>!drin.has(i));
    const farben=[['','Automatisch',null],...this.show.palettes.map(p=>[p.name,p.name,p.colors])].map(([w,t,f])=>{const m=h('span',{},(f||['#444','#666','#888']).map(x=>h('i',{style:'background:'+x}))),n=h('div',{},t),b=h('button',{class:'wahl farbe',onclick:()=>this.setze({palette:w})},m,n);this.schau(()=>{b.setAttribute('aria-pressed',S().set.palette===w);if(!w){(S().cover||[]).forEach((x,i)=>{if(m.children[i])m.children[i].style.background=S().album?x:['#444','#666','#888'][i]});n.textContent=S().album?'Album-Cover':'Automatisch'}});return b});
    const looks=h('div',{class:'looks'},extra.length>0&&[h('h2',{},'Momente'),h('div',{class:'gitter'},extra.map(c=>h('button',{onclick:()=>this.sende({scene:c,beats:((this.show.words||[]).find(w=>w[1]===c)||[])[2]||8})},c)))],
      Object.entries(TEILE).map(([k,t])=>[h('h2',{},t),h('div',{class:'gitter'},(this.show.sections[k]||[]).map(i=>look(this.show.cues[i])))]),h('h2',{},'Farben'),h('div',{class:'gitter'},farben));
    const alt=this.wurzel.querySelector('.looks'),rollen=alt?alt.scrollTop:0;
    this.wurzel.replaceChildren(
      h('div',{class:'buehne'},this.b.element,this.text=h('div',{class:'text',hidden:true}),h('div',{class:'oben'},h('div',{},cue,info),h('button',{'aria-label':'Musik wünschen',onclick:()=>this.musikseite(true)},svg(ZEICHEN.note)),h('button',{'aria-label':'Raumlicht',onclick:()=>this.raumlicht()},svg(ZEICHEN.lampe)),h('button',{'aria-label':'Fernseher',onclick:()=>this.fernseher()},svg(ZEICHEN.tv)),voll,this.menue),this.netz,puls),
      h('div',{class:'lied'},bild,h('div',{},titel,wer,kommt,h('div',{class:'lauf'},ist,h('div',{},lauf),soll)),h('div',{class:'knoepfe'},musik)),
      h('div',{class:'tasten'},h('div',{class:'pads'+(nebel?' mitnebel':'')},dunkel,this.halte('Blitz','halten','flash'),this.halte('Strobe','halten','strobe'),weiter,steht,ruhe,tippe,nebel,show),fern,energie,looks),
      this.fader('licht','Licht',()=>Math.round(S().set.master*100),v=>{S().set.master=v/100;this.sende({set:{master:v/100}})}),
      this.fader('musik','Musik',()=>M()&&M().volume,(()=>{let uhr,z=0;return v=>{if(M())M().volume=v;clearTimeout(uhr);const los=()=>{z=Date.now();this.spiele('volume',v)};Date.now()-z>250?los():uhr=setTimeout(los,250)}})()));
    looks.scrollTop=rollen;this.b.starte();this.textKey=this.textStand=null;this.schau(()=>this.singe());
    const takt=()=>{if(!this.da||this.tippe!==tippe)return;const s=S(),p=s.beat+(performance.now()-s.um)/60000*s.bpm;tippe.classList.toggle('schlag',p-Math.floor(p)<.25);requestAnimationFrame(takt)};this.tippe=tippe;takt()}
}
if(!customElements.get('leskalight-pult'))customElements.define('leskalight-pult',Lichtpult);
