// Erzeugt von tools/buehne.py aus leskalight/seite.h. Nicht von Hand aendern.
export function macheBuehne(wurzel){
let rig=null,st=null,seite='show',wahl=new Set();const $=q=>wurzel.querySelector(q);
function h(tag,a,...kinder){const e=document.createElement(tag);for(const k in a||{}){const v=a[k];if(k.startsWith('on'))e.addEventListener(k.slice(2),v);else if(k==='value'||k==='checked'||k==='disabled'||k==='selected')e[k]=v;else if(v!=null&&v!==false)e.setAttribute(k,v===true?'':v)}e.append(...kinder.flat(9).filter(x=>x!=null&&x!==false));return e}
const LEER={fx:'none',fxSec:2,sparkle:0,dim:0,r:0,g:0,b:0,uv:0,strobe:0,rot:0,pan:0,tilt:0};
const typ=f=>rig.types.find(t=>t.id===f.type);
const wled=f=>!!typ(f).wled;
const kanaele=f=>wled(f)?[]:typ(f).modes[f.mode||0].channels;
const kann=(f,fkt)=>wled(f)?['red','green','blue'].includes(fkt):kanaele(f).some(c=>c.f===fkt);
const lage=id=>st&&st.out.find(x=>x.id===id)||{id,...LEER};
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
return{element:buehne(),starte:()=>requestAnimationFrame(male),zeige:(r,s)=>{rig=r;st=s}}}
