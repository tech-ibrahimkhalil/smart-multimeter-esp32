#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>ESP32 Smart Multimeter</title>
<link rel="manifest" href="/manifest.json">
<link rel="icon" type="image/svg+xml" href="/icon.svg">
<meta name="theme-color" content="#d92d20">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="ESP32 DMM">
<style>
  :root {
    --shell-red: #d92d20;
    --body-bg: #1e293b;
    --lcd-bg: #b8e3f5;
    --lcd-bg-2: #9ad1ea;
    --lcd-ink: #0c1f2e;
    --lcd-muted: #36596e;
    --gold: #f59e0b;
    --sky: #38bdf8;
    --ok: #22c55e;
    --err: #ef4444;
    --text: #e2e8f0;
    --muted: #94a3b8;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  html, body {
    margin: 0; padding: 0;
    background: radial-gradient(circle at top, #1f2937 0%, #0b1120 100%);
    color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
    min-height: 100vh;
    display: flex;
    justify-content: center;
    align-items: flex-start;
    padding: 10px 8px 24px;
  }
  .meter {
    width: 100%;
    max-width: 400px;
    background: linear-gradient(160deg, var(--shell-red) 0%, #b91c1c 100%);
    border-radius: 34px;
    padding: 10px;
    box-shadow: 0 22px 50px rgba(0,0,0,0.65), inset 0 2px 3px rgba(255,255,255,0.28);
  }
  .face {
    background: linear-gradient(180deg, #273449 0%, #172030 60%, #111827 100%);
    border-radius: 26px;
    padding: 12px 12px 14px;
    border: 2px solid #0f172a;
    box-shadow: inset 0 2px 12px rgba(0,0,0,0.55);
  }
  .topbar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 8px;
    gap: 8px;
  }
  .brand { display: flex; align-items: center; gap: 6px; }
  .brand-tag {
    background: var(--shell-red);
    color: #fff;
    font-weight: 800;
    font-size: 11px;
    letter-spacing: 0.7px;
    padding: 3px 8px;
    border-radius: 6px;
  }
  .model-name { font-size: 12px; font-weight: 700; color: #cbd5e1; letter-spacing: 0.6px; }
  .status-wrap { display: flex; align-items: center; gap: 6px; font-size: 11px; color: var(--muted); }
  .dot {
    width: 9px; height: 9px; border-radius: 50%;
    background: var(--err); box-shadow: 0 0 6px var(--err);
    transition: background 0.2s, box-shadow 0.2s;
  }
  .dot.online { background: var(--ok); box-shadow: 0 0 8px var(--ok); }
  .icon-btn {
    border: 1px solid #334155; background: #1e293b; color: #e2e8f0;
    border-radius: 8px; padding: 4px 8px; font-size: 13px; cursor: pointer; line-height: 1.2;
  }
  .icon-btn:active { transform: scale(0.95); }

  /* LCD Screen */
  .lcd {
    background: linear-gradient(180deg, var(--lcd-bg) 0%, var(--lcd-bg-2) 100%);
    border-radius: 12px;
    border: 4px solid #0b1220;
    box-shadow: inset 0 4px 14px rgba(0,0,0,0.35), 0 0 12px rgba(56,189,248,0.18);
    padding: 8px 11px 9px;
    color: var(--lcd-ink);
    min-height: 108px;
    display: flex; flex-direction: column; justify-content: space-between;
    transition: box-shadow 0.15s;
  }
  .lcd.beeping { box-shadow: inset 0 4px 14px rgba(0,0,0,0.3), 0 0 18px rgba(34,197,94,0.85); }
  .lcd.overload { box-shadow: inset 0 4px 14px rgba(0,0,0,0.35), 0 0 16px rgba(239,68,68,0.75); }
  .lcd-top, .lcd-bot {
    display: flex; justify-content: space-between; align-items: center;
    font-size: 10px; font-weight: 800; letter-spacing: 0.5px;
  }
  .badges { display: flex; gap: 4px; flex-wrap: wrap; }
  .badge { opacity: 0.2; padding: 1px 4px; border-radius: 3px; transition: opacity 0.15s, background 0.15s; }
  .badge.on { opacity: 1; background: rgba(12,31,46,0.14); }
  .lcd-main { display: flex; justify-content: flex-end; align-items: baseline; gap: 5px; padding: 2px 0; }
  .lcd-value {
    font-family: "Courier New", ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
    font-size: 48px; font-weight: 900; line-height: 1; letter-spacing: -1px; font-variant-numeric: tabular-nums;
  }
  .lcd-unit { font-size: 21px; font-weight: 900; min-width: 28px; text-align: left; }
  .lcd-sub { color: var(--lcd-muted); font-weight: 700; font-variant-numeric: tabular-nums; }

  /* Ratings Strip */
  .ratings-strip {
    margin-top: 8px;
    padding: 5px 8px;
    border-radius: 8px;
    background: rgba(15,23,42,0.68);
    border: 1px solid #283548;
    font-size: 10px;
    font-weight: 700;
    color: #cbd5e1;
    text-align: center;
    letter-spacing: 0.2px;
    line-height: 1.4;
  }
  .ratings-strip .rv { color: #fde68a; }
  .ratings-strip .ro { color: #7dd3fc; }
  .ratings-strip .rc { color: #fdba74; }
  .ratings-strip .rd { color: #86efac; }

  /* Quick Action Buttons */
  .actions { display: grid; grid-template-columns: repeat(4, 1fr); gap: 6px; margin: 9px 0 7px; }
  .act-btn {
    border: none; border-radius: 9px; padding: 7px 3px; font-size: 10px; font-weight: 800;
    letter-spacing: 0.3px; cursor: pointer; background: #334155; color: #f8fafc;
    box-shadow: 0 3px 0 #0f172a; transition: transform 0.08s, background 0.15s;
  }
  .act-btn:active { transform: translateY(2px); box-shadow: 0 1px 0 #0f172a; }
  .act-btn.gold { background: var(--gold); color: #111827; box-shadow: 0 3px 0 #92400e; }
  .act-btn.sky  { background: var(--sky);  color: #082f49; box-shadow: 0 3px 0 #0369a1; }
  .act-btn.active { background: var(--ok); color: #052e16; box-shadow: 0 3px 0 #166534; }
  .act-btn.hold-on { background: #fde047; color: #111827; box-shadow: 0 3px 0 #a16207; }

  /* Min/Max bar */
  .minmax {
    display: flex; justify-content: space-between; align-items: center;
    background: rgba(15,23,42,0.55); border: 1px solid #283548; border-radius: 8px;
    padding: 4px 10px; font-size: 11px; color: #cbd5e1; margin-bottom: 8px;
    font-variant-numeric: tabular-nums;
  }
  .minmax span strong { color: #f8fafc; }
  .mini-reset {
    background: transparent; border: 1px solid #475569; color: #cbd5e1;
    border-radius: 5px; font-size: 10px; padding: 2px 6px; cursor: pointer;
  }

  /* Live Sparkline Graph */
  .graph-box {
    display: none; background: #0f172a; border: 1px solid #334155;
    border-radius: 10px; padding: 6px 8px; margin-bottom: 8px;
  }
  .graph-box.open { display: block; }
  .graph-hdr { display: flex; justify-content: space-between; font-size: 10px; color: var(--muted); margin-bottom: 4px; }
  #spark { width: 100%; height: 74px; display: block; }

  /* 10-Position Rated Rotary Dial */
  .dial-area {
    position: relative;
    width: 100%;
    max-width: 312px;
    height: 272px;
    margin: 2px auto 8px;
    user-select: none;
  }
  .dial-ticks {
    position: absolute;
    inset: 0;
    width: 100%;
    height: 100%;
    pointer-events: none;
  }
  .grp-legend {
    position: absolute;
    font-size: 12px;
    font-weight: 900;
    letter-spacing: 0.4px;
    pointer-events: none;
    opacity: 0.9;
  }
  .grp-v { right: 6px; top: 8px; color: #fde047; }
  .grp-o { left: 6px; top: 8px; color: #7dd3fc; }
  .dial-ring {
    position: absolute;
    left: 50%; top: 50%;
    width: 112px; height: 112px;
    transform: translate(-50%, -50%);
    border-radius: 50%;
    background: radial-gradient(circle at 35% 30%, #334155, #0f172a 85%);
    border: 3px solid #020617;
    box-shadow: 0 8px 20px rgba(0,0,0,0.6), inset 0 2px 4px rgba(255,255,255,0.12);
    display: flex; align-items: center; justify-content: center;
    cursor: pointer;
  }
  .knob {
    width: 96px; height: 24px;
    border-radius: 12px;
    background: linear-gradient(180deg, #475569 0%, #1e293b 55%, #0f172a 100%);
    box-shadow: 0 4px 10px rgba(0,0,0,0.65), inset 0 1px 1px rgba(255,255,255,0.22);
    position: relative;
    transform: rotate(-90deg);
    transition: transform 0.25s cubic-bezier(0.34, 1.56, 0.64, 1);
  }
  .knob::after {
    content: "";
    position: absolute; right: 8px; top: 50%; transform: translateY(-50%);
    width: 16px; height: 6px; border-radius: 3px;
    background: #ef4444; box-shadow: 0 0 8px rgba(239,68,68,0.85);
  }
  .dial-lbl {
    position: absolute;
    transform: translate(-50%, -50%);
    background: #172030;
    border: 1px solid #334155;
    color: #cbd5e1;
    font-size: 10px;
    font-weight: 800;
    padding: 4px 7px;
    border-radius: 7px;
    cursor: pointer;
    transition: all 0.15s;
    white-space: nowrap;
    line-height: 1.1;
  }
  .dial-lbl.grp-dcv { color: #fde68a; border-color: rgba(245,158,11,0.45); }
  .dial-lbl.grp-dio { color: #86efac; border-color: rgba(34,197,94,0.45); }
  .dial-lbl.grp-cnt { color: #fdba74; border-color: rgba(249,115,22,0.45); }
  .dial-lbl.grp-ohm { color: #bae6fd; border-color: rgba(56,189,248,0.38); }
  .dial-lbl:hover { filter: brightness(1.18); }
  .dial-lbl.active {
    background: var(--gold);
    border-color: #fef08a;
    color: #111827;
    box-shadow: 0 0 12px rgba(245,158,11,0.65);
  }
  /* 10 positions spaced every 36 deg starting at -90 deg (top) */
  .pos-0 { left: 50.0%; top: 8.8%;  }  /* OFF      -90 deg */
  .pos-1 { left: 71.2%; top: 19.1%; }  /* 2V       -54 deg */
  .pos-2 { left: 84.3%; top: 38.2%; }  /* 18V      -18 deg */
  .pos-3 { left: 84.3%; top: 61.8%; }  /* AUTO V   +18 deg */
  .pos-4 { left: 71.2%; top: 80.9%; }  /* DIODE    +54 deg */
  .pos-5 { left: 50.0%; top: 91.2%; }  /* CONT     +90 deg */
  .pos-6 { left: 28.8%; top: 80.9%; }  /* 200Ω    +126 deg */
  .pos-7 { left: 15.7%; top: 61.8%; }  /* 2k      +162 deg */
  .pos-8 { left: 15.7%; top: 38.2%; }  /* 200k    +198 deg */
  .pos-9 { left: 28.8%; top: 19.1%; }  /* 1M AUTO +234 deg */

  /* Quick Category Pills */
  .pills { display: grid; grid-template-columns: repeat(5, 1fr); gap: 5px; margin-bottom: 10px; }
  .pill {
    border: 1px solid #334155; background: #0f172a; color: #94a3b8;
    font-size: 10px; font-weight: 800; padding: 6px 2px; border-radius: 7px; cursor: pointer; text-align: center;
  }
  .pill.active { background: #1d4ed8; border-color: #60a5fa; color: #ffffff; }

  /* Probe Jack Indicators */
  .jacks {
    display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px;
    border-top: 1px solid #334155; padding-top: 10px; text-align: center;
  }
  .jack { display: flex; flex-direction: column; align-items: center; gap: 3px; }
  .jack-lbl { font-size: 10px; font-weight: 800; letter-spacing: 0.4px; color: #cbd5e1; }
  .jack-lbl.v-lbl { color: #fca5a5; }
  .jack-lbl.o-lbl { color: #fde68a; }
  .jack-rate { font-size: 9px; font-weight: 700; color: #94a3b8; line-height: 1.2; }
  .socket {
    width: 36px; height: 36px; border-radius: 50%; background: #020617;
    border: 4px solid #475569; box-shadow: inset 0 4px 8px rgba(0,0,0,0.85); transition: all 0.2s;
  }
  .jack.lit-com .socket { border-color: #38bdf8; box-shadow: 0 0 12px rgba(56,189,248,0.65), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-v .socket { border-color: #ef4444; box-shadow: 0 0 14px rgba(239,68,68,0.85), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-ohm .socket { border-color: #f59e0b; box-shadow: 0 0 14px rgba(245,158,11,0.85), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack-hint { text-align: center; font-size: 10px; color: #cbd5e1; margin-top: 7px; min-height: 14px; }
  .safety-bar { margin-top: 6px; text-align: center; font-size: 10px; color: #fca5a5; opacity: 0.92; }

  /* Settings Modal */
  .modal-bg {
    display: none; position: fixed; inset: 0; background: rgba(2,6,23,0.82);
    z-index: 50; justify-content: center; align-items: center; padding: 12px;
  }
  .modal-bg.open { display: flex; }
  .modal {
    width: 100%; max-width: 390px; max-height: 90vh; overflow-y: auto;
    background: #1e293b; border: 1px solid #475569; border-radius: 16px; padding: 16px;
    box-shadow: 0 20px 50px rgba(0,0,0,0.7);
  }
  .modal h2 { margin: 0 0 12px; font-size: 16px; display: flex; justify-content: space-between; align-items: center; }
  .field-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .field label { display: block; font-size: 11px; color: var(--muted); margin-bottom: 3px; }
  .field input {
    width: 100%; background: #0f172a; border: 1px solid #334155; color: #f8fafc;
    border-radius: 8px; padding: 7px 9px; font-size: 13px;
  }
  .field-full { grid-column: 1 / -1; }
  .chk-row { display: flex; align-items: center; gap: 8px; font-size: 12px; margin: 6px 0; }
  .chk-row input { width: auto; }
  .modal-btns { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-top: 12px; }
  .btn { border: none; border-radius: 9px; padding: 9px 10px; font-size: 12px; font-weight: 700; cursor: pointer; color: #fff; background: #334155; }
  .btn-primary { background: #2563eb; }
  .btn-danger  { background: #dc2626; }
  .btn-green   { background: #16a34a; }
  .toast { margin-top: 8px; font-size: 11px; text-align: center; color: #86efac; min-height: 15px; }
</style>
</head>
<body>
<div class="meter">
  <div class="face">
    <div class="topbar">
      <div class="brand">
        <span class="brand-tag">ESP32</span>
        <span class="model-name">SMART DMM</span>
      </div>
      <div class="status-wrap">
        <span id="connText">Offline</span>
        <span class="dot" id="connDot"></span>
        <button class="icon-btn" id="btnSettings" title="Calibration & Settings">&#9881;</button>
      </div>
    </div>

    <div class="lcd" id="lcdBox">
      <div class="lcd-top">
        <div class="badges">
          <span class="badge" id="bDC">DC</span>
          <span class="badge" id="bCONT">&#8226;)))</span>
          <span class="badge" id="bOHM">&Omega;</span>
          <span class="badge" id="bDIODE">&rarr;|</span>
          <span class="badge" id="bHOLD">HOLD</span>
          <span class="badge" id="bZERO">ZERO</span>
        </div>
        <span class="badge on" id="bAUTO">AUTO</span>
      </div>
      <div class="lcd-main">
        <span class="lcd-value" id="lcdVal">---</span>
        <span class="lcd-unit" id="lcdUnit"></span>
      </div>
      <div class="lcd-bot">
        <span class="lcd-sub" id="lcdRange">OFF</span>
        <span class="lcd-sub" id="lcdRaw">ADC: -- mV</span>
      </div>
    </div>

    <div class="ratings-strip" id="ratingsStrip">
      <span class="rv">DC: 0&ndash;17.7V</span> &middot;
      <span class="ro">&Omega;: 0&ndash;1M&Omega;</span> &middot;
      <span class="rc">CONT: &le;50&Omega;</span> &middot;
      <span class="rd">LED: 3.2V</span>
    </div>

    <div class="actions">
      <button class="act-btn gold" id="btnHold">HOLD</button>
      <button class="act-btn sky" id="btnZero">ZERO</button>
      <button class="act-btn" id="btnBeep">PHONE BEEP</button>
      <button class="act-btn" id="btnGraph">GRAPH</button>
    </div>

    <div class="minmax">
      <span>MIN: <strong id="minVal">--</strong></span>
      <span>MAX: <strong id="maxVal">--</strong></span>
      <button class="mini-reset" id="btnResetMM">CLR</button>
    </div>

    <div class="graph-box" id="graphBox">
      <div class="graph-hdr">
        <span id="graphTitle">Live Trace (60 pts)</span>
        <span id="graphSpan">--</span>
      </div>
      <canvas id="spark" width="340" height="74"></canvas>
    </div>

    <div class="dial-area">
      <svg class="dial-ticks" viewBox="0 0 312 272" aria-hidden="true">
        <circle cx="156" cy="136" r="76" fill="none" stroke="rgba(148,163,184,0.22)" stroke-width="1.5" stroke-dasharray="3 5"/>
        <circle cx="156" cy="60" r="3" fill="#94a3b8"/>
        <circle cx="200.7" cy="74.5" r="3" fill="#f59e0b"/>
        <circle cx="228.3" cy="112.5" r="3" fill="#f59e0b"/>
        <circle cx="228.3" cy="159.5" r="3" fill="#f59e0b"/>
        <circle cx="200.7" cy="197.5" r="3" fill="#22c55e"/>
        <circle cx="156" cy="212" r="3" fill="#f97316"/>
        <circle cx="111.3" cy="197.5" r="3" fill="#38bdf8"/>
        <circle cx="83.7" cy="159.5" r="3" fill="#38bdf8"/>
        <circle cx="83.7" cy="112.5" r="3" fill="#38bdf8"/>
        <circle cx="111.3" cy="74.5" r="3" fill="#38bdf8"/>
      </svg>
      <span class="grp-legend grp-o">&Omega;</span>
      <span class="grp-legend grp-v">V&#9107;</span>
      <div class="dial-ring" id="dialRing" title="Tap to cycle range">
        <div class="knob" id="knob"></div>
      </div>
      <button class="dial-lbl pos-0 active" data-mode="0">OFF</button>
      <button class="dial-lbl grp-dcv pos-1" data-mode="1">2V</button>
      <button class="dial-lbl grp-dcv pos-2" data-mode="2" id="lblMaxV">18V</button>
      <button class="dial-lbl grp-dcv pos-3" data-mode="3">AUTO V</button>
      <button class="dial-lbl grp-dio pos-4" data-mode="4">&rarr;| 3.2V</button>
      <button class="dial-lbl grp-cnt pos-5" data-mode="5" id="lblCont">&#8226;))) 50&Omega;</button>
      <button class="dial-lbl grp-ohm pos-6" data-mode="6">200&Omega;</button>
      <button class="dial-lbl grp-ohm pos-7" data-mode="7">2k</button>
      <button class="dial-lbl grp-ohm pos-8" data-mode="8">200k</button>
      <button class="dial-lbl grp-ohm pos-9" data-mode="9">1M AUTO</button>
    </div>

    <div class="pills">
      <button class="pill active" data-cat="off" data-mode="0">OFF</button>
      <button class="pill" data-cat="dcv" data-mode="3">DC V</button>
      <button class="pill" data-cat="cont" data-mode="5">CONT</button>
      <button class="pill" data-cat="ohm" data-mode="9">OHM</button>
      <button class="pill" data-cat="diode" data-mode="4">DIODE</button>
    </div>

    <div class="jacks">
      <div class="jack" id="jackOhm">
        <div class="socket"></div>
        <span class="jack-lbl o-lbl">&Omega; / &#8226;))) / &rarr;|</span>
        <span class="jack-rate">MAX 3.3V &middot; NO PWR</span>
      </div>
      <div class="jack" id="jackCom">
        <div class="socket"></div>
        <span class="jack-lbl">COM</span>
        <span class="jack-rate">GND</span>
      </div>
      <div class="jack" id="jackV">
        <div class="socket"></div>
        <span class="jack-lbl v-lbl">V&#9107; DC</span>
        <span class="jack-rate" id="jackVRate">MAX 17.7V DC</span>
      </div>
    </div>
    <div class="jack-hint" id="jackHint">Select a range on the dial</div>
    <div class="safety-bar">&#9888; Low-Voltage DC Only &mdash; NEVER connect to AC Mains!</div>
  </div>
</div>

<!-- Settings Modal -->
<div class="modal-bg" id="modalBg">
  <div class="modal">
    <h2>
      <span>Calibration &amp; Hardware</span>
      <button class="icon-btn" id="btnCloseModal">&times;</button>
    </h2>
    <div class="field-grid">
      <div class="field">
        <label for="cfgR1">R1 Top Divider (&Omega;)</label>
        <input type="number" id="cfgR1" step="100" min="100">
      </div>
      <div class="field">
        <label for="cfgR2">R2 Bottom Divider (&Omega;)</label>
        <input type="number" id="cfgR2" step="100" min="100">
      </div>
      <div class="field">
        <label for="cfgVcal">Voltage Cal Multiplier</label>
        <input type="number" id="cfgVcal" step="0.001" min="0.5" max="1.5">
      </div>
      <div class="field">
        <label for="cfgVdd">GPIO High Vdd (mV)</label>
        <input type="number" id="cfgVdd" step="10" min="2800" max="3600">
      </div>
      <div class="field">
        <label for="cfgRlow">R_low GPIO 26 (&Omega;)</label>
        <input type="number" id="cfgRlow" step="10" min="100">
      </div>
      <div class="field">
        <label for="cfgRhigh">R_high GPIO 27 (0=off)</label>
        <input type="number" id="cfgRhigh" step="100" min="0">
      </div>
      <div class="field">
        <label for="cfgRgpio">GPIO Drive R (&Omega;)</label>
        <input type="number" id="cfgRgpio" step="1" min="0" max="200">
      </div>
      <div class="field">
        <label for="cfgCthresh">Continuity Beep (&Omega;)</label>
        <input type="number" id="cfgCthresh" step="5" min="1" max="500">
      </div>
      <div class="field field-full">
        <div class="chk-row">
          <input type="checkbox" id="cfgPassive">
          <label for="cfgPassive" style="margin:0;color:#e2e8f0">Passive piezo buzzer (use PWM tone)</label>
        </div>
      </div>
      <div class="field field-full">
        <label for="cfgFreq">Passive Buzzer Freq (Hz)</label>
        <input type="number" id="cfgFreq" step="100" min="500" max="6000">
      </div>
    </div>
    <div class="modal-btns">
      <button class="btn btn-green" id="btnTestBuzz">Test Buzzer</button>
      <button class="btn btn-danger" id="btnFactory">Factory Reset</button>
      <button class="btn" id="btnClearZero">Clear Zero</button>
      <button class="btn btn-primary" id="btnSaveCfg">Save Settings</button>
    </div>
    <div class="toast" id="cfgToast"></div>
  </div>
</div>

<script>
(function() {
  const DIAL_ANGLES = {
    0: -90, 1: -54, 2: -18, 3: 18, 4: 54,
    5: 90, 6: 126, 7: 162, 8: 198, 9: 234
  };
  const MODE_CAT = {
    0: 'off', 1: 'dcv', 2: 'dcv', 3: 'dcv', 4: 'diode',
    5: 'cont', 6: 'ohm', 7: 'ohm', 8: 'ohm', 9: 'ohm'
  };

  let currentMode = 0;
  let held = false;
  let phoneBeepEnabled = false;
  let graphOpen = false;
  let polling = false;
  let minNum = null, maxNum = null;
  let lastUnit = '';
  let history = [];
  let maxVRated = 17.7;
  let contThresh = 50;
  let audioCtx = null, osc = null, gain = null;

  const $ = id => document.getElementById(id);

  function updateRatingsText(maxV, cth) {
    if (isFinite(maxV) && maxV > 0) maxVRated = maxV;
    if (isFinite(cth) && cth > 0) contThresh = Math.round(cth);
    $('lblMaxV').textContent = `${Math.round(maxVRated)}V`;
    $('lblCont').textContent = `\u2022))) ${contThresh}\u03A9`;
    $('jackVRate').textContent = `MAX ${maxVRated.toFixed(1)}V DC`;
    $('ratingsStrip').innerHTML =
      `<span class="rv">DC: 0&ndash;${maxVRated.toFixed(1)}V</span> &middot; ` +
      `<span class="ro">&Omega;: 0&ndash;1M&Omega;</span> &middot; ` +
      `<span class="rc">CONT: &le;${contThresh}&Omega;</span> &middot; ` +
      `<span class="rd">LED: 3.2V</span>`;
  }

  function setAudioBeep(active) {
    if (!phoneBeepEnabled || !active) {
      if (gain && audioCtx) {
        gain.gain.setTargetAtTime(0, audioCtx.currentTime, 0.01);
      }
      return;
    }
    try {
      if (!audioCtx) {
        const AC = window.AudioContext || window.webkitAudioContext;
        audioCtx = new AC();
        osc = audioCtx.createOscillator();
        gain = audioCtx.createGain();
        osc.type = 'square';
        osc.frequency.value = 2600;
        gain.gain.value = 0;
        osc.connect(gain);
        gain.connect(audioCtx.destination);
        osc.start();
      }
      if (audioCtx.state === 'suspended') audioCtx.resume();
      gain.gain.setTargetAtTime(0.08, audioCtx.currentTime, 0.01);
    } catch (e) {}
  }

  function updateDialUI(mode) {
    currentMode = mode;
    const cat = MODE_CAT[mode] || 'off';
    const angle = DIAL_ANGLES[mode] !== undefined ? DIAL_ANGLES[mode] : -90;
    $('knob').style.transform = `rotate(${angle}deg)`;
    document.querySelectorAll('.dial-lbl').forEach(el => {
      el.classList.toggle('active', Number(el.dataset.mode) === mode);
    });
    document.querySelectorAll('.pill').forEach(el => {
      el.classList.toggle('active', el.dataset.cat === cat);
    });

    $('bDC').classList.toggle('on', cat === 'dcv');
    $('bDIODE').classList.toggle('on', mode === 4);
    $('bCONT').classList.toggle('on', mode === 5);
    $('bOHM').classList.toggle('on', cat === 'ohm');
    $('bAUTO').classList.toggle('on', mode === 3 || mode === 9);

    $('jackCom').classList.toggle('lit-com', mode !== 0);
    $('jackV').classList.toggle('lit-v', cat === 'dcv');
    $('jackOhm').classList.toggle('lit-ohm', mode >= 4);

    if (mode === 0) $('jackHint').textContent = 'Select a range on the dial';
    else if (cat === 'dcv') $('jackHint').textContent = `Red probe in V (MAX ${maxVRated.toFixed(1)}V DC) + Black in COM`;
    else $('jackHint').textContent = 'Red probe in \u03A9 (GPIO 35) + Black in COM \u2014 NO VOLTAGE!';
  }

  function resetStats() {
    minNum = null;
    maxNum = null;
    history = [];
    $('minVal').textContent = '--';
    $('maxVal').textContent = '--';
    drawSpark();
  }

  function drawSpark() {
    const cv = $('spark');
    const ctx = cv.getContext('2d');
    const w = cv.width, h = cv.height;
    ctx.clearRect(0, 0, w, h);
    ctx.strokeStyle = 'rgba(148,163,184,0.18)';
    ctx.lineWidth = 1;
    for (let i = 1; i < 4; i++) {
      const y = (h / 4) * i;
      ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
    }
    if (history.length < 2) {
      $('graphSpan').textContent = '--';
      return;
    }
    let lo = Math.min(...history), hi = Math.max(...history);
    if (hi - lo < 0.01) { hi = lo + 1; lo = Math.max(0, lo - 0.5); }
    const pad = (hi - lo) * 0.1;
    lo -= pad; hi += pad;
    $('graphSpan').textContent = `${lo.toFixed(2)} \u2013 ${hi.toFixed(2)}`;
    ctx.strokeStyle = '#38bdf8';
    ctx.lineWidth = 2;
    ctx.beginPath();
    history.forEach((v, idx) => {
      const x = (idx / Math.max(1, history.length - 1)) * w;
      const y = h - ((v - lo) / (hi - lo)) * h;
      if (idx === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    });
    ctx.stroke();
  }

  async function setMode(mode) {
    held = false;
    $('btnHold').classList.remove('hold-on');
    $('bHOLD').classList.remove('on');
    updateDialUI(mode);
    resetStats();
    setAudioBeep(false);
    try {
      await fetch(`/api/mode?m=${mode}`, { method: 'POST' });
    } catch (e) {}
  }

  async function pollRead() {
    if (polling) return;
    polling = true;
    try {
      const res = await fetch('/api/read', { cache: 'no-store' });
      if (!res.ok) throw new Error('HTTP ' + res.status);
      const d = await res.json();

      $('connDot').classList.add('online');
      $('connText').textContent = 'Live';

      if (d.maxV !== undefined || d.cthresh !== undefined) {
        updateRatingsText(Number(d.maxV), Number(d.cthresh));
      }
      if (d.mode !== currentMode) {
        updateDialUI(d.mode);
        resetStats();
      }
      const isOhmOrCont = d.mode >= 5 && d.mode <= 9;
      $('bZERO').classList.toggle('on', Number(d.zeroOffset) > 0.05 && isOhmOrCont);
      $('lcdRange').textContent = d.range || 'OFF';
      $('lcdRaw').textContent = `ADC: ${Number(d.rawMv || 0).toFixed(0)} mV`;
      $('lcdBox').classList.toggle('beeping', Boolean(d.beeping));
      $('lcdBox').classList.toggle('overload', Boolean(d.overload) && d.mode >= 1 && d.mode <= 3);

      setAudioBeep(Boolean(d.beeping) && d.mode === 5);

      if (!held) {
        $('lcdVal').textContent = d.display;
        $('lcdUnit').textContent = d.unit || '';
        if (!d.overload && d.mode !== 0 && isFinite(d.value)) {
          const val = Number(d.value);
          if (d.unit !== lastUnit) {
            minNum = val; maxNum = val; lastUnit = d.unit;
          } else {
            if (minNum === null || val < minNum) minNum = val;
            if (maxNum === null || val > maxNum) maxNum = val;
          }
          const dec = (d.mode === 5) ? 0 : (d.mode === 1 ? 3 : 2);
          $('minVal').textContent = `${minNum.toFixed(dec)} ${d.unit || ''}`;
          $('maxVal').textContent = `${maxNum.toFixed(dec)} ${d.unit || ''}`;
          history.push(val);
          if (history.length > 60) history.shift();
          if (graphOpen) drawSpark();
        }
      }
    } catch (e) {
      $('connDot').classList.remove('online');
      $('connText').textContent = 'Offline';
      setAudioBeep(false);
    } finally {
      polling = false;
    }
  }

  function toast(msg, isErr) {
    const el = $('cfgToast');
    el.style.color = isErr ? '#fca5a5' : '#86efac';
    el.textContent = msg;
    setTimeout(() => { if (el.textContent === msg) el.textContent = ''; }, 3000);
  }

  async function loadConfigIntoForm() {
    try {
      const res = await fetch('/api/config', { cache: 'no-store' });
      const c = await res.json();
      $('cfgR1').value = c.r1;
      $('cfgR2').value = c.r2;
      $('cfgVcal').value = c.vcal;
      $('cfgVdd').value = c.vdd;
      $('cfgRlow').value = c.rlow;
      $('cfgRhigh').value = c.rhigh;
      $('cfgRgpio').value = c.rgpio;
      $('cfgCthresh').value = c.cthresh;
      $('cfgPassive').checked = Boolean(c.passive);
      $('cfgFreq').value = c.freq;
      const maxV = 3.1 * ((Number(c.r1) + Number(c.r2)) / Number(c.r2));
      updateRatingsText(maxV, Number(c.cthresh));
    } catch (e) {
      toast('Failed to load settings', true);
    }
  }

  // Bind UI events
  document.querySelectorAll('.dial-lbl, .pill').forEach(el => {
    el.addEventListener('click', () => setMode(Number(el.dataset.mode)));
  });
  $('dialRing').addEventListener('click', () => setMode((currentMode + 1) % 10));

  $('btnHold').addEventListener('click', () => {
    held = !held;
    $('btnHold').classList.toggle('hold-on', held);
    $('bHOLD').classList.toggle('on', held);
  });

  $('btnZero').addEventListener('click', async () => {
    try {
      const res = await fetch('/api/zero', { method: 'POST' });
      const d = await res.json();
      if (d.ok) {
        $('bZERO').classList.toggle('on', Number(d.offset) > 0.05);
        resetStats();
      } else {
        alert(d.message || 'Short probes together in CONT or OHM range first.');
      }
    } catch (e) {}
  });

  $('btnBeep').addEventListener('click', () => {
    phoneBeepEnabled = !phoneBeepEnabled;
    $('btnBeep').classList.toggle('active', phoneBeepEnabled);
    if (phoneBeepEnabled) {
      setAudioBeep(true);
      setTimeout(() => setAudioBeep(false), 90);
    } else {
      setAudioBeep(false);
    }
  });

  $('btnGraph').addEventListener('click', () => {
    graphOpen = !graphOpen;
    $('btnGraph').classList.toggle('active', graphOpen);
    $('graphBox').classList.toggle('open', graphOpen);
    if (graphOpen) drawSpark();
  });

  $('btnResetMM').addEventListener('click', resetStats);

  $('btnSettings').addEventListener('click', () => {
    $('modalBg').classList.add('open');
    loadConfigIntoForm();
  });
  $('btnCloseModal').addEventListener('click', () => $('modalBg').classList.remove('open'));
  $('modalBg').addEventListener('click', e => {
    if (e.target === $('modalBg')) $('modalBg').classList.remove('open');
  });

  $('btnSaveCfg').addEventListener('click', async () => {
    const params = new URLSearchParams({
      r1: $('cfgR1').value,
      r2: $('cfgR2').value,
      vcal: $('cfgVcal').value,
      vdd: $('cfgVdd').value,
      rlow: $('cfgRlow').value,
      rhigh: $('cfgRhigh').value,
      rgpio: $('cfgRgpio').value,
      cthresh: $('cfgCthresh').value,
      passive: $('cfgPassive').checked ? '1' : '0',
      freq: $('cfgFreq').value
    });
    try {
      const res = await fetch('/api/config', {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: params.toString()
      });
      const d = await res.json();
      if (d.ok) {
        const maxV = 3.1 * ((Number(d.r1) + Number(d.r2)) / Number(d.r2));
        updateRatingsText(maxV, Number(d.cthresh));
      }
      toast(d.ok ? 'Saved to ESP32 flash!' : 'Save failed', !d.ok);
    } catch (e) {
      toast('Connection error', true);
    }
  });

  $('btnFactory').addEventListener('click', async () => {
    try {
      const res = await fetch('/api/config?reset=1', { method: 'POST' });
      const d = await res.json();
      if (d.ok) {
        loadConfigIntoForm();
        toast('Defaults restored!');
      }
    } catch (e) {
      toast('Connection error', true);
    }
  });

  $('btnClearZero').addEventListener('click', async () => {
    try {
      const res = await fetch('/api/zero?clear=1', { method: 'POST' });
      const d = await res.json();
      toast(d.ok ? 'Zero offset cleared' : 'Error', !d.ok);
    } catch (e) {
      toast('Connection error', true);
    }
  });

  $('btnTestBuzz').addEventListener('click', async () => {
    try {
      await fetch('/api/buzzer-test', { method: 'POST' });
      toast('Buzzer pulsed (200 ms)');
    } catch (e) {
      toast('Connection error', true);
    }
  });

  updateRatingsText(17.7, 50);
  updateDialUI(0);
  pollRead();
  setInterval(pollRead, 180);
})();
</script>
</body>
</html>
)rawliteral";

const char MANIFEST_JSON[] PROGMEM = R"rawliteral({
  "name": "ESP32 Smart Multimeter",
  "short_name": "ESP32 DMM",
  "description": "Wi-Fi Smart Digital Multimeter powered by ESP32 DevKit V1",
  "start_url": "/",
  "display": "standalone",
  "orientation": "portrait",
  "background_color": "#0b1120",
  "theme_color": "#d92d20",
  "icons": [
    {
      "src": "/icon.svg",
      "sizes": "any",
      "type": "image/svg+xml",
      "purpose": "any maskable"
    }
  ]
})rawliteral";

const char ICON_SVG[] PROGMEM = R"rawliteral(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 192 192">
  <rect width="192" height="192" rx="38" fill="#0b1120"/>
  <rect x="30" y="18" width="132" height="156" rx="24" fill="#d92d20"/>
  <rect x="42" y="30" width="108" height="132" rx="16" fill="#1e293b"/>
  <rect x="52" y="42" width="88" height="36" rx="6" fill="#9ad1ea"/>
  <text x="96" y="68" font-family="monospace" font-size="22" font-weight="900" fill="#0c1f2e" text-anchor="middle">3.52V</text>
  <circle cx="96" cy="118" r="28" fill="#0f172a" stroke="#475569" stroke-width="4"/>
  <rect x="74" y="112" width="44" height="12" rx="6" fill="#334155" transform="rotate(-32 96 118)"/>
  <circle cx="107" cy="111" r="4" fill="#ef4444"/>
  <circle cx="64" cy="151" r="6" fill="#f59e0b"/>
  <circle cx="96" cy="151" r="6" fill="#38bdf8"/>
  <circle cx="128" cy="151" r="6" fill="#ef4444"/>
</svg>)rawliteral";
