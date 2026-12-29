#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>LazyBoat — Leme Náutico</title>
<style>
  :root{
    --bg:#04101d;
    --bg2:#071a2f;
    --card:rgba(10,27,48,.88);
    --card-solid:#0a1b30;
    --border:#1b3b5c;
    --brass:#d4a84b;
    --brass-dim:rgba(212,168,75,.28);
    --accent:#2ec4b6;
    --cyan:#38bdf8;
    --ok:#22c55e;
    --warn:#f59e0b;
    --err:#ef4444;
    --txt:#eef6fb;
    --mut:#89a7c2;
  }
  *{box-sizing:border-box;user-select:none;-webkit-user-select:none;-webkit-tap-highlight-color:transparent;font-family:system-ui,-apple-system,Segoe UI,sans-serif}
  html,body{margin:0;min-height:100%;background:var(--bg);color:var(--txt)}
  body{
    background:
      radial-gradient(circle at 50% 0%,rgba(46,196,182,.13),transparent 55%),
      radial-gradient(circle at 85% 95%,rgba(212,168,75,.08),transparent 45%),
      linear-gradient(180deg,#061629 0%,#04101d 100%);
    padding:10px 12px 18px;
    max-width:460px;
    margin-inline:auto;
  }

  /* Header Nautico */
  header{
    display:flex;align-items:center;justify-content:space-between;gap:8px;
    padding:9px 12px;margin-bottom:8px;
    background:linear-gradient(180deg,rgba(14,36,63,.95),rgba(8,22,40,.92));
    border:1px solid var(--brass-dim);border-radius:14px;
    box-shadow:0 6px 18px rgba(0,0,0,.35),inset 0 1px 0 rgba(255,255,255,.05);
  }
  .brand{display:flex;align-items:center;gap:8px;min-width:0}
  .helm-ico{width:24px;height:24px;flex-shrink:0;color:var(--brass);transition:opacity .25s}
  .helm-ico.off{opacity:.42}
  h1{font-size:1rem;margin:0;letter-spacing:1.2px;font-weight:800;color:#f5f9fc}

  /* Icone compacto de Bateria (so porcentagem dentro + exclamacao se baixa) */
  .bat-wrap{display:flex;align-items:center;gap:5px;flex-shrink:0}
  .bat-warn{
    width:18px;height:18px;border-radius:50%;display:none;align-items:center;justify-content:center;
    font-size:.74rem;font-weight:900;line-height:1;background:var(--warn);color:#08121f;
    box-shadow:0 0 8px rgba(245,158,11,.75);flex-shrink:0;
  }
  .bat-warn.show{display:inline-flex}
  .bat-warn.crit{background:var(--err);color:#fff;box-shadow:0 0 10px rgba(239,68,68,.9)}
  .bat-cell{display:flex;align-items:center}
  .bat-body{
    position:relative;width:54px;height:24px;border-radius:6px;
    border:1.8px solid var(--brass);background:#071525;
    padding:2px;display:flex;align-items:center;justify-content:center;overflow:hidden;
    box-shadow:inset 0 1px 4px rgba(0,0,0,.6);transition:border-color .25s;
  }
  .bat-body.warn-b{border-color:var(--warn)}
  .bat-body.crit-b{border-color:var(--err)}
  .bat-fill{
    position:absolute;left:2px;top:2px;bottom:2px;border-radius:3px;
    background:linear-gradient(90deg,#16a34a,#2ec4b6);transition:width .35s ease,background .35s ease;
    width:0%;
  }
  .bat-fill.mid{background:linear-gradient(90deg,#d97706,#f59e0b)}
  .bat-fill.low{background:linear-gradient(90deg,#b91c1c,#ef4444)}
  .bat-pct{
    position:relative;z-index:1;font-size:.7rem;font-weight:800;
    color:#fff;text-shadow:0 1px 3px rgba(0,0,0,.95);letter-spacing:.2px;
  }
  .bat-nub{width:3.5px;height:10px;border-radius:0 2px 2px 0;background:var(--brass);margin-left:1px;transition:background .25s}
  .bat-nub.warn-b{background:var(--warn)}
  .bat-nub.crit-b{background:var(--err)}

  /* Outras notificacoes (embaixo do botao Opcoes Avancadas) */
  .alerts{display:flex;flex-wrap:wrap;gap:5px;margin-top:8px}
  .alerts:empty{display:none}
  .pill{font-size:.66rem;font-weight:800;padding:3px 8px;border-radius:999px;background:var(--warn);color:#09131f;letter-spacing:.3px}
  .pill.err{background:var(--err);color:#fff}
  .pill.ok{background:var(--accent);color:#041620}

  /* Instrumentos Nauticos Superiores (Inclinacao + Motores) */
  .inst-grid{display:grid;grid-template-columns:1.18fr .82fr;gap:8px;margin-bottom:10px;align-items:stretch}
  .card{
    background:var(--card);border:1px solid var(--border);border-radius:14px;padding:9px 10px;
    box-shadow:0 6px 16px rgba(0,0,0,.28),inset 0 1px 0 rgba(255,255,255,.04);
    transition:border-color .2s,box-shadow .2s;
  }
  .card-brass{border-color:var(--brass-dim)}
  .card.warn-card{
    border-color:var(--warn);
    box-shadow:0 0 14px rgba(245,158,11,.24),inset 0 0 0 1px rgba(245,158,11,.2);
  }
  .card-note{
    height:13px;line-height:13px;margin-top:4px;font-size:.57rem;font-weight:800;
    color:#fcd34d;letter-spacing:.35px;text-transform:uppercase;
    white-space:nowrap;overflow:hidden;text-overflow:ellipsis;
  }
  .lbl{font-size:.64rem;color:var(--mut);text-transform:uppercase;letter-spacing:.7px;font-weight:700}

  /* Inclinometro Nautico (Horizonte Artificial Maritimo) */
  .inclin-head{display:flex;align-items:center;justify-content:space-between;gap:4px;min-height:18px}
  .w-tag{
    height:18px;line-height:18px;padding:0 6px;border-radius:999px;
    font-size:.58rem;font-weight:800;letter-spacing:.35px;white-space:nowrap;
    background:rgba(46,196,182,.12);border:1px solid rgba(46,196,182,.32);color:var(--accent);
    flex-shrink:0;
  }
  .w-tag.boost{background:rgba(46,196,182,.22);border-color:var(--accent);color:#72efdd}
  .w-tag.warn{background:rgba(245,158,11,.22);border-color:var(--warn);color:#fcd34d}
  .w-tag.off{background:rgba(137,167,194,.1);border-color:rgba(137,167,194,.25);color:var(--mut)}
  .inclin-box{display:flex;align-items:center;gap:10px;margin-top:5px}
  .horizon-dial{
    width:58px;height:58px;border-radius:50%;flex-shrink:0;
    border:2px solid var(--brass);background:#082038;position:relative;overflow:hidden;
    box-shadow:inset 0 0 12px rgba(0,0,0,.7),0 0 0 2px rgba(212,168,75,.14);
  }
  .horizon-dial svg{width:100%;height:100%;display:block}
  .inclin-nums{display:flex;flex-direction:column;gap:4px;min-width:0;flex:1}
  .ang-row{display:flex;align-items:baseline;justify-content:space-between;gap:6px;font-size:.74rem;color:var(--mut)}
  .ang-row strong{font-size:.88rem;color:var(--txt);font-weight:800;font-variant-numeric:tabular-nums}

  /* Card Motores (1 potencia + 2 pontos verde/vermelho) */
  .mot-head{display:flex;align-items:center;justify-content:space-between;gap:4px;min-height:18px}
  .mot-dots{display:flex;align-items:center;gap:6px}
  .mdot{
    width:10px;height:10px;border-radius:50%;background:var(--ok);
    box-shadow:0 0 8px rgba(34,197,94,.85);border:1px solid rgba(255,255,255,.35);
    transition:background .2s,box-shadow .2s;
  }
  .mdot.bad{background:var(--err);box-shadow:0 0 9px rgba(239,68,68,.95)}
  .mot-big{
    font-size:1.38rem;font-weight:800;letter-spacing:.3px;line-height:1.1;
    margin:4px 0 5px;color:#f4fbff;font-variant-numeric:tabular-nums;
  }
  .pwr-track{height:7px;border-radius:999px;background:#071525;border:1px solid #1a3552;overflow:hidden}
  .pwr-fill{height:100%;width:0%;border-radius:999px;background:linear-gradient(90deg,var(--accent),var(--brass));transition:width .12s linear}

  /* Deck Principal: Acelerador Nautico + Joystick Grande */
  .helm-deck{
    display:grid;grid-template-columns:64px 1fr;gap:10px;align-items:center;
    background:linear-gradient(180deg,rgba(10,27,48,.84),rgba(5,16,30,.92));
    border:1px solid var(--brass-dim);border-radius:18px;padding:12px 10px 12px 10px;
    margin-bottom:10px;
    box-shadow:0 10px 26px rgba(0,0,0,.4),inset 0 1px 0 rgba(212,168,75,.12);
  }

  /* Acelerador (Manete Nautica) */
  .thr-col{display:flex;flex-direction:column;align-items:center;gap:6px}
  .thr-val{font-size:.7rem;font-weight:800;color:var(--brass);font-variant-numeric:tabular-nums}
  .thr-track{
    position:relative;width:44px;height:198px;border-radius:22px;
    background:linear-gradient(180deg,#08192d 0%,#0b223d 50%,#08192d 100%);
    border:1.8px solid #264b73;touch-action:none;cursor:ns-resize;
    box-shadow:inset 0 4px 14px rgba(0,0,0,.75);
  }
  .thr-mid{position:absolute;left:6px;right:6px;top:50%;height:2px;background:rgba(212,168,75,.55);pointer-events:none}
  .thr-ticks{
    position:absolute;inset:12px 0;pointer-events:none;
    background:repeating-linear-gradient(180deg,rgba(137,167,194,.28) 0 1px,transparent 1px 18px);
    margin:0 14px;
  }
  .thr-bar{
    position:absolute;left:13px;right:13px;border-radius:6px;pointer-events:none;
    background:linear-gradient(180deg,var(--cyan),var(--accent));
    top:50%;height:0;
  }
  .thr-bar.rev{background:linear-gradient(180deg,#f59e0b,#ef4444)}
  .thr-handle{
    position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);
    width:52px;height:28px;border-radius:9px;
    background:linear-gradient(180deg,#e8c673 0%,#b8892e 55%,#8b641c 100%);
    border:1.5px solid #fae3a2;
    box-shadow:0 4px 12px rgba(0,0,0,.6),inset 0 1px 0 rgba(255,255,255,.5);
    display:flex;align-items:center;justify-content:center;pointer-events:none;
  }
  .thr-handle::after{content:"";width:24px;height:3px;border-radius:2px;background:rgba(7,21,37,.65)}
  .thr-zero{
    width:46px;padding:4px 0;font-size:.66rem;font-weight:800;border-radius:7px;
    border:1px solid var(--brass-dim);background:#0c223b;color:var(--brass);cursor:pointer;
  }

  /* Joystick Grande com Rosa dos Ventos e Velocidade Radial */
  .joy-col{display:flex;flex-direction:column;align-items:center;gap:6px}
  .joy-top{display:flex;width:100%;justify-content:space-between;align-items:center;padding:0 6px}
  .joy-spd{
    font-size:.72rem;font-weight:800;color:var(--accent);
    background:rgba(46,196,182,.12);border:1px solid rgba(46,196,182,.35);
    padding:2px 8px;border-radius:999px;font-variant-numeric:tabular-nums;
  }
  #joyBase{
    width:min(244px,64vw);height:min(244px,64vw);
    border-radius:50%;position:relative;touch-action:none;cursor:grab;
    background:
      radial-gradient(circle at center,rgba(46,196,182,.14) 0%,rgba(12,35,62,.85) 45%,#061528 76%,#040e1a 100%);
    border:2.5px solid var(--brass);
    box-shadow:
      0 0 0 4px rgba(212,168,75,.1),
      inset 0 0 28px rgba(0,0,0,.78),
      0 10px 26px rgba(0,0,0,.45);
  }
  /* Aneis concentricos de velocidade */
  .joy-ring{position:absolute;border-radius:50%;border:1px dashed rgba(137,167,194,.26);pointer-events:none;left:50%;top:50%;transform:translate(-50%,-50%)}
  .joy-ring.r1{width:36%;height:36%}
  .joy-ring.r2{width:68%;height:68%}
  .joy-ring.r3{width:92%;height:92%;border-style:solid;border-color:rgba(212,168,75,.22)}
  .joy-cross-v,.joy-cross-h{position:absolute;background:rgba(212,168,75,.18);pointer-events:none}
  .joy-cross-v{left:50%;top:10px;bottom:10px;width:1px}
  .joy-cross-h{top:50%;left:10px;right:10px;height:1px}
  .cardinal{
    position:absolute;font-size:.6rem;font-weight:800;color:rgba(212,168,75,.72);
    letter-spacing:.6px;pointer-events:none;
  }
  .c-n{top:5px;left:50%;transform:translateX(-50%)}
  .c-s{bottom:5px;left:50%;transform:translateX(-50%)}
  .c-w{left:7px;top:50%;transform:translateY(-50%)}
  .c-e{right:7px;top:50%;transform:translateY(-50%)}
  #joyGlow{
    position:absolute;inset:0;border-radius:50%;pointer-events:none;
    background:radial-gradient(circle,rgba(46,196,182,.32) 0%,transparent 70%);
    opacity:0;transition:opacity .08s linear;
  }
  #joyKnob{
    width:66px;height:66px;border-radius:50%;position:absolute;left:50%;top:50%;
    transform:translate(-50%,-50%);
    background:radial-gradient(circle at 35% 30%,#72efdd 0%,#0096c7 52%,#023e8a 100%);
    border:2.5px solid #f5dfa2;
    box-shadow:0 6px 18px rgba(0,180,216,.5),inset 0 2px 5px rgba(255,255,255,.45);
    display:flex;align-items:center;justify-content:center;pointer-events:none;
  }
  #joyKnob::after{
    content:"";width:18px;height:18px;border-radius:50%;
    border:2px solid rgba(255,255,255,.7);
  }

  /* Botoes Inferiores (Modos + Parar Tudo + Opcoes Avancadas) */
  .modes{display:grid;grid-template-columns:repeat(3,1fr);gap:7px;margin-bottom:8px}
  button{
    border:1px solid var(--border);background:linear-gradient(180deg,#0f2642,#0a1c33);
    color:var(--txt);border-radius:11px;padding:11px 6px;font-weight:800;font-size:.76rem;
    letter-spacing:.4px;cursor:pointer;touch-action:manipulation;transition:transform .06s,border-color .15s,background .15s;
  }
  button:active{transform:scale(.98)}
  button.active{
    background:linear-gradient(180deg,#2ec4b6,#189488);color:#041620;border-color:#72efdd;
    box-shadow:0 0 14px rgba(46,196,182,.35);
  }
  button.eco.active{background:linear-gradient(180deg,#22c55e,#15803d);color:#04160d;border-color:#86efac}
  button.rad.active{background:linear-gradient(180deg,#f59e0b,#d97706);color:#140b02;border-color:#fde68a;box-shadow:0 0 14px rgba(245,158,11,.38)}
  button.stop{
    width:100%;background:linear-gradient(180deg,#ef4444,#b91c1c);border-color:#fca5a5;
    color:#fff;font-size:.94rem;padding:13px;letter-spacing:.8px;margin-bottom:10px;
    box-shadow:0 6px 18px rgba(239,68,68,.32);
  }
  button.adv-btn{
    width:100%;display:flex;align-items:center;justify-content:center;gap:8px;
    background:linear-gradient(180deg,rgba(15,38,66,.9),rgba(9,24,43,.95));
    border:1px solid var(--brass-dim);color:var(--brass);padding:11px;font-size:.8rem;
  }

  /* Painel de Modo Bancada (so aparece na tela principal quando habilitado em Opcoes Avancadas) */
  .bench-panel{display:none;margin-bottom:10px;border-color:var(--brass)}
  .bench-panel.show{display:block}
  .bench-head{display:flex;justify-content:space-between;align-items:center;margin-bottom:8px}
  .bench-title{font-size:.74rem;font-weight:800;color:var(--brass);letter-spacing:.6px;text-transform:uppercase}
  .mini-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:6px;margin-bottom:8px}
  .mini-stat{background:#061527;border:1px solid #183454;border-radius:9px;padding:7px 8px}
  .mini-stat .k{font-size:.6rem;color:var(--mut);text-transform:uppercase;letter-spacing:.5px}
  .mini-stat .v{font-size:.86rem;font-weight:800;margin-top:2px;font-variant-numeric:tabular-nums}
  .bench-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:6px;margin-top:6px}
  .bench-grid button{padding:9px 6px;font-size:.72rem}
  .btn-sm{padding:5px 9px;font-size:.68rem;border-radius:8px}

  /* Pagina de Opcoes Avancadas */
  .view{display:block}
  .view.hidden{display:none}
  .adv-header{
    display:flex;align-items:center;justify-content:space-between;gap:8px;
    margin-bottom:10px;padding:8px 10px;background:var(--card);
    border:1px solid var(--brass-dim);border-radius:14px;
  }
  .adv-sec{margin-bottom:10px}
  .adv-sec-title{
    font-size:.7rem;font-weight:800;color:var(--brass);text-transform:uppercase;
    letter-spacing:.8px;margin-bottom:8px;display:flex;align-items:center;gap:6px;
  }
  .set-row{
    display:flex;align-items:center;justify-content:space-between;gap:10px;
    padding:8px 0;border-bottom:1px solid rgba(27,59,92,.55);
  }
  .set-row:last-child{border-bottom:none;padding-bottom:2px}
  .set-info{display:flex;flex-direction:column;gap:2px}
  .set-name{font-size:.82rem;font-weight:700}
  .set-desc{font-size:.68rem;color:var(--mut);line-height:1.3}

  /* Switch Nautico */
  .sw{position:relative;width:48px;height:26px;flex-shrink:0}
  .sw input{opacity:0;width:0;height:0}
  .sw span{
    position:absolute;inset:0;border-radius:999px;background:#10253f;
    border:1px solid #284b70;cursor:pointer;transition:.2s;
  }
  .sw span::before{
    content:"";position:absolute;width:20px;height:20px;left:2px;top:2px;
    border-radius:50%;background:#9fb9d3;transition:.2s;
  }
  .sw input:checked + span{background:rgba(46,196,182,.35);border-color:var(--accent)}
  .sw input:checked + span::before{transform:translateX(22px);background:var(--accent)}

  .sl-block{padding:7px 0;border-bottom:1px solid rgba(27,59,92,.55)}
  .sl-block:last-child{border-bottom:none;padding-bottom:2px}
  .sl-top{display:flex;justify-content:space-between;align-items:center;margin-bottom:5px;font-size:.8rem;font-weight:700}
  .sl-top span.num{color:var(--accent);font-variant-numeric:tabular-nums}
  input[type=range]{width:100%;accent-color:var(--brass);height:6px}
  .rad-note{
    background:#07172b;border:1px solid rgba(245,158,11,.35);border-radius:10px;
    padding:9px 10px;margin-top:8px;
  }
  .rad-bar{height:7px;border-radius:999px;background:#04101d;border:1px solid #2c3f59;overflow:hidden;margin-top:6px}
  .rad-bar-fill{height:100%;background:linear-gradient(90deg,#f59e0b,#ef4444);width:100%;transition:width .3s}
</style>
</head>
<body>

<!-- ==================== TELA PRINCIPAL (LEME) ==================== -->
<div id="mainView" class="view">
  <header>
    <div class="brand">
      <svg id="helmIco" class="helm-ico off" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round">
        <circle cx="12" cy="12" r="6.5"/>
        <circle cx="12" cy="12" r="2"/>
        <path d="M12 2v3.5M12 18.5V22M2 12h3.5M18.5 12H22M4.9 4.9l2.5 2.5M16.6 16.6l2.5 2.5M19.1 4.9l-2.5 2.5M7.4 16.6l-2.5 2.5"/>
      </svg>
      <h1>LAZYBOAT</h1>
    </div>

    <div class="bat-wrap" aria-label="Bateria">
      <span id="batWarn" class="bat-warn" title="Bateria baixa">!</span>
      <div class="bat-cell">
        <div id="batBody" class="bat-body">
          <div id="batFill" class="bat-fill"></div>
          <span id="batPct" class="bat-pct">--%</span>
        </div>
        <div id="batNub" class="bat-nub"></div>
      </div>
    </div>
  </header>

  <!-- Instrumentos compactos: Inclinacao Nautica + Motores -->
  <div class="inst-grid">
    <div id="inclinCard" class="card card-brass">
      <div class="inclin-head">
        <span class="lbl">Inclinação</span>
        <span id="waveBadge" class="w-tag">CALMO</span>
      </div>
      <div class="inclin-box">
        <div class="horizon-dial">
          <svg viewBox="0 0 60 60">
            <defs>
              <clipPath id="hClip"><circle cx="30" cy="30" r="28"/></clipPath>
            </defs>
            <g clip-path="url(#hClip)">
              <rect width="60" height="60" fill="#0b2847"/>
              <g id="horizonSea" transform="translate(30,30) rotate(0) translate(0,0)">
                <rect x="-45" y="0" width="90" height="50" fill="#0e6ba8" opacity="0.88"/>
                <line x1="-45" y1="0" x2="45" y2="0" stroke="#72efdd" stroke-width="1.6"/>
                <path d="M-40 9 Q-28 5 -16 9 T8 9 T32 9" fill="none" stroke="#90e0ef" stroke-width="1" opacity="0.45"/>
              </g>
            </g>
            <!-- Silhueta nautica fixa ao centro -->
            <path d="M18 31 L23 35 L37 35 L42 31 Z" fill="#e8c673" stroke="#04101d" stroke-width="0.9"/>
            <line x1="30" y1="22" x2="30" y2="31" stroke="#f5dfa2" stroke-width="1.3"/>
            <line x1="7" y1="30" x2="12" y2="30" stroke="rgba(212,168,75,.75)" stroke-width="1.2"/>
            <line x1="48" y1="30" x2="53" y2="30" stroke="rgba(212,168,75,.75)" stroke-width="1.2"/>
            <line x1="30" y1="5" x2="30" y2="9" stroke="rgba(212,168,75,.85)" stroke-width="1.3"/>
          </svg>
        </div>
        <div class="inclin-nums" id="inclinNums">
          <div class="ang-row"><span>Proa</span><strong id="pitchVal">0°</strong></div>
          <div class="ang-row"><span>Bordo</span><strong id="rollVal">0°</strong></div>
        </div>
      </div>
    </div>

    <div id="motCard" class="card card-brass">
      <div class="mot-head">
        <span class="lbl">Motores</span>
        <div class="mot-dots" title="Status dos dois motores">
          <span id="mDotL" class="mdot"></span>
          <span id="mDotR" class="mdot"></span>
        </div>
      </div>
      <div class="mot-big" id="motPct">0%</div>
      <div class="pwr-track"><div id="motBar" class="pwr-fill"></div></div>
      <div id="motNote" class="card-note"></div>
    </div>
  </div>

  <!-- Deck de Pilotagem: Acelerador + Joystick Grande -->
  <div class="helm-deck">
    <div class="thr-col">
      <span class="lbl">Aceler.</span>
      <span id="thrVal" class="thr-val">0%</span>
      <div id="thrTrack" class="thr-track">
        <div class="thr-ticks"></div>
        <div class="thr-mid"></div>
        <div id="thrBar" class="thr-bar"></div>
        <div id="thrHandle" class="thr-handle"></div>
      </div>
      <button class="thr-zero" onclick="resetThrottle()" title="Voltar ao Neutro">N</button>
    </div>

    <div class="joy-col">
      <div class="joy-top">
        <span class="lbl">Leme &amp; Velocidade</span>
        <span id="joySpd" class="joy-spd">VEL 0%</span>
      </div>
      <div id="joyBase">
        <div id="joyGlow"></div>
        <div class="joy-ring r1"></div>
        <div class="joy-ring r2"></div>
        <div class="joy-ring r3"></div>
        <div class="joy-cross-v"></div>
        <div class="joy-cross-h"></div>
        <span class="cardinal c-n">PROA</span>
        <span class="cardinal c-s">RÉ</span>
        <span class="cardinal c-w">BB</span>
        <span class="cardinal c-e">BE</span>
        <div id="joyKnob"></div>
      </div>
    </div>
  </div>

  <!-- Painel de Modo Bancada (visivel somente quando ativado nas Opcoes Avancadas) -->
  <div id="benchPanel" class="card bench-panel">
    <div class="bench-head">
      <span class="bench-title">Modo Bancada &amp; Sensores</span>
      <button class="btn-sm" onclick="setBenchEnabled(false)">Fechar</button>
    </div>

    <div class="mini-grid">
      <div class="mini-stat"><div class="k">Bateria 2S</div><div class="v" id="bBat">--% (--V)</div></div>
      <div class="mini-stat"><div class="k">Ultrassônico</div><div class="v" id="bDist">-- cm</div></div>
      <div class="mini-stat"><div class="k">IMU (P / R / Y)</div><div class="v" id="bImu">0° / 0° / 0°</div></div>
      <div class="mini-stat"><div class="k">PWM Motores (E/D)</div><div class="v" id="bMot">0% / 0%</div></div>
      <div class="mini-stat"><div class="k">Sensores</div><div class="v" id="bSens">IMU ON · US ON</div></div>
      <div class="mini-stat"><div class="k">Estab. / Radical</div><div class="v" id="bCap">ON · 100%</div></div>
    </div>

    <div class="lbl" style="margin-top:4px">Acionamento Individual (Segure)</div>
    <div class="bench-grid">
      <button onpointerdown="bench(1,0)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Esq FRENTE</button>
      <button onpointerdown="bench(0,1)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Dir FRENTE</button>
      <button onpointerdown="bench(-1,0)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Esq RÉ</button>
      <button onpointerdown="bench(0,-1)" onpointerup="bench(0,0)" onpointerleave="bench(0,0)">Motor Dir RÉ</button>
    </div>

    <div class="lbl" style="margin-top:10px">Simulação FDIR &amp; Calibração</div>
    <div class="bench-grid">
      <button onclick="wsSend('F:0')">Resetar (2 Motores)</button>
      <button onclick="wsSend('CAL')">Calibrar Giroscópio</button>
      <button onclick="wsSend('F:1')">Simular Esq Morto</button>
      <button onclick="wsSend('F:2')">Simular Dir Morto</button>
    </div>

    <div style="margin-top:10px">
      <div class="sl-top"><span class="lbl">Trim de Direção (Esq / Dir)</span><span class="num" id="trimVal">0%</span></div>
      <input id="trim" type="range" min="-25" max="25" value="0" oninput="setTrim(this.value)">
    </div>
  </div>

  <!-- Controles de Modo + Parar Tudo (embaixo) -->
  <div class="modes">
    <button id="m0" class="active" onclick="setMode(0)">MANUAL</button>
    <button id="m1" class="eco" onclick="setMode(1)">AUTO ECO</button>
    <button id="m2" class="rad" onclick="setMode(2)">RADICAL</button>
  </div>
  <button class="stop" onclick="sendStop()">PARAR TUDO (STOP)</button>

  <!-- Botao de Opcoes Avancadas no final + outras notificacoes abaixo -->
  <button class="adv-btn" onclick="openAdv(true)">⚙ OPÇÕES AVANÇADAS</button>
  <div id="alerts" class="alerts"></div>
</div>

<!-- ==================== PAGINA DE OPCOES AVANCADAS ==================== -->
<div id="advView" class="view hidden">
  <div class="adv-header">
    <button class="btn-sm" onclick="openAdv(false)">← Voltar ao Leme</button>
    <span class="bench-title">Opções Avançadas</span>
  </div>

  <div class="card card-brass adv-sec">
    <div class="adv-sec-title">Sensores</div>
    <div class="set-row">
      <div class="set-info">
        <span class="set-name">Giroscópio / Ondas (MPU6050)</span>
        <span class="set-desc" id="imuStatusTxt">Estabilizador sempre ativo enquanto o sensor estiver ligado.</span>
      </div>
      <label class="sw"><input id="swImu" type="checkbox" checked onchange="toggleImu(this.checked)"><span></span></label>
    </div>
    <div class="set-row">
      <div class="set-info">
        <span class="set-name">Sensor Ultrassônico (HC-SR04)</span>
        <span class="set-desc" id="usStatusTxt">Desvio de bordas e obstáculos nos modos autônomos.</span>
      </div>
      <label class="sw"><input id="swUs" type="checkbox" checked onchange="toggleUs(this.checked)"><span></span></label>
    </div>
    <div style="margin-top:8px">
      <button style="width:100%;padding:9px" onclick="wsSend('CAL')">Calibrar Giroscópio (Manter barco parado)</button>
    </div>
  </div>

  <div class="card card-brass adv-sec">
    <div class="adv-sec-title">Velocidades</div>
    <div class="sl-block">
      <div class="sl-top"><span>Velocidade Máx. Manual</span><span class="num" id="vmVal">87%</span></div>
      <input id="slVm" type="range" min="30" max="100" value="87" oninput="setManualSpeed(this.value)">
    </div>
    <div class="sl-block">
      <div class="sl-top"><span>Velocidade Auto ECO</span><span class="num" id="veVal">67%</span></div>
      <input id="slVe" type="range" min="30" max="85" value="67" oninput="setEcoSpeed(this.value)">
    </div>
    <div class="rad-note">
      <div class="sl-top" style="margin-bottom:3px">
        <span style="color:#fbbf24">Auto RADICAL (Máximo Automático)</span>
        <span class="num" style="color:#fbbf24" id="radCapVal">100%</span>
      </div>
      <div class="set-desc">Opera sempre na potência máxima e reduz gradualmente conforme a bateria descarrega.</div>
      <div class="rad-bar"><div id="radCapBar" class="rad-bar-fill"></div></div>
    </div>
  </div>

  <div class="card card-brass adv-sec">
    <div class="adv-sec-title">Diagnóstico &amp; Bancada</div>
    <div class="set-row">
      <div class="set-info">
        <span class="set-name">Modo Bancada</span>
        <span class="set-desc">Mostra na tela principal todos os dados dos sensores, teste individual de motores, trim e simulação FDIR.</span>
      </div>
      <label class="sw"><input id="swBench" type="checkbox" onchange="setBenchEnabled(this.checked)"><span></span></label>
    </div>
    <div id="goBenchWrap" style="display:none;margin-top:8px">
      <button class="active" style="width:100%;padding:10px" onclick="openAdv(false)">Ir para Tela Principal (Bancada Ativa)</button>
    </div>
  </div>
</div>

<script>
let ws, mode = 0, benchEnabled = false;
let joyX = 0, joyY = 0, joyMag = 0, draggingJoy = false;
let leverThr = 0, draggingThr = false;
let syncedInit = false;

const base = document.getElementById('joyBase');
const knob = document.getElementById('joyKnob');
const glow = document.getElementById('joyGlow');
const thrTrack = document.getElementById('thrTrack');
const thrHandle = document.getElementById('thrHandle');
const thrBar = document.getElementById('thrBar');

function connectWS() {
  ws = new WebSocket(`ws://${location.hostname}:81/`);
  ws.onopen  = () => document.getElementById('helmIco').classList.remove('off');
  ws.onclose = () => { document.getElementById('helmIco').classList.add('off'); setTimeout(connectWS, 1200); };
  ws.onmessage = (e) => {
    try { renderTel(JSON.parse(e.data)); } catch (_) {}
  };
}
function wsSend(msg) { if (ws && ws.readyState === 1) ws.send(msg); }

function openAdv(show) {
  document.getElementById('mainView').classList.toggle('hidden', show);
  document.getElementById('advView').classList.toggle('hidden', !show);
}

function setBenchEnabled(on) {
  benchEnabled = !!on;
  document.getElementById('swBench').checked = benchEnabled;
  document.getElementById('benchPanel').classList.toggle('show', benchEnabled);
  document.getElementById('goBenchWrap').style.display = benchEnabled ? 'block' : 'none';
  if (benchEnabled) {
    resetThrottle();
    joyX = 0; joyY = 0; joyMag = 0; moveKnob(0, 0);
    setMode(3);
  } else if (mode === 3) {
    setMode(0);
  }
}

function syncModeUI(m) {
  mode = m;
  for (let i = 0; i < 3; i++) {
    document.getElementById('m' + i).classList.toggle('active', i === m);
  }
}
function setMode(m) {
  syncModeUI(m);
  if (m !== 0) {
    leverThr = 0; updateThrottleUI();
  }
  wsSend('M:' + m);
}

function setManualSpeed(v) {
  document.getElementById('vmVal').textContent = v + '%';
  wsSend('VM:' + v);
}
function setEcoSpeed(v) {
  document.getElementById('veVal').textContent = v + '%';
  wsSend('VE:' + v);
}
function toggleImu(on) { wsSend('SI:' + (on ? 1 : 0)); }
function toggleUs(on)  { wsSend('SU:' + (on ? 1 : 0)); }
function setTrim(v) {
  document.getElementById('trimVal').textContent = v + '%';
  wsSend('T:' + (v / 100).toFixed(2));
}
function sendStop() {
  joyX = 0; joyY = 0; joyMag = 0; leverThr = 0;
  moveKnob(0, 0); updateThrottleUI();
  syncModeUI(0);
  wsSend('STOP');
}
function bench(l, r) {
  if ((l !== 0 || r !== 0) && mode !== 3) setMode(3);
  wsSend(`B:${l},${r}`);
}

function renderTel(d) {
  // Bateria (icone compacto com porcentagem dentro + exclamacao se baixa/critica)
  const bp = Math.max(0, Math.min(100, Math.round(d.bp)));
  document.getElementById('batPct').textContent = bp + '%';
  const bf = document.getElementById('batFill');
  bf.style.width = bp + '%';
  bf.classList.toggle('low', bp <= 20);
  bf.classList.toggle('mid', bp > 20 && bp <= 45);

  const batLow = !!(d.lb || d.cb || bp <= 20);
  const batCrit = !!d.cb;
  const bw = document.getElementById('batWarn');
  bw.classList.toggle('show', batLow);
  bw.classList.toggle('crit', batCrit);
  document.getElementById('batBody').classList.toggle('warn-b', batLow && !batCrit);
  document.getElementById('batBody').classList.toggle('crit-b', batCrit);
  document.getElementById('batNub').classList.toggle('warn-b', batLow && !batCrit);
  document.getElementById('batNub').classList.toggle('crit-b', batCrit);

  // Inclinometro nautico + status de onda / falha IMU no proprio quadro (sem deslocar layout)
  const imuActive = !!(d.imu && d.ie !== 0);
  const p = imuActive ? d.p : 0;
  const r = imuActive ? d.r : 0;
  const shiftY = Math.max(-14, Math.min(14, p * 0.7));
  const rotR = Math.max(-45, Math.min(45, -r));
  document.getElementById('horizonSea').setAttribute('transform', `translate(30,30) rotate(${rotR.toFixed(1)}) translate(0,${shiftY.toFixed(1)})`);
  document.getElementById('pitchVal').textContent = imuActive ? `${p.toFixed(0)}°` : 'OFF';
  document.getElementById('rollVal').textContent  = imuActive ? `${r.toFixed(0)}°` : 'OFF';

  const wb = document.getElementById('waveBadge');
  document.getElementById('inclinCard').classList.toggle('warn-card', !imuActive);
  if (d.ie === 0) {
    wb.textContent = 'DESATIV.';
    wb.className = 'w-tag warn';
  } else if (!d.imu) {
    wb.textContent = 'SENSOR OFF';
    wb.className = 'w-tag warn';
  } else if (d.rp) {
    wb.textContent = 'AGITADO';
    wb.className = 'w-tag warn';
  } else if (d.wa > 0) {
    wb.textContent = 'BOOST ONDA';
    wb.className = 'w-tag boost';
  } else if (d.wa < 0) {
    wb.textContent = 'MAROLA';
    wb.className = 'w-tag warn';
  } else {
    wb.textContent = 'CALMO';
    wb.className = 'w-tag';
  }

  // Motores (1 porcentagem + 2 pontos verde/vermelho + alerta interno e borda amarela se OFF)
  const pwrPct = Math.min(100, Math.round((Math.max(Math.abs(d.ml), Math.abs(d.mr)) / 0.75) * 100));
  document.getElementById('motPct').textContent = pwrPct + '%';
  document.getElementById('motBar').style.width = pwrPct + '%';
  document.getElementById('mDotL').classList.toggle('bad', d.mf === 1);
  document.getElementById('mDotR').classList.toggle('bad', d.mf === 2);
  document.getElementById('motCard').classList.toggle('warn-card', d.mf === 1 || d.mf === 2);
  document.getElementById('motNote').textContent =
    d.mf === 1 ? 'MOTOR ESQ OFF' : (d.mf === 2 ? 'MOTOR DIR OFF' : '');

  if (d.m !== mode) syncModeUI(d.m);

  // Outras notificacoes (aparecem somente embaixo do botao Opcoes Avancadas)
  const al = [];
  if (d.ue === 0) al.push('<span class="pill">ULTRASSÔNICO DESATIVADO</span>');
  else if (!d.us) al.push('<span class="pill">ULTRASSÔNICO OFFLINE</span>');
  if (d.fs) al.push('<span class="pill">FAILSAFE ATIVO</span>');
  document.getElementById('alerts').innerHTML = al.join('');

  // Sincronia das Opcoes Avancadas
  if (!syncedInit) {
    syncedInit = true;
    if (typeof d.vm === 'number') { document.getElementById('slVm').value = d.vm; document.getElementById('vmVal').textContent = d.vm + '%'; }
    if (typeof d.ve === 'number') { document.getElementById('slVe').value = d.ve; document.getElementById('veVal').textContent = d.ve + '%'; }
    if (typeof d.ie === 'number') document.getElementById('swImu').checked = d.ie !== 0;
    if (typeof d.ue === 'number') document.getElementById('swUs').checked  = d.ue !== 0;
    if (typeof d.tr === 'number') {
      const tv = Math.round(d.tr * 100);
      document.getElementById('trim').value = tv;
      document.getElementById('trimVal').textContent = tv + '%';
    }
  }
  const rc = (typeof d.rc === 'number') ? d.rc : 100;
  document.getElementById('radCapVal').textContent = rc + '%';
  document.getElementById('radCapBar').style.width = rc + '%';
  document.getElementById('imuStatusTxt').textContent = d.imu
    ? 'Hardware OK · Estabilizador sempre ativo enquanto ligado.'
    : 'Hardware offline · Navegação opera por tempo.';
  document.getElementById('usStatusTxt').textContent = d.us
    ? `Hardware OK (${Math.round(d.d)} cm) · Desvio de bordas ativo.`
    : 'Hardware offline · Autônomo entra em modo seguro.';

  // Telemetria completa no Painel de Modo Bancada
  if (benchEnabled) {
    document.getElementById('bBat').textContent = `${bp}% (${d.bv.toFixed(2)}V)`;
    document.getElementById('bDist').textContent = (d.us && d.ue !== 0) ? `${Math.round(d.d)} cm` : (d.ue === 0 ? 'DESAT.' : 'OFFLINE');
    const yaw = (typeof d.y === 'number') ? d.y.toFixed(0) : '0';
    document.getElementById('bImu').textContent = imuActive ? `${d.p.toFixed(0)}° / ${d.r.toFixed(0)}° / ${yaw}°` : 'OFF';
    document.getElementById('bMot').textContent = `${Math.round(d.ml * 100)}% / ${Math.round(d.mr * 100)}%`;
    document.getElementById('bSens').textContent = `IMU ${imuActive ? 'ON' : 'OFF'} · US ${(d.us && d.ue !== 0) ? 'ON' : 'OFF'}`;
    document.getElementById('bCap').textContent  = `${imuActive ? 'ON' : 'OFF'} · Rad ${rc}%`;
  }
}

/* ===== Acelerador Nautico (Manete Vertical) ===== */
function updateThrottleUI() {
  const pct = (1 - leverThr) * 50; // +1 -> 0%, 0 -> 50%, -1 -> 100%
  thrHandle.style.top = pct + '%';
  const absPct = Math.abs(leverThr) * 50;
  if (leverThr >= 0) {
    thrBar.classList.remove('rev');
    thrBar.style.top = (50 - absPct) + '%';
    thrBar.style.height = absPct + '%';
  } else {
    thrBar.classList.add('rev');
    thrBar.style.top = '50%';
    thrBar.style.height = absPct + '%';
  }
  const v = Math.round(leverThr * 100);
  document.getElementById('thrVal').textContent = (v > 0 ? '+' : '') + v + '%';
  updateSpeedBadge();
}
function resetThrottle() {
  leverThr = 0;
  updateThrottleUI();
  if (mode === 0) sendDriveCmd();
}
function handleThrPtr(e) {
  const rect = thrTrack.getBoundingClientRect();
  let norm = 1 - ((e.clientY - rect.top) / rect.height) * 2; // +1 topo .. -1 base
  norm = Math.max(-1, Math.min(1, norm));
  if (Math.abs(norm) < 0.06) norm = 0; // encaixe suave no Neutro
  leverThr = norm;
  updateThrottleUI();
  if (mode !== 0) setMode(0);
}
thrTrack.addEventListener('pointerdown', (e) => { draggingThr = true; thrTrack.setPointerCapture(e.pointerId); handleThrPtr(e); });
thrTrack.addEventListener('pointermove', (e) => { if (draggingThr) handleThrPtr(e); });
thrTrack.addEventListener('pointerup', () => { draggingThr = false; });
thrTrack.addEventListener('pointercancel', () => { draggingThr = false; });

/* ===== Joystick Grande com Velocidade Proporcional ao Raio ===== */
function updateSpeedBadge() {
  const effThr = Math.max(-1, Math.min(1, leverThr + joyY));
  const spd = Math.min(100, Math.round(Math.max(joyMag, Math.abs(effThr)) * 100));
  document.getElementById('joySpd').textContent = 'VEL ' + spd + '%';
  glow.style.opacity = (joyMag * 0.95).toFixed(2);
}
function moveKnob(nx, ny) {
  const maxR = base.clientWidth * 0.37;
  knob.style.left = (50 + nx * (maxR / base.clientWidth) * 100) + '%';
  knob.style.top  = (50 - ny * (maxR / base.clientHeight) * 100) + '%';
  updateSpeedBadge();
}
function handleJoyPtr(e) {
  const rect = base.getBoundingClientRect();
  const cx = rect.left + rect.width / 2, cy = rect.top + rect.height / 2;
  const maxR = rect.width * 0.38;
  let dx = (e.clientX - cx) / maxR;
  let dy = -(e.clientY - cy) / maxR;
  let mag = Math.hypot(dx, dy);
  if (mag > 1) { dx /= mag; dy /= mag; mag = 1; }
  // Velocidade cresce suavemente conforme puxa do centro ate a borda do circulo
  joyX = dx;
  joyY = dy;
  joyMag = mag;
  moveKnob(dx, dy);
  if (mode !== 0) setMode(0);
}
base.addEventListener('pointerdown', (e) => { draggingJoy = true; base.setPointerCapture(e.pointerId); handleJoyPtr(e); });
base.addEventListener('pointermove', (e) => { if (draggingJoy) handleJoyPtr(e); });
const endJoy = () => { draggingJoy = false; joyX = 0; joyY = 0; joyMag = 0; moveKnob(0, 0); if (mode === 0) sendDriveCmd(); };
base.addEventListener('pointerup', endJoy);
base.addEventListener('pointercancel', endJoy);

function sendDriveCmd() {
  const thr = Math.max(-1, Math.min(1, leverThr + joyY));
  wsSend(`J:${thr.toFixed(2)},${joyX.toFixed(2)}`);
}

// Heartbeat continuo a 20 Hz no modo MANUAL
setInterval(() => {
  if (mode === 0) sendDriveCmd();
}, 50);

updateThrottleUI();
connectWS();
</script>
</body>
</html>
)rawliteral";
