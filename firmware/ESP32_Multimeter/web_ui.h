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
    --page-bg: radial-gradient(circle at top, #1f2937 0%, #0b1120 100%);
    --shell-red: #d92d20;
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
    --modal-bg: #1e293b;
    --modal-border: #475569;
    --input-bg: #0f172a;
  }
  body.light {
    --page-bg: linear-gradient(180deg, #e2e8f0 0%, #cbd5e1 100%);
    --modal-bg: #ffffff;
    --modal-border: #cbd5e1;
    --input-bg: #f1f5f9;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  html, body {
    margin: 0; padding: 0;
    background: var(--page-bg);
    color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
    min-height: 100vh;
    display: flex;
    justify-content: center;
    align-items: flex-start;
    padding: 8px 8px 20px;
  }
  .meter {
    width: 100%;
    max-width: 404px;
    background: linear-gradient(160deg, var(--shell-red) 0%, #b91c1c 100%);
    border-radius: 34px;
    padding: 10px;
    box-shadow: 0 22px 50px rgba(0,0,0,0.55), inset 0 2px 3px rgba(255,255,255,0.28);
  }
  .face {
    background: linear-gradient(180deg, #273449 0%, #172030 60%, #111827 100%);
    border-radius: 26px;
    padding: 11px 11px 13px;
    border: 2px solid #0f172a;
    box-shadow: inset 0 2px 12px rgba(0,0,0,0.55);
  }
  .topbar {
    display: flex; justify-content: space-between; align-items: center;
    margin-bottom: 7px; gap: 6px;
  }
  .brand { display: flex; align-items: center; gap: 5px; }
  .brand-tag {
    background: var(--shell-red); color: #fff; font-weight: 800; font-size: 11px;
    letter-spacing: 0.7px; padding: 3px 7px; border-radius: 6px;
  }
  .model-name { font-size: 11px; font-weight: 700; color: #cbd5e1; letter-spacing: 0.5px; }
  .status-wrap { display: flex; align-items: center; gap: 5px; font-size: 11px; color: #94a3b8; }
  .dot {
    width: 9px; height: 9px; border-radius: 50%;
    background: var(--err); box-shadow: 0 0 6px var(--err);
    transition: background 0.2s, box-shadow 0.2s;
  }
  .dot.online { background: var(--ok); box-shadow: 0 0 8px var(--ok); }
  .icon-btn {
    border: 1px solid #334155; background: #1e293b; color: #e2e8f0;
    border-radius: 8px; padding: 4px 7px; font-size: 12px; cursor: pointer; line-height: 1.2;
  }
  .icon-btn:active { transform: scale(0.95); }

  /* LCD Screen */
  .lcd {
    background: linear-gradient(180deg, var(--lcd-bg) 0%, var(--lcd-bg-2) 100%);
    border-radius: 12px; border: 4px solid #0b1220;
    box-shadow: inset 0 4px 14px rgba(0,0,0,0.35), 0 0 12px rgba(56,189,248,0.18);
    padding: 7px 10px 8px; color: var(--lcd-ink); min-height: 104px;
    display: flex; flex-direction: column; justify-content: space-between;
    transition: box-shadow 0.15s;
  }
  .lcd.beeping { box-shadow: inset 0 4px 14px rgba(0,0,0,0.3), 0 0 18px rgba(34,197,94,0.85); }
  .lcd.overload { box-shadow: inset 0 4px 14px rgba(0,0,0,0.35), 0 0 16px rgba(239,68,68,0.75); }
  .lcd-top, .lcd-bot {
    display: flex; justify-content: space-between; align-items: center;
    font-size: 9.5px; font-weight: 800; letter-spacing: 0.4px;
  }
  .badges { display: flex; gap: 3px; flex-wrap: wrap; }
  .badge { opacity: 0.2; padding: 1px 3.5px; border-radius: 3px; transition: opacity 0.15s, background 0.15s; }
  .badge.on { opacity: 1; background: rgba(12,31,46,0.14); }
  .lcd-main { display: flex; justify-content: flex-end; align-items: baseline; gap: 5px; padding: 1px 0; }
  .lcd-value {
    font-family: "Courier New", ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
    font-size: 46px; font-weight: 900; line-height: 1; letter-spacing: -1px; font-variant-numeric: tabular-nums;
  }
  .lcd-unit { font-size: 20px; font-weight: 900; min-width: 28px; text-align: left; }
  .lcd-sub { color: var(--lcd-muted); font-weight: 700; font-variant-numeric: tabular-nums; }

  /* Ratings Strip */
  .ratings-strip {
    margin-top: 7px; padding: 4px 7px; border-radius: 8px;
    background: rgba(15,23,42,0.68); border: 1px solid #283548;
    font-size: 9.5px; font-weight: 700; color: #cbd5e1;
    text-align: center; letter-spacing: 0.15px; line-height: 1.35;
  }
  .ratings-strip .rv { color: #fde68a; }
  .ratings-strip .ro { color: #7dd3fc; }
  .ratings-strip .rc { color: #fdba74; }
  .ratings-strip .rp { color: #5eead4; }

  /* Quick Action Buttons (5 buttons) */
  .actions { display: grid; grid-template-columns: repeat(5, 1fr); gap: 4px; margin: 8px 0 6px; }
  .act-btn {
    border: none; border-radius: 8px; padding: 7px 2px; font-size: 9.5px; font-weight: 800;
    letter-spacing: 0.2px; cursor: pointer; background: #334155; color: #f8fafc;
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
    padding: 4px 9px; font-size: 10.5px; color: #cbd5e1; margin-bottom: 7px;
    font-variant-numeric: tabular-nums;
  }
  .minmax span strong { color: #f8fafc; }
  .mini-reset {
    background: transparent; border: 1px solid #475569; color: #cbd5e1;
    border-radius: 5px; font-size: 9.5px; padding: 2px 6px; cursor: pointer;
  }

  /* Live Sparkline + CSV Logger */
  .graph-box {
    display: none; background: #0f172a; border: 1px solid #334155;
    border-radius: 10px; padding: 6px 8px; margin-bottom: 7px;
  }
  .graph-box.open { display: block; }
  .graph-hdr {
    display: flex; justify-content: space-between; align-items: center;
    font-size: 10px; color: #94a3b8; margin-bottom: 4px; gap: 6px;
  }
  .log-btns { display: flex; gap: 4px; align-items: center; }
  .log-btn {
    border: 1px solid #475569; background: #1e293b; color: #e2e8f0;
    border-radius: 5px; font-size: 9.5px; font-weight: 800; padding: 2px 6px; cursor: pointer;
  }
  .log-btn.rec-on { background: #dc2626; border-color: #fca5a5; color: #fff; }
  .log-btn.csv-btn { background: #0284c7; border-color: #7dd3fc; color: #fff; }
  #spark { width: 100%; height: 70px; display: block; }

  /* 11-Position Rated Rotary Dial */
  .dial-area {
    position: relative; width: 100%; max-width: 318px; height: 278px;
    margin: 2px auto 7px; user-select: none;
  }
  .dial-ticks { position: absolute; inset: 0; width: 100%; height: 100%; pointer-events: none; }
  .grp-legend { position: absolute; font-size: 11px; font-weight: 900; pointer-events: none; opacity: 0.9; }
  .grp-v { right: 4px; top: 6px; color: #fde047; }
  .grp-o { left: 4px; top: 6px; color: #7dd3fc; }
  .dial-ring {
    position: absolute; left: 50%; top: 50%; width: 108px; height: 108px;
    transform: translate(-50%, -50%); border-radius: 50%;
    background: radial-gradient(circle at 35% 30%, #334155, #0f172a 85%);
    border: 3px solid #020617;
    box-shadow: 0 8px 20px rgba(0,0,0,0.6), inset 0 2px 4px rgba(255,255,255,0.12);
    display: flex; align-items: center; justify-content: center; cursor: pointer;
  }
  .knob {
    width: 92px; height: 22px; border-radius: 11px;
    background: linear-gradient(180deg, #475569 0%, #1e293b 55%, #0f172a 100%);
    box-shadow: 0 4px 10px rgba(0,0,0,0.65), inset 0 1px 1px rgba(255,255,255,0.22);
    position: relative; transform: rotate(-90deg);
    transition: transform 0.25s cubic-bezier(0.34, 1.56, 0.64, 1);
  }
  .knob::after {
    content: ""; position: absolute; right: 7px; top: 50%; transform: translateY(-50%);
    width: 15px; height: 5px; border-radius: 3px;
    background: #ef4444; box-shadow: 0 0 8px rgba(239,68,68,0.85);
  }
  .dial-lbl {
    position: absolute; transform: translate(-50%, -50%);
    background: #172030; border: 1px solid #334155; color: #cbd5e1;
    font-size: 9.5px; font-weight: 800; padding: 3.5px 6px; border-radius: 7px;
    cursor: pointer; transition: all 0.15s; white-space: nowrap; line-height: 1.1;
  }
  .dial-lbl.grp-dcv { color: #fde68a; border-color: rgba(245,158,11,0.45); }
  .dial-lbl.grp-dio { color: #86efac; border-color: rgba(34,197,94,0.45); }
  .dial-lbl.grp-cnt { color: #fdba74; border-color: rgba(249,115,22,0.45); }
  .dial-lbl.grp-ohm { color: #bae6fd; border-color: rgba(56,189,248,0.38); }
  .dial-lbl.grp-cap { color: #5eead4; border-color: rgba(45,212,191,0.45); }
  .dial-lbl.active {
    background: var(--gold); border-color: #fef08a; color: #111827;
    box-shadow: 0 0 12px rgba(245,158,11,0.65);
  }
  /* 11 positions spaced every 32.73 deg starting at -90 deg (top) */
  .pos-0  { left: 50.0%; top: 8.5%;  }  /* OFF     -90.0 deg */
  .pos-1  { left: 69.5%; top: 15.5%; }  /* 2V      -57.3 deg */
  .pos-2  { left: 82.8%; top: 32.8%; }  /* 18V     -24.5 deg */
  .pos-3  { left: 85.8%; top: 55.8%; }  /* AUTO V   +8.2 deg */
  .pos-4  { left: 77.2%; top: 76.9%; }  /* DIODE   +40.9 deg */
  .pos-5  { left: 60.2%; top: 89.6%; }  /* CONT    +73.6 deg */
  .pos-6  { left: 39.8%; top: 89.6%; }  /* 200Ω   +106.4 deg */
  .pos-7  { left: 22.8%; top: 76.9%; }  /* 2k     +139.1 deg */
  .pos-8  { left: 14.2%; top: 55.8%; }  /* 200k   +171.8 deg */
  .pos-9  { left: 17.2%; top: 32.8%; }  /* 1M     +204.5 deg */
  .pos-10 { left: 30.5%; top: 15.5%; }  /* CAP    +237.3 deg */

  /* Quick Category Pills (6 pills) */
  .pills { display: grid; grid-template-columns: repeat(6, 1fr); gap: 4px; margin-bottom: 9px; }
  .pill {
    border: 1px solid #334155; background: #0f172a; color: #94a3b8;
    font-size: 9.5px; font-weight: 800; padding: 5.5px 1px; border-radius: 7px; cursor: pointer; text-align: center;
  }
  .pill.active { background: #1d4ed8; border-color: #60a5fa; color: #ffffff; }

  /* Probe Jack Indicators */
  .jacks {
    display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px;
    border-top: 1px solid #334155; padding-top: 9px; text-align: center;
  }
  .jack { display: flex; flex-direction: column; align-items: center; gap: 2.5px; }
  .jack-lbl { font-size: 9.5px; font-weight: 800; letter-spacing: 0.3px; color: #cbd5e1; }
  .jack-lbl.v-lbl { color: #fca5a5; }
  .jack-lbl.o-lbl { color: #fde68a; }
  .jack-rate { font-size: 8.8px; font-weight: 700; color: #94a3b8; line-height: 1.2; }
  .socket {
    width: 34px; height: 34px; border-radius: 50%; background: #020617;
    border: 4px solid #475569; box-shadow: inset 0 4px 8px rgba(0,0,0,0.85); transition: all 0.2s;
  }
  .jack.lit-com .socket { border-color: #38bdf8; box-shadow: 0 0 12px rgba(56,189,248,0.65), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-v .socket { border-color: #ef4444; box-shadow: 0 0 14px rgba(239,68,68,0.85), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-ohm .socket { border-color: #f59e0b; box-shadow: 0 0 14px rgba(245,158,11,0.85), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack-hint { text-align: center; font-size: 10px; color: #cbd5e1; margin-top: 6px; min-height: 14px; }
  .safety-bar { margin-top: 5px; text-align: center; font-size: 9.5px; color: #fca5a5; opacity: 0.92; }

  /* Settings Modal */
  .modal-bg {
    display: none; position: fixed; inset: 0; background: rgba(2,6,23,0.82);
    z-index: 50; justify-content: center; align-items: center; padding: 12px;
  }
  .modal-bg.open { display: flex; }
  .modal {
    width: 100%; max-width: 394px; max-height: 92vh; overflow-y: auto;
    background: var(--modal-bg); border: 1px solid var(--modal-border); border-radius: 16px;
    padding: 15px; box-shadow: 0 20px 50px rgba(0,0,0,0.65); color: #e2e8f0;
  }
  body.light .modal { color: #0f172a; }
  .modal h2 { margin: 0 0 10px; font-size: 15px; display: flex; justify-content: space-between; align-items: center; }
  .pref-bar {
    display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-bottom: 10px;
  }
  .autocal-box {
    background: rgba(56,189,248,0.12); border: 1px solid rgba(56,189,248,0.4);
    border-radius: 10px; padding: 8px 10px; margin-bottom: 10px;
  }
  .autocal-box label { display: block; font-size: 11px; font-weight: 700; margin-bottom: 4px; }
  .autocal-row { display: flex; gap: 6px; }
  .autocal-row input {
    flex: 1; background: var(--input-bg); border: 1px solid var(--modal-border);
    color: inherit; border-radius: 7px; padding: 6px 8px; font-size: 13px;
  }
  .field-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .field label { display: block; font-size: 10.5px; color: var(--muted); margin-bottom: 2px; }
  body.light .field label { color: #475569; }
  .field input {
    width: 100%; background: var(--input-bg); border: 1px solid var(--modal-border);
    color: inherit; border-radius: 8px; padding: 6px 8px; font-size: 12.5px;
  }
  .field-full { grid-column: 1 / -1; }
  .chk-row { display: flex; align-items: center; gap: 8px; font-size: 12px; margin: 4px 0; }
  .chk-row input { width: auto; }
  .modal-btns { display: grid; grid-template-columns: 1fr 1fr; gap: 7px; margin-top: 10px; }
  .btn { border: none; border-radius: 9px; padding: 8px 9px; font-size: 11.5px; font-weight: 700; cursor: pointer; color: #fff; background: #334155; }
  .btn-primary { background: #2563eb; }
  .btn-danger  { background: #dc2626; }
  .btn-green   { background: #16a34a; }
  .btn-sky     { background: #0284c7; }
  .toast { margin-top: 7px; font-size: 11px; text-align: center; color: #86efac; min-height: 15px; }
  body.light .toast { color: #15803d; }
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
          <span class="badge" id="bCAP">CAP</span>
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
      <span class="rc">&le;50&Omega;</span> &middot;
      <span class="rp">CAP: 10nF&ndash;2mF</span>
    </div>

    <div class="actions">
      <button class="act-btn gold" id="btnHold">HOLD</button>
      <button class="act-btn sky" id="btnZero">ZERO</button>
      <button class="act-btn" id="btnBeep">BEEP</button>
      <button class="act-btn" id="btnVoice">VOICE</button>
      <button class="act-btn" id="btnGraph">GRAPH</button>
    </div>

    <div class="minmax">
      <span>MIN: <strong id="minVal">--</strong></span>
      <span>MAX: <strong id="maxVal">--</strong></span>
      <button class="mini-reset" id="btnResetMM">CLR</button>
    </div>

    <div class="graph-box" id="graphBox">
      <div class="graph-hdr">
        <span id="graphSpan">Live Trace</span>
        <div class="log-btns">
          <span id="logCount">0 pts</span>
          <button class="log-btn" id="btnRec">REC</button>
          <button class="log-btn csv-btn" id="btnCsv">CSV</button>
        </div>
      </div>
      <canvas id="spark" width="340" height="70"></canvas>
    </div>

    <div class="dial-area">
      <svg class="dial-ticks" viewBox="0 0 318 278" aria-hidden="true">
        <circle cx="159" cy="139" r="76" fill="none" stroke="rgba(148,163,184,0.22)" stroke-width="1.5" stroke-dasharray="3 5"/>
      </svg>
      <span class="grp-legend grp-o">&Omega; / F</span>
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
      <button class="dial-lbl grp-ohm pos-9" data-mode="9">1M</button>
      <button class="dial-lbl grp-cap pos-10" data-mode="10">CAP &micro;F</button>
    </div>

    <div class="pills">
      <button class="pill active" data-cat="off" data-mode="0">OFF</button>
      <button class="pill" data-cat="dcv" data-mode="3">DC V</button>
      <button class="pill" data-cat="cont" data-mode="5">CONT</button>
      <button class="pill" data-cat="ohm" data-mode="9">OHM</button>
      <button class="pill" data-cat="diode" data-mode="4">LED</button>
      <button class="pill" data-cat="cap" data-mode="10">CAP</button>
    </div>

    <div class="jacks">
      <div class="jack" id="jackOhm">
        <div class="socket"></div>
        <span class="jack-lbl o-lbl">&Omega; / &#8226;))) / CAP</span>
        <span class="jack-rate" id="jackOhmRate">MAX 3.3V &middot; NO PWR</span>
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
    <div class="safety-bar" id="safetyBar">&#9888; Low-Voltage DC Only &mdash; NEVER connect to AC Mains!</div>
  </div>
</div>

<!-- Settings Modal -->
<div class="modal-bg" id="modalBg">
  <div class="modal">
    <h2>
      <span id="cfgTitle">Calibration &amp; Hardware</span>
      <button class="icon-btn" id="btnCloseModal">&times;</button>
    </h2>

    <div class="pref-bar">
      <button class="btn" id="btnLang">Lang: English</button>
      <button class="btn" id="btnTheme">Theme: Dark</button>
    </div>

    <div class="autocal-box">
      <label for="calRefV" id="lblAutoCal">&#9889; One-Tap Voltage Auto-Cal (known DC source on V+)</label>
      <div class="autocal-row">
        <input type="number" id="calRefV" step="0.01" min="0.5" max="40" value="5.00" placeholder="5.00">
        <button class="btn btn-sky" id="btnAutoCal">Auto-Calibrate</button>
      </div>
    </div>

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
          <label for="cfgPassive" style="margin:0;color:inherit">Passive piezo buzzer (use PWM tone)</label>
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
    0: -90, 1: -57.3, 2: -24.5, 3: 8.2, 4: 40.9, 5: 73.6,
    6: 106.4, 7: 139.1, 8: 171.8, 9: 204.5, 10: 237.3
  };
  const MODE_CAT = {
    0: 'off', 1: 'dcv', 2: 'dcv', 3: 'dcv', 4: 'diode',
    5: 'cont', 6: 'ohm', 7: 'ohm', 8: 'ohm', 9: 'ohm', 10: 'cap'
  };

  const I18N = {
    en: {
      live: 'Live', offline: 'Offline',
      hold: 'HOLD', zero: 'ZERO', beep: 'BEEP', voice: 'VOICE', graph: 'GRAPH',
      hintOff: 'Select a range on the dial',
      hintDcv: m => `Red probe in V (MAX ${m}V DC) + Black in COM`,
      hintOhm: 'Red probe in \u03A9 (D35) + Black in COM \u2014 NO VOLTAGE!',
      hintCap: 'Discharge capacitor first! Connect to \u03A9+ & COM',
      safety: '\u26A0 Low-Voltage DC Only \u2014 NEVER connect to AC Mains!',
      langBtn: 'Lang: English',
      darkBtn: 'Theme: Dark',
      lightBtn: 'Theme: Light',
      cfgTitle: 'Calibration & Hardware',
      autoCalLbl: '\u26A1 One-Tap Voltage Auto-Cal (known DC source on V+)',
      autoCalBtn: 'Auto-Calibrate',
      ohmRate: 'MAX 3.3V \u00B7 NO PWR',
      spokenOl: 'Open circuit',
      spokenShort: 'Short',
      spokenDisch: 'Discharge capacitor'
    },
    bn: {
      live: '\u09B2\u09BE\u0987\u09AD', offline: '\u0985\u09AB\u09B2\u09BE\u0987\u09A8',
      hold: '\u09B9\u09CB\u09B2\u09CD\u09A1', zero: '\u099C\u09BF\u09B0\u09CB', beep: '\u09AC\u09BF\u09AA', voice: '\u09AD\u09DF\u09C7\u09B8', graph: '\u0997\u09CD\u09B0\u09BE\u09AB',
      hintOff: '\u09A1\u09BE\u09DF\u09BE\u09B2 \u09A5\u09C7\u0995\u09C7 \u09B0\u09C7\u099E\u09CD\u099C \u09B8\u09BF\u09B2\u09C7\u0995\u09CD\u099F \u0995\u09B0\u09C1\u09A8',
      hintDcv: m => `V \u09AA\u09CD\u09B0\u09CB\u09AC (\u09B8\u09B0\u09CD\u09AC\u09CB\u099A\u09CD\u099A ${m}V DC) + COM (\u0995\u09BE\u09B2\u09CB)`,
      hintOhm: '\u03A9+ (D35) + COM \u2014 \u0995\u09CB\u09A8\u09CB \u09AC\u09CD\u09AF\u09BE\u099F\u09BE\u09B0\u09BF \u09B2\u09BE\u0997\u09BE\u09AC\u09C7\u09A8 \u09A8\u09BE!',
      hintCap: '\u0986\u0997\u09C7 \u0995\u09CD\u09AF\u09BE\u09AA\u09BE\u09B8\u09BF\u099F\u09B0 \u09A1\u09BF\u09B8\u099A\u09BE\u09B0\u09CD\u099C \u0995\u09B0\u09C7 \u03A9+ \u0993 COM-\u098F \u09B2\u09BE\u0997\u09BE\u09A8',
      safety: '\u26A0 \u09B6\u09C1\u09A7\u09C1 \u09B2\u09CB-\u09AD\u09CB\u09B2\u09CD\u099F\u09C7\u099C DC \u2014 220V AC-\u09A4\u09C7 \u0995\u0996\u09A8\u09CB \u09B2\u09BE\u0997\u09BE\u09AC\u09C7\u09A8 \u09A8\u09BE!',
      langBtn: '\u09AD\u09BE\u09B7\u09BE: \u09AC\u09BE\u0982\u09B2\u09BE',
      darkBtn: '\u09A5\u09BF\u09AE: \u09A1\u09BE\u09B0\u09CD\u0995',
      lightBtn: '\u09A5\u09BF\u09AE: \u09B2\u09BE\u0987\u099F',
      cfgTitle: '\u0995\u09CD\u09AF\u09BE\u09B2\u09BF\u09AC\u09CD\u09B0\u09C7\u09B6\u09A8 \u0993 \u09B8\u09C7\u099F\u09BF\u0982\u09B8',
      autoCalLbl: '\u26A1 \u0985\u099F\u09CB-\u0995\u09CD\u09AF\u09BE\u09B2\u09BF\u09AC\u09CD\u09B0\u09C7\u09B6\u09A8 (V+ \u098F \u099C\u09BE\u09A8\u09BE DC \u09AD\u09CB\u09B2\u09CD\u099F\u09C7\u099C \u09A6\u09BF\u09A8)',
      autoCalBtn: '\u0985\u099F\u09CB-\u0995\u09CD\u09AF\u09BE\u09B2',
      ohmRate: '\u09B8\u09B0\u09CD\u09AC\u09CB\u099A\u09CD\u099A 3.3V \u00B7 NO PWR',
      spokenOl: 'Open circuit',
      spokenShort: 'Short',
      spokenDisch: 'Discharge capacitor'
    }
  };

  let currentMode = 0;
  let held = false;
  let phoneBeepEnabled = false;
  let voiceEnabled = false;
  let graphOpen = false;
  let recording = false;
  let polling = false;
  let minNum = null, maxNum = null;
  let lastUnit = '';
  let history = [];
  let logRows = [];
  let lastSpokenKey = '';
  let lastSpokenMs = 0;
  let maxVRated = 17.7;
  let contThresh = 50;
  let lang = 'en';
  let theme = 'dark';
  let audioCtx = null, osc = null, gain = null;

  try {
    lang = localStorage.getItem('dmm_lang') || 'en';
    theme = localStorage.getItem('dmm_theme') || 'dark';
  } catch (e) {}

  const $ = id => document.getElementById(id);

  function applyPrefs() {
    const t = I18N[lang] || I18N.en;
    document.body.classList.toggle('light', theme === 'light');
    $('btnLang').textContent = t.langBtn;
    $('btnTheme').textContent = theme === 'light' ? t.lightBtn : t.darkBtn;
    $('btnHold').textContent = t.hold;
    $('btnZero').textContent = t.zero;
    $('btnBeep').textContent = t.beep;
    $('btnVoice').textContent = t.voice;
    $('btnGraph').textContent = t.graph;
    $('safetyBar').textContent = t.safety;
    $('cfgTitle').textContent = t.cfgTitle;
    $('lblAutoCal').textContent = t.autoCalLbl;
    $('btnAutoCal').textContent = t.autoCalBtn;
    $('jackOhmRate').textContent = t.ohmRate;
    updateDialUI(currentMode);
  }

  function updateRatingsText(maxV, cth) {
    if (isFinite(maxV) && maxV > 0) maxVRated = maxV;
    if (isFinite(cth) && cth > 0) contThresh = Math.round(cth);
    $('lblMaxV').textContent = `${Math.round(maxVRated)}V`;
    $('lblCont').textContent = `\u2022))) ${contThresh}\u03A9`;
    $('jackVRate').textContent = `MAX ${maxVRated.toFixed(1)}V DC`;
    $('ratingsStrip').innerHTML =
      `<span class="rv">DC: 0&ndash;${maxVRated.toFixed(1)}V</span> &middot; ` +
      `<span class="ro">&Omega;: 0&ndash;1M&Omega;</span> &middot; ` +
      `<span class="rc">&le;${contThresh}&Omega;</span> &middot; ` +
      `<span class="rp">CAP: 10nF&ndash;2mF</span>`;
  }

  function speakText(text) {
    if (!text) return;
    if (window.AndroidBridge && typeof window.AndroidBridge.speak === 'function') {
      try { window.AndroidBridge.speak(text); return; } catch (e) {}
    }
    try {
      if ('speechSynthesis' in window) {
        window.speechSynthesis.cancel();
        const u = new SpeechSynthesisUtterance(text);
        u.rate = 1.05;
        window.speechSynthesis.speak(u);
      }
    } catch (e) {}
  }

  function maybeSpeak(d) {
    if (!voiceEnabled || held || d.mode === 0) return;
    const t = I18N[lang] || I18N.en;
    const now = Date.now();
    let msg = '';
    let key = '';
    if (d.display === 'DISCH') {
      msg = t.spokenDisch;
      key = 'DISCH';
    } else if (d.overload) {
      msg = t.spokenOl;
      key = 'OL_' + d.mode;
    } else if (d.mode === 5 && d.beeping) {
      msg = t.spokenShort;
      key = 'SHORT';
    } else {
      const unitWord = { 'V': 'volts', '\u03A9': 'ohms', 'k\u03A9': 'kilo ohms', 'M\u03A9': 'mega ohms', 'nF': 'nano farads', '\u00B5F': 'micro farads' }[d.unit] || d.unit;
      msg = `${d.display} ${unitWord}`;
      key = `${d.mode}_${d.display}_${d.unit}`;
    }
    if (key !== lastSpokenKey || (now - lastSpokenMs) >= 2600) {
      if ((now - lastSpokenMs) >= 1100) {
        lastSpokenKey = key;
        lastSpokenMs = now;
        speakText(msg);
      }
    }
  }

  function setAudioBeep(active) {
    if (!phoneBeepEnabled || !active) {
      if (gain && audioCtx) gain.gain.setTargetAtTime(0, audioCtx.currentTime, 0.01);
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
    const t = I18N[lang] || I18N.en;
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
    $('bCAP').classList.toggle('on', mode === 10);
    $('bAUTO').classList.toggle('on', mode === 3 || mode === 9 || mode === 10);

    $('jackCom').classList.toggle('lit-com', mode !== 0);
    $('jackV').classList.toggle('lit-v', cat === 'dcv');
    $('jackOhm').classList.toggle('lit-ohm', mode >= 4);

    if (mode === 0) $('jackHint').textContent = t.hintOff;
    else if (cat === 'dcv') $('jackHint').textContent = t.hintDcv(maxVRated.toFixed(1));
    else if (mode === 10) $('jackHint').textContent = t.hintCap;
    else $('jackHint').textContent = t.hintOhm;
  }

  function resetStats() {
    minNum = null; maxNum = null; history = [];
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
      $('graphSpan').textContent = 'Live Trace';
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

  function exportCsv() {
    if (!logRows.length) {
      alert('No data recorded yet. Tap REC inside GRAPH first.');
      return;
    }
    const header = 'timestamp,mode,range,value,unit,raw_mv\n';
    const body = logRows.map(r => r.join(',')).join('\n');
    const csv = header + body;
    const filename = `esp32_dmm_${Date.now()}.csv`;
    if (window.AndroidBridge && typeof window.AndroidBridge.shareCsv === 'function') {
      try { window.AndroidBridge.shareCsv(filename, csv); return; } catch (e) {}
    }
    const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = filename;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
  }

  async function setMode(mode) {
    held = false;
    $('btnHold').classList.remove('hold-on');
    $('bHOLD').classList.remove('on');
    updateDialUI(mode);
    resetStats();
    setAudioBeep(false);
    lastSpokenKey = '';
    try {
      await fetch(`/api/mode?m=${mode}`, { method: 'POST' });
    } catch (e) {}
  }

  async function pollRead() {
    if (polling) return;
    polling = true;
    const t = I18N[lang] || I18N.en;
    try {
      const res = await fetch('/api/read', { cache: 'no-store' });
      if (!res.ok) throw new Error('HTTP ' + res.status);
      const d = await res.json();

      $('connDot').classList.add('online');
      $('connText').textContent = t.live;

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
        maybeSpeak(d);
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

          if (recording && logRows.length < 3600) {
            logRows.push([
              new Date().toISOString(),
              d.mode,
              `"${String(d.range || '').replace(/"/g, '')}"`,
              val.toFixed(3),
              `"${String(d.unit || '')}"`,
              Number(d.rawMv || 0).toFixed(1)
            ]);
            $('logCount').textContent = `${logRows.length} pts`;
          }
        }
      }
    } catch (e) {
      $('connDot').classList.remove('online');
      $('connText').textContent = t.offline;
      setAudioBeep(false);
    } finally {
      polling = false;
    }
  }

  function toast(msg, isErr) {
    const el = $('cfgToast');
    el.style.color = isErr ? '#fca5a5' : (theme === 'light' ? '#15803d' : '#86efac');
    el.textContent = msg;
    setTimeout(() => { if (el.textContent === msg) el.textContent = ''; }, 3500);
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
  $('dialRing').addEventListener('click', () => setMode((currentMode + 1) % 11));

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

  $('btnVoice').addEventListener('click', () => {
    voiceEnabled = !voiceEnabled;
    $('btnVoice').classList.toggle('active', voiceEnabled);
    lastSpokenKey = '';
    lastSpokenMs = 0;
    if (voiceEnabled) speakText(lang === 'bn' ? 'Voice on' : 'Voice readout on');
  });

  $('btnGraph').addEventListener('click', () => {
    graphOpen = !graphOpen;
    $('btnGraph').classList.toggle('active', graphOpen);
    $('graphBox').classList.toggle('open', graphOpen);
    if (graphOpen) drawSpark();
  });

  $('btnRec').addEventListener('click', () => {
    recording = !recording;
    $('btnRec').classList.toggle('rec-on', recording);
    $('btnRec').textContent = recording ? 'STOP' : 'REC';
    if (recording) {
      logRows = [];
      $('logCount').textContent = '0 pts';
    }
  });

  $('btnCsv').addEventListener('click', exportCsv);
  $('btnResetMM').addEventListener('click', resetStats);

  $('btnSettings').addEventListener('click', () => {
    $('modalBg').classList.add('open');
    loadConfigIntoForm();
  });
  $('btnCloseModal').addEventListener('click', () => $('modalBg').classList.remove('open'));
  $('modalBg').addEventListener('click', e => {
    if (e.target === $('modalBg')) $('modalBg').classList.remove('open');
  });

  $('btnLang').addEventListener('click', () => {
    lang = (lang === 'en') ? 'bn' : 'en';
    try { localStorage.setItem('dmm_lang', lang); } catch (e) {}
    applyPrefs();
  });

  $('btnTheme').addEventListener('click', () => {
    theme = (theme === 'dark') ? 'light' : 'dark';
    try { localStorage.setItem('dmm_theme', theme); } catch (e) {}
    applyPrefs();
  });

  $('btnAutoCal').addEventListener('click', async () => {
    const refVal = Number($('calRefV').value);
    if (!isFinite(refVal) || refVal < 0.5 || refVal > 40) {
      toast('Enter known DC voltage (0.5 - 40 V)', true);
      return;
    }
    try {
      const res = await fetch(`/api/autocal?ref=${encodeURIComponent(refVal)}`, { method: 'POST' });
      const d = await res.json();
      if (d.ok) {
        $('cfgVcal').value = d.vcal;
        toast(`Calibrated! voltCal = ${d.vcal}`);
      } else {
        toast(d.message || 'Auto-cal failed', true);
      }
    } catch (e) {
      toast('Connection error', true);
    }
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

  applyPrefs();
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
