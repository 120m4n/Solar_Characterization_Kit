#pragma once
#include <pgmspace.h>

// Página única, sin recursos externos (FR-002). Aspecto de multímetro; vistas: tiempo real y gráfica.
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Multímetro INA219</title>
<style>
:root{--mono:Consolas,"Lucida Console","DejaVu Sans Mono",ui-monospace,monospace;--fg:#17220f;--lcd:#b9cc9f}
*{box-sizing:border-box}
body{margin:0;padding:.75rem;background:#2a2d30;font-family:system-ui,sans-serif}
.meter{max-width:36rem;margin:0 auto;background:linear-gradient(#f2c200,#d9a300);border:4px solid #1d1d1d;border-radius:1.2rem;padding:.9rem;box-shadow:0 .5rem 1.2rem #000a}
.brand{display:flex;justify-content:space-between;color:#1d1d1d;font-weight:800;letter-spacing:.08em;font-size:.85rem;margin-bottom:.5rem}
.lcd{background:var(--lcd);color:var(--fg);font-family:var(--mono);border:4px solid #3a3a3a;border-radius:.5rem;padding:.6rem .8rem;box-shadow:inset 0 0 .6rem #0006}
#st{font-size:.9rem;font-weight:700;padding:.1rem .4rem;margin-bottom:.4rem;display:flex;justify-content:space-between}
#st.bad{background:var(--fg);color:var(--lcd)}
.ch{border-top:2px solid #17220f55;padding:.35rem 0}
.ch:first-of-type{border-top:0}
.nm{font-size:.8rem;font-weight:700;letter-spacing:.08em}
.rd{display:flex;justify-content:flex-end;align-items:baseline;gap:.5rem}
.rd .n{font-size:clamp(2.4rem,11vw,3.6rem);font-weight:700;font-variant-numeric:tabular-nums;line-height:1.1}
.un{font-size:1.4rem;font-weight:700;width:3.2ch;text-align:left}
.mm{display:flex;justify-content:space-between;font-size:.95rem;font-variant-numeric:tabular-nums}
.mm span{display:inline-block;min-width:10ch}.mm span:last-child{text-align:right}
.mm b{font-weight:700}
.btns{display:flex;flex-wrap:wrap;gap:.5rem;justify-content:center;margin-top:.7rem}
button,select{background:#262626;color:#f2c200;border:2px solid #000;border-bottom-width:4px;border-radius:.6rem;padding:.55rem .9rem;font-size:1rem;font-weight:700;font-family:inherit}
button:active{border-bottom-width:2px;transform:translateY(2px)}
button.on{background:#f2c200;color:#1d1d1d;border-color:#000}
.sel{color:#1d1d1d;font-weight:700;display:flex;gap:.4rem;align-items:center}
#ch{display:none}
canvas{width:100%;display:block;touch-action:pan-y}
#tip{min-height:1.3rem;font-size:.9rem;font-weight:700}
#info{font-size:.85rem}
</style></head><body>
<div class="meter">
<div class="brand"><span>INA219 · DMM</span><span>V · mA · mW</span></div>
<div class="lcd">
 <div id="st"><span id="stt">● OK</span><span id="mode">EN VIVO</span></div>
 <div id="rt">
  <div class="ch"><div class="nm">VOLTAJE</div>
   <div class="rd"><span class="n" id="v">--</span><span class="un">V</span></div>
   <div class="mm"><span>MIN <b id="nv">--</b></span><span>MAX <b id="xv">--</b></span></div></div>
  <div class="ch"><div class="nm">CORRIENTE</div>
   <div class="rd"><span class="n" id="i">--</span><span class="un">mA</span></div>
   <div class="mm"><span>MIN <b id="ni">--</b></span><span>MAX <b id="xi">--</b></span></div></div>
  <div class="ch"><div class="nm">POTENCIA</div>
   <div class="rd"><span class="n" id="p">--</span><span class="un">mW</span></div>
   <div class="mm"><span>MIN <b id="np">--</b></span><span>MAX <b id="xp">--</b></span></div></div>
 </div>
 <div id="ch">
  <canvas id="cv"></canvas>
  <div id="tip"></div><div id="info"></div>
 </div>
</div>
<div class="btns">
 <button id="bRt" class="on">TIEMPO REAL</button><button id="bCh">GRÁFICA</button>
 <button id="bMM">RESET MIN/MAX</button>
</div>
<div class="btns" id="ctl" style="display:none">
 <label class="sel">MUESTREO <select id="iv"><option>1</option><option>2</option><option>5</option><option>10</option></select> s</label>
 <button id="bPa">PAUSA</button><button id="bRs">BORRAR</button>
</div>
</div>
<script>
const $=id=>document.getElementById(id),MAX=600,K=['v','i','p'];
const DEC={v:3,i:1,p:1},UN={v:'V',i:'mA',p:'mW'},NAME={v:'VOLTAJE',i:'CORRIENTE',p:'POTENCIA'};
const COL={v:'#0b4f8a',i:'#9a4300',p:'#17692c'},FG='#17220f',GRID='rgba(23,34,15,.22)';
let view='rt',paused=false,data=[],last=null,t0=Date.now(),timer=null,hov=-1,mm={};
const fmt=(x,k)=>x==null?'--':x.toFixed(DEC[k]);
function resetMM(){for(const k of K)mm[k]={mn:null,mx:null};showMM();if(view==='ch')draw();}
function showMM(){for(const k of K){$('n'+k).textContent=fmt(mm[k].mn,k);$('x'+k).textContent=fmt(mm[k].mx,k);}}
function setSt(msg,bad){$('stt').textContent=(bad?'⚠ ':'● ')+msg;$('st').className=bad?'bad':'';}
function bad(msg){setSt(msg,true);last=null;for(const k of K)$(k).textContent='--';}
async function tick(){
 try{
  const r=await fetch('/api/readings',{cache:'no-store'});
  if(!r.ok)throw 0;
  const d=await r.json();
  if(d.status==='unavailable')return bad('SENSOR NO DISPONIBLE');
  if(d.age_ms>1000)return bad('DATOS DESACTUALIZADOS');
  if(d.status==='out_of_range')setSt('FUERA DE RANGO',true);else setSt('OK',false);
  last={v:d.voltage_v,i:d.current_ma,p:d.power_mw};
  for(const k of K){
   $(k).textContent=last[k].toFixed(DEC[k]);
   const m=mm[k];if(m.mn==null||last[k]<m.mn)m.mn=last[k];if(m.mx==null||last[k]>m.mx)m.mx=last[k];
  }
  showMM();
 }catch(e){bad('DESCONECTADO');}
}
// Muestreo: una muestra por intervalo; sin lectura válida => hueco (nunca datos inventados).
function sample(){
 if(paused)return;
 const t=(Date.now()-t0)/1000;
 data.push(last?{t,v:last.v,i:last.i,p:last.p}:{t,gap:1});
 if(data.length>MAX)data.shift();
 if(view==='ch')draw();
}
function setIv(){clearInterval(timer);timer=setInterval(sample,+$('iv').value*1000);}
function nice(r){const e=Math.pow(10,Math.floor(Math.log10(r))),f=r/e;return(f<=1?1:f<=2?2:f<=5?5:10)*e;}
const L=60,R=8,PH=132,MINR={v:0.1,i:2,p:10}; // rango mínimo visible para que una señal estable no se amplifique
function span(){const ta=data.length?data[0].t:0;return[ta,Math.max(data.length?data[data.length-1].t:1,ta+1)];}
function draw(){
 const cv=$('cv'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=PH*3;
 cv.width=W*dpr;cv.height=H*dpr;cv.style.height=H+'px';
 const c=cv.getContext('2d');c.scale(dpr,dpr);c.font='12px Consolas,monospace';
 const pts=data.filter(d=>!d.gap),[ta,tb]=span(),X=t=>L+(t-ta)/(tb-ta)*(W-L-R),ts=nice((tb-ta)/5);
 $('info').textContent=data.length+' muestras'+(paused?' · PAUSA':'');
 K.forEach((k,n)=>{
  const y0=n*PH,top=y0+22,bot=y0+PH-(n===2?20:6);
  let mn=Infinity,mx=-Infinity;
  for(const d of pts){if(d[k]<mn)mn=d[k];if(d[k]>mx)mx=d[k];}
  if(!pts.length){mn=0;mx=MINR[k];}
  if(mx-mn<MINR[k]){const m=(mx+mn)/2;mn=m-MINR[k]/2;mx=m+MINR[k]/2;}
  const st=nice((mx-mn)/4),lo=Math.floor(mn/st)*st;let hi=Math.ceil(mx/st)*st;if(hi-lo<st)hi=lo+st;
  const Y=v=>bot-(v-lo)/(hi-lo)*(bot-top),dec=Math.max(0,-Math.floor(Math.log10(st)+1e-9));
  c.lineWidth=1;c.fillStyle=FG;c.textAlign='right';
  for(let v=lo;v<=hi+st/2;v+=st){const y=Math.round(Y(v))+.5;
   c.strokeStyle=Math.abs(v)<st/1e3?'rgba(23,34,15,.65)':GRID;c.beginPath();c.moveTo(L,y);c.lineTo(W-R,y);c.stroke();
   c.fillText(v.toFixed(dec),L-5,y+4);}
  c.textAlign='center';
  for(let t=Math.ceil(ta/ts)*ts;t<=tb+1e-9;t+=ts){const x=Math.round(X(t))+.5;
   c.strokeStyle=GRID;c.beginPath();c.moveTo(x,top);c.lineTo(x,bot);c.stroke();
   if(n===2)c.fillText(t.toFixed(0)+'s',x,y0+PH-5);}
  c.textAlign='left';c.font='bold 12px Consolas,monospace';
  c.fillText(NAME[k]+' ('+UN[k]+')   MIN '+fmt(mm[k].mn,k)+'   MAX '+fmt(mm[k].mx,k),L,y0+14);c.font='12px Consolas,monospace';
  c.strokeStyle=COL[k];c.lineWidth=2;c.beginPath();let pen=false;
  for(const d of data){if(d.gap){pen=false;continue;}const x=X(d.t),y=Y(d[k]);pen?c.lineTo(x,y):c.moveTo(x,y);pen=true;}
  c.stroke();
 });
 if(hov>=0&&hov<data.length&&!data[hov].gap){
  const x=Math.round(X(data[hov].t))+.5;c.strokeStyle=FG;c.lineWidth=1;c.beginPath();c.moveTo(x,0);c.lineTo(x,H);c.stroke();
 }
}
function hover(e){
 if(!data.length)return;
 const r=$('cv').getBoundingClientRect(),[ta,tb]=span(),t=ta+(e.clientX-r.left-L)/(r.width-L-R)*(tb-ta);
 let b=-1,bd=1e9;data.forEach((d,j)=>{const q=Math.abs(d.t-t);if(q<bd){bd=q;b=j;}});
 hov=b;const d=data[b];
 $('tip').textContent=d.gap?'t='+d.t.toFixed(0)+' s · sin datos':'t='+d.t.toFixed(0)+' s · '+d.v.toFixed(3)+' V · '+d.i.toFixed(1)+' mA · '+d.p.toFixed(1)+' mW';
 draw();
}
function show(v){
 view=v;$('rt').style.display=v==='rt'?'':'none';$('ch').style.display=v==='ch'?'block':'none';
 $('ctl').style.display=v==='ch'?'flex':'none';$('mode').textContent=v==='rt'?'EN VIVO':'GRÁFICA';
 $('bRt').className=v==='rt'?'on':'';$('bCh').className=v==='ch'?'on':'';
 if(v==='ch')draw();
}
$('bRt').onclick=()=>show('rt');$('bCh').onclick=()=>show('ch');$('bMM').onclick=resetMM;
$('iv').onchange=setIv;
$('bPa').onclick=()=>{paused=!paused;$('bPa').textContent=paused?'SEGUIR':'PAUSA';
 if(!paused)data.push({t:(Date.now()-t0)/1000,gap:1});draw();};
$('bRs').onclick=()=>{data=[];t0=Date.now();hov=-1;$('tip').textContent='';draw();};
$('cv').addEventListener('pointermove',hover);
$('cv').addEventListener('pointerleave',()=>{hov=-1;$('tip').textContent='';draw();});
window.addEventListener('resize',()=>{if(view==='ch')draw();});
resetMM();setInterval(tick,500);tick();setIv();
</script></body></html>)HTML";
