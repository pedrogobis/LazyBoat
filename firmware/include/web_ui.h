#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>LazyBoat V1</title>
<style>
  :root{--bg:#071324;--card:#0f213a;--border:#1d3557;--accent:#00b4d8;--ok:#2ec4b6;--warn:#f4a261;--err:#e63946;--txt:#eaf4f8;--mut:#8da9c4}
  *{box-sizing:border-box;user-select:none;-webkit-user-select:none;font-family:system-ui,-apple-system,sans-serif}
  body{margin:0;background:var(--bg);color:var(--txt);padding:12px;max-width:480px;margin-inline:auto}
  header{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
  h1{font-size:1.15rem;margin:0;letter-spacing:.5px;display:flex;align-items:center;gap:8px}
  .dot{width:10px;height:10px;border-radius:50%;background:var(--err);display:inline-block}
  .dot.on{background:var(--ok);box-shadow:0 0 8px var(--ok)}
  .badge{font-size:.75rem;padding:4px 9px;border-radius:999px;background:var(--card);border:1px solid var(--border);color:var(--accent);font-weight:600}
  .alerts{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:10px}
  .pill{font-size:.72rem;font-weight:700;padding:4px 8px;border-radius:6px;background:var(--warn);color:#08121f}
  .pill.err{background:var(--err);color:#fff}
  .pill.ok{background:var(--ok);color:#061820}
  .grid4{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-bottom:10px}
  .card{background:var(--card);border:1px solid var(--border);border-radius:12px;padding:9px 11px}
  .lbl{font-size:.7rem;color:var(--mut);text-transform:uppercase;letter-spacing:.4px}
  .val{font-size:1.05rem;font-weight:700;margin-top:2px}
  .modes{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:8px}
  button{border:1px solid var(--border);background:var(--card);color:var(--txt);border-radius:10px;padding:10px 6px;font-weight:700;font-size:.76rem;cursor:pointer;touch-action:manipulation}
  button.active{background:var(--accent);color:#041524;border-color:var(--accent)}
  button.rad.active{background:#f77f00;border-color:#f77f00;color:#08121f}
  button.stop{width:100%;background:var(--err);border-color:var(--err);color:#fff;font-size:.95rem;padding:12px;margin-bottom:12px}
  .joy-wrap{display:flex;justify-content:center;margin:10px 0 14px}
  #joyBase{width:210px;height:210px;border-radius:50%;background:radial-gradient(circle,#152d4f 0%,#0b1a30 70%);border:2px solid var(--border);position:relative;touch-action:none}
  #joyBase::before,#joyBase::after{content:"";position:absolute;background:rgba(141,169,196,.18)}
  #joyBase::before{left:50%;top:12px;bottom:12px;width:1px}
  #joyBase::after{top:50%;left:12px;right:12px;height:1px}
  #joyKnob{width:68px;height:68px;border-radius:50%;background:linear-gradient(145deg,#48cae4,#0077b6);border:2px solid #caf0f8;position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);box-shadow:0 4px 16px rgba(0,180,216,.45)}
  .row{display:flex;gap:6px;align-items:center;justify-content:space-between;margin-top:8px}
  .profiles{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-top:6px}
  input[type=range]{width:100%;accent-color:var(--accent)}
  .bench{display:none;margin-top:10px}
  .bench.show{display:block}
  .bench-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:6px;margin-top:8px}
</style>
</head>
<body>
  <header>
    <h1><span id="dot" class="dot"></span>LAZYBOAT V1</h1>
    <span id="st" class="badge">Conectando...</span>
  </header>

  <div id="alerts" class="alerts"></div>

  <div class="grid4">
    <div class="card"><div class="lbl">Bateria 2S</div><div class="val" id="bat">--% (--V)</div></div>
    <div class="card"><div class="lbl">Distancia</div><div class="val" id="dist">-- cm</div></div>
    <div class="card"><div class="lbl">Inclinacao (P/R)</div><div class="val" id="imu">0° / 0°</div></div>
    <div class="card"><div class="lbl">Motores (E/D)</div><div class="val" id="mot">0% / 0%</div></div>
  </div>

  <div class="modes">
    <button id="m0" class="active" onclick="setMode(0)">MANUAL</button>
    <button id="m1" onclick="setMode(1)">AUTO ECO</button>
    <button id="m2" class="rad" onclick="setMode(2)">RADICAL</button>
    <button id="m3" onclick="setMode(3)">BANCADA</button>
  </div>
  <button class="stop" onclick="sendStop()">PARAR TUDO (STOP)</button>

  <div id="joySection">
    <div class="joy-wrap">
      <div id="joyBase"><div id="joyKnob"></div></div>
    </div>

    <div class="card">
      <div class="lbl">Perfil de Eficiencia / Potencia</div>
      <div class="profiles">
        <button id="p0" onclick="setProf(0)">ECO 50%</button>
        <button id="p1" class="active" onclick="setProf(1)">NORMAL 65%</button>
        <button id="p2" onclick="setProf(2)">MAX 75%</button>
      </div>
      <div class="row" style="margin-top:12px">
        <span class="lbl">Estabilizador Ondas (MPU6050)</span>
        <button id="stabBtn" class="active" style="padding:6px 12px" onclick="toggleStab()">LIGADO</button>
      </div>
      <div style="margin-top:10px">
        <div class="row"><span class="lbl">Trim de Direcao (Esq / Dir)</span><span class="lbl" id="trimVal">0%</span></div>
        <input id="trim" type="range" min="-25" max="25" value="0" oninput="setTrim(this.value)">
      </div>
    </div>
  </div>

  <div id="benchSection" class="card bench">
    <div class="lbl">Modo Teste de Bancada (Segure para acionar)</div>
    <div class="bench-grid">
      <button onpointerdown="bench(1,0)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Esq FRENTE</button>
      <button onpointerdown="bench(0,1)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Dir FRENTE</button>
      <button onpointerdown="bench(-1,0)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Esq RE</button>
      <button onpointerdown="bench(0,-1)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Dir RE</button>
    </div>
    <div class="lbl" style="margin-top:12px">Simulacao FDIR (Teste 1 Motor) &amp; Calibracao</div>
    <div class="bench-grid">
      <button onclick="wsSend('F:0')">Resetar (2 Motores)</button>
      <button onclick="wsSend('CAL')">Calibrar Giroscopio</button>
      <button onclick="wsSend('F:1')">Simular Esq Morto</button>
      <button onclick="wsSend('F:2')">Simular Dir Morto</button>
    </div>
  </div>

<script>
let ws, mode = 0, prof = 1, stab = 1, joyX = 0, joyY = 0, dragging = false;
const base = document.getElementById('joyBase');
const knob = document.getElementById('joyKnob');

function connectWS() {
  ws = new WebSocket(`ws://${location.hostname}:81/`);
  ws.onopen  = () => document.getElementById('dot').classList.add('on');
  ws.onclose = () => { document.getElementById('dot').classList.remove('on'); setTimeout(connectWS, 1200); };
  ws.onmessage = (e) => {
    try { renderTel(JSON.parse(e.data)); } catch (_) {}
  };
}
function wsSend(msg) { if (ws && ws.readyState === 1) ws.send(msg); }

function renderTel(d) {
  document.getElementById('st').textContent = d.st;
  document.getElementById('bat').textContent = `${d.bp}% (${d.bv.toFixed(2)}V)`;
  document.getElementById('dist').textContent = d.us ? `${Math.round(d.d)} cm` : 'OFFLINE';
  document.getElementById('imu').textContent = d.imu ? `${d.p.toFixed(0)}° / ${d.r.toFixed(0)}°` : 'OFFLINE';
  document.getElementById('mot').textContent = `${Math.round(d.ml*100)}% / ${Math.round(d.mr*100)}%`;

  if (d.m !== mode) syncModeUI(d.m);

  const al = [];
  if (d.cb) al.push('<span class="pill err">BATERIA CRITICA</span>');
  else if (d.lb) al.push('<span class="pill">MODO ECO (&lt;20%)</span>');
  if (d.mf === 1) al.push('<span class="pill err">MOTOR ESQ OFF (MODO 1M)</span>');
  if (d.mf === 2) al.push('<span class="pill err">MOTOR DIR OFF (MODO 1M)</span>');
  if (!d.imu) al.push('<span class="pill">SEM IMU (MODO TEMPO)</span>');
  if (!d.us)  al.push('<span class="pill">SEM ULTRASSONICO</span>');
  if (d.rp)   al.push('<span class="pill">REDUZ ROLL (ONDA)</span>');
  else if (d.wa > 0) al.push('<span class="pill ok">BOOST ONDA (+%)</span>');
  else if (d.wa < 0) al.push('<span class="pill">REDUZ ONDA (-%)</span>');
  if (d.fs)   al.push('<span class="pill">FAILSAFE</span>');
  document.getElementById('alerts').innerHTML = al.join('');
}

function syncModeUI(m) {
  mode = m;
  for (let i = 0; i < 4; i++) document.getElementById('m'+i).classList.toggle('active', i === m);
  document.getElementById('joySection').style.display = (m === 3) ? 'none' : 'block';
  document.getElementById('benchSection').classList.toggle('show', m === 3);
}
function setMode(m) { syncModeUI(m); wsSend('M:' + m); }
function setProf(p) {
  prof = p;
  for (let i = 0; i < 3; i++) document.getElementById('p'+i).classList.toggle('active', i === p);
  wsSend('P:' + p);
}
function toggleStab() {
  stab = stab ? 0 : 1;
  const b = document.getElementById('stabBtn');
  b.textContent = stab ? 'LIGADO' : 'DESLIGADO';
  b.classList.toggle('active', !!stab);
  wsSend('S:' + stab);
}
function setTrim(v) { document.getElementById('trimVal').textContent = v + '%'; wsSend('T:' + (v/100).toFixed(2)); }
function sendStop() { joyX = 0; joyY = 0; moveKnob(0,0); syncModeUI(0); wsSend('STOP'); }
function bench(l, r) { wsSend(`B:${l},${r}`); }

function moveKnob(nx, ny) {
  const maxR = base.clientWidth * 0.34;
  knob.style.left = (50 + nx * (maxR / base.clientWidth) * 100) + '%';
  knob.style.top  = (50 - ny * (maxR / base.clientHeight) * 100) + '%';
}
function handlePtr(e) {
  const rect = base.getBoundingClientRect();
  const cx = rect.left + rect.width / 2, cy = rect.top + rect.height / 2;
  const maxR = rect.width * 0.36;
  let dx = (e.clientX - cx) / maxR;
  let dy = -(e.clientY - cy) / maxR;
  const mag = Math.hypot(dx, dy);
  if (mag > 1) { dx /= mag; dy /= mag; }
  joyX = dx; joyY = dy;
  moveKnob(dx, dy);
  if (mode !== 0 && mode !== 3) setMode(0);
}
base.addEventListener('pointerdown', (e) => { dragging = true; base.setPointerCapture(e.pointerId); handlePtr(e); });
base.addEventListener('pointermove', (e) => { if (dragging) handlePtr(e); });
const endDrag = () => { dragging = false; joyX = 0; joyY = 0; moveKnob(0,0); wsSend('J:0,0'); };
base.addEventListener('pointerup', endDrag);
base.addEventListener('pointercancel', endDrag);

// Heartbeat continuo de joystick a 20 Hz (mantem failsafe feliz no modo manual)
setInterval(() => {
  if (mode === 0) wsSend(`J:${joyY.toFixed(2)},${joyX.toFixed(2)}`);
}, 50);

connectWS();
</script>
</body>
</html>
)rawliteral";
