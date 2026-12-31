// Musikseite fuer das Tablet: suchen, mit einem Tipp wuenschen, Warteschlange umsortieren. Fuer Gaeste gedacht, die sie noch nie gesehen haben.
export const STIL=`
.wunschseite{position:absolute;inset:0;display:grid;gap:.8rem;padding:calc(.8rem + env(safe-area-inset-top)) calc(.8rem + env(safe-area-inset-right)) calc(.8rem + env(safe-area-inset-bottom)) calc(.8rem + env(safe-area-inset-left));background:var(--bg);
 grid-template-columns:minmax(0,1.25fr) minmax(0,1fr);grid-template-rows:auto minmax(0,1fr);grid-template-areas:"kopf kopf" "finde reihe"}
.mkopf{grid-area:kopf;display:flex;gap:.7rem;align-items:center}.mkopf button{min-height:3.4rem;white-space:nowrap}.mkopf .rund{width:3.4rem;padding:.4rem}
.suche{flex:1;position:relative}.suche svg{position:absolute;left:1rem;top:50%;transform:translateY(-50%);width:1.5rem;color:var(--leise);pointer-events:none}
.suche input{width:100%;font:inherit;font-size:1.25rem;color:var(--text);background:var(--karte);border:2px solid var(--rand);border-radius:1rem;min-height:3.4rem;padding:.4rem 3.4rem .4rem 3.2rem;-webkit-user-select:text;user-select:text;-webkit-appearance:none;appearance:none}
.suche input::placeholder{color:var(--leise);opacity:1}.suche input:focus{border-color:var(--akz);outline:0}.suche input::-webkit-search-cancel-button{display:none}.suche button{position:absolute;right:.3rem;top:.3rem;min-height:2.8rem;width:2.8rem;padding:0;background:none}.suche button svg{position:static;transform:none;margin:auto}
.suche.sucht>svg{color:var(--akz);animation:sucht 1s infinite alternate}@keyframes sucht{to{opacity:.35}}
.finde,.reihe{min-height:0;background:var(--karte);border-radius:1rem;overflow:hidden;display:flex;flex-direction:column}.finde{grid-area:finde}.reihe{grid-area:reihe}
.rolle{flex:1;min-height:0;overflow-y:auto;-webkit-overflow-scrolling:touch;overscroll-behavior:contain;padding:.7rem}
.wunschseite h2{font-size:1rem;margin:1rem .3rem .5rem;color:var(--leise)}.wunschseite h2:first-child{margin-top:.2rem}
.ti{display:flex;align-items:center;gap:.8rem;width:100%;text-align:left;background:none;padding:.4rem .5rem;border-radius:.8rem;min-height:4rem}.ti>button{flex:none}
.ti .wahlb{flex:1;min-width:0;display:flex;align-items:center;gap:.8rem;background:none;padding:0;text-align:left;min-height:3.4rem;border-radius:.6rem}
.ti img,.ti .leer{width:3.4rem;height:3.4rem;border-radius:.5rem;object-fit:cover;background:var(--el);flex:none}.ti .wer{flex:1;min-width:0}.ti b,.ti .kl{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.ti b{font-size:1.08rem;font-weight:600}.ti b i{font-style:normal;font-weight:400;color:var(--leise)}.ti .kl{font-size:.92rem;color:var(--leise)}
.plus{display:grid;place-items:center;flex:none;width:3.2rem;height:3.2rem;min-height:0;padding:0;border-radius:50%;background:var(--akz);color:#1d1400}.plus svg{width:1.7rem;margin:0}.plus.da{background:#2c5a3a;color:#d9ffe4}.mehr{width:2.8rem;min-height:3.2rem;padding:0;background:none;color:var(--leise)}
.marke{flex:none;font-size:.85rem;color:#a8e6bb;white-space:nowrap}.marke.alt{color:var(--leise)}
.filter{display:flex;gap:.4rem;overflow-x:auto;margin-bottom:.6rem}.filter button{flex:none;min-height:2.7rem;border-radius:2rem;padding:.2rem 1.1rem}
.alle{display:flex;align-items:center;justify-content:center;gap:.6rem;width:calc(100% - .6rem);margin:.6rem .3rem .3rem;background:var(--akz);color:#1d1400;font-weight:600;min-height:3.6rem}.alle svg{margin:0}
.mehrl{display:block;margin:.6rem auto;padding:.4rem 1.6rem}
.kacheln{display:grid;grid-template-columns:repeat(auto-fill,minmax(8.4rem,1fr));gap:.7rem}.kachel{background:var(--el);border-radius:.9rem;padding:.6rem;text-align:left;min-height:0;min-width:0}.kachel img,.kachel .leer{width:100%;aspect-ratio:1;border-radius:.6rem;object-fit:cover;background:var(--rand);display:block;margin-bottom:.45rem}.kachel.person img,.kachel.person .leer{border-radius:50%}.kachel b{display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden;font-size:.95rem;line-height:1.25;font-weight:600}
.reihe .kacheln.quer,.finde .quer{display:flex;overflow-x:auto;gap:.7rem;padding-bottom:.3rem}.quer .kachel{flex:0 0 8.4rem}
.mitknopf{display:flex;align-items:center;justify-content:space-between;gap:.8rem;margin:.8rem 0 .5rem}.mitknopf h2,.mitknopf h2:first-child{margin:0 .3rem}.abgleich{border-radius:2rem;padding:.2rem 1.1rem;min-height:2.8rem;font-variant-numeric:tabular-nums}.abgleich:disabled{opacity:.7}.abgleich[hidden]{display:none}
.ideen{display:flex;flex-wrap:wrap;gap:.5rem}.ideen button{border-radius:2rem;padding:.4rem 1.1rem}
.rkopf{padding:.8rem .8rem .2rem}.rkopf .seg{display:grid;grid-template-columns:1fr 1fr;gap:.4rem}.rkopf .frage{font-size:.95rem;color:var(--leise);margin:0 .2rem .4rem}
.jetzt{display:flex;gap:.8rem;align-items:center;margin:.8rem .8rem 0;padding:.6rem;border-radius:.9rem;background:var(--el)}.jetzt img{width:3.6rem;height:3.6rem;border-radius:.5rem;object-fit:cover}.jetzt .wer{flex:1;min-width:0}.jetzt b,.jetzt .kl{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.jetzt .kl{font-size:.9rem;color:var(--leise)}.jetzt .st{height:.25rem;border-radius:1rem;background:var(--rand);margin-top:.4rem;overflow:hidden}.jetzt .st i{display:block;height:100%;background:var(--akz)}.jetzt button{width:3.2rem;padding:0;background:var(--karte)}
.laut{display:flex;align-items:center;gap:.8rem;margin:.5rem .8rem 0;padding:0 .8rem;border-radius:.9rem;background:var(--el);min-height:3.2rem}.laut[hidden]{display:none}.laut svg{width:1.5rem;flex:none;margin:0;color:var(--leise)}.laut input{flex:1;min-width:0;height:3rem;margin:0;accent-color:#54c7ec}.laut span{width:3.4rem;text-align:right;font-variant-numeric:tabular-nums}
.q{position:relative;height:3.9rem;display:flex;align-items:center;gap:.7rem;padding:0 .2rem 0 .4rem;border-radius:.7rem}.q img,.q .leer{width:2.9rem;height:2.9rem;border-radius:.4rem;object-fit:cover;background:var(--el);flex:none}.q .wer{flex:1;min-width:0}.q b,.q .kl{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.q b{font-weight:600}.q .kl{font-size:.88rem;color:var(--leise)}.q .wann{flex:none;font-size:.88rem;color:var(--leise);font-variant-numeric:tabular-nums}
.q.wunsch{box-shadow:inset .25rem 0 0 var(--akz)}.q.neu{animation:neu 2.2s ease-out}@keyframes neu{0%,40%{background:#4a3a14}100%{background:transparent}}
.q .weg{width:2.7rem;min-height:3rem;padding:0;background:none;color:var(--leise)}.q .griff{width:3rem;height:3.6rem;min-height:0;padding:0;background:none;color:var(--leise);touch-action:none;cursor:grab}.q .griff svg,.q .weg svg{width:1.5rem}
.q.bewegt{transition:transform .16s}.q.zieht{z-index:5;background:var(--el);box-shadow:0 .6rem 1.6rem #000a;transition:none}
.hinweis{padding:2rem 1rem;text-align:center;color:var(--leise)}
.toast{position:absolute;left:50%;bottom:calc(1.4rem + env(safe-area-inset-bottom));transform:translate(-50%,1rem);display:flex;align-items:center;gap:1rem;max-width:min(40rem,92%);background:#f0f1f7;color:#12131a;border-radius:1rem;padding:.8rem 1rem .8rem 1.3rem;font-size:1.05rem;box-shadow:0 .8rem 2.4rem #000c;opacity:0;pointer-events:none;transition:opacity .2s,transform .2s;z-index:20}.toast.an{opacity:1;transform:translate(-50%,0);pointer-events:auto}.toast button{background:#d9dcea;color:#12131a;font-weight:600;white-space:nowrap;min-height:2.7rem}.toast.schlecht{background:#ffd9d5}
.blatt button{width:100%;text-align:left;min-height:3.6rem;margin-top:.5rem;padding:.4rem 1.1rem}.blatt button small{display:block;color:var(--leise)}.blatt .heikel{color:#ffb0a8}.blatt .kopfz{display:flex;gap:.9rem;align-items:center;margin-bottom:.6rem}.blatt .kopfz img{width:4rem;height:4rem;border-radius:.6rem;object-fit:cover}.blatt .kopfz b{font-size:1.25rem;display:block}
.schloss{position:relative;overflow:hidden}.schloss i{position:absolute;left:0;bottom:0;height:.3rem;width:0;background:var(--akz)}.schloss.haelt i{width:100%;transition:width 1.8s linear}
.reiter{display:none}
@media(max-width:62rem),(orientation:portrait){.wunschseite{grid-template-columns:minmax(0,1fr);grid-template-rows:auto minmax(0,1.15fr) minmax(0,1fr);grid-template-areas:"kopf" "finde" "reihe"}}
@media(max-width:40rem){.wunschseite{gap:.5rem;grid-template-rows:auto auto minmax(0,1fr);grid-template-areas:"kopf" "reiter" "finde"}.reihe{grid-area:finde}.reiter{grid-area:reiter;display:grid;grid-template-columns:1fr 1fr;gap:.4rem}.wunschseite:not(.zeigt) .reihe,.wunschseite.zeigt .finde{display:none}.mkopf .lang{display:none}.suche input{font-size:1.05rem}}
`;
const Z={laut:'M4 9v6h4l5 5V4L8 9zM16 7.500v2.200a3 3 0 0 1 0 4.600v2.200a5 5 0 0 0 0-9z',suche:'M10.500 3a7.500 7.500 0 1 0 4.600 13.400l4.800 4.800 1.400-1.400-4.800-4.800A7.500 7.500 0 0 0 10.500 3zm0 2a5.500 5.500 0 1 1 0 11 5.500 5.500 0 0 1 0-11z',x:'M6.400 5 5 6.400 10.600 12 5 17.600 6.400 19 12 13.400 17.600 19 19 17.600 13.400 12 19 6.400 17.600 5 12 10.600z',plus:'M11 4h2v7h7v2h-7v7h-2v-7H4v-2h7z',haken:'M9.500 16.200 5.300 12l-1.400 1.400 5.600 5.600 11-11-1.400-1.400z',mehr:'M12 4a2 2 0 1 1 0 4 2 2 0 0 1 0-4zm0 6a2 2 0 1 1 0 4 2 2 0 0 1 0-4zm0 6a2 2 0 1 1 0 4 2 2 0 0 1 0-4z',griff:'M4 7h16v2H4zM4 11h16v2H4zM4 15h16v2H4z',zu:'M12 2a5 5 0 0 0-5 5v3H5v12h14V10h-2V7a5 5 0 0 0-5-5zm-3 8V7a3 3 0 0 1 6 0v3zm-2 2h10v8H7z',offen:'M12 2a5 5 0 0 0-5 5h2a3 3 0 0 1 6 0v3H5v12h14V10h-2V7a5 5 0 0 0-5-5zM7 12h10v8H7z',zurueck:'M15.400 5 8.400 12l7 7 1.400-1.400L11.200 12l5.600-5.600z'};
const IDEEN=['Party-Hits','80er','90er','2000er','Schlager','Deutschrap','Rock Klassiker','Neue Deutsche Welle','Latin','Disco','Apres Ski','Charts'];
const kern=s=>(s||'').toLowerCase().replace(/\(.*?\)|\[.*?\]| - .*$/g,'').replace(/[^\p{L}\p{N}]+/gu,'');

export function macheMusik({h,svg,zeit,ruf,zurueck,spiele,ZEICHEN}){
  let q=null,qUm=0,wo='wishes',gast=false,uhr,frageNr=0,verlauf=[],zieht=null,sichtbar=false,ruhe=0,laeuftGerade=new Set();
  try{gast=localStorage.getItem('leskalight_gast')==='1'}catch(e){}
  const bild=(u,k)=>u?h('img',{src:u,alt:'',loading:'lazy',...(k?{class:k}:{}),onerror:e=>e.target.replaceWith(h('span',{class:'leer'}))}):h('span',{class:'leer'});
  // ---------- Meldung unten ----------
  const toast=h('div',{class:'toast',role:'status'});let toastUhr;
  const melde=(t,knopf,tu,schlecht)=>{clearTimeout(toastUhr);toast.classList.toggle('schlecht',!!schlecht);toast.replaceChildren(h('span',{},t),knopf?h('button',{onclick:()=>{toast.classList.remove('an');tu()}},knopf):'');toast.classList.add('an');toastUhr=setTimeout(()=>toast.classList.remove('an'),knopf?7000:3500)};
  const pech=e=>melde(e.message||'Das hat nicht geklappt',null,null,true);
  // ---------- Warteschlange ----------
  const liste=h('div',{class:'rolle'}),jetzt=h('div',{class:'jetzt',hidden:true}),balken=h('i');
  const nimm=n=>{q=n;qUm=Date.now();lerne(n.next);lerne(n.played);malLaut();malReihe();malMarken()};
  // Lautstaerke: beim Ziehen hoechstens viermal je Sekunde senden, der letzte Wert kommt immer an
  const lautZahl=h('span'),lautRegler=h('input',{type:'range',min:0,max:100,step:1,'aria-label':'Lautstärke'}),laut=h('div',{class:'laut',hidden:true},svg(Z.laut),lautRegler,lautZahl);let gezogen=0,gesendet=0,lautUhr;
  const malLaut=()=>{laut.hidden=gast||!q||q.volume==null;if(!laut.hidden&&Date.now()-gezogen>2000){lautRegler.value=q.volume;lautZahl.textContent=q.volume+' %'}};
  lautRegler.addEventListener('input',()=>{const v=+lautRegler.value;gezogen=Date.now();lautZahl.textContent=v+' %';clearTimeout(lautUhr);const los=()=>{gesendet=gezogen=Date.now();spiele('volume',v).catch(pech)};Date.now()-gesendet>250?los():lautUhr=setTimeout(los,250)});
  async function holeReihe(){try{const n=await ruf({type:'leskalight/queue'});if(!zieht)nimm(n)}catch(e){if(!q){liste.replaceChildren(h('div',{class:'hinweis'},e.message));jetzt.hidden=true}}}
  const mach=async b=>{const r=await ruf({type:'leskalight/queue_do',...b});nimm(r.queue);return r};
  const vergangen=()=>q.elapsed+(q.playing?(Date.now()-qUm)/1000:0);
  const wann=i=>{let s=q.current&&q.current.duration?Math.max(0,q.current.duration-vergangen()):0;for(let k=0;k<i;k++)s+=q.next[k].duration||210;return s};
  const alsZeit=s=>s<45?'gleich':s<3570?'in '+Math.max(1,Math.round(s/60))+' Min.':new Date(Date.now()+s*1000).toLocaleTimeString('de-DE',{hour:'2-digit',minute:'2-digit'});
  let stand='',neueIds=new Set();
  function malReihe(){
    if(zieht)return;const c=q.current;jetzt.hidden=!c;
    if(c){if(jetzt.dataset.id!==c.id+q.playing+gast){jetzt.dataset.id=c.id+q.playing+gast;jetzt.replaceChildren(bild(c.image),h('div',{class:'wer'},h('b',{},c.title),h('span',{class:'kl'},(q.playing?'Läuft gerade · ':'Pause · ')+c.artist),h('div',{class:'st'},balken)),...(gast?[]:[h('button',{'aria-label':q.playing?'Pause':'Abspielen',onclick:()=>spiele('play_pause').then(holeReihe,pech)},svg(q.playing?ZEICHEN.pause:ZEICHEN.spiel)),h('button',{'aria-label':'Nächstes Lied',onclick:()=>spiele('next').then(holeReihe,pech)},svg(ZEICHEN.vor))]))}
      balken.style.width=c.duration?Math.min(100,vergangen()/c.duration*100)+'%':0}
    const neu=q.next.map(t=>t.id+t.wish+t.locked).join()+gast+q.more;
    if(neu!==stand){stand=neu;const oben=liste.scrollTop;
      liste.replaceChildren(...q.next.map((t,i)=>h('div',{class:'q'+(t.wish?' wunsch':'')+(neueIds.has(t.id)?' neu':''),'data-id':t.id},bild(t.image),h('div',{class:'wer'},h('b',{},t.title),h('span',{class:'kl'},(t.wish?'Wunsch · ':'')+t.artist)),h('span',{class:'wann'}),
        ...(t.locked?[]:[...(gast&&!t.wish?[]:[h('button',{class:'weg','aria-label':t.title+' entfernen',onclick:()=>entferne(t)},svg(Z.x))]),h('button',{class:'griff','aria-label':t.title+' verschieben, mit Pfeiltasten hoch und runter',onpointerdown:e=>fasse(e,i),onkeydown:e=>{const d={ArrowUp:-1,ArrowDown:1}[e.key];if(d){e.preventDefault();setzeUm(i,i+d)}}},svg(Z.griff))]))),
        q.next.length?h('div',{class:'hinweis'},q.more?'und '+q.more+' weitere aus der Playlist':'Danach ist Schluss. Wünsch dir noch etwas!'):h('div',{class:'hinweis'},'Die Warteschlange ist leer. Such links ein Lied aus.'));
      liste.scrollTop=oben;for(const id of neueIds){const e=liste.querySelector(`[data-id="${CSS.escape(id)}"]`);if(e){const r=e.getBoundingClientRect(),l=liste.getBoundingClientRect();if(r.bottom>l.bottom||r.top<l.top)liste.scrollTo({top:e.offsetTop-liste.offsetTop-liste.clientHeight/2,behavior:'smooth'});break}}neueIds=new Set()}
    liste.querySelectorAll('.q .wann').forEach((e,i)=>{const t=alsZeit(wann(i));if(e.textContent!==t)e.textContent=t})}
  async function entferne(t){const i=q.next.findIndex(x=>x.id===t.id),vor=i>0?q.next[i-1].id:null;
    try{await mach({action:'remove',item:t.id});melde('„'+t.title+'“ ist raus','Rückgängig',async()=>{if(!t.uri)return;try{const r=await mach({action:'add',uri:t.uri,where:'next'});if(r.ids[0])await mach({action:'move',item:r.ids[0],after:vor})}catch(e){pech(e)}})}catch(e){pech(e);holeReihe()}}
  async function setzeUm(von,nach){const n=q.next;nach=Math.max(n.findIndex(t=>!t.locked),Math.min(n.length-1,nach));if(von===nach||nach<0)return;const t=n[von],rest=n.filter((_,k)=>k!==von),after=nach?rest[nach-1].id:null;
    q={...q,next:[...rest.slice(0,nach),t,...rest.slice(nach)]};malReihe();try{await mach({action:'move',item:t.id,after})}catch(e){pech(e);stand='';holeReihe()}}
  // Ziehen am Griff: Die anderen Zeilen machen Platz, am Rand rollt die Liste mit
  function fasse(e,i){
    if(e.button)return;e.preventDefault();const zeilen=[...liste.querySelectorAll('.q')],el=zeilen[i],hoehe=el.offsetHeight,fest=q.next.filter(t=>t.locked).length,y0=e.clientY,s0=liste.scrollTop;let y=y0,ziel=i,laeuft=true;zieht=el;el.classList.add('zieht');zeilen.forEach(z=>z!==el&&z.classList.add('bewegt'));
    const zeige=()=>{const d=y-y0+liste.scrollTop-s0;ziel=Math.max(fest,Math.min(zeilen.length-1,i+Math.round(d/hoehe)));el.style.transform=`translateY(${Math.max((fest-i)*hoehe,d)}px)`;zeilen.forEach((z,k)=>{if(z!==el)z.style.transform=k>i&&k<=ziel?`translateY(${-hoehe}px)`:k<i&&k>=ziel?`translateY(${hoehe}px)`:''})};
    const rolle=()=>{if(!laeuft)return;const r=liste.getBoundingClientRect(),o=y-r.top,u=r.bottom-y;if(o<60)liste.scrollTop-=(60-o)/5;else if(u<60)liste.scrollTop+=(60-u)/5;if(o<60||u<60)zeige();requestAnimationFrame(rolle)};
    const zieh=v=>{if(v.pointerId===e.pointerId){y=v.clientY;zeige()}},los=v=>{if(v.pointerId!==e.pointerId)return;laeuft=false;removeEventListener('pointermove',zieh);removeEventListener('pointerup',los);removeEventListener('pointercancel',los);
      zeilen.forEach(z=>{z.classList.remove('zieht','bewegt');z.style.transform=''});zieht=null;if(v.type==='pointerup'&&ziel!==i)setzeUm(i,ziel);else holeReihe()};
    addEventListener('pointermove',zieh);addEventListener('pointerup',los);addEventListener('pointercancel',los);rolle()}
  // ---------- Wuenschen ----------
  const platz=t=>{if(!q)return null;const k=kern(t.title)+'|'+kern((t.artist||'').split(',')[0]),gleich=x=>x.uri===t.uri||kern(x.title)+'|'+kern((x.artist||'').split(',')[0])===k;
    if(q.current&&gleich(q.current))return{art:'jetzt',text:'läuft gerade'};const i=q.next.findIndex(gleich);if(i>=0&&(q.next[i].wish||i<15))return{art:'da',i,text:'Platz '+(i+1)};if(q.played.some(gleich))return{art:'alt',text:'lief gerade erst'};return null};
  async function wuensche(t,ziel=wo,trotzdem){
    if(laeuftGerade.has(t.uri))return;const p=platz(t);
    if(p&&!trotzdem){melde(p.art==='da'?`„${t.title}“ steht schon auf Platz ${p.i+1}, ${alsZeit(wann(p.i))}`:p.art==='jetzt'?`„${t.title}“ läuft gerade`:`„${t.title}“ lief gerade erst`,'Trotzdem',()=>wuensche(t,ziel,true));return}
    laeuftGerade.add(t.uri);malMarken();
    try{const r=await ruf({type:'leskalight/queue_do',action:'add',uri:t.uri,where:ziel});neueIds=new Set(r.ids);laeuftGerade.delete(t.uri);nimm(r.queue);const i=q.next.findIndex(x=>x.id===r.ids[0]);
      melde(i<0?`„${t.title}“ ist dabei`:`„${t.title}“ kommt auf Platz ${i+1}, ${alsZeit(wann(i))}`,r.ids.length?'Rückgängig':null,async()=>{try{for(const id of r.ids)await mach({action:'remove',item:id})}catch(e){pech(e)}})}
    catch(e){laeuftGerade.delete(t.uri);malMarken();pech(e)}}
  async function alle(x,n,ziel=wo){
    try{const r=await ruf({type:'leskalight/queue_do',action:'add',uri:x.uri,where:ziel});neueIds=new Set(r.ids);nimm(r.queue);
      melde(ziel==='next'?`„${x.title}“ kommt als Nächstes`:`„${x.title}“ kommt nach den Wünschen. Einzelne Wünsche gehen weiter vor.`,r.ids.length?'Rückgängig':null,()=>mach({action:'remove',items:r.ids}).catch(pech))}catch(e){pech(e)}}
  // ---------- Suche ----------
  const treffer=h('div',{class:'rolle'}),feld=h('input',{type:'search',placeholder:'Lied oder Interpret suchen','aria-label':'Lied oder Interpret suchen',autocomplete:'off',autocorrect:'off',autocapitalize:'off',spellcheck:'false',enterkeyhint:'search'}),leeren=h('button',{'aria-label':'Suche leeren',hidden:true,onclick:()=>{feld.value='';start();feld.focus()}},svg(Z.x));
  const lied=t=>{const marke=h('span',{class:'marke'}),plus=h('span',{class:'plus','aria-hidden':'true'}),z=h('div',{class:'ti'},h('button',{class:'wahlb','aria-label':t.title+' von '+t.artist+' wünschen',onclick:()=>{feld.blur();wuensche(t)}},bild(t.image),h('span',{class:'wer'},h('b',{},t.title,t.version?h('i',{},' '+t.version):''),h('span',{class:'kl'},[t.artist,t.album,zeit(t.duration)].filter(Boolean).join(' · '))),marke,plus),h('button',{class:'mehr','aria-label':'Mehr zu '+t.title,onclick:()=>menue(t)},svg(Z.mehr)));
    z.male=()=>{const p=platz(t),w=laeuftGerade.has(t.uri);marke.textContent=w?'…':p?p.text:'';marke.classList.toggle('alt',!!p&&p.art==='alt');const da=p&&p.art!=='alt';if(plus.dataset.da!==String(!!da)){plus.dataset.da=!!da;plus.classList.toggle('da',!!da);plus.replaceChildren(svg(da?Z.haken:Z.plus))}};z.male();return z};
  const malMarken=()=>treffer.querySelectorAll('.ti').forEach(z=>z.male&&z.male());
  const kachel=(x,person)=>h('button',{class:'kachel'+(person?' person':''),onclick:()=>oeffne(x)},bild(x.image),h('b',{},x.title));
  const zeigeTreffer=(...k)=>{treffer.replaceChildren(...k.flat(4).filter(Boolean));treffer.scrollTop=0};
  const warte=()=>zeigeTreffer(h('div',{class:'hinweis'},'Einen Moment …'));
  // ---------- Playlists von Spotify holen ----------
  // Music Assistant gleicht nur einmal am Tag ab und laesst das von Hand nur Verwalter starten. Deshalb laeuft der Aufruf
  // ueber die Music-Assistant-Seite von Home Assistant, mit dem Konto, das hier angemeldet ist.
  let startNr=0;const abgleich=h('button',{class:'abgleich',onclick:()=>gleicheAb()},'Neue Playlists holen');
  async function gleicheAb(){
    const sup=(endpoint,method)=>ruf({type:'supervisor/api',endpoint,method}),namen=async()=>(await ruf({type:'leskalight/browse'})).playlists,AN='Neue Playlists holen';
    abgleich.disabled=true;abgleich.textContent='Starte …';
    try{
      const vor=new Set((await namen()).map(p=>p.uri)),app=Object.keys(await ruf({type:'get_panels'})).find(p=>/_music_assistant/.test(p));
      if(!app)throw new Error('Dafür muss Music Assistant in der Seitenleiste von Home Assistant stehen');
      const pfad=(await sup('/addons/'+app+'/info','get')).ingress_entry.replace(/\/$/,'')+'/api',s=(await sup('/ingress/session','post')).session;
      document.cookie='ingress_session='+s+';path=/api/hassio_ingress/;SameSite=Strict'+(location.protocol==='https:'?';Secure':'');
      const ma=async(command,args)=>{const r=await fetch(pfad,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({message_id:'1',command,args})});if(!r.ok)throw new Error(r.status===401||r.status===403?'Neue Playlists kann nur ein Administrator von Music Assistant holen':'Music Assistant hat nicht geantwortet ('+r.status+')');return r.json()};
      const ids=(await ma('music/sync',{media_types:['playlist']})).map(t=>t.id);let fehler=false;
      for(let n=0;ids.length&&n<150;n++){await new Promise(r=>setTimeout(r,2000));let noch=false;fehler=false;
        for(const t of (await ma('tasks/list',{})).filter(t=>ids.includes(t.id))){if(t.status==='running'||t.status==='pending')noch=true;if(t.status==='failed')fehler=true}
        if(!noch)break;abgleich.textContent='Suche neue Playlists … '+(n+1)*2+' s';if(n===149)throw new Error('Der Abgleich läuft noch, schau in ein paar Minuten wieder')}
      const neu=(await namen()).filter(p=>!vor.has(p.uri));
      if(fehler)throw new Error('Spotify hat den Abgleich abgebrochen, versuch es in ein paar Minuten noch einmal');
      melde(neu.length?(neu.length===1?'Neu: '+neu[0].title.slice(0,40):neu.length+' neue Playlists sind da'):'Keine neuen Playlists gefunden');
      if(startNr===frageNr&&!feld.value)start()
    }catch(e){pech(e)}finally{abgleich.disabled=false;abgleich.textContent=AN}}
  async function start(){const nr=startNr=++frageNr;verlauf=[];leeren.hidden=true;
    const ideen=()=>[h('h2',{},'Worauf hast du Lust?'),h('div',{class:'ideen'},IDEEN.map(t=>h('button',{onclick:()=>sucheListen(t)},t)))];zeigeTreffer(ideen());
    try{const d=await ruf({type:'leskalight/browse'});if(nr===frageNr)zeigeTreffer(ideen(),h('div',{class:'mitknopf'},h('h2',{},'Unsere Playlists'),abgleich),h('div',{class:'kacheln'},d.playlists.map(p=>kachel(p))))}catch(e){}}
  const oben=(t,x)=>h('div',{class:'ti'},h('button',{class:'mehr','aria-label':'Zurück',onclick:()=>{const v=verlauf.pop();v?v():start()}},svg(Z.zurueck)),h('div',{class:'wer'},h('b',{},t),x&&h('span',{class:'kl'},x.artist||'')),x&&x.type!=='artist'&&h('button',{class:'mehr','aria-label':'Mehr zu '+t,onclick:()=>menue(x)},svg(Z.mehr)));
  async function sucheListen(t){const nr=++frageNr;verlauf=[];warte();try{const d=await ruf({type:'leskalight/search',text:t+' playlist'});if(nr===frageNr)zeigeTreffer(oben(t),d.playlists.length?h('div',{class:'kacheln'},d.playlists.map(p=>kachel({...p,zu:()=>sucheListen(t)}))):h('div',{class:'hinweis'},'Dazu habe ich nichts gefunden.'))}catch(e){if(nr===frageNr){start();pech(e)}}}
  // Beim Tippen kommt sofort, was schon bekannt ist: eigene Bibliothek, Warteschlange, fruehere Treffer. Spotify wird erst in einer
  // kurzen Tipppause gefragt, denn dort ist die Zahl der Anfragen begrenzt.
  const kennt=new Map(),lieder=new Map();let sucht=false,sucheNr=0;
  const lerne=l=>{for(const t of l||[])if(t.uri&&(!t.type||t.type==='track')&&!lieder.has(t.uri))lieder.set(t.uri,{...t,wort:' '+(t.title+' '+t.artist).toLowerCase()})};
  const bekannt=t=>{const w=t.toLowerCase().split(/\s+/).filter(Boolean),da=new Set(),r=[];for(const x of lieder.values()){if(!w.every(v=>x.wort.includes(' '+v)||v.length>3&&x.wort.includes(v)))continue;const k=kern(x.title)+kern(x.artist);if(da.has(k))continue;da.add(k);r.push([x.wort.startsWith(' '+w[0])?0:1,x]);if(r.length>40)break}return r.sort((a,b)=>a[0]-b[0]).slice(0,7).map(x=>x[1])};
  function sofort(){const t=feld.value.trim();leeren.hidden=!feld.value;if(t.length<2){if(!t)start();return}sucheNr=++frageNr;
    if(kennt.has(t))return zeigeSuche(t,kennt.get(t));
    let listen=[];const mal=()=>{const l=bekannt(t),lz=filter===''||filter==='tracks',pz=filter===''||filter==='playlists';zeigeTreffer(filterleiste(),lz&&l.length>0&&[h('h2',{class:'treffer'},'Lieder, antippen zum Wünschen'),l.map(lied)],pz&&listen.length>0&&[h('h2',{},'Unsere Playlists'),h('div',{class:'quer'},listen.map(x=>kachel({...x,zu:wieder})))],h('div',{class:'hinweis sucht'},'Suche nach „'+t+'“ …'))};mal();
    const nr=sucheNr;ruf({type:'leskalight/search',text:t,own:true}).then(d=>{lerne(d.tracks);listen=d.playlists||[];if(nr===frageNr&&!kennt.has(t))mal()},()=>0)}
  async function suche(){const t=feld.value.trim();if(t.length<3||sucht||frageNr!==sucheNr)return;
    sucht=true;feld.parentNode.classList.add('sucht');let zuletzt='';
    try{for(;;){const x=feld.value.trim();if(x.length<3||x===zuletzt||frageNr!==sucheNr)break;zuletzt=x;let d=kennt.get(x),fehler=null;
      if(!d)try{d=await ruf({type:'leskalight/search',text:x});lerne(d.tracks);kennt.set(x,d);if(kennt.size>80)kennt.delete(kennt.keys().next().value)}catch(e){fehler=e}
      if(frageNr===sucheNr&&x===feld.value.trim()){if(d)zeigeSuche(x,d);else zeigeTreffer(h('div',{class:'hinweis'},fehler.message));break}
      await new Promise(r=>setTimeout(r,250))}}
    finally{sucht=false;feld.parentNode.classList.remove('sucht')}}
  const wieder=()=>{sofort();suche()};
  function zeigeSuche(t,d){verlauf=[];
    if(!d.tracks.length&&!d.artists.length&&!d.playlists.length&&!d.albums.length){if(t===feld.value.trim())zeigeTreffer(h('div',{class:'hinweis'},'Zu „'+t+'“ habe ich nichts gefunden. Versuch es mit weniger Wörtern oder nur mit dem Interpreten.'));return}
    const nochmal=x=>({...x,zu:wieder}),reihe=(n,l,person)=>l.length>0&&[h('h2',{},n),h('div',{class:'quer'},l.map(x=>kachel(nochmal(x),person)))],gitter=(l,person)=>l.length?h('div',{class:'kacheln'},l.map(x=>kachel(nochmal(x),person))):h('div',{class:'hinweis'},'Dazu habe ich hier nichts gefunden.'),
      mehr=!d.voll&&h('button',{class:'mehrl',onclick:async e=>{const b=e.currentTarget,nr=frageNr;b.disabled=true;b.textContent='Einen Moment …';try{const m=await ruf({type:'leskalight/search',text:t,more:true}),da=new Set(d.tracks.map(x=>x.uri));const n={...d,voll:true,tracks:[...d.tracks,...m.tracks.filter(x=>!da.has(x.uri))]};kennt.set(t,n);if(nr===frageNr){const y=treffer.scrollTop;zeigeSuche(t,n);treffer.scrollTop=y}}catch(x){b.disabled=false;b.textContent='Mehr Lieder zeigen';pech(x)}}},'Mehr Lieder zeigen');
    zeigeTreffer(filterleiste(),
      filter==='playlists'?gitter(d.playlists):filter==='albums'?gitter(d.albums):filter==='artists'?gitter(d.artists,true):filter==='tracks'?[d.tracks.map(lied),mehr]:
      [h('h2',{class:'treffer'},'Lieder, antippen zum Wünschen'),d.tracks.slice(0,6).map(lied),reihe('Playlists',d.playlists),reihe('Interpreten',d.artists,true),d.tracks.length>6&&[h('h2',{},'Weitere Lieder'),d.tracks.slice(6).map(lied),mehr],reihe('Alben',d.albums)])}
  let filter='';const filterleiste=()=>h('div',{class:'filter',role:'group','aria-label':'Treffer filtern'},[['','Alles'],['tracks','Lieder'],['playlists','Playlists'],['artists','Interpreten'],['albums','Alben']].map(([w,t])=>h('button',{class:'wahl','aria-pressed':String(filter===w),onclick:()=>{filter=w;wieder()}},t)));
  // Lange Playlists: erst hundert Lieder zeichnen, die naechsten beim Herunterwischen
  const stueckweise=l=>{if(l.length<=150)return l.map(lied);let n=100;const ende=h('div',{class:'hinweis'},'Weitere Lieder …'),auge=new IntersectionObserver(e=>{
    if(!ende.isConnected)return auge.disconnect();if(!e.some(x=>x.isIntersecting))return;ende.before(...l.slice(n,n+=100).map(lied));auge.unobserve(ende);if(n<l.length)auge.observe(ende);else{auge.disconnect();ende.remove()}},{root:treffer,rootMargin:'1200px'});
    requestAnimationFrame(()=>auge.observe(ende));return[...l.slice(0,100).map(lied),ende]};
  async function oeffne(x){const nr=++frageNr;if(x.zu)verlauf.push(x.zu);warte();try{const d=await ruf({type:'leskalight/browse',uri:x.uri});if(nr!==frageNr)return;lerne(d.tracks);const n=d.tracks.length,min=Math.round(d.tracks.reduce((s,t)=>s+(t.duration||0),0)/60);zeigeTreffer(oben(d.item.title,{...d.item,artist:[d.item.artist,n+(n===1?' Lied':' Lieder'),min>=60?Math.floor(min/60)+' Std. '+min%60+' Min.':min+' Min.'].filter(Boolean).join(' · ')}),n>1&&d.item.type!=='artist'&&h('button',{class:'alle',onclick:e=>{e.currentTarget.disabled=true;alle(d.item,n)}},svg(Z.plus),'Alle '+n+' Lieder hinzufügen'),n>1&&h('h2',{},'Oder einzelne Lieder antippen'),d.tracks.length?stueckweise(d.tracks):h('div',{class:'hinweis'},'Hier sind keine Lieder drin.'))}catch(e){if(nr===frageNr){const v=verlauf.pop();v?v():start();pech(e)}}}
  feld.addEventListener('input',()=>{clearTimeout(uhr);sofort();uhr=setTimeout(suche,320)});feld.addEventListener('keydown',e=>{e.stopPropagation();if(e.key==='Enter'){clearTimeout(uhr);feld.blur();sofort();suche()}});treffer.addEventListener('pointerdown',()=>feld.blur());
  // ---------- Untermenue ----------
  function menue(x){
    const einzeln=x.type==='track',d=h('dialog',{class:'blatt','aria-label':x.title}),zu=()=>d.close(),teil=(t,klein,tu,k)=>h('button',{...(k?{class:k}:{}),onclick:tu},t,klein&&h('small',{},klein));
    const heikel=(t,klein,frage,tu)=>{const b=teil(t,klein,()=>{if(b.dataset.sicher){zu();tu()}else{b.dataset.sicher=1;b.replaceChildren(frage,h('small',{},'Noch einmal tippen zum Bestätigen'));b.classList.add('heikel')}});return b};
    d.append(h('div',{class:'kopfz'},bild(x.image),h('div',{},h('b',{},x.title),h('span',{class:'leise'},x.artist))),
      teil(einzeln?'Als Nächstes spielen':'Alle Lieder als Nächstes',null,()=>{zu();einzeln?wuensche(x,'next'):alle(x,0,'next')}),teil(einzeln?'Hinter die Wünsche stellen':'Alle Lieder hinter die Wünsche',null,()=>{zu();einzeln?wuensche(x,'wishes'):alle(x,0,'wishes')}),
      ...(einzeln&&x.artist_uri?[teil('Mehr von '+x.artist.split(',')[0],null,()=>{zu();oeffne({uri:x.artist_uri,zu:wieder})})]:[]),...(einzeln&&x.album_uri?[teil('Album ansehen',x.album,()=>{zu();oeffne({uri:x.album_uri,zu:wieder})})]:[]),
      heikel('Jetzt sofort spielen','Bricht das laufende Lied ab, die Warteschlange bleibt','Laufendes Lied wirklich abbrechen?',()=>mach({action:'play',uri:x.uri}).then(()=>melde('Los geht’s'),pech)),
      ...(!einzeln&&!gast?[heikel('Warteschlange ersetzen','Alles raus, auch die Wünsche','Wirklich alles ersetzen?',()=>mach({action:'replace',uri:x.uri}).then(()=>melde('Die Warteschlange ist jetzt „'+x.title+'“'),pech))]:[]),
      h('button',{onclick:zu,style:'text-align:center;background:none'},'Schließen'));
    d.addEventListener('close',()=>d.remove());d.addEventListener('click',e=>{if(e.target===d)zu()});el.append(d);d.showModal()}
  // ---------- Kopf und Gaestemodus ----------
  const seg=h('div',{class:'seg',role:'group','aria-label':'Wo neue Lieder landen'},[['wishes','Hinten anstellen'],['next','Als Nächstes']].map(([w,t])=>h('button',{class:'wahl','data-w':w,onclick:()=>{wo=w;malWo()}},t))),malWo=()=>seg.querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',b.dataset.w===wo));malWo();
  const heim=h('button',{onclick:()=>zurueck()},'‹ Lichtpult'),schloss=h('button',{class:'schloss'}),reiter=h('div',{class:'reiter'},[['Suchen',false],['Warteschlange',true]].map(([t,z])=>h('button',{class:'wahl','aria-pressed':String(!z),onclick:e=>{el.classList.toggle('zeigt',z);reiter.querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',b===e.currentTarget))}},t)));
  const malGast=()=>{heim.hidden=abgleich.hidden=gast;malLaut();schloss.replaceChildren(svg(gast?Z.zu:Z.offen),h('i'));schloss.classList.add('rund');schloss.setAttribute('aria-label',gast?'Gästemodus beenden, zwei Sekunden halten':'Gästemodus einschalten');stand='';jetzt.dataset.id='';if(q)malReihe()};
  const setzeGast=w=>{gast=w;try{localStorage.setItem('leskalight_gast',w?'1':'0')}catch(e){}malGast()};
  let halte;const lass=()=>{clearTimeout(halte);halte=0;schloss.classList.remove('haelt')};
  schloss.addEventListener('pointerdown',()=>{if(gast){schloss.classList.add('haelt');halte=setTimeout(()=>{lass();setzeGast(false);schloss.dataset.eben=1;melde('Gästemodus ist aus')},1900)}});for(const n of['pointerup','pointerleave','pointercancel'])schloss.addEventListener(n,lass);schloss.addEventListener('contextmenu',e=>e.preventDefault());
  schloss.addEventListener('click',()=>{if(schloss.dataset.eben){delete schloss.dataset.eben;return}if(gast)melde('Zum Beenden das Schloss zwei Sekunden halten');else{setzeGast(true);melde('Gästemodus an: Hier gibt es jetzt nur Musikwünsche. Zum Beenden das Schloss halten.')}});
  const el=h('div',{class:'wunschseite',hidden:true},h('div',{class:'mkopf'},heim,h('div',{class:'suche'},svg(Z.suche),feld,leeren),schloss),reiter,h('div',{class:'finde'},treffer),h('div',{class:'reihe'},h('div',{class:'rkopf'},h('div',{class:'frage'},'Wohin kommt dein Lied?'),seg),jetzt,laut,liste),toast);
  malGast();
  // Nach einer Minute ohne Beruehrung steht fuer den naechsten Gast wieder alles auf Anfang
  el.addEventListener('pointerdown',()=>ruhe=Date.now(),true);el.addEventListener('keydown',()=>ruhe=Date.now(),true);
  setInterval(()=>{if(!sichtbar||document.hidden)return;if(!zieht)holeReihe();if(gast&&ruhe&&Date.now()-ruhe>75000){ruhe=0;feld.value='';filter='';feld.blur();el.querySelectorAll('dialog').forEach(d=>d.close());wo='wishes';malWo();liste.scrollTop=0;start()}},2500);
  return{element:el,gast:()=>gast,zeige:w=>{sichtbar=w;el.hidden=!w;if(w){holeReihe();if(!feld.value)start()}}}}
