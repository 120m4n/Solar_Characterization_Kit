#pragma once
#include <pgmspace.h>

// Página única, sin recursos externos. Tres vistas: En vivo, Curvas, Ajustes y validación.
// La función validate() (entre marcadores) se prueba en el host: firmware/test_js/validate.test.js
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Kit de caracterización solar</title>
<style>
:root{--bg:#f2f4f1;--ink:#101c2c;--mu:#566574;--rule:#c4ced4;--pa:#b85c00;--ba:#1556c0;--lo:#a3246b;--ok:#17703f;--bad:#bf2229;--wn:#8a6100;
--ctl:2.25rem;--mono:"JetBrains Mono","IBM Plex Mono","Fira Mono","DejaVu Sans Mono","Liberation Mono",ui-monospace,Menlo,Consolas,monospace}
*{box-sizing:border-box}
body{margin:0;color:var(--ink);font:15px/1.4 var(--mono);background-color:var(--bg);
 background-image:linear-gradient(#dfe5e3 1px,transparent 1px),linear-gradient(90deg,#dfe5e3 1px,transparent 1px);background-size:24px 24px}
:focus-visible{outline:3px solid var(--ba);outline-offset:2px}
.top{position:sticky;top:0;z-index:2;background:var(--bg);border-bottom:2px solid var(--ink)}
.top>div{max-width:62rem;margin:0 auto;padding:.5rem .8rem .0;display:flex;flex-wrap:wrap;align-items:flex-end;justify-content:space-between;gap:.3rem 1rem}
.brand{font:700 1.25rem var(--mono);padding-bottom:.4rem}
.link{font-size:.8rem;color:var(--mu);padding-bottom:.4rem}
.link i{display:inline-block;width:.55rem;height:.55rem;border-radius:50%;background:var(--bad);margin-right:.35rem}
.link.ok i{background:var(--ok)}
.tabs{display:flex;gap:.2rem;width:100%;overflow-x:auto;scrollbar-width:none}
.tabs button{flex:none;position:relative;font:600 1rem var(--mono);min-block-size:2.5rem;padding:.4rem 1rem;border:0;background:none;color:var(--mu);cursor:pointer}
.tabs button[aria-selected=true]{color:var(--ink);background:#fff}
/* el subrayado va en un borde (sobrevive al modo de alto contraste) y no cambia el tamaño de la pestaña */
.tabs button[aria-selected=true]::after{content:"";position:absolute;inset:auto 0 -2px;border-block-end:5px solid var(--pa)}
.vh:where(:not(:focus-within,:active)){position:absolute!important;clip-path:inset(50%)!important;overflow:hidden!important;inline-size:1px!important;block-size:1px!important;margin:-1px!important;padding:0!important;border:0!important;white-space:nowrap!important}
.tw{overflow-x:auto;max-inline-size:100%}
th[scope=row]{font-weight:400;text-align:left}
.tw th[scope=row]{position:sticky;inset-inline-start:0;background:#fff}
@media(pointer:coarse){:root{--ctl:2.75rem}}
main{max-width:62rem;margin:0 auto;padding:.9rem .8rem 3rem}
section[hidden]{display:none}
h2{font:700 1.05rem var(--mono);margin:1.4rem 0 .5rem}
h2:first-child{margin-top:0}
#diag{display:none;border:2px solid var(--bad);background:#fbe9e9;padding:.5rem .7rem;margin-bottom:.8rem;font-size:.85rem}
/* reparto de potencia */
.split{display:flex;height:3.2rem;border:2px solid var(--ink);background:#e6ebe9;font:600 .95rem var(--mono);overflow:hidden}
.split div{display:flex;align-items:center;padding:0 .5rem;color:#fff;white-space:nowrap;overflow:hidden;transition:width .4s}
.split .b{background:var(--ba)}.split .l{background:var(--lo)}.split .x{background:#6b7782}
.split .none{width:100%;background:none;color:var(--mu);font-weight:400}
.cap{margin:.4rem 0 1rem;color:var(--mu);font-size:.9rem;min-height:1.3em}
.cap b{color:var(--ink)}
/* lecturas */
.ch{display:grid;grid-template-columns:.4rem 1fr;gap:0 .7rem;margin-bottom:.7rem;background:#fff;border:1px solid var(--rule)}
.ch>i{grid-row:1/3}
.ch h3{margin:.4rem 0 0;font:600 1rem var(--mono);display:flex;justify-content:space-between;gap:1rem;padding-right:.6rem}
.ch h3 span{font:400 .8rem var(--mono);color:var(--mu)}.ch h3 span.bad{color:var(--bad);font-weight:700}
.nums{display:grid;grid-template-columns:repeat(3,1fr);gap:.4rem;padding:0 .6rem .5rem 0}
.nums div{font:700 clamp(1.7rem,7.5vw,2.7rem)/1.1 var(--mono);font-variant-numeric:tabular-nums;white-space:nowrap}
.nums small{font:400 .75rem var(--mono);color:var(--mu);margin-left:.15rem}
table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums;font-size:.9rem;background:#fff;border:1px solid var(--rule)}
th,td{padding:.35rem .5rem;text-align:right;border-top:1px solid var(--rule)}
th:first-child,td:first-child{text-align:left}
thead th{border-top:0;color:var(--mu);font-weight:500;font-size:.8rem}
/* controles */
button.b,select,input{font:inherit;font-size:.9rem;color:var(--ink)}
/* una sola altura para botones, listas y campos; el mismo tamaño de letra para etiquetas y valores */
button.b,select,input[type=text],input[type=number]{block-size:var(--ctl)}
.row label,.cr label{font-size:.9rem}
button.b{background:var(--ink);color:#fff;border:0;padding:.45rem .9rem;cursor:pointer}
button.b.s{background:#fff;color:var(--ink);border:1px solid var(--ink)}
button.b:disabled{opacity:.4;cursor:default}
select,input[type=text],input[type=number]{background:#fff;border:1px solid var(--ink);padding:.3rem .4rem;min-width:0}
input[type=number]{width:5.5rem}input[type=text]{width:100%}
.row{display:flex;flex-wrap:wrap;gap:.5rem;align-items:center;margin:.4rem 0}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(9rem,1fr));gap:.5rem .8rem}
.grid label{display:grid;align-content:end;gap:.15rem;font-size:.9rem;color:var(--mu)}
.grid input{width:100%}
.grid label .note{font-size:inherit}
.cr{display:flex;flex-wrap:wrap;gap:.3rem 1rem;align-items:center;padding:.45rem 0;border-top:1px solid var(--rule)}
.cr>label{flex:1 1 15rem;font-weight:600}
.cr span{display:flex;gap:.4rem;align-items:center;flex-wrap:wrap;font-size:.9rem;color:var(--mu)}
.note{font-size:.8rem;color:var(--mu)}
/* curvas */
.cv{display:block;width:100%;height:15rem;background:#fff;border:1px solid var(--rule)}
.cv.s{height:13rem}.cv{touch-action:pan-y}
.two{display:grid;grid-template-columns:1fr 1fr;gap:.7rem}
.leg{display:flex;gap:1rem;font-size:.85rem;color:var(--mu)}.leg b{display:inline-block;width:1.6rem;height:0;margin-right:.35rem;vertical-align:.3rem}
/* veredicto */
.verdict{font:700 1.6rem var(--mono);padding:.5rem .8rem;color:#fff;margin-bottom:.5rem;display:flex;justify-content:space-between;align-items:baseline;gap:1rem}
.verdict small{font:400 .85rem var(--mono)}
.v-pass{background:var(--ok)}.v-fail{background:var(--bad)}.v-inc{background:var(--wn)}
.est{border-left:4px solid var(--ba);background:#fff;padding:.5rem .8rem;margin:.6rem 0}.est:empty{display:none}
.chip{font-weight:700}.chip.pass{color:var(--ok)}.chip.fail{color:var(--bad)}.chip.inc{color:var(--wn)}
@media(max-width:36rem){.two{grid-template-columns:1fr}.nums div{font-size:6vw}.nums small{display:block;margin:0}.tabs button{font-size:.85rem;padding:.4rem .6rem}}
@media(prefers-reduced-motion:reduce){.split div{transition:none}}
</style></head><body>
<header class="top"><div>
 <h1 class="brand">Kit de caracterización solar</h1>
 <div class="link" id="cs" role="status"><i></i><span>conectando…</span> · <span id="up">--</span><b id="recDot" class="bad" hidden> · ● grabando</b></div>
 <div class="tabs" role="tablist" aria-label="Vistas">
  <button type="button" role="tab" id="t_live" data-v="live" aria-selected="true">En vivo</button>
  <button type="button" role="tab" id="t_curves" data-v="curves" aria-selected="false" tabindex="-1">Curvas</button>
  <button type="button" role="tab" id="t_setup" data-v="setup" aria-selected="false" tabindex="-1">Ajustes y validación</button>
 </div></div></header>
<main>
<div id="diag" role="status"></div>
<div class="est row" id="fbar" style="display:none"><span id="fname" role="status"></span><button type="button" class="b" id="bLive">Volver a en vivo</button></div>

<div id="v_live" role="tabpanel" aria-labelledby="t_live">
 <h2>A dónde va la potencia del panel</h2>
 <div class="split" id="split"><div class="none">Esperando datos…</div></div>
 <p class="cap" id="cap"></p>
 <div id="chs"></div>
 <div id="est" role="status"></div>
 <h2 id="h_en">Energía de esta sesión</h2>
 <div class="tw" role="region" aria-labelledby="h_en" tabindex="0"><table><caption class="vh">Energía acumulada por canal</caption>
 <thead><tr><th scope="col">Canal</th><th scope="col">Wh</th><th scope="col">Ah</th><th scope="col">Pico (mW)</th></tr></thead><tbody id="en"></tbody></table></div>
 <div class="row"><button type="button" class="b s" id="bE">Reiniciar energía</button></div>
 <h2>Grabar en la placa</h2>
 <p class="note">Revisa primero el cableado y que las lecturas de arriba sean correctas. La placa no graba nada hasta que pulses «Iniciar grabación»; si se reinicia, queda detenida.</p>
 <div class="row">
  <label>Intervalo <select id="recIv"><option value="250">250 ms</option><option value="500">500 ms</option><option value="1000" selected>1 s</option><option value="5000">5 s</option></select></label>
  <button type="button" class="b" id="bRec" disabled>Iniciar grabación</button>
 </div>
 <p id="recSt" role="status">Consultando la memoria de la placa…</p>
 <div class="row"><b>Grabaciones guardadas</b><button type="button" class="b s" id="bFiles">Actualizar lista</button><span class="note" id="recm" role="status"></span></div>
 <div id="files"></div>
 <p class="note">Se guarda cada 60 s: un corte de luz pierde como mucho ese minuto. Si la memoria se llena, se borra la grabación más antigua.</p>
</div>

<div id="v_curves" role="tabpanel" aria-labelledby="t_curves" hidden>
 <h2>Evolución en el tiempo</h2>
 <div class="row">
  <select id="win" aria-label="Ventana"><option value="60">1 min</option><option value="300" selected>5 min</option><option value="1800">30 min</option><option value="0">Toda la sesión</option></select>
  <button type="button" class="b s" id="bPause" aria-pressed="false">Pausar</button>
  <button type="button" class="b s" id="bNew" title="La sesión (CSV y validación) se conserva">Reiniciar curvas</button>
  <button type="button" class="b s" id="bDl2">Descargar CSV</button><button type="button" class="b s" id="bImp">Importar CSV</button><input type="file" id="fImp" accept=".csv,.txt,text/csv" hidden>
  <span class="note" id="impm" role="status"></span>
  <label><input type="checkbox" id="auto"> Auto-escala</label>
 </div>
 <p class="note">El CSV sale de aquí: «Descargar CSV» guarda en tu equipo lo registrado desde que abriste la página (máximo unas 2 h). Descárgalo antes de cerrar o recargar; para conservar los datos en la placa usa «Grabar en la placa», en En vivo. Después puedes volver a verlo con «Importar CSV».</p>
 <div id="tcs"></div>
 <p class="note" id="tip">Pasa el cursor o toca cualquiera de las gráficas para leer los valores de las tres (con el teclado, las flechas ← →). Pausa para congelarlas.</p>
 <h2>Curvas del panel</h2>
 <p class="note" id="mpp">Varía la carga del panel para recorrer la curva. Cada punto es una lectura de la ventana elegida; los más opacos son los más recientes.</p>
 <div class="two"><canvas class="cv s" id="cvIV" role="img" aria-label="Corriente frente a tensión del panel"></canvas><canvas class="cv s" id="cvPV" role="img" aria-label="Potencia frente a tensión del panel"></canvas></div>
 <h2>Descarga de la batería</h2>
 <div class="row"><button type="button" class="b" id="bDis">Analizar curva de descarga</button></div>
 <div id="dis" role="status"></div>
 <canvas class="cv s" id="cvD" style="display:none" role="img" aria-label="Tensión de la batería medida y proyectada hasta la tensión de corte"></canvas>
 <h2>Resistencia interna de la batería</h2>
 <p class="note" id="rint">Tensión de la batería frente a su corriente en la ventana elegida.</p>
 <canvas class="cv s" id="cvR" role="img" aria-label="Tensión frente a corriente de la batería con su recta de ajuste"></canvas>
 <h2>Energía acumulada (Wh)</h2>
 <p class="note">Desde el inicio de la sesión. Positiva = entra energía por ese canal; en la batería, negativa = se descarga.</p>
 <canvas class="cv s" id="cvW" role="img" aria-label="Energía acumulada por canal en el tiempo"></canvas>
 <h2>Eficiencia del controlador</h2>
 <p class="note">Potencia que llega a batería y carga, dividida entre la del panel. Solo se dibuja con más de 50 mW de panel y sin que la batería aporte.</p>
 <canvas class="cv s" id="cvE" role="img" aria-label="Eficiencia en el tiempo"></canvas>
 <h2>Exportar gráficas</h2>
 <div class="row" id="png"></div><span class="note" id="pngm" role="status"></span>
</div>

<div id="v_setup" role="tabpanel" aria-labelledby="t_setup" hidden>
 <h2>Ensayo</h2>
 <div class="row"><select id="pre" aria-label="Preset"></select>
  <button type="button" class="b s" id="bSave">Guardar como preset</button><button type="button" class="b s" id="bDel">Eliminar preset</button></div>
 <p class="note" id="msg" role="status"></p>
 <label class="grid" style="display:block"><span class="note">Nombre del ensayo (aparece en el informe)</span><input type="text" data-k="test" placeholder="Ej. CN3791 con panel 6 V, jardín"></label>

 <h2>Batería (para estimar la descarga)</h2>
 <div class="grid">
  <label>Capacidad (mAh)<input type="number" step="1" data-k="bat.mah"></label>
  <label>Tensión de corte del BMS (V)<input type="number" step="0.01" data-k="bat.cutV"></label>
 </div>
 <p class="note">Estimación con una curva genérica de Li-ion 1S (tensión → carga restante). Es orientativa: otra química o una celda envejecida darán otro resultado.</p>

 <h2>Datos del panel (de su placa)</h2>
 <div class="grid">
  <label>Tensión en vacío Voc (V)<input type="number" step="0.01" data-k="panel.voc"></label>
  <label>Corriente de cortocircuito Isc (mA)<input type="number" step="1" data-k="panel.isc"></label>
  <label>Tensión de máxima potencia Vmp (V)<input type="number" step="0.01" data-k="panel.vmp"></label>
  <label>Corriente de máxima potencia Imp (mA)<input type="number" step="1" data-k="panel.imp"></label>
  <label>Potencia nominal (W)<input type="number" step="0.01" data-k="panel.pnom"></label>
 </div>
 <label class="row"><input type="checkbox" data-k="irr"> Mido con sol fuerte (≥ 800 W/m², mediodía despejado) o con celda de referencia</label>
 <p class="note">Sin esa marca, el criterio de potencia máxima queda como inconcluso: con poca luz el panel no puede alcanzar su nominal.</p>

 <h2>Qué se valida</h2>
 <div id="crit">
  <div class="cr"><label><input type="checkbox" data-k="crit.eff"> Eficiencia del controlador</label>
   <span><select data-k="crit.effMode"><option value="abs">mínima absoluta</option><option value="lin">relativa a Vbat/Vpanel (lineal)</option></select>
   mínima <input type="number" data-k="crit.effMin" step="1"> % · factor <input type="number" data-k="crit.effK" step="0.01"></span></div>
  <div class="cr"><label><input type="checkbox" data-k="crit.cut"> Tensión de corte de la batería</label>
   <span><input type="number" data-k="crit.cutV" step="0.01"> V ± <input type="number" data-k="crit.cutTol" step="0.01"> V</span></div>
  <div class="cr"><label><input type="checkbox" data-k="crit.idle"> Corriente de reposo (panel a 0 V)</label>
   <span>máximo <input type="number" data-k="crit.idleMa" step="0.1"> mA (el sensor no resuelve menos de 0,4 mA)</span></div>
  <div class="cr"><label><input type="checkbox" data-k="crit.stab"> Estabilidad (sin fuera de rango ni cortes)</label><span>mínimo 60 s de datos</span></div>
  <div class="cr"><label><input type="checkbox" data-k="crit.pmax"> Potencia máxima del panel</label>
   <span>al menos <input type="number" data-k="crit.pPct" step="1"> % de la nominal</span></div>
  <div class="cr"><label><input type="checkbox" data-k="crit.voc"> Tensión en vacío del panel</label>
   <span>dentro de ± <input type="number" data-k="crit.vocTol" step="1"> % de la placa</span></div>
 </div>

 <h2 id="h_res">Resultado con los datos de esta sesión</h2>
 <div id="verdict"></div>
 <div class="tw" role="region" aria-labelledby="h_res" tabindex="0"><table><caption class="vh">Criterios validados</caption>
 <thead><tr><th scope="col">Criterio</th><th scope="col">Medido</th><th scope="col">Límite</th><th scope="col">Resultado</th></tr></thead><tbody id="vrows"></tbody></table></div>
 <div class="row"><button type="button" class="b" id="bRep">Descargar informe</button><span class="note" id="vstat"></span></div>

 <h2 id="h_mm">Contraste con tu multímetro</h2>
 <p class="note">Anota lo que marca el multímetro; se compara con la lectura actual del kit. Criterio: tensión y corriente dentro del 2 %.</p>
 <div class="tw" role="region" aria-labelledby="h_mm" tabindex="0"><table><caption class="vh">Comparación con el multímetro</caption>
 <thead><tr><th scope="col">Canal</th><th scope="col">Multímetro V</th><th scope="col">Kit V</th><th scope="col">Error</th><th scope="col">Multímetro mA</th><th scope="col">Kit mA</th><th scope="col">Error</th></tr></thead><tbody id="mm"></tbody></table></div>

 <h2>Sesión</h2>
 <div class="row"><span id="rows">0 muestras</span><button type="button" class="b s" id="bDl">Descargar CSV</button><button type="button" class="b s" id="bClr">Reiniciar sesión</button></div>
</div>
</main>
<script>
const $=id=>document.getElementById(id),K=['panel','bat','load'],NAME={panel:'Panel',bat:'Batería',load:'Carga'};
const COL={panel:'#b85c00',bat:'#1556c0',load:'#a3246b'},DASH={panel:[],bat:[8,4],load:[2,4]},LIM=14400; // el trazo, además del color, distingue las series
const fmt=(x,d)=>x==null||isNaN(x)?'--':x.toFixed(d);

//VALIDATE-BEGIN
const has=x=>x!==''&&x!=null&&!isNaN(x);
// La eficiencia solo se mide cuando todo lo que sale viene del panel: si la batería aporta, la salida / panel pasa del 100 %.
const solo=S=>S.panel.p>50&&S.bat.i>=-2;
// log: [{t:segundos, S:{panel:{v,i,p},bat:{...},load:{...}}}]; devuelve {verdict:'PASS'|'FAIL'|'INCONCLUSO', rows, stats}
function validate(log,cfg,oor){
 const c=cfg.crit,P=cfg.panel,rows=[];
 const add=(id,label,measured,limit,res,note)=>rows.push({id,label,measured,limit,res,note:note||''});
 let wp=0,wchg=0,wl=0,ep=0,eo=0,dur=0,gaps=0,rS=0,rN=0,vb=-1,iS=0,iN=0,pMax=0,vOc=0;
 for(let n=0;n<log.length;n++){
  const s=log[n].S,q=n?log[n-1].S:null;
  if(s.bat.v>vb)vb=s.bat.v;
  if(s.panel.p>pMax)pMax=s.panel.p;
  if(Math.abs(s.panel.i)<2&&s.panel.v>vOc)vOc=s.panel.v;
  if(s.panel.v<0.5){iS+=Math.abs(s.bat.i);iN++;}
  if(solo(s)&&s.panel.v>0){rS+=s.bat.v/s.panel.v;rN++;}
  if(!q)continue;
  const dt=log[n].t-log[n-1].t;
  if(dt>5||dt<0){gaps++;continue;}
  dur+=dt;wp+=(s.panel.p+q.panel.p)/2*dt/3600;wl+=(s.load.p+q.load.p)/2*dt/3600;
  wchg+=(Math.max(s.bat.p,0)+Math.max(q.bat.p,0))/2*dt/3600;
  if(solo(s)&&solo(q)){ep+=(s.panel.p+q.panel.p)/2*dt/3600;eo+=(Math.max(s.bat.p,0)+Math.max(q.bat.p,0)+s.load.p+q.load.p)/2*dt/3600;}
 }
 const eta=ep>0?eo/ep*100:null;
 if(c.eff){
  if(ep<200)add('eff','Eficiencia del controlador',eta==null?'--':eta.toFixed(1)+' %','≥ 0,2 Wh de panel','inc','Solo '+(ep/1000).toFixed(3)+' Wh de panel sin ayuda de la batería; faltan datos');
  else if(c.effMode==='lin'){
   if(!rN)add('eff','Eficiencia del controlador',eta.toFixed(1)+' %','--','inc','Sin muestras con panel activo');
   else{const lim=(has(c.effK)?c.effK:0.9)*rS/rN*100;add('eff','Eficiencia del controlador',eta.toFixed(1)+' %','≥ '+lim.toFixed(1)+' % (lineal)',eta>=lim?'pass':'fail');}
  }else{const lim=has(c.effMin)?c.effMin:85;add('eff','Eficiencia del controlador',eta.toFixed(1)+' %','≥ '+lim+' %',eta>=lim?'pass':'fail');}
 }
 if(c.cut){
  const v=c.cutV,t=c.cutTol;
  if(vb<v-t)add('cut','Tensión de corte de la batería',vb<0?'--':vb.toFixed(3)+' V',''+v+' ± '+t+' V','inc','La batería no llegó al corte');
  else add('cut','Tensión de corte de la batería',vb.toFixed(3)+' V','' +v+' ± '+t+' V',vb<=v+t?'pass':'fail');
 }
 if(c.idle){
  if(iN<10)add('idle','Corriente de reposo','--','≤ '+c.idleMa+' mA','inc','Hacen falta 10 muestras con panel a 0 V');
  else{const m=iS/iN;add('idle','Corriente de reposo',m.toFixed(2)+' mA','≤ '+c.idleMa+' mA',m<=c.idleMa?'pass':'fail');}
 }
 if(c.stab){
  const bad=(oor||0)+gaps;
  if(dur<60)add('stab','Estabilidad',Math.round(dur)+' s de datos','≥ 60 s, 0 eventos','inc','Falta duración');
  else if(oor===null&&!bad)add('stab','Estabilidad','sin estado','0 eventos','inc','El CSV no trae el estado de las lecturas: estabilidad no verificable');
  else add('stab','Estabilidad',bad+' eventos','0 eventos',bad===0?'pass':'fail');
 }
 const pn=has(P.pnom)?P.pnom*1000:(has(P.vmp)&&has(P.imp)?P.vmp*P.imp:null);
 if(c.pmax){
  if(!pn)add('pmax','Potencia máxima del panel',pMax.toFixed(0)+' mW','--','inc','Falta la potencia nominal (o Vmp e Imp)');
  else if(!cfg.irr)add('pmax','Potencia máxima del panel',pMax.toFixed(0)+' mW','≥ '+c.pPct+' % de '+pn.toFixed(0)+' mW','inc','Marca que mides con sol fuerte');
  else{const pct=pMax/pn*100;add('pmax','Potencia máxima del panel',pMax.toFixed(0)+' mW ('+pct.toFixed(0)+' %)','≥ '+c.pPct+' % de '+pn.toFixed(0)+' mW',pct>=c.pPct?'pass':'fail');}
 }
 if(c.voc){
  if(!has(P.voc))add('voc','Tensión en vacío',vOc.toFixed(2)+' V','--','inc','Falta Voc de la placa');
  else if(vOc<0.5)add('voc','Tensión en vacío','--','± '+c.vocTol+' % de '+P.voc+' V','inc','No hay lecturas con el panel casi sin corriente');
  else{const e=(vOc-P.voc)/P.voc*100;add('voc','Tensión en vacío',vOc.toFixed(2)+' V ('+(e>=0?'+':'')+e.toFixed(1)+' %)','± '+c.vocTol+' % de '+P.voc+' V',Math.abs(e)<=c.vocTol?'pass':'fail');}
 }
 const verdict=!rows.length?'INCONCLUSO':rows.some(r=>r.res==='fail')?'FAIL':rows.some(r=>r.res==='inc')?'INCONCLUSO':'PASS';
 return{verdict,rows,stats:{wp,wchg,wl,dur,eta,pMax,vOc,vb,gaps,oor:oor||0}};
}
//VALIDATE-END

//ESTIMATE-BEGIN
const SOC=[[3.0,0],[3.3,3],[3.4,6],[3.5,12],[3.6,25],[3.7,40],[3.8,55],[3.9,68],[4.0,80],[4.1,90],[4.2,100]]; // Li-ion 1S genérica, tensión en reposo → % de carga
function soc(v){if(v<=SOC[0][0])return 0;if(v>=4.2)return 100;let j=1;while(SOC[j][0]<v)j++;const a=SOC[j-1],b=SOC[j];return a[1]+(b[1]-a[1])*(v-a[0])/(b[0]-a[0]);}
// b:{mah,cutV}; v: V batería; i: mA (negativa = descarga); p: mW medios de descarga (>0). Devuelve {st, h?, lo?, hi?}
function estimate(b,v,i,p){
 if(!(i<-2)||!(p>0))return{st:'idle'};
 if(!(b&&b.mah>0))return{st:'nocap'};
 const cut=b.cutV>0?b.cutV:3;
 if(v<=cut)return{st:'cut'};
 const h=b.mah/1000*3.7*(soc(v)-soc(cut))/100*1000/p;
 return{st:'ok',h,lo:h*0.8,hi:h*1.2};}
// V a partir de % de carga (inversa de soc()), para dibujar la caída de tensión proyectada.
function vOf(p){if(p<=0)return SOC[0][0];if(p>=100)return 4.2;let j=1;while(SOC[j][1]<p)j++;const a=SOC[j-1],c=SOC[j];return a[0]+(c[0]-a[0])*(p-a[1])/(c[1]-a[1]);}
// Descarga continua más reciente (hasta 1 h; la corta una muestra cargando a >2 mA o un hueco >30 s). b:{mah,cutV}.
// Con picos de consumo muy breves: optimista = consumo base (mediana), probable = consumo medio, pesimista = consumo máximo sostenido.
// sc = horas hasta el corte por capacidad en cada escenario. h = horas por tendencia de tensión, solo si la caída total supera 8 mV (resolución del INA3221).
// Devuelve {st:'none'|'short'|'cut'|'nocap'|'ok', cut, v, span, po, pr, pp, sc, h, slope, v0, run}
function discharge(log,b){
 const cut=b&&b.cutV>0?b.cutV:3;let run=[];
 for(let j=log.length-1;j>=0;j--){const q=log[j];if(q.S.bat.i>2||(run.length&&run[run.length-1].t-q.t>30))break;run.push(q);}
 run.reverse();if(run.length)run=run.filter(q=>q.t>=run[run.length-1].t-3600);
 const n=run.length;if(!n||run.reduce((a,q)=>a+q.S.bat.i,0)/n>=-2)return{st:'none'};
 const t1=run[n-1].t,span=t1-run[0].t;if(span<60)return{st:'short'};
 const v=run.map(q=>q.S.bat.v).sort((x,y)=>x-y)[n>>1];if(v<=cut)return{st:'cut'};
 const ps=run.map(q=>Math.max(0,-q.S.bat.p)).sort((x,y)=>x-y),po=Math.max(ps[n>>1],0.5),pp=Math.max(ps[n-1],po),pr=Math.min(pp,Math.max(po,ps.reduce((a,x)=>a+x,0)/n));
 const mt=run.reduce((a,q)=>a+q.t,0)/n,mv=run.reduce((a,q)=>a+q.S.bat.v,0)/n;let sxy=0,sxx=0;for(const q of run){sxy+=(q.t-mt)*(q.S.bat.v-mv);sxx+=(q.t-mt)**2;}
 const slope=sxy/sxx,v0=mv+slope*(t1-mt),ht=slope<0&&-slope*span>=0.008&&v0>cut?(v0-cut)/-slope/3600:null;
 let sc=null;if(b&&b.mah>0){const mwh=b.mah*3.7*(soc(v)-soc(cut))/100;sc={opt:mwh/po,prob:mwh/pr,pes:mwh/pp};}
 return{st:sc||ht!=null?'ok':'nocap',cut,v,span,po,pr,pp,sc,h:ht,slope,v0,run};}
//ESTIMATE-END
//CURVES-BEGIN
// Reduce a ≤n puntos promediando cubos de igual tamaño (conserva la forma de series temporales).
function bucket(pts,n){const k=Math.ceil(pts.length/n);if(k<=1)return pts;const o=[];
 for(let j=0;j<pts.length;j+=k){let a=0,b=0,m=0;for(let q=j;q<j+k&&q<pts.length;q++){a+=pts[q][0];b+=pts[q][1];m++;}o.push([a/m,b/m]);}return o;}
// Para nubes de puntos: 1 de cada k, sin promediar (no inventa puntos fuera de la nube).
function stride(pts,n){const k=Math.ceil(pts.length/n);return k<=1?pts:pts.filter((_,j)=>j%k===0);}
// Resistencia interna: pendiente de V frente a I (mA). {st:'few'|'flat'|'noisy'|'ok', r (Ω), v0 (V a I=0), r2, lo, hi}
function rint(pts){const n=pts.length;if(n<20)return{st:'few'};
 let mi=0,mv=0;for(const p of pts){mi+=p[0];mv+=p[1];}mi/=n;mv/=n;
 let sxy=0,sxx=0,syy=0,lo=Infinity,hi=-Infinity;
 for(const p of pts){const a=p[0]-mi,b=p[1]-mv;sxy+=a*b;sxx+=a*a;syy+=b*b;if(p[0]<lo)lo=p[0];if(p[0]>hi)hi=p[0];}
 if(hi-lo<20||!sxx)return{st:'flat'};
 const m=sxy/sxx,r2=syy?sxy*sxy/(sxx*syy):0;
 if(!(m>0)||r2<0.5)return{st:'noisy',r2};
 return{st:'ok',r:m*1000,v0:mv-m*mi,r2,lo,hi};}
// Energía acumulada (Wh) del canal k: integral trapezoidal, ignorando huecos de más de 5 s.
function cumWh(log,k){let e=0;const o=[];for(let j=0;j<log.length;j++){if(j){const a=log[j-1],b=log[j],dt=b.t-a.t;if(dt>=0&&dt<5)e+=(a.S[k].p+b.S[k].p)/2*dt/3600000;}o.push([log[j].t,e]);}return o;}
// Escala Y fija de las gráficas de tiempo. u: [mín, máx] escritos por el usuario; si no valen, la de fábrica d.
function yRange(u,d){return u&&u[0]!==''&&u[1]!==''&&+u[0]<+u[1]?[+u[0],+u[1]]:d;}
// Auto-escala: rango redondeado hacia fuera que contiene v, de al menos minR. null si no hay datos.
function autoRange(v,minR){if(!v.length)return null;let a=v[0],b=v[0];for(const x of v){if(x<a)a=x;if(x>b)b=x;}
 const pos=a>=0,m=(a+b)/2,h=Math.max((b-a)*1.16,minR)/2,e=10**Math.floor(Math.log10(h/2)),f=h/2/e,st=(f<=1?1:f<=2?2:f<=5?5:10)*e,r=x=>+x.toPrecision(12);
 const lo=r(Math.floor((m-h)/st)*st);const l=pos&&lo<0?0:lo;return[l,r(Math.ceil(Math.max(m+h,l+2*h)/st)*st)];}
//CURVES-END
//CSV-BEGIN
function toCSV(log){const t0=log.length?log[0].t:0,K=['panel','bat','load'];
 return '# shunt_ohm=0.1'+(log.length?',t0='+new Date(t0*1000).toISOString():'')+'\nt_ms,'+K.map(k=>k+'_v,'+k+'_ma,'+k+'_mw,'+k+'_st').join(',')+'\n'+
  log.map(h=>[Math.round((h.t-t0)*1000),...K.flatMap(k=>[h.S[k].v.toFixed(3),h.S[k].i.toFixed(1),h.S[k].p.toFixed(1),h.S[k].st||'ok'])].join(',')).join('\n')+'\n';}
// Mismas reglas que parse_csv() de analysis/analyze.py. Devuelve {log, oor}; oor=null si el CSV no trae estado.
// Autocontenida: su código fuente se copia al Worker.
function parseCSV(text){const K=['panel','bat','load'],log=[];let H=null,t0=0,oor=0;
 text.split('\n').forEach((raw,n)=>{const line=raw.trim();if(!line)return;
  if(line[0]==='#'){const m=/\bt0=([^,\s]+)/.exec(line);if(m&&!H)t0=Date.parse(m[1])/1000||0;return;}
  const c=line.split(',').map(x=>x.trim());
  if(c[0]==='t_ms'){if(H)return;H={};c.forEach((x,j)=>H[x]=j);
   const miss=K.flatMap(k=>[k+'_v',k+'_ma',k+'_mw']).filter(x=>!(x in H));if(miss.length)throw new Error('faltan columnas: '+miss.join(', '));return;}
  if(!H)throw new Error('línea '+(n+1)+': datos antes de la cabecera');
  const num=x=>{const v=c[H[x]];if(!v||!isFinite(+v))throw new Error('línea '+(n+1)+': fila no válida');return +v;};
  const q={t:t0+num('t_ms')/1000,S:{}};for(const k of K)q.S[k]={v:num(k+'_v'),i:num(k+'_ma'),p:num(k+'_mw')};
  if(K.some(k=>k+'_st' in H&&c[H[k+'_st']]!=='ok'))oor++;else log.push(q);});
 if(!H)throw new Error('el archivo no tiene la cabecera t_ms,panel_v,…');
 if(!log.length)throw new Error('el archivo no tiene filas válidas');
 return{log,oor:K.some(k=>k+'_st' in H)?oor:null};}
//CSV-END
/* ---------- ajustes y presets (solo en este navegador) ---------- */
const CRIT0={eff:false,effMode:'abs',effMin:85,effK:0.9,cut:false,cutV:4.2,cutTol:0.05,idle:false,idleMa:2,stab:false,pmax:false,pPct:70,voc:false,vocTol:10};
const BUILTIN={
 cn3791:{name:'CN3791 · MPPT, Li-ion 1S',crit:{eff:true,effMode:'abs',effMin:85,cut:true,idle:true,stab:true}},
 tp4056:{name:'TP4056 · lineal, Li-ion 1S',crit:{eff:true,effMode:'lin',effK:0.9,cut:true,idle:true,stab:true}},
 panel:{name:'Panel solo',crit:{pmax:true,voc:true,stab:true}},
 custom:{name:'Personalizado',crit:{}}};
const store={get:(k,d)=>{try{return JSON.parse(localStorage.getItem(k))||d;}catch(e){return d;}},set:(k,v)=>{try{localStorage.setItem(k,JSON.stringify(v));}catch(e){}}};
let cfg=store.get('sck.cfg',null)||{preset:'cn3791',test:'',panel:{voc:'',isc:'',vmp:'',imp:'',pnom:''},irr:false,crit:{...CRIT0,...BUILTIN.cn3791.crit}};
cfg.bat=cfg.bat||{mah:'',cutV:3};
let users=store.get('sck.presets',{});
const allPresets=()=>({...BUILTIN,...Object.fromEntries(Object.entries(users).map(([k,v])=>['u:'+k,v]))});
function getK(path){return path.split('.').reduce((o,k)=>o&&o[k],cfg);}
function setK(path,val){const a=path.split('.'),l=a.pop();let o=cfg;for(const k of a)o=o[k];o[l]=val;}
function fillForm(){document.querySelectorAll('[data-k]').forEach(e=>{const v=getK(e.dataset.k);if(e.type==='checkbox')e.checked=!!v;else e.value=v==null?'':v;});
 $('pre').innerHTML=Object.entries(allPresets()).map(([k,p])=>`<option value="${k}">${p.name.replace(/</g,'&lt;')}</option>`).join('');$('pre').value=cfg.preset;}
document.addEventListener('input',e=>{const k=e.target.dataset&&e.target.dataset.k;if(!k)return;
 setK(k,e.target.type==='checkbox'?e.target.checked:e.target.type==='number'?(e.target.value===''?'':+e.target.value):e.target.value);
 if(k.startsWith('panel.')){delete YC.top;store.set('sck.y',YC);}
 store.set('sck.cfg',cfg);renderValidation();renderEst();});
$('pre').onchange=()=>{const p=allPresets()[$('pre').value];cfg.preset=$('pre').value;cfg.crit={...CRIT0,...p.crit};if(p.panel)cfg.panel={...p.panel};store.set('sck.cfg',cfg);fillForm();renderValidation();};
$('bSave').onclick=()=>{const name=(cfg.test||'').trim();
 if(!name){$('msg').textContent='Escribe un nombre de ensayo y vuelve a guardar: ese nombre será el del preset.';document.querySelector('[data-k=test]').focus();return;}
 users[name]={name,crit:{...cfg.crit},panel:{...cfg.panel}};store.set('sck.presets',users);cfg.preset='u:'+name;store.set('sck.cfg',cfg);fillForm();$('msg').textContent='Preset «'+name+'» guardado.';};
$('bDel').onclick=()=>{const k=$('pre').value;if(k.slice(0,2)!=='u:'){$('msg').textContent='Solo se pueden eliminar tus propios presets.';return;}
 delete users[k.slice(2)];store.set('sck.presets',users);cfg.preset='custom';store.set('sck.cfg',cfg);fillForm();$('msg').textContent='Preset eliminado.';};

/* ---------- sesión ---------- */
let file=null,log=[],E={},okc=0,failc=0,oor=0,prev=null,cur=null,tDiag=0,view='live';
// Datos que muestran curvas y validación: el archivo importado o la sesión en vivo.
const data=()=>file?file.log:log;
function resetE(){E={ep:0,eo:0};K.forEach(k=>E[k]={mwh:0,mah:0,pk:0});}
function resetSession(){log=[];oor=0;prev=null;resetE();renderEnergy();}
function renderEnergy(){$('en').innerHTML=K.map(k=>`<tr><th scope="row" style="color:${COL[k]};font-weight:700">${NAME[k]}</th><td>${fmt(E[k].mwh/1000,4)}</td><td>${fmt(E[k].mah/1000,4)}</td><td>${fmt(E[k].pk,1)}</td></tr>`).join('')+
 `<tr><th scope="row">Eficiencia acumulada</th><td colspan=3>${E.ep>0.5?fmt(E.eo/E.ep*100,1)+' %':'--'} <small class="note">solo sin aporte de la batería</small></td></tr>`;}
// Solo escribe si cambia: así los lectores de pantalla no repiten anuncios.
function setText(el,t){if(el.textContent!==t)el.textContent=t;}
function setHTML(el,h){if(el.innerHTML!==h)el.innerHTML=h;}
$('chs').innerHTML=K.map(k=>`<div class="ch"><i style="background:${COL[k]}"></i><h3 style="color:${COL[k]}">${NAME[k]}<span id="${k}_s"></span></h3>
 <div class="nums"><div><span id="${k}_p">--</span><small>mW</small></div><div><span id="${k}_v">--</span><small>V</small></div><div><span id="${k}_i">--</span><small>mA</small></div></div></div>`).join('');
$('mm').innerHTML=K.map(k=>`<tr><th scope="row">${NAME[k]}</th><td><input type="number" step="0.001" id="mv_${k}" aria-label="${NAME[k]} multímetro V"></td><td id="kv_${k}">--</td><td id="ev_${k}">--</td>
 <td><input type="number" step="0.1" id="mi_${k}" aria-label="${NAME[k]} multímetro mA"></td><td id="ki_${k}">--</td><td id="ei_${k}">--</td></tr>`).join('');
function errCell(id,kit,mult,lowRef){const e=$(id);if(mult===''||mult==null||isNaN(mult)||kit==null){e.textContent='--';e.className='';return;}
 if(Math.abs(mult)<lowRef){e.textContent='usa ≥ '+lowRef;e.className='chip inc';return;}
 const p=(kit-mult)/mult*100;e.textContent=(p>=0?'+':'')+p.toFixed(1)+' %';e.className='chip '+(Math.abs(p)<=2?'pass':'fail');}
function renderMM(){for(const k of K){const s=cur&&cur[k];$('kv_'+k).textContent=s?fmt(s.v,3):'--';$('ki_'+k).textContent=s?fmt(s.i,1):'--';
 errCell('ev_'+k,s&&s.v,$('mv_'+k).value===''?'':+$('mv_'+k).value,0.5);errCell('ei_'+k,s&&s.i,$('mi_'+k).value===''?'':+$('mi_'+k).value,20);}}
document.addEventListener('input',e=>{if(e.target.id&&/^m[vi]_/.test(e.target.id))renderMM();});

/* ---------- lectura en vivo ---------- */
function offline(k,msg){['p','v','i'].forEach(s=>$(k+'_'+s).textContent='--');$(k+'_s').textContent=msg;$(k+'_s').className='bad';}
async function tick(){
 try{
  const r=await fetch('/api/readings',{cache:'no-store'});if(!r.ok)throw 0;const d=await r.json();okc++;
  const stale=d.age_ms>1500,now=Date.now()/1000;
  $('cs').className='link ok';setText($('cs').children[1],'conectado');$('up').textContent='encendido hace '+new Date(d.t_ms).toISOString().substr(11,8);
  const S={};let all=true,anyOor=false;
  for(const k of K){const c=d[k];
   if(c.status==='unavailable'||stale){all=false;offline(k,stale&&c.status!=='unavailable'?'datos desactualizados':'sin lectura');continue;}
   S[k]={v:c.voltage_v,i:c.current_ma,p:c.power_mw,st:c.status};if(c.status!=='ok')anyOor=true;
   $(k+'_p').textContent=fmt(c.power_mw,1);$(k+'_v').textContent=fmt(c.voltage_v,3);$(k+'_i').textContent=fmt(c.current_ma,1);
   $(k+'_s').textContent=c.status!=='ok'?'fuera de rango':k==='bat'?(c.current_ma>1?'cargando':c.current_ma<-1?'descargando':'en reposo'):'';
   $(k+'_s').className=c.status!=='ok'?'bad':'';}
  cur=all?S:null;renderMM();
  if(all){
   if(anyOor)oor++;
   log.push({t:now,S});if(log.length>LIM)log.splice(0,1000);
   if(prev&&now-prev.t<5){const dt=now-prev.t;for(const k of K){const p=(S[k].p+prev.S[k].p)/2,i=(S[k].i+prev.S[k].i)/2;
     E[k].mwh+=p*dt/3600;E[k].mah+=i*dt/3600;E[k].pk=Math.max(E[k].pk,S[k].p);}
     if(solo(S)&&solo(prev.S)){E.ep+=(S.panel.p+prev.S.panel.p)/2*dt/3600;E.eo+=(Math.max(S.bat.p,0)+Math.max(prev.S.bat.p,0)+S.load.p+prev.S.load.p)/2*dt/3600;}}
   prev={t:now,S};renderEnergy();renderSplit(S);renderEst();$('diag').style.display='none';
   if(view==='curves'&&!paused&&!file)redraw();
  }else{renderSplit(null);if(now-tDiag>5){diag();tDiag=now;}}
 }catch(e){failc++;$('cs').className='link';setText($('cs').children[1],'sin conexión');}
}
function dur(h){if(h>999)return'más de 999 h';const m=Math.round(h*60);return m<1?'menos de 1 min':m<60?m+' min':Math.floor(m/60)+' h '+(m%60)+' min';}
function renderEst(){
 const el=$('est');if(!cur){setHTML(el,'');return;}
 const now=Date.now()/1000;let n=0,si=0,sp=0;
 for(let j=log.length-1;j>=0&&log[j].t>now-30;j--){n++;si+=log[j].S.bat.i;sp+=log[j].S.bat.p;}
 const r=n?estimate(cfg.bat,cur.bat.v,si/n,-sp/n):{st:'idle'};
 const T={idle:'',nocap:'La batería se está descargando. Anota su capacidad en Ajustes para estimar cuánto durará.',cut:'La batería ya está en o bajo la tensión de corte del BMS.'};
 setHTML(el,r.st==='ok'?`<div class="est"><b>La batería se descarga a ${fmt(-sp/n,0)} mW.</b> Tiempo estimado hasta el corte del BMS (${fmt(cfg.bat.cutV>0?cfg.bat.cutV:3,2)} V): <b>${dur(r.h)}</b> <span class="note">(entre ${dur(r.lo)} y ${dur(r.hi)}, a este ritmo)</span></div>`
  :T[r.st]?`<div class="est">${T[r.st]}</div>`:'');}
function renderSplit(S){
 const sp=$('split'),cap=$('cap');
 if(!S){sp.innerHTML='<div class="none">Sin lecturas del sensor</div>';cap.textContent='';return;}
 const pp=S.panel.p;
 if(pp<=50){sp.innerHTML='<div class="none">El panel entrega menos de 50 mW: no hay potencia que repartir.</div>';
  cap.innerHTML=S.bat.p<-50?'La batería está alimentando la carga con <b>'+fmt(-S.bat.p,0)+' mW</b>.':'';return;}
 if(!solo(S)){sp.innerHTML='<div class="none">La batería también aporta: no se puede repartir la potencia del panel.</div>';
  cap.innerHTML='Panel <b>'+fmt(pp,0)+' mW</b> + batería <b>'+fmt(Math.max(-S.bat.p,0),0)+' mW</b> · carga <b>'+fmt(S.load.p,0)+' mW</b>';return;}
 const b=Math.max(S.bat.p,0),l=Math.max(S.load.p,0),x=Math.max(pp-b-l,0),t=b+l+x,w=v=>(v/t*100);
 const seg=(cl,n,v)=>v>0?`<div class="${cl}" style="width:${w(v)}%">${w(v)>16?n+' '+fmt(w(v),0)+' %':''}</div>`:'';
 sp.innerHTML=seg('b','Batería',b)+seg('l','Carga',l)+seg('x','Pérdida',x);
 cap.innerHTML='El panel entrega <b>'+fmt(pp,0)+' mW</b> · eficiencia ahora <b>'+fmt((b+l)/pp*100,1)+' %</b> · pérdida <b>'+fmt(x,0)+' mW</b>';
}
async function diag(){
 try{const d=await(await fetch('/api/diag',{cache:'no-store'})).json(),e=$('diag');e.style.display='block';
  setHTML(e,'<b>INA3221 no detectado.</b> Bus I2C: '+(d.scan.length?'responden '+d.scan.map(a=>'0x'+a.toString(16)).join(', '):'no responde ningún dispositivo')+
   (d.id?' · ID leído 0x'+d.id.toString(16)+' (esperado 0x5449)':'')+'. Revisa 3V3, GND común, SDA→GPIO4 y SCL→GPIO5.');}catch(e){}
}

/* ---------- gráficas ---------- */
function nice(r){const e=Math.pow(10,Math.floor(Math.log10(r))),f=r/e;return(f<=1?1:f<=2?2:f<=5?5:10)*e;}
function ext(series,ax){let a=Infinity,b=-Infinity;for(const s of series)for(const p of s.pts){if(p[ax]<a)a=p[ax];if(p[ax]>b)b=p[ax];}return a===Infinity?[0,1]:[a,b];}
function plot(cv,o){
 const dpr=devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;if(!W)return;cv.width=W*dpr;cv.height=H*dpr;
 const c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.font='11px '+getComputedStyle(document.body).fontFamily;c.fillStyle='#fff';c.fillRect(0,0,W,H);
 let[x0,x1]=o.xr||ext(o.series,0),[y0,y1]=o.yr||ext(o.series,1);
 const mr=o.minR||1;if(y1-y0<mr){const m=(y0+y1)/2;y0=m-mr/2;y1=m+mr/2;}if(x1-x0<1)x1=x0+1;
 if(!o.yr){const p=(y1-y0)*.08;y0-=p;y1+=p;if(o.y0&&y0<0&&ext(o.series,1)[0]>=0)y0=0;}
 const G=o.gap==null?3:o.gap,st=nice((y1-y0)/4),yl=Math.ceil(y0/st)*st,L=48,R=8,T=8,B=20,X=v=>L+(v-x0)/(x1-x0)*(W-L-R),Y=v=>H-B-(v-y0)/(y1-y0)*(H-B-T);cv._g={L,R,W,x0,x1};
 c.fillStyle='#566574';c.strokeStyle='#dfe5e3';c.lineWidth=1;c.textAlign='right';
 const dec=Math.max(0,-Math.floor(Math.log10(st)+1e-9));
 for(let v=yl;v<=y1+st*1e-6;v+=st){const y=Math.round(Y(v))+.5;c.beginPath();c.moveTo(L,y);c.lineTo(W-R,y);c.stroke();c.fillText(v.toFixed(dec),L-5,y+4);}
 const xs=nice((x1-x0)/5);
 for(let v=Math.ceil(x0/xs)*xs;v<=x1+1e-9;v+=xs){const x=Math.round(X(v))+.5;c.beginPath();c.moveTo(x,T);c.lineTo(x,H-B);c.stroke();c.textAlign=x>W-22?'right':'center';c.fillText(o.xf?o.xf(v):v.toFixed(0),x,H-5);}
 c.strokeStyle='#101c2c';c.beginPath();c.moveTo(L+.5,T);c.lineTo(L+.5,H-B+.5);c.lineTo(W-R,H-B+.5);c.stroke();
 c.setLineDash([5,4]);for(const l of o.marks||[]){if(l.x!=null?(X(l.x)<L||X(l.x)>W-R):(Y(l.y)<T||Y(l.y)>H-B))continue;c.strokeStyle=l.c;c.beginPath();
  if(l.x!=null){const x=X(l.x);c.moveTo(x,T);c.lineTo(x,H-B);}else{const y=Y(l.y);c.moveTo(L,y);c.lineTo(W-R,y);}c.stroke();}c.setLineDash([]);
 c.save();c.beginPath();c.rect(L,T-2,W-R-L,H-B-T+4);c.clip();
 for(const s of o.series){c.strokeStyle=s.c;c.fillStyle=s.c;
  if(s.dots){for(const p of s.pts){c.globalAlpha=p[2]==null?.45:.15+.75*p[2];c.beginPath();c.arc(X(p[0]),Y(p[1]),2.4,0,6.3);c.fill();}c.globalAlpha=1;}
  else{c.lineWidth=2;c.setLineDash(s.dash||[]);c.beginPath();let pen=false,lx=null;for(const p of s.pts){if(lx!=null&&p[0]-lx>G)pen=false;lx=p[0];const x=X(p[0]),y=Y(p[1]);pen?c.lineTo(x,y):c.moveTo(x,y);pen=true;}c.stroke();c.setLineDash([]);}}
 c.restore();
 if(o.title){c.fillStyle='#101c2c';c.textAlign='left';c.fillText(o.title,L+6,T+10);}
 if(o.ring){const x=X(o.ring[0]),y=Y(o.ring[1]);c.strokeStyle='#101c2c';c.lineWidth=2;c.beginPath();c.arc(x,y,7,0,6.3);c.stroke();}
}
const tf=v=>v===0?(file?'fin':'ahora'):Math.abs(v)>=120?Math.round(v/60)+' min':Math.round(v)+' s';
let paused=null,since=0,curAbs=null,tSec=0,rq=0;const U={p:'mW',i:'mA',v:'V'},mg=k=>$('mag_'+k).value;
$('tcs').innerHTML=K.map(k=>`<div class="row"><h3 style="color:${COL[k]};margin:0">${NAME[k]}</h3><select id="mag_${k}" aria-label="Magnitud de ${NAME[k]}"><option value="p">Potencia (mW)</option><option value="v">Tensión (V)</option><option value="i">Corriente (mA)</option></select><label>mín <input type="number" step="any" id="y0_${k}" aria-label="Mínimo del eje de ${NAME[k]}"></label><label>máx <input type="number" step="any" id="y1_${k}" aria-label="Máximo del eje de ${NAME[k]}"></label></div><canvas class="cv" id="cvT_${k}" tabindex="0" role="img" aria-label="Gráfica de ${NAME[k]} en el tiempo"></canvas>`).join('');
const nowT=()=>file?file.end:paused||Date.now()/1000,from=()=>file?-Infinity:since;
// Rangos de fábrica por canal y magnitud; la batería admite negativos (descarga).
const YDEF={panel:{p:[0,8000],v:[0,8],i:[0,1500]},bat:{p:[-8000,8000],v:[0,5],i:[-1500,1500]},load:{p:[0,8000],v:[0,6],i:[0,1500]}};
const YC=store.get('sck.y',{}),yr=k=>yRange(YC[k+'.'+mg(k)],YDEF[k][mg(k)]);
function fillY(){$('auto').checked=!!YC.auto;for(const k of K){const r=yr(k);[0,1].forEach(n=>$('y'+n+'_'+k).value=r[n]);}}
fillY();
function ctx(){const now=nowT(),w=+$('win').value,src=data().filter(h=>h.t>=from()&&h.t<=now&&(!w||h.t>=now-w));
 return{now,w,src,span:w||Math.max(now-(src.length?src[0].t:now),10)};}
function drawT(){
 const{now,src,span}=ctx();
 for(const k of K){const cv=$('cvT_'+k),m=mg(k),W=cv.clientWidth||600,marks=[{y:0,c:'#8c99a4'}];
  if(curAbs!=null)marks.push({x:curAbs-now,c:'#101c2c'});
  const pts=bucket(src.map(h=>[h.t-now,h.S[k][m]]),W),r=YC.auto&&autoRange(pts.map(q=>q[1]),{p:10,i:2,v:0.1}[m]);
  if(r){YC[k+'.'+m]=r;$('y0_'+k).value=r[0];$('y1_'+k).value=r[1];}
  plot(cv,{xr:[-span,0],xf:tf,yr:yr(k),minR:1e-9,gap:Math.max(3,3*span/W),marks,series:[{c:COL[k],pts}]});}}
// Las gráficas lentas (panel, batería, energía, eficiencia) se repintan como mucho cada 2 s, salvo que se fuerce.
function drawCurves(full){drawT();if(!full&&Date.now()-tSec<2000)return;tSec=Date.now();drawRest();}
function drawRest(){
 const{now,w,src,span}=ctx(),W=$('cvIV').clientWidth||300,age=h=>(h.t-src[0].t)/Math.max(now-src[0].t,1),l=src[src.length-1];
 if(l)for(const k of K)$('cvT_'+k).setAttribute('aria-label','Gráfica de '+NAME[k]+' en el tiempo. Último valor: '+fmt(l.S[k][mg(k)],mg(k)==='v'?3:1)+' '+U[mg(k)]);
 const pv=stride(src.map(h=>[h.S.panel.v,h.S.panel.i,age(h)]),400),pw=stride(src.map(h=>[h.S.panel.v,h.S.panel.p,age(h)]),400);
 let mp=null;for(const h of src)if(!mp||h.S.panel.p>mp.p)mp={p:h.S.panel.p,v:h.S.panel.v,i:h.S.panel.i};
 const P=cfg.panel,mi=[],mp2=[];
 if(has(P.voc)){mi.push({x:P.voc,c:'#566574'});mp2.push({x:P.voc,c:'#566574'});}
 if(has(P.vmp)){mi.push({x:P.vmp,c:'#17703f'});mp2.push({x:P.vmp,c:'#17703f'});}
 if(has(P.isc))mi.push({y:P.isc,c:'#566574'});
 const pn=has(P.pnom)?P.pnom*1000:(has(P.vmp)&&has(P.imp)?P.vmp*P.imp:null);if(pn)mp2.push({y:pn,c:'#17703f'});
 // Curvas del panel: ambos ejes parten de 0. Tope: datos de la placa (o el de fábrica); con auto-escala, lo medido.
 if(YC.auto&&pv.length){const t=(pts,a)=>autoRange([0,...pts.map(q=>q[a])],1)[1];YC.top={v:t(pv,0),i:t(pv,1),p:t(pw,1)};}
 const F=YC.top||{},D=YDEF.panel,top=(f,plate,def)=>f||(has(plate)?plate*1.1:def),xr=[0,top(F.v,P.voc,D.v[1])];
 plot($('cvIV'),{title:'Corriente (mA) / tensión (V)',xr,yr:[0,top(F.i,P.isc,D.i[1])],xf:v=>+v.toFixed(1)+' V',marks:mi,series:[{c:COL.panel,dots:true,pts:pv}],ring:mp&&[mp.v,mp.i]});
 plot($('cvPV'),{title:'Potencia (mW) / tensión (V)',xr,yr:[0,top(F.p,pn,D.p[1])],xf:v=>+v.toFixed(1)+' V',marks:mp2,series:[{c:COL.panel,dots:true,pts:pw}],ring:mp&&[mp.v,mp.p]});
 $('mpp').textContent=mp&&mp.p>1?'Máxima potencia medida: '+fmt(mp.p,0)+' mW a '+fmt(mp.v,2)+' V y '+fmt(mp.i,0)+' mA'+(pn?' · nominal '+fmt(pn,0)+' mW ('+fmt(mp.p/pn*100,0)+' %)':'')+'. Las líneas punteadas son los datos de la placa.':'Varía la carga del panel para recorrer la curva. Cada punto es una lectura de esta sesión.';
 const ep=[];for(const h of src)if(solo(h.S))ep.push([h.t-now,(Math.max(h.S.bat.p,0)+h.S.load.p)/h.S.panel.p*100]);
 plot($('cvE'),{xr:[-span,0],xf:tf,minR:100,y0:1,yr:[0,ep.reduce((m,p)=>Math.max(m,p[1]),100)*1.05],gap:Math.max(3,3*span/W),series:[{c:'#17703f',pts:bucket(ep,W)}],marks:[{y:100,c:'#c4ced4'}]});
 drawBat(now,w,src,span,W);
}
function renderDis(){
 const r=discharge(data().filter(h=>h.t>=from()),cfg.bat),el=$('dis'),cv=$('cvD');
 const T={none:'La batería no se está descargando (corriente media mayor que −2 mA). Conecta una carga y vuelve a pulsar.',short:'Hace falta al menos 1 min de descarga continua. Espera un poco y vuelve a pulsar.',cut:'La batería ya está en o bajo la tensión de corte del BMS.'};
 if(T[r.st]){cv.style.display='none';setText(el,T[r.st]);return;}
 let h=`<div class="est"><b>Descarga de ${dur(r.span/3600)}: consumo base ${fmt(r.po,0)} mW, medio ${fmt(r.pr,0)} mW, pico ${fmt(r.pp,0)} mW.</b> `;
 h+=r.sc?`Tiempo hasta el corte del BMS (${fmt(r.cut,2)} V): <b>optimista ${dur(r.sc.opt)}</b> (solo el consumo base), <b>probable ${dur(r.sc.prob)}</b> (consumo medio, con los picos) y <b>pesimista ${dur(r.sc.pes)}</b> (el consumo máximo sostenido).`:'Anota la capacidad en Ajustes para proyectar los tres escenarios.';
 if(r.h!=null)h+=` Por tendencia de la tensión (${fmt(-r.slope*60000,1)} mV/min): ${dur(r.h)}.`;
 setHTML(el,h+' <span class="note">En la gráfica: optimista a rayas largas (verde), probable continua (azul), pesimista a puntos (rojo). Orientativo: curva genérica de Li-ion 1S y consumos medidos en esta sesión.</span></div>');
 if(!r.sc&&r.h==null){cv.style.display='none';return;}
 const now=nowT(),ser=[{c:COL.bat,pts:r.run.map(q=>[q.t-now,q.S.bat.v])}];let x1;
 if(r.sc){x1=Math.min(r.sc.opt,4*r.sc.prob)*3600;const s0=soc(r.v),s1=soc(r.cut);
  const proj=(hh,c,d)=>{const tm=Math.min(hh*3600,x1),pts=[];for(let k=0;k<=24;k++){const t=tm*k/24;pts.push([t,vOf(s0-(s0-s1)*t/(hh*3600))]);}return{c,dash:d,pts};};
  ser.push(proj(r.sc.opt,'#17703f',[10,5]),proj(r.sc.prob,COL.bat,[]),proj(r.sc.pes,'#bf2229',[2,4]));
 }else{x1=r.h*3600;const pts=[];for(let k=0;k<=20;k++)pts.push([x1*k/20,r.v0+r.slope*x1*k/20]);ser.push({c:COL.bat,dash:[6,4],pts});}
 const df=v=>v===0?tf(0):(v>0?'+':'')+(Math.abs(v)>=7200?(v/3600).toFixed(1)+' h':tf(v));
 cv.style.display='';
 plot(cv,{xr:[r.run[0].t-now,x1],xf:df,minR:0.1,gap:Infinity,series:ser,marks:[{y:r.cut,c:'#a3246b'}]});
}
$('bDis').onclick=renderDis;
function drawBat(now,w,src,span,W){
 const ip=src.map(h=>[h.S.bat.i,h.S.bat.v]),r=rint(ip),ser=[{c:COL.bat,dots:true,pts:stride(ip,400)}];
 if(r.st==='ok')ser.push({c:'#101c2c',pts:[[r.lo,r.v0+r.r/1000*r.lo],[r.hi,r.v0+r.r/1000*r.hi]]});
 plot($('cvR'),{xf:v=>Math.round(v*10)/10+' mA',minR:0.05,gap:Infinity,series:ser});
 const T={few:'Faltan datos: se necesitan al menos 20 lecturas en la ventana.',flat:'La corriente de la batería casi no varía (menos de 20 mA de rango). Cambia la carga para poder medir la resistencia interna.',noisy:'La tensión no sigue una recta frente a la corriente (R² '+fmt(r.r2,2)+'): la deriva de carga o el ruido dominan. Prueba con escalones de carga más marcados.'};
 setText($('rint'),r.st==='ok'?'Resistencia interna ≈ '+fmt(r.r,2)+' Ω · tensión en vacío ≈ '+fmt(r.v0,2)+' V (R² '+fmt(r.r2,2)+'). Orientativa: supone que la carga de la batería casi no cambia durante la medida.':T[r.st]);
 const full=data().filter(h=>h.t>=from()&&h.t<=now);
 plot($('cvW'),{xr:[-span,0],xf:tf,minR:0.001,gap:Math.max(3,3*span/W),marks:[{y:0,c:'#8c99a4'}],series:K.map(k=>({c:COL[k],dash:DASH[k],pts:bucket(cumWh(full,k).filter(q=>!w||q[0]>=now-w).map(q=>[q[0]-now,q[1]]),W)}))});
}
const redraw=()=>rq||(rq=requestAnimationFrame(()=>{rq=0;drawCurves();}));
// Cursor: lee los valores de la muestra más cercana (ratón, toque o flechas del teclado).
function setCursor(abs){const{now,src}=ctx();let b=null;for(const h of src)if(!b||Math.abs(h.t-abs)<Math.abs(b.t-abs))b=h;
 curAbs=b&&b.t;setText($('tip'),b?tf(b.t-now)+' · '+K.map(k=>NAME[k]+' '+fmt(b.S[k][mg(k)],mg(k)==='v'?3:1)+' '+U[mg(k)]).join(' · '):'Sin datos en la ventana.');drawT();}
for(const k of K){const cv=$('cvT_'+k);
 const atX=e=>{const g=cv._g;if(!g)return;const px=Math.min(Math.max(e.clientX-cv.getBoundingClientRect().left,g.L),g.W-g.R);setCursor(nowT()+g.x0+(px-g.L)/(g.W-g.L-g.R)*(g.x1-g.x0));};
 cv.addEventListener('pointermove',atX);cv.addEventListener('pointerdown',atX);
 cv.addEventListener('pointerleave',e=>{if(e.pointerType==='mouse'){curAbs=null;drawT();}});
 cv.addEventListener('keydown',e=>{const d={ArrowLeft:-1,ArrowRight:1}[e.key];if(!d)return;e.preventDefault();const{now,span}=ctx();setCursor((curAbs==null?now:curAbs)+d*span/50);});}
$('bPause').onclick=()=>{paused=paused?null:Date.now()/1000;$('bPause').textContent=paused?'Reanudar':'Pausar';$('bPause').setAttribute('aria-pressed',!!paused);drawCurves(true);};
document.addEventListener('change',e=>{const id=e.target.id||'',k=id.slice(id.indexOf('_')+1);
 if(id==='auto')YC.auto=e.target.checked;else if(/^y[01]_/.test(id))YC[k+'.'+mg(k)]=[$('y0_'+k).value,$('y1_'+k).value];else if(!id.startsWith('mag_'))return;
 store.set('sck.y',YC);fillY();drawCurves(true);});
// Los límites nunca se bloquean: al escribir uno, se quita la auto-escala (si no, el siguiente repintado lo pisaría).
document.addEventListener('input',e=>{if(YC.auto&&/^y[01]_/.test(e.target.id||'')){YC.auto=false;$('auto').checked=false;store.set('sck.y',YC);}});
const PNG=[['cvT_panel','Panel'],['cvT_bat','Batería'],['cvT_load','Carga'],['cvIV','I-V panel'],['cvPV','P-V panel'],['cvD','Descarga'],['cvR','V-I batería'],['cvW','Energía'],['cvE','Eficiencia']];
$('png').innerHTML=PNG.map(([id,n])=>`<button type="button" class="b s" data-png="${id}">${n}</button>`).join('');
$('png').onclick=e=>{const id=e.target.dataset.png;if(!id)return;if(!$(id)._g){setText($('pngm'),'Esa gráfica aún no tiene datos.');return;}setText($('pngm'),'');
 $(id).toBlob(b=>{const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=id+'_'+stamp()+'.png';a.click();});};
// Las curvas vuelven a empezar desde ahora; el registro de la sesión no se toca.
$('bNew').onclick=()=>{since=Date.now()/1000;curAbs=null;if(paused)$('bPause').onclick();$('dis').innerHTML='';$('cvD').style.display='none';drawCurves(true);};
$('win').onchange=()=>drawCurves(true);addEventListener('resize',()=>{if(view==='curves')drawCurves(true);});

/* ---------- validación e informe ---------- */
let lastRes=null;
function renderValidation(){
 const r=lastRes=validate(data(),cfg,file?file.oor:oor),cls={PASS:'v-pass',FAIL:'v-fail',INCONCLUSO:'v-inc'}[r.verdict];
 $('verdict').innerHTML=`<div class="verdict ${cls}">${r.verdict}<small>${cfg.test?cfg.test.replace(/</g,'&lt;'):'sin nombre de ensayo'}</small></div>`;
 const T={pass:'Cumple',fail:'No cumple',inc:'Sin datos suficientes'};
 $('vrows').innerHTML=r.rows.length?r.rows.map(x=>`<tr><th scope="row">${x.label}</th><td>${x.measured}</td><td>${x.limit}</td><td><span class="chip ${x.res}">${T[x.res]}</span>${x.note?'<br><small class="note">'+x.note+'</small>':''}</td></tr>`).join(''):'<tr><td colspan=4>Activa al menos un criterio.</td></tr>';
 $('vstat').textContent=Math.round(r.stats.dur)+' s de datos · '+fmt(r.stats.wp/1000,3)+' Wh del panel';
 $('rows').textContent=log.length+' muestras';
}
$('bRep').onclick=()=>{const rep={fecha:new Date().toISOString(),archivo:file?file.name:null,ensayo:cfg.test,preset:cfg.preset,panel:cfg.panel,sol_fuerte:cfg.irr,criterios:cfg.crit,veredicto:lastRes.verdict,filas:lastRes.rows,medidas:lastRes.stats,graficas:Object.fromEntries(PNG.filter(([id])=>$(id)._g).map(([id])=>[id,$(id).toDataURL('image/png')]))};
 dl('informe_'+stamp()+'.json',JSON.stringify(rep,null,1),'application/json');};
$('bDl').onclick=$('bDl2').onclick=()=>{if(!log.length){setText($('impm'),'Aún no hay muestras que descargar.');return;}
 setText($('impm'),'');dl('solar_'+stamp()+'.csv',toCSV(log),'text/csv');};
$('bClr').onclick=()=>{resetSession();renderValidation();if(view==='curves')drawCurves(true);};
$('bE').onclick=()=>{resetE();renderEnergy();};
const stamp=()=>new Date().toISOString().replace(/[:.]/g,'-');
function dl(name,text,type){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type}));a.download=name;a.click();}

/* ---------- importación de CSV (se lee en un Worker para no congelar la página) ---------- */
const WSRC=parseCSV.toString()+';onmessage=async e=>{try{postMessage(parseCSV(await e.data.text()));}catch(x){postMessage({err:x.message});}}';
let winLive=null;
function setFile(f){
 if(f&&!file)winLive=$('win').value;
 if(f&&paused)$('bPause').onclick();
 $('win').value=f?'0':winLive;file=f;curAbs=null;
 $('bPause').disabled=$('bNew').disabled=!!f;
 $('fbar').style.display=f?'':'none';
 setText($('fname'),f?'Viendo el archivo '+f.name+' · '+f.log.length+' muestras'+(f.oor?' · '+f.oor+' fuera de rango descartadas':'')+(f.oor===null?' · sin estado: estabilidad no verificable':'')+'. «En vivo» sigue mostrando la placa.':'');
 $('dis').innerHTML='';$('cvD').style.display='none';
 if(view==='curves')drawCurves(true);renderValidation();}
function importCSV(f){
 if(f.size>20e6){setText($('impm'),'El archivo supera 20 MB.');return;}
 setText($('impm'),'Leyendo…');
 const url=URL.createObjectURL(new Blob([WSRC],{type:'text/javascript'})),w=new Worker(url);
 const end=msg=>{setText($('impm'),msg);w.terminate();URL.revokeObjectURL(url);};
 w.onmessage=e=>{const r=e.data;if(r.err){end('No se pudo importar: '+r.err);return;}
  end('');setFile({name:f.name,log:r.log,oor:r.oor,end:r.log.reduce((m,q)=>Math.max(m,q.t),-Infinity)});};
 w.onerror=()=>end('No se pudo leer el archivo.');
 w.postMessage(f);}
$('bImp').onclick=()=>$('fImp').click();
$('fImp').onchange=()=>{const f=$('fImp').files[0];$('fImp').value='';if(f)importCSV(f);};
$('bLive').onclick=()=>setFile(null);

/* ---------- registro en la flash de la placa ---------- */
let rec=null;
function renderRec(){
 const b=$('bRec');b.disabled=!rec||!rec.mounted;
 $('recDot').hidden=!(rec&&rec.logging);
 b.textContent=rec&&rec.logging?'Detener grabación':'Iniciar grabación';
 $('recIv').disabled=!!(rec&&rec.logging);
 if(!rec){setText($('recSt'),'Sin respuesta de la placa.');return;}
 if(rec.logging)$('recIv').value=rec.interval_ms;
 const h=rec.free/16*$('recIv').value/3.6e6;
 setText($('recSt'),(rec.error?rec.error+'. ':'')+(rec.logging?'Grabando: '+rec.rows+' muestras.':'Detenida.')+
  ' Libre '+fmt(rec.free/1048576,1)+' de '+fmt(rec.total/1048576,1)+' MB (unas '+(h<48?fmt(h,0)+' h':fmt(h/24,0)+' días')+' a este intervalo).');}
async function api(url,opt){const r=await fetch(url,Object.assign({cache:'no-store'},opt));if(!r.ok)throw 0;return r.json();}
async function recPoll(){try{rec=await api('/api/log');}catch(e){rec=null;}renderRec();}
async function listFiles(){
 try{const l=(await api('/api/log/files')).sort((a,b)=>b.t0-a.t0);
  $('files').innerHTML=l.length?l.map(x=>`<div class="row"><span>${new Date(x.t0*1000).toLocaleString()} · ${x.rows} muestras</span><a href="/api/log/get?f=${+x.t0}.bin" download>Descargar CSV</a><button type="button" class="b s" data-f="${+x.t0}">Ver en Curvas</button></div>`).join(''):'<p class="note">Aún no hay grabaciones.</p>';
  setText($('recm'),'');}catch(e){setText($('recm'),'No se pudo leer la lista.');}}
$('bRec').onclick=async()=>{const on=rec&&rec.logging;$('bRec').disabled=true;
 try{rec=await api(on?'/api/log/stop':'/api/log/start?epoch='+Math.floor(Date.now()/1000)+'&interval='+$('recIv').value,{method:'POST'});setText($('recm'),'');}
 catch(e){setText($('recm'),'La placa no aceptó la orden.');}
 await recPoll();listFiles();};
$('recIv').onchange=renderRec;
$('bFiles').onclick=listFiles;
$('files').onclick=async e=>{const t=e.target.dataset.f;if(!t)return;
 setText($('recm'),'Descargando de la placa…');
 try{const r=await fetch('/api/log/get?f='+t+'.bin');if(!r.ok)throw 0;
  const f=new File([await r.blob()],'solar_'+t+'.csv');setText($('recm'),'');show('curves');importCSV(f);}
 catch(x){setText($('recm'),'No se pudo descargar la grabación.');}};
setInterval(recPoll,5000);recPoll();listFiles();

/* ---------- vistas ---------- */
const TITLE={live:'En vivo',curves:'Curvas',setup:'Ajustes y validación'},tabs=[...document.querySelectorAll('[role=tab]')];
function show(v){view=v;for(const s in TITLE)$('v_'+s).hidden=s!==v;
 tabs.forEach(b=>{const on=b.dataset.v===v;b.setAttribute('aria-selected',on);b.tabIndex=on?0:-1;if(on)b.scrollIntoView({block:'nearest',inline:'nearest'});});
 document.title=TITLE[v]+' · Kit de caracterización solar';
 if(v==='curves')drawCurves(true);if(v==='setup')renderValidation();history.replaceState(null,'','#'+v);}
tabs.forEach(b=>b.onclick=()=>show(b.dataset.v));
// Teclado: las flechas mueven el foco (tabindex itinerante); Intro o Espacio activan, porque cambiar de vista modifica la URL.
$('t_live').parentNode.addEventListener('keydown',e=>{const i=tabs.indexOf(document.activeElement);if(i<0)return;
 const n={ArrowRight:i+1,ArrowLeft:i-1,Home:0,End:tabs.length-1}[e.key];if(n==null)return;
 e.preventDefault();const t=tabs[(n+tabs.length)%tabs.length];tabs.forEach(b=>b.tabIndex=b===t?0:-1);t.focus();});
// Etiquetas asociadas de forma explícita (for/id), como piden las guías de accesibilidad y el control por voz.
document.querySelectorAll('label:not([for])').forEach((l,n)=>{const c=l.querySelector('input,select');if(c){c.id=c.id||'f'+n;l.htmlFor=c.id;}});
// Celdas sueltas dentro de las filas de criterios: nombre accesible para cada campo.
document.querySelectorAll('.cr input[type=number],.cr select').forEach(e=>{if(!e.getAttribute('aria-label'))e.setAttribute('aria-label',(e.closest('.cr').querySelector('label').textContent.trim())+' · '+({effMin:'mínimo %',effK:'factor',cutV:'tensión V',cutTol:'tolerancia V',idleMa:'máximo mA',pPct:'% de la nominal',vocTol:'tolerancia %',effMode:'modo'}[e.dataset.k.split('.')[1]]));});
document.querySelectorAll('input[type=number]').forEach(e=>{e.step='any';e.inputMode='decimal';});
resetE();renderEnergy();fillForm();K.forEach(k=>offline(k,'esperando datos'));
setInterval(tick,500);setInterval(()=>{if(view==='setup')renderValidation();},2000);tick();
show(['live','curves','setup'].includes(location.hash.slice(1))?location.hash.slice(1):'live');
</script></body></html>)HTML";
