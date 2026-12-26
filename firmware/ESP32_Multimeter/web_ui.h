#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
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
  .guide-btn {
    background: rgba(2,132,199,0.28); border-color: #38bdf8; color: #e0f2fe;
    font-size: 10.5px; font-weight: 800; padding: 4px 7px; white-space: nowrap;
  }

  /* Responsive Full-Screen Phone Mode */
  @media (max-width: 540px) {
    html, body {
      padding: 0;
      min-height: 100dvh;
      overflow-x: hidden;
      align-items: stretch;
    }
    .meter {
      max-width: 100%;
      min-height: 100dvh;
      border-radius: 0;
      padding: 6px;
      display: flex;
      flex-direction: column;
      box-shadow: none;
    }
    .face {
      flex: 1;
      display: flex;
      flex-direction: column;
      justify-content: space-between;
      border-radius: 18px;
      padding: 9px 10px 10px;
    }
  }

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
  .ratings-strip .rm { color: #fda4af; }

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
  .dial-lbl.grp-ma  { color: #fda4af; border-color: rgba(251,113,133,0.52); }
  .dial-lbl.active {
    background: var(--gold); border-color: #fef08a; color: #111827;
    box-shadow: 0 0 12px rgba(245,158,11,0.65);
  }
  /* 12 clock-face positions spaced every 30 deg starting at -90 deg (top) */
  .pos-0  { left: 50.0%; top: 8.5%;  }  /* OFF     -90 deg */
  .pos-1  { left: 69.5%; top: 14.1%; }  /* 2V      -60 deg */
  .pos-2  { left: 83.8%; top: 29.3%; }  /* 18V     -30 deg */
  .pos-3  { left: 89.0%; top: 50.0%; }  /* AUTO V    0 deg */
  .pos-4  { left: 83.8%; top: 70.7%; }  /* DIODE   +30 deg */
  .pos-5  { left: 69.5%; top: 85.9%; }  /* CONT    +60 deg */
  .pos-6  { left: 50.0%; top: 91.5%; }  /* 200Ω    +90 deg */
  .pos-7  { left: 30.5%; top: 85.9%; }  /* 2k     +120 deg */
  .pos-8  { left: 16.2%; top: 70.7%; }  /* 200k   +150 deg */
  .pos-9  { left: 11.0%; top: 50.0%; }  /* 1M     +180 deg */
  .pos-10 { left: 16.2%; top: 29.3%; }  /* CAP    +210 deg */
  .pos-11 { left: 30.5%; top: 14.1%; }  /* DC mA  +240 deg */

  /* Quick Category Pills (7 pills) */
  .pills { display: grid; grid-template-columns: repeat(7, 1fr); gap: 3px; margin-bottom: 8px; }
  .pill {
    border: 1px solid #334155; background: #0f172a; color: #94a3b8;
    font-size: 9px; font-weight: 800; padding: 5.5px 1px; border-radius: 7px; cursor: pointer; text-align: center;
  }
  .pill.active { background: #1d4ed8; border-color: #60a5fa; color: #ffffff; }

  /* Probe Jack Indicators (4 jacks) */
  .jacks {
    display: grid; grid-template-columns: repeat(4, 1fr); gap: 4px;
    border-top: 1px solid #334155; padding-top: 8px; text-align: center;
  }
  .jack { display: flex; flex-direction: column; align-items: center; gap: 2px; }
  .jack-lbl { font-size: 8.8px; font-weight: 800; letter-spacing: 0.2px; color: #cbd5e1; white-space: nowrap; }
  .jack-lbl.v-lbl { color: #fca5a5; }
  .jack-lbl.o-lbl { color: #fde68a; }
  .jack-lbl.m-lbl { color: #fda4af; }
  .jack-rate { font-size: 7.8px; font-weight: 700; color: #94a3b8; line-height: 1.15; }
  .socket {
    width: 30px; height: 30px; border-radius: 50%; background: #020617;
    border: 4px solid #475569; box-shadow: inset 0 4px 8px rgba(0,0,0,0.85); transition: all 0.2s;
  }
  .jack.lit-com .socket { border-color: #38bdf8; box-shadow: 0 0 12px rgba(56,189,248,0.65), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-v .socket { border-color: #ef4444; box-shadow: 0 0 14px rgba(239,68,68,0.85), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-ohm .socket { border-color: #f59e0b; box-shadow: 0 0 14px rgba(245,158,11,0.85), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack.lit-ma .socket { border-color: #fb7185; box-shadow: 0 0 14px rgba(251,113,133,0.9), inset 0 4px 8px rgba(0,0,0,0.8); }
  .jack-hint { text-align: center; font-size: 10px; color: #cbd5e1; margin-top: 6px; min-height: 14px; cursor: pointer; text-decoration: underline dotted rgba(148,163,184,0.45); }
  .safety-bar { margin-top: 4px; text-align: center; font-size: 9.2px; color: #fca5a5; opacity: 0.92; }

  /* Shunt presets inside Settings */
  .shunt-presets { display: grid; grid-template-columns: repeat(3, 1fr); gap: 5px; margin-bottom: 6px; }
  .preset-btn {
    border: 1px solid #fb7185; background: rgba(251,113,133,0.14); color: inherit;
    border-radius: 7px; font-size: 9.5px; font-weight: 800; padding: 5px 2px; cursor: pointer;
  }
  .preset-btn:active { transform: scale(0.96); }

  /* Connection Guide Modal */
  .guide-tabs {
    display: grid; grid-template-columns: repeat(3, 1fr); gap: 5px; margin-bottom: 10px;
  }
  .gtab {
    border: 1px solid var(--modal-border); background: var(--input-bg); color: inherit;
    border-radius: 8px; padding: 6px 4px; font-size: 10.5px; font-weight: 800; cursor: pointer;
  }
  .gtab.active { background: #0284c7; border-color: #7dd3fc; color: #fff; }
  .guide-svg-box {
    background: #0b1220; border: 1px solid #334155; border-radius: 12px;
    padding: 8px; margin-bottom: 10px; text-align: center;
  }
  .guide-svg-box svg { width: 100%; height: auto; display: block; }
  .guide-steps {
    margin: 0 0 9px 16px; padding: 0; font-size: 11.5px; line-height: 1.5;
  }
  .guide-steps li { margin-bottom: 4px; }
  .guide-warn {
    background: rgba(220,38,38,0.16); border: 1px solid rgba(248,113,113,0.65);
    color: #fecaca; border-radius: 9px; padding: 8px 10px; font-size: 11px; font-weight: 700; line-height: 1.4;
  }
  body.light .guide-warn { background: #fee2e2; color: #991b1b; border-color: #f87171; }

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
        <button class="icon-btn guide-btn" id="btnGuide" title="How to Connect">&#128268; Guide</button>
        <button class="icon-btn" id="btnSettings" title="Calibration & Settings">&#9881;</button>
      </div>
    </div>

    <div class="lcd" id="lcdBox">
      <div class="lcd-top">
        <div class="badges">
          <span class="badge" id="bDC">DC</span>
          <span class="badge" id="bMA">mA</span>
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
      <span class="rm">mA: 0&ndash;158mA</span> &middot;
      <span class="ro">&Omega;: 0&ndash;1M&Omega;</span> &middot;
      <span class="rp">CAP</span>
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
      <button class="dial-lbl grp-ma pos-11" data-mode="11" id="lblMa">DC mA</button>
    </div>

    <div class="pills">
      <button class="pill active" data-cat="off" data-mode="0">OFF</button>
      <button class="pill" data-cat="dcv" data-mode="3">DC V</button>
      <button class="pill" data-cat="ma" data-mode="11">mA</button>
      <button class="pill" data-cat="cont" data-mode="5">CONT</button>
      <button class="pill" data-cat="ohm" data-mode="9">OHM</button>
      <button class="pill" data-cat="diode" data-mode="4">LED</button>
      <button class="pill" data-cat="cap" data-mode="10">CAP</button>
    </div>

    <div class="jacks">
      <div class="jack" id="jackOhm">
        <div class="socket"></div>
        <span class="jack-lbl o-lbl">&Omega;/&#8226;)))/F</span>
        <span class="jack-rate" id="jackOhmRate">NO PWR</span>
      </div>
      <div class="jack" id="jackCom">
        <div class="socket"></div>
        <span class="jack-lbl">COM</span>
        <span class="jack-rate">GND</span>
      </div>
      <div class="jack" id="jackV">
        <div class="socket"></div>
        <span class="jack-lbl v-lbl">V&#9107; DC</span>
        <span class="jack-rate" id="jackVRate">MAX 17.7V</span>
      </div>
      <div class="jack" id="jackMa">
        <div class="socket"></div>
        <span class="jack-lbl m-lbl">mA (D32)</span>
        <span class="jack-rate" id="jackMaRate">158mA&middot;10&Omega;</span>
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
      <div class="field field-full" style="border-top:1px solid var(--modal-border);padding-top:7px;margin-top:2px;">
        <label style="margin-bottom:4px;">DC mA Shunt Presets (D32 + 10k&Omega; prot, 1/4W):</label>
        <div class="shunt-presets">
          <button type="button" class="preset-btn" data-shunt="100">100&Omega; (1-30mA)</button>
          <button type="button" class="preset-btn" data-shunt="10">10&Omega; (10-120mA)</button>
          <button type="button" class="preset-btn" data-shunt="1">1&Omega; (100-500mA)</button>
        </div>
      </div>
      <div class="field">
        <label for="cfgRshunt">R_shunt D32 (&Omega;)</label>
        <input type="number" id="cfgRshunt" step="0.5" min="0.1" max="1000">
      </div>
      <div class="field">
        <label for="cfgIcal">Current Cal Multiplier</label>
        <input type="number" id="cfgIcal" step="0.001" min="0.5" max="1.5">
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

<!-- Interactive Connection Guide Modal -->
<div class="modal-bg" id="guideModalBg">
  <div class="modal">
    <h2>
      <span id="guideTitle">&#128268; How to Connect Circuit</span>
      <button class="icon-btn" id="btnCloseGuide">&times;</button>
    </h2>
    <div class="guide-tabs" id="guideTabs">
      <button type="button" class="gtab" data-tab="dcv">DC V</button>
      <button type="button" class="gtab" data-tab="ma">DC mA</button>
      <button type="button" class="gtab" data-tab="ohm">&Omega; / CONT</button>
      <button type="button" class="gtab" data-tab="diode">DIODE / LED</button>
      <button type="button" class="gtab" data-tab="cap">CAP &micro;F</button>
      <button type="button" class="gtab" data-tab="pinout">PINOUT</button>
    </div>
    <div class="guide-svg-box" id="guideSvg"></div>
    <ol class="guide-steps" id="guideSteps"></ol>
    <div class="guide-warn" id="guideWarn"></div>
  </div>
</div>

<script>
(function() {
  const DIAL_ANGLES = {
    0: -90, 1: -60, 2: -30, 3: 0, 4: 30, 5: 60,
    6: 90, 7: 120, 8: 150, 9: 180, 10: 210, 11: 240
  };
  const MODE_CAT = {
    0: 'off', 1: 'dcv', 2: 'dcv', 3: 'dcv', 4: 'diode',
    5: 'cont', 6: 'ohm', 7: 'ohm', 8: 'ohm', 9: 'ohm', 10: 'cap', 11: 'ma'
  };
  const MODE_TO_TAB = {
    0: 'pinout', 1: 'dcv', 2: 'dcv', 3: 'dcv', 4: 'diode',
    5: 'ohm', 6: 'ohm', 7: 'ohm', 8: 'ohm', 9: 'ohm', 10: 'cap', 11: 'ma'
  };

  const I18N = {
    en: {
      live: 'Live', offline: 'Offline',
      hold: 'HOLD', zero: 'ZERO', beep: 'BEEP', voice: 'VOICE', graph: 'GRAPH',
      guideBtn: '\uD83D\uDD0C Guide',
      guideTitle: '\uD83D\uDD0C How to Connect Circuit',
      hintOff: 'Tap dial or \uD83D\uDD0C Guide for wiring help',
      hintDcv: m => `V+ (MAX ${m}V DC) + COM (GND) \u2014 Tap for diagram`,
      hintMa: m => `SERIES Low-Side! I+ (D32, MAX ${m}mA) + COM \u2014 Tap for diagram`,
      hintOhm: '\u03A9+ (D35) + COM \u2014 NO VOLTAGE! Tap for diagram',
      hintCap: 'Discharge capacitor first! \u03A9+ & COM \u2014 Tap for diagram',
      safety: '\u26A0 Low-Voltage DC Only \u2014 NEVER connect to AC Mains!',
      langBtn: 'Lang: English',
      darkBtn: 'Theme: Dark',
      lightBtn: 'Theme: Light',
      cfgTitle: 'Calibration & Hardware',
      autoCalLbl: '\u26A1 One-Tap Voltage Auto-Cal (known DC source on V+)',
      autoCalBtn: 'Auto-Calibrate',
      ohmRate: 'NO PWR',
      spokenOl: 'Open circuit',
      spokenShort: 'Short',
      spokenDisch: 'Discharge capacitor'
    },
    bn: {
      live: '\u09B2\u09BE\u0987\u09AD', offline: '\u0985\u09AB\u09B2\u09BE\u0987\u09A8',
      hold: '\u09B9\u09CB\u09B2\u09CD\u09A1', zero: '\u099C\u09BF\u09B0\u09CB', beep: '\u09AC\u09BF\u09AA', voice: '\u09AD\u09DF\u09C7\u09B8', graph: '\u0997\u09CD\u09B0\u09BE\u09AB',
      guideBtn: '\uD83D\uDD0C \u0997\u09BE\u0987\u09A1',
      guideTitle: '\uD83D\uDD0C \u09B8\u09BE\u09B0\u09CD\u0995\u09BF\u099F \u0995\u09BE\u09A8\u09C7\u0995\u09B6\u09A8 \u0997\u09BE\u0987\u09A1',
      hintOff: '\u09A1\u09BE\u09DF\u09BE\u09B2 \u09AC\u09BE \uD83D\uDD0C \u0997\u09BE\u0987\u09A1 \u099F\u09CD\u09AF\u09BE\u09AA \u0995\u09B0\u09C1\u09A8',
      hintDcv: m => `V+ (\u09B8\u09B0\u09CD\u09AC\u09CB\u099A\u09CD\u099A ${m}V DC) + COM \u2014 \u09A1\u09BE\u09DF\u09BE\u0997\u09CD\u09B0\u09BE\u09AE \u09A6\u09C7\u0996\u09C1\u09A8`,
      hintMa: m => `\u09B8\u09BF\u09B0\u09BF\u099C\u09C7 \u09B2\u09BE\u0997\u09BE\u09A8! I+ (D32, MAX ${m}mA) + COM`,
      hintOhm: '\u03A9+ (D35) + COM \u2014 \u0995\u09CB\u09A8\u09CB \u09AD\u09CB\u09B2\u09CD\u099F\u09C7\u099C \u09A8\u09BE!',
      hintCap: '\u0986\u0997\u09C7 \u0995\u09CD\u09AF\u09BE\u09AA\u09BE\u09B8\u09BF\u099F\u09B0 \u09A1\u09BF\u09B8\u099A\u09BE\u09B0\u09CD\u099C \u0995\u09B0\u09C7 \u03A9+ \u0993 COM-\u098F \u09B2\u09BE\u0997\u09BE\u09A8',
      safety: '\u26A0 \u09B6\u09C1\u09A7\u09C1 \u09B2\u09CB-\u09AD\u09CB\u09B2\u09CD\u099F\u09C7\u099C DC \u2014 220V AC-\u09A4\u09C7 \u0995\u0996\u09A8\u09CB \u09B2\u09BE\u0997\u09BE\u09AC\u09C7\u09A8 \u09A8\u09BE!',
      langBtn: '\u09AD\u09BE\u09B7\u09BE: \u09AC\u09BE\u0982\u09B2\u09BE',
      darkBtn: '\u09A5\u09BF\u09AE: \u09A1\u09BE\u09B0\u09CD\u0995',
      lightBtn: '\u09A5\u09BF\u09AE: \u09B2\u09BE\u0987\u099F',
      cfgTitle: '\u0995\u09CD\u09AF\u09BE\u09B2\u09BF\u09AC\u09CD\u09B0\u09C7\u09B6\u09A8 \u0993 \u09B8\u09C7\u099F\u09BF\u0982\u09B8',
      autoCalLbl: '\u26A1 \u0985\u099F\u09CB-\u0995\u09CD\u09AF\u09BE\u09B2\u09BF\u09AC\u09CD\u09B0\u09C7\u09B6\u09A8 (V+ \u098F \u099C\u09BE\u09A8\u09BE DC \u09AD\u09CB\u09B2\u09CD\u099F\u09C7\u099C \u09A6\u09BF\u09A8)',
      autoCalBtn: '\u0985\u099F\u09CB-\u0995\u09CD\u09AF\u09BE\u09B2',
      ohmRate: 'NO PWR',
      spokenOl: 'Open circuit',
      spokenShort: 'Short',
      spokenDisch: 'Discharge capacitor'
    }
  };

  const GUIDE_DATA = {
    dcv: {
      svg: `<svg viewBox="0 0 340 148" xmlns="http://www.w3.org/2000/svg">
        <rect width="340" height="148" rx="8" fill="#0f172a"/>
        <text x="170" y="17" fill="#fde047" font-size="11" font-weight="800" text-anchor="middle">DC VOLTAGE (PARALLEL CONNECTION)</text>
        <rect x="20" y="42" width="52" height="72" rx="6" fill="#1e293b" stroke="#f59e0b" stroke-width="2"/>
        <text x="46" y="70" fill="#fde68a" font-size="10" font-weight="800" text-anchor="middle">DC</text>
        <text x="46" y="83" fill="#fde68a" font-size="9" font-weight="700" text-anchor="middle">BATTERY</text>
        <text x="46" y="56" fill="#f87171" font-size="12" font-weight="900" text-anchor="middle">+</text>
        <text x="46" y="106" fill="#38bdf8" font-size="14" font-weight="900" text-anchor="middle">&#8722;</text>
        <path d="M72 54 H136" stroke="#ef4444" stroke-width="3" fill="none"/>
        <text x="104" y="47" fill="#fca5a5" font-size="9" font-weight="800" text-anchor="middle">V+ RED</text>
        <rect x="136" y="44" width="56" height="20" rx="4" fill="#92400e" stroke="#fbbf24" stroke-width="1.5"/>
        <text x="164" y="58" fill="#fff" font-size="9" font-weight="800" text-anchor="middle">R1: 47k&#937;</text>
        <path d="M192 54 H228" stroke="#fbbf24" stroke-width="2.5" fill="none"/>
        <circle cx="228" cy="54" r="4" fill="#fde047"/>
        <path d="M228 54 H262" stroke="#fde047" stroke-width="2.5" fill="none"/>
        <path d="M228 54 V70" stroke="#fbbf24" stroke-width="2.5" fill="none"/>
        <rect x="208" y="70" width="40" height="28" rx="4" fill="#1d4ed8" stroke="#93c5fd" stroke-width="1.5"/>
        <text x="228" y="83" fill="#fff" font-size="8.5" font-weight="800" text-anchor="middle">R2</text>
        <text x="228" y="93" fill="#dbeafe" font-size="8" font-weight="700" text-anchor="middle">10k&#937;</text>
        <path d="M228 98 V108 H72" stroke="#38bdf8" stroke-width="3" fill="none"/>
        <path d="M228 108 H262" stroke="#38bdf8" stroke-width="3" fill="none"/>
        <text x="148" y="122" fill="#7dd3fc" font-size="9" font-weight="800" text-anchor="middle">COM BLACK (GND)</text>
        <rect x="262" y="34" width="62" height="90" rx="6" fill="#1e293b" stroke="#64748b" stroke-width="2"/>
        <text x="293" y="57" fill="#fde047" font-size="10" font-weight="900" text-anchor="middle">D34</text>
        <text x="293" y="70" fill="#94a3b8" font-size="8" text-anchor="middle">ADC1</text>
        <text x="293" y="111" fill="#38bdf8" font-size="10" font-weight="900" text-anchor="middle">GND</text>
        <text x="170" y="140" fill="#94a3b8" font-size="8.5" text-anchor="middle">Default 47k/10k: 0&#8211;17.7 V DC &bull; Use 100k/10k for up to 34.1 V DC</text>
      </svg>`,
      en: {
        steps: [
          'Connect Red probe (V+) to R1 (47k\u03A9) \u2192 midpoint \u2192 D34.',
          'Connect R2 (10k\u03A9) from D34 midpoint down to GND.',
          'Touch Black probe (COM/GND) to Battery (\u2212) and Red (V+) to Battery (+).',
          'Dial to 2V, 18V, or AUTO V for live DC voltage.'
        ],
        warn: '\u26A0 NEVER connect to AC mains (110V/220V) or exceed 17.7V with default 47k/10k divider!'
      },
      bn: {
        steps: [
          '\u09B2\u09BE\u09B2 \u09AA\u09CD\u09B0\u09CB\u09AC (V+) \u2192 R1 (47k\u03A9) \u2192 \u09AE\u09BE\u099D\u09C7\u09B0 \u09A8\u09CB\u09A1 \u2192 ESP32 D34\u0964',
          'D34 \u09A5\u09C7\u0995\u09C7 R2 (10k\u03A9) \u09A6\u09BF\u09DF\u09C7 GND-\u09A4\u09C7 \u09B2\u09BE\u0997\u09BE\u09A8\u0964',
          '\u0995\u09BE\u09B2\u09CB \u09AA\u09CD\u09B0\u09CB\u09AC (COM) \u09AC\u09CD\u09AF\u09BE\u099F\u09BE\u09B0\u09BF\u09B0 (\u2212) \u098F\u09AC\u0982 \u09B2\u09BE\u09B2 (V+) \u09B2\u09BE\u0997\u09BE\u09A8 (+)-\u098F\u0964',
          '\u09A1\u09BE\u09DF\u09BE\u09B2\u09C7 2V, 18V \u09AC\u09BE AUTO V \u09B8\u09BF\u09B2\u09C7\u0995\u09CD\u099F \u0995\u09B0\u09C1\u09A8\u0964'
        ],
        warn: '\u26A0 220V AC \u09B2\u09BE\u0987\u09A8\u09C7 \u0995\u0996\u09A8\u09CB \u09B2\u09BE\u0997\u09BE\u09AC\u09C7\u09A8 \u09A8\u09BE! 47k/10k \u09A6\u09BF\u09DF\u09C7 \u09B8\u09B0\u09CD\u09AC\u09CB\u099A\u09CD\u099A 17.7V DC\u0964'
      }
    },
    ma: {
      svg: `<svg viewBox="0 0 340 156" xmlns="http://www.w3.org/2000/svg">
        <rect width="340" height="156" rx="8" fill="#0f172a"/>
        <text x="170" y="16" fill="#fda4af" font-size="10.5" font-weight="800" text-anchor="middle">DC mA CURRENT (LOW-SIDE SERIES ONLY!)</text>
        <rect x="14" y="42" width="44" height="72" rx="6" fill="#1e293b" stroke="#f59e0b" stroke-width="2"/>
        <text x="36" y="75" fill="#fde68a" font-size="9" font-weight="800" text-anchor="middle">BAT</text>
        <text x="36" y="87" fill="#fde68a" font-size="8" text-anchor="middle">DC</text>
        <text x="36" y="56" fill="#f87171" font-size="12" font-weight="900" text-anchor="middle">+</text>
        <text x="36" y="106" fill="#38bdf8" font-size="14" font-weight="900" text-anchor="middle">&#8722;</text>
        <path d="M58 52 H84" stroke="#ef4444" stroke-width="3" fill="none"/>
        <rect x="84" y="39" width="58" height="26" rx="5" fill="#065f46" stroke="#34d399" stroke-width="1.8"/>
        <text x="113" y="55" fill="#ecfdf5" font-size="9" font-weight="800" text-anchor="middle">LOAD / LED</text>
        <path d="M142 52 H200" stroke="#fb7185" stroke-width="3" fill="none"/>
        <text x="171" y="45" fill="#fda4af" font-size="8.5" font-weight="800" text-anchor="middle">I+ PROBE</text>
        <circle cx="200" cy="52" r="4" fill="#fb7185"/>
        <path d="M200 52 H214" stroke="#fb7185" stroke-width="2.2" fill="none"/>
        <rect x="214" y="43" width="44" height="18" rx="3" fill="#475569" stroke="#cbd5e1" stroke-width="1.3"/>
        <text x="236" y="55" fill="#fff" font-size="8" font-weight="800" text-anchor="middle">10k&#937; prot</text>
        <path d="M258 52 H272" stroke="#fb7185" stroke-width="2.2" fill="none"/>
        <path d="M200 52 V68" stroke="#fb7185" stroke-width="2.5" fill="none"/>
        <rect x="176" y="68" width="48" height="30" rx="4" fill="#9f1239" stroke="#fda4af" stroke-width="1.6"/>
        <text x="200" y="81" fill="#fff" font-size="8.5" font-weight="800" text-anchor="middle">R_shunt</text>
        <text x="200" y="92" fill="#ffe4e6" font-size="7.5" text-anchor="middle">10&#937;/100&#937;/1&#937;</text>
        <path d="M200 98 V108 H58" stroke="#38bdf8" stroke-width="3" fill="none"/>
        <path d="M200 108 H272" stroke="#38bdf8" stroke-width="3" fill="none"/>
        <text x="130" y="121" fill="#7dd3fc" font-size="8.8" font-weight="800" text-anchor="middle">COM BLACK (GND)</text>
        <rect x="272" y="34" width="54" height="90" rx="6" fill="#1e293b" stroke="#64748b" stroke-width="2"/>
        <text x="299" y="56" fill="#fda4af" font-size="10" font-weight="900" text-anchor="middle">D32</text>
        <text x="299" y="69" fill="#94a3b8" font-size="8" text-anchor="middle">ADC1</text>
        <text x="299" y="111" fill="#38bdf8" font-size="10" font-weight="900" text-anchor="middle">GND</text>
        <rect x="30" y="130" width="280" height="20" rx="5" fill="#7f1d1d" stroke="#ef4444" stroke-width="1.2"/>
        <text x="170" y="143" fill="#fecaca" font-size="8.5" font-weight="800" text-anchor="middle">&#10006; NEVER connect across battery + / &#8722; directly!</text>
      </svg>`,
      en: {
        steps: [
          'Connect Shunt resistor (10\u03A9 default) between I+ node and GND (COM).',
          'Add 10k\u03A9 protection resistor from I+ node to ESP32 D32.',
          'Break the circuit on the GROUND side: Battery+ \u2192 Load \u2192 I+ \u2192 Shunt \u2192 COM \u2192 Battery\u2212.',
          'Match R_shunt in \u2699 Settings (100\u03A9: 1\u201330mA | 10\u03A9: 10\u2013120mA | 1\u03A9: 100\u2013500mA).'
        ],
        warn: '\u26A0 SERIES ONLY on the GND (low) side! Touching directly across a battery burns the shunt resistor!'
      },
      bn: {
        steps: [
          'I+ \u09A8\u09CB\u09A1 \u0993 GND-\u098F\u09B0 \u09AE\u09BE\u099D\u09C7 Shunt resistor (10\u03A9 default) \u09B2\u09BE\u0997\u09BE\u09A8\u0964',
          'I+ \u09A5\u09C7\u0995\u09C7 10k\u03A9 \u09AA\u09CD\u09B0\u09CB\u099F\u09C7\u0995\u09B6\u09A8 \u09B0\u09C7\u099C\u09BF\u09B8\u09CD\u099F\u09B0 \u09A6\u09BF\u09DF\u09C7 ESP32 D32-\u09A4\u09C7 \u09B2\u09BE\u0997\u09BE\u09A8\u0964',
          '\u09B2\u09CB\u09A1\u09C7\u09B0 \u0997\u09CD\u09B0\u09BE\u0989\u09A8\u09CD\u09A1 \u09A6\u09BF\u0995\u09C7 \u09B8\u09BF\u09B0\u09BF\u099C\u09C7 \u09B2\u09BE\u0997\u09BE\u09A8: Bat+ \u2192 Load \u2192 I+ \u2192 Shunt \u2192 COM \u2192 Bat\u2212\u0964',
          '\u2699 Settings-\u098F Shunt \u09B8\u09C7\u099F \u0995\u09B0\u09C1\u09A8 (100\u03A9: 1\u201330mA | 10\u03A9: 10\u2013120mA | 1\u03A9: 100\u2013500mA)\u0964'
        ],
        warn: '\u26A0 \u09B6\u09C1\u09A7\u09C1 \u09B8\u09BF\u09B0\u09BF\u099C\u09C7! \u09AC\u09CD\u09AF\u09BE\u099F\u09BE\u09B0\u09BF\u09B0 + / \u2212 \u098F \u09A1\u09BE\u0987\u09B0\u09C7\u0995\u09CD\u099F \u09B2\u09BE\u0997\u09BE\u09B2\u09C7 \u09B0\u09C7\u099C\u09BF\u09B8\u09CD\u099F\u09B0 \u09AA\u09C1\u09DC\u09C7 \u09AF\u09BE\u09AC\u09C7!'
      }
    },
    ohm: {
      svg: `<svg viewBox="0 0 340 148" xmlns="http://www.w3.org/2000/svg">
        <rect width="340" height="148" rx="8" fill="#0f172a"/>
        <text x="170" y="17" fill="#7dd3fc" font-size="11" font-weight="800" text-anchor="middle">RESISTANCE / CONTINUITY (POWER OFF!)</text>
        <rect x="18" y="30" width="76" height="92" rx="6" fill="#1e293b" stroke="#64748b" stroke-width="2"/>
        <text x="56" y="49" fill="#38bdf8" font-size="9.5" font-weight="900" text-anchor="middle">D26 (LO)</text>
        <text x="56" y="71" fill="#7dd3fc" font-size="9.5" font-weight="900" text-anchor="middle">D27 (HI)</text>
        <text x="56" y="93" fill="#fde047" font-size="9.5" font-weight="900" text-anchor="middle">D35 (ADC)</text>
        <text x="56" y="114" fill="#38bdf8" font-size="9.5" font-weight="900" text-anchor="middle">GND</text>
        <rect x="116" y="38" width="52" height="15" rx="3" fill="#0369a1"/><text x="142" y="49" fill="#fff" font-size="8" font-weight="800" text-anchor="middle">1k&#937; R_low</text>
        <rect x="116" y="60" width="52" height="15" rx="3" fill="#1d4ed8"/><text x="142" y="71" fill="#fff" font-size="8" font-weight="800" text-anchor="middle">100k&#937; HI</text>
        <rect x="116" y="82" width="52" height="15" rx="3" fill="#475569"/><text x="142" y="93" fill="#fff" font-size="8" font-weight="800" text-anchor="middle">1k&#937; prot</text>
        <path d="M94 45 H116 M168 45 H192 V90 M94 67 H116 M168 67 H192 M94 89 H116 M168 89 H192" stroke="#93c5fd" stroke-width="2" fill="none"/>
        <circle cx="192" cy="67" r="4" fill="#fbbf24"/>
        <path d="M192 67 H256 V56" stroke="#f59e0b" stroke-width="2.8" fill="none"/>
        <text x="224" y="49" fill="#fde68a" font-size="8.5" font-weight="800" text-anchor="middle">&#937;+ PROBE</text>
        <path d="M94 110 H256 V96" stroke="#38bdf8" stroke-width="2.8" fill="none"/>
        <rect x="234" y="56" width="46" height="40" rx="5" fill="#78350f" stroke="#fbbf24" stroke-width="1.8"/>
        <text x="257" y="74" fill="#fef3c7" font-size="9" font-weight="800" text-anchor="middle">DUT</text>
        <text x="257" y="86" fill="#fde68a" font-size="8" text-anchor="middle">Rx / Wire</text>
        <text x="170" y="138" fill="#94a3b8" font-size="8.5" text-anchor="middle">Short probes &amp; tap ZERO to subtract jumper-wire resistance</text>
      </svg>`,
      en: {
        steps: [
          'Join D26 (1k\u03A9), D27 (100k\u03A9 opt.), and D35 (1k\u03A9 prot.) into the \u03A9+ probe node.',
          'Connect Black probe to GND (COM).',
          'In CONT or OHM mode, short probes together and tap ZERO once.',
          'Measure only unpowered resistors, wires, fuses, or PCB tracks.'
        ],
        warn: '\u26A0 ZERO external voltage on \u03A9+ probe! Connecting a battery can damage ESP32.'
      },
      bn: {
        steps: [
          'D26 (1k\u03A9), D27 (100k\u03A9) \u0993 D35 (1k\u03A9 prot.) \u098F\u0995\u09B8\u09BE\u09A5\u09C7 \u03A9+ \u09AA\u09CD\u09B0\u09CB\u09AC\u09C7 \u09B2\u09BE\u0997\u09BE\u09A8\u0964',
          '\u0995\u09BE\u09B2\u09CB \u09AA\u09CD\u09B0\u09CB\u09AC GND (COM)-\u098F \u09B2\u09BE\u0997\u09BE\u09A8\u0964',
          'CONT \u09AC\u09BE OHM \u09AE\u09CB\u09A1\u09C7 \u09A6\u09C1\u0987 \u09AA\u09CD\u09B0\u09CB\u09AC \u09B6\u09B0\u09CD\u099F \u0995\u09B0\u09C7 ZERO \u099F\u09CD\u09AF\u09BE\u09AA \u0995\u09B0\u09C1\u09A8\u0964',
          '\u09B6\u09C1\u09A7\u09C1 \u09AC\u09A8\u09CD\u09A7 (unpowered) \u09B0\u09C7\u099C\u09BF\u09B8\u09CD\u099F\u09B0, \u09A4\u09BE\u09B0 \u09AC\u09BE \u09AB\u09BF\u0989\u099C \u09AE\u09BE\u09AA\u09C1\u09A8\u0964'
        ],
        warn: '\u26A0 \u03A9+ \u09AA\u09CD\u09B0\u09CB\u09AC\u09C7 \u0995\u09CB\u09A8\u09CB \u09AC\u09CD\u09AF\u09BE\u099F\u09BE\u09B0\u09BF \u09B2\u09BE\u0997\u09BE\u09AC\u09C7\u09A8 \u09A8\u09BE! ESP32 \u09A8\u09B7\u09CD\u099F \u09B9\u09A4\u09C7 \u09AA\u09BE\u09B0\u09C7\u0964'
      }
    },
    diode: {
      svg: `<svg viewBox="0 0 340 142" xmlns="http://www.w3.org/2000/svg">
        <rect width="340" height="142" rx="8" fill="#0f172a"/>
        <text x="170" y="18" fill="#86efac" font-size="11" font-weight="800" text-anchor="middle">DIODE / LED FORWARD VOLTAGE TEST</text>
        <path d="M56 68 H130" stroke="#f59e0b" stroke-width="3" fill="none"/>
        <polygon points="130,48 130,88 182,68" fill="#22c55e" stroke="#bbf7d0" stroke-width="2"/>
        <line x1="184" y1="46" x2="184" y2="90" stroke="#bbf7d0" stroke-width="4"/>
        <path d="M186 68 H282" stroke="#38bdf8" stroke-width="3" fill="none"/>
        <text x="90" y="58" fill="#fde68a" font-size="9.5" font-weight="800" text-anchor="middle">&#937;+ ANODE (+)</text>
        <text x="90" y="84" fill="#94a3b8" font-size="8" text-anchor="middle">Long leg</text>
        <text x="236" y="58" fill="#7dd3fc" font-size="9.5" font-weight="800" text-anchor="middle">COM CATHODE (&#8722;)</text>
        <text x="236" y="84" fill="#94a3b8" font-size="8" text-anchor="middle">Flat side / band</text>
        <text x="170" y="114" fill="#e2e8f0" font-size="9" text-anchor="middle">Si Diode: ~0.65V &bull; Red LED: ~1.8V &bull; Green: ~2.1V &bull; Blue/White: ~2.9V</text>
        <text x="170" y="130" fill="#94a3b8" font-size="8.5" text-anchor="middle">Test current: ~3 mA (safe for LEDs) &bull; Reverse = OL</text>
      </svg>`,
      en: {
        steps: [
          'Use the same \u03A9+ (D35/D26) and COM (GND) probes.',
          'Touch \u03A9+ to LED long leg (Anode) and COM to short/flat leg (Cathode).',
          'Forward voltage (Vf) shows on LCD (OL means reversed or dead diode).'
        ],
        warn: '\u26A0 Test only unpowered diodes and LEDs removed from power.'
      },
      bn: {
        steps: [
          '\u098F\u0995\u0987 \u03A9+ (D35/D26) \u0993 COM (GND) \u09AA\u09CD\u09B0\u09CB\u09AC \u09AC\u09CD\u09AF\u09AC\u09B9\u09BE\u09B0 \u0995\u09B0\u09C1\u09A8\u0964',
          'LED-\u098F\u09B0 \u09B2\u09AE\u09CD\u09AC\u09BE \u09AA\u09BE (+) \u098F \u03A9+ \u098F\u09AC\u0982 \u099B\u09CB\u099F \u09AA\u09BE (\u2212) \u098F COM \u09B2\u09BE\u0997\u09BE\u09A8\u0964',
          'Vf \u09AD\u09CB\u09B2\u09CD\u099F\u09C7\u099C LCD-\u09A4\u09C7 \u09A6\u09C7\u0996\u09BE\u09AC\u09C7 (OL = \u0989\u09B2\u09CD\u099F\u09BE \u09AC\u09BE \u09A8\u09B7\u09CD\u099F)\u0964'
        ],
        warn: '\u26A0 \u09B6\u09C1\u09A7\u09C1 \u09AA\u09BE\u0993\u09DF\u09BE\u09B0 \u099B\u09BE\u09DC\u09BE \u09A1\u09BE\u09DF\u09CB\u09A1 \u09AC\u09BE LED \u099F\u09C7\u09B8\u09CD\u099F \u0995\u09B0\u09C1\u09A8\u0964'
      }
    },
    cap: {
      svg: `<svg viewBox="0 0 340 142" xmlns="http://www.w3.org/2000/svg">
        <rect width="340" height="142" rx="8" fill="#0f172a"/>
        <text x="170" y="18" fill="#5eead4" font-size="11" font-weight="800" text-anchor="middle">CAPACITANCE (DISCHARGE FIRST!)</text>
        <path d="M56 68 H152" stroke="#f59e0b" stroke-width="3" fill="none"/>
        <line x1="152" y1="42" x2="152" y2="94" stroke="#5eead4" stroke-width="5"/>
        <path d="M174 42 Q160 68 174 94" stroke="#5eead4" stroke-width="5" fill="none"/>
        <path d="M168 68 H282" stroke="#38bdf8" stroke-width="3" fill="none"/>
        <text x="104" y="57" fill="#fde68a" font-size="9.5" font-weight="800" text-anchor="middle">&#937;+ POS (+)</text>
        <text x="142" y="40" fill="#fde68a" font-size="11" font-weight="900">+</text>
        <text x="232" y="57" fill="#7dd3fc" font-size="9.5" font-weight="800" text-anchor="middle">COM NEG (&#8722;)</text>
        <text x="232" y="84" fill="#94a3b8" font-size="8" text-anchor="middle">Stripe side</text>
        <text x="170" y="114" fill="#e2e8f0" font-size="9" text-anchor="middle">Auto-ranges RC charge time (~10 nF &#8211; 2500 &#181;F) via D26/D27</text>
        <text x="170" y="130" fill="#fda4af" font-size="8.5" font-weight="700" text-anchor="middle">Short both legs together before touching probes!</text>
      </svg>`,
      en: {
        steps: [
          'ALWAYS discharge the capacitor legs together before testing.',
          'Connect \u03A9+ probe to (+) leg and COM (GND) to (\u2212) striped leg.',
          'Wait ~1 second per reading; DISCH warning means voltage is still trapped.'
        ],
        warn: '\u26A0 Charged electrolytic capacitors can spike and damage GPIO 35!'
      },
      bn: {
        steps: [
          '\u09AE\u09BE\u09AA\u09BE\u09B0 \u0986\u0997\u09C7 \u0985\u09AC\u09B6\u09CD\u09AF\u0987 \u0995\u09CD\u09AF\u09BE\u09AA\u09BE\u09B8\u09BF\u099F\u09B0\u09C7\u09B0 \u09A6\u09C1\u0987 \u09AA\u09BE \u09B6\u09B0\u09CD\u099F \u0995\u09B0\u09C7 \u09A1\u09BF\u09B8\u099A\u09BE\u09B0\u09CD\u099C \u0995\u09B0\u09C1\u09A8\u0964',
          '\u03A9+ \u09B2\u09BE\u0997\u09BE\u09A8 (+) \u09AA\u09BE\u09DF\u09C7 \u098F\u09AC\u0982 COM \u09B2\u09BE\u0997\u09BE\u09A8 (\u2212) \u09B8\u09CD\u099F\u09CD\u09B0\u09BE\u0987\u09AA \u09AA\u09BE\u09DF\u09C7\u0964',
          '\u09AA\u09CD\u09B0\u09A4\u09BF \u09B0\u09BF\u09A1\u09BF\u0982\u09C7 ~1 \u09B8\u09C7\u0995\u09C7\u09A8\u09CD\u09A1 \u0985\u09AA\u09C7\u0995\u09CD\u09B7\u09BE \u0995\u09B0\u09C1\u09A8\u0964'
        ],
        warn: '\u26A0 \u099A\u09BE\u09B0\u09CD\u099C\u09A5\u09BE\u0995\u09BE \u0995\u09CD\u09AF\u09BE\u09AA\u09BE\u09B8\u09BF\u099F\u09B0 ESP32 GPIO 35 \u09A8\u09B7\u09CD\u099F \u0995\u09B0\u09A4\u09C7 \u09AA\u09BE\u09B0\u09C7!'
      }
    },
    pinout: {
      svg: `<svg viewBox="0 0 340 164" xmlns="http://www.w3.org/2000/svg">
        <rect width="340" height="164" rx="8" fill="#0f172a"/>
        <text x="170" y="16" fill="#e2e8f0" font-size="10.5" font-weight="800" text-anchor="middle">ESP32 DEVKIT V1 &#8212; ALL 7 ACTIVE PINS (SAME SIDE)</text>
        <rect x="26" y="34" width="288" height="72" rx="8" fill="#1e293b" stroke="#64748b" stroke-width="2"/>
        <rect x="26" y="42" width="38" height="56" rx="4" fill="#334155"/><text x="45" y="73" fill="#94a3b8" font-size="7.5" font-weight="800" text-anchor="middle">ANT</text>
        <rect x="286" y="54" width="28" height="32" rx="3" fill="#94a3b8"/><text x="300" y="73" fill="#0f172a" font-size="7" font-weight="900" text-anchor="middle">USB</text>
        <text x="170" y="64" fill="#e2e8f0" font-size="10" font-weight="800" text-anchor="middle">ESP-WROOM-32</text>
        <text x="170" y="78" fill="#94a3b8" font-size="8" text-anchor="middle">Antenna LEFT &bull; Micro-USB RIGHT</text>
        <circle cx="80" cy="106" r="4.5" fill="#fde047"/><text x="80" y="123" fill="#fde047" font-size="8.5" font-weight="800" text-anchor="middle">D34</text><text x="80" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">V+</text>
        <circle cx="114" cy="106" r="4.5" fill="#f59e0b"/><text x="114" y="123" fill="#fde68a" font-size="8.5" font-weight="800" text-anchor="middle">D35</text><text x="114" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">&#937; ADC</text>
        <circle cx="148" cy="106" r="4.5" fill="#fb7185"/><text x="148" y="123" fill="#fda4af" font-size="8.5" font-weight="800" text-anchor="middle">D32</text><text x="148" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">mA I+</text>
        <circle cx="182" cy="106" r="4.5" fill="#a78bfa"/><text x="182" y="123" fill="#ddd6fe" font-size="8.5" font-weight="800" text-anchor="middle">D25</text><text x="182" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">Buzz+</text>
        <circle cx="216" cy="106" r="4.5" fill="#38bdf8"/><text x="216" y="123" fill="#7dd3fc" font-size="8.5" font-weight="800" text-anchor="middle">D26</text><text x="216" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">R_low</text>
        <circle cx="250" cy="106" r="4.5" fill="#60a5fa"/><text x="250" y="123" fill="#93c5fd" font-size="8.5" font-weight="800" text-anchor="middle">D27</text><text x="250" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">R_hi</text>
        <circle cx="284" cy="106" r="4.5" fill="#22c55e"/><text x="284" y="123" fill="#86efac" font-size="8.5" font-weight="800" text-anchor="middle">GND</text><text x="284" y="134" fill="#94a3b8" font-size="6.8" text-anchor="middle">COM</text>
        <text x="170" y="153" fill="#94a3b8" font-size="8.2" text-anchor="middle">All analog reads use ADC1 (works alongside Wi-Fi AP)</text>
      </svg>`,
      en: {
        steps: [
          'D34 \u2192 47k/10k midpoint (DC V) | D32 \u2192 10k\u03A9 + R_shunt (DC mA).',
          'D35 \u2192 1k\u03A9 prot | D26 \u2192 1k\u03A9 R_low | D27 \u2192 100k\u03A9 R_high (\u03A9/LED/CAP).',
          'D25 \u2192 Buzzer (+) | GND \u2192 Buzzer (\u2212), R2, R_shunt, COM black probe.'
        ],
        warn: '\u26A0 Power from a USB power bank for isolated floating measurements.'
      },
      bn: {
        steps: [
          'D34 \u2192 47k/10k \u09AE\u09BE\u099D\u0996\u09BE\u09A8 (DC V) | D32 \u2192 10k\u03A9 + R_shunt (DC mA)\u0964',
          'D35 \u2192 1k\u03A9 prot | D26 \u2192 1k\u03A9 R_low | D27 \u2192 100k\u03A9 R_high\u0964',
          'D25 \u2192 Buzzer (+) | GND \u2192 Buzzer (\u2212), R2, R_shunt, COM \u0995\u09BE\u09B2\u09CB \u09AA\u09CD\u09B0\u09CB\u09AC\u0964'
        ],
        warn: '\u26A0 Isolated \u09AE\u09C7\u099C\u09BE\u09B0\u09AE\u09C7\u09A8\u09CD\u099F\u09C7\u09B0 \u099C\u09A8\u09CD\u09AF USB Power Bank \u09A6\u09BF\u09DF\u09C7 ESP32 \u099A\u09BE\u09B2\u09BE\u09A8\u0964'
      }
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
  let maxMaRated = 158;
  let rShuntVal = 10;
  let contThresh = 50;
  let activeGuideTab = 'pinout';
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
    $('btnGuide').textContent = t.guideBtn;
    $('guideTitle').textContent = t.guideTitle;
    $('safetyBar').textContent = t.safety;
    $('cfgTitle').textContent = t.cfgTitle;
    $('lblAutoCal').textContent = t.autoCalLbl;
    $('btnAutoCal').textContent = t.autoCalBtn;
    $('jackOhmRate').textContent = t.ohmRate;
    updateDialUI(currentMode);
    if ($('guideModalBg').classList.contains('open')) renderGuideTab(activeGuideTab);
  }

  function renderGuideTab(tab) {
    activeGuideTab = GUIDE_DATA[tab] ? tab : 'pinout';
    document.querySelectorAll('.gtab').forEach(el => {
      el.classList.toggle('active', el.dataset.tab === activeGuideTab);
    });
    const entry = GUIDE_DATA[activeGuideTab];
    $('guideSvg').innerHTML = entry.svg;
    const loc = entry[lang] || entry.en;
    $('guideSteps').innerHTML = loc.steps.map(s => `<li>${s}</li>`).join('');
    $('guideWarn').textContent = loc.warn;
  }

  function openGuideForCurrentMode() {
    renderGuideTab(MODE_TO_TAB[currentMode] || 'pinout');
    $('guideModalBg').classList.add('open');
  }

  function updateRatingsText(maxV, cth, maxMa, rshunt) {
    if (isFinite(maxV) && maxV > 0) maxVRated = maxV;
    if (isFinite(cth) && cth > 0) contThresh = Math.round(cth);
    if (isFinite(maxMa) && maxMa > 0) maxMaRated = Math.round(maxMa);
    if (isFinite(rshunt) && rshunt > 0) rShuntVal = rshunt;
    $('lblMaxV').textContent = `${Math.round(maxVRated)}V`;
    $('lblCont').textContent = `\u2022))) ${contThresh}\u03A9`;
    $('jackVRate').textContent = `MAX ${maxVRated.toFixed(1)}V`;
    $('jackMaRate').textContent = `${maxMaRated}mA\u00B7${rShuntVal}\u03A9`;
    $('ratingsStrip').innerHTML =
      `<span class="rv">DC: 0&ndash;${maxVRated.toFixed(1)}V</span> &middot; ` +
      `<span class="rm">mA: 0&ndash;${maxMaRated}mA</span> &middot; ` +
      `<span class="ro">&Omega;: 0&ndash;1M&Omega;</span> &middot; ` +
      `<span class="rp">CAP</span>`;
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
      const unitWord = { 'V': 'volts', 'mA': 'milliamps', '\u03A9': 'ohms', 'k\u03A9': 'kilo ohms', 'M\u03A9': 'mega ohms', 'nF': 'nano farads', '\u00B5F': 'micro farads' }[d.unit] || d.unit;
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

    $('bDC').classList.toggle('on', cat === 'dcv' || cat === 'ma');
    $('bMA').classList.toggle('on', cat === 'ma');
    $('bDIODE').classList.toggle('on', mode === 4);
    $('bCONT').classList.toggle('on', mode === 5);
    $('bOHM').classList.toggle('on', cat === 'ohm');
    $('bCAP').classList.toggle('on', mode === 10);
    $('bAUTO').classList.toggle('on', mode === 3 || mode === 9 || mode === 10);

    $('jackCom').classList.toggle('lit-com', mode !== 0);
    $('jackV').classList.toggle('lit-v', cat === 'dcv');
    $('jackOhm').classList.toggle('lit-ohm', mode >= 4 && mode <= 10);
    $('jackMa').classList.toggle('lit-ma', cat === 'ma');

    if (mode === 0) $('jackHint').textContent = t.hintOff;
    else if (cat === 'dcv') $('jackHint').textContent = t.hintDcv(maxVRated.toFixed(1));
    else if (cat === 'ma') $('jackHint').textContent = t.hintMa(maxMaRated);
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

      if (d.maxV !== undefined || d.cthresh !== undefined || d.maxMa !== undefined || d.rshunt !== undefined) {
        updateRatingsText(Number(d.maxV), Number(d.cthresh), Number(d.maxMa), Number(d.rshunt));
      }
      if (d.mode !== currentMode) {
        updateDialUI(d.mode);
        resetStats();
      }
      const isOhmOrCont = d.mode >= 5 && d.mode <= 9;
      const isZeroed = (isOhmOrCont && Number(d.zeroOffset) > 0.05) || (d.mode === 11 && Number(d.izero) > 0.05);
      $('bZERO').classList.toggle('on', isZeroed);
      $('lcdRange').textContent = d.range || 'OFF';
      $('lcdRaw').textContent = `ADC: ${Number(d.rawMv || 0).toFixed(0)} mV`;
      $('lcdBox').classList.toggle('beeping', Boolean(d.beeping));
      $('lcdBox').classList.toggle('overload', Boolean(d.overload) && ((d.mode >= 1 && d.mode <= 3) || d.mode === 11));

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
      $('cfgRshunt').value = c.rshunt !== undefined ? c.rshunt : 10;
      $('cfgIcal').value = c.ical !== undefined ? c.ical : 1.0;
      $('cfgPassive').checked = Boolean(c.passive);
      $('cfgFreq').value = c.freq;
      const maxV = 3.1 * ((Number(c.r1) + Number(c.r2)) / Number(c.r2));
      const rs = Math.max(0.1, Number($('cfgRshunt').value) || 10);
      const maxMa = Math.min(Math.sqrt(0.25 / rs) * 1000, 3050 / rs);
      updateRatingsText(maxV, Number(c.cthresh), maxMa, rs);
    } catch (e) {
      toast('Failed to load settings', true);
    }
  }

  // Bind UI events
  document.querySelectorAll('.dial-lbl, .pill').forEach(el => {
    el.addEventListener('click', () => setMode(Number(el.dataset.mode)));
  });
  $('dialRing').addEventListener('click', () => setMode((currentMode + 1) % 12));
  $('btnGuide').addEventListener('click', openGuideForCurrentMode);
  $('jackHint').addEventListener('click', openGuideForCurrentMode);
  $('btnCloseGuide').addEventListener('click', () => $('guideModalBg').classList.remove('open'));
  $('guideModalBg').addEventListener('click', e => {
    if (e.target === $('guideModalBg')) $('guideModalBg').classList.remove('open');
  });
  document.querySelectorAll('.gtab').forEach(el => {
    el.addEventListener('click', () => renderGuideTab(el.dataset.tab));
  });
  document.querySelectorAll('.preset-btn').forEach(el => {
    el.addEventListener('click', () => {
      $('cfgRshunt').value = el.dataset.shunt;
      toast(`Preset ${el.dataset.shunt}\u03A9 selected — tap Save Settings`);
    });
  });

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
      rshunt: $('cfgRshunt').value,
      ical: $('cfgIcal').value,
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
        const rs = Math.max(0.1, Number(d.rshunt) || 10);
        const maxMa = Math.min(Math.sqrt(0.25 / rs) * 1000, 3050 / rs);
        updateRatingsText(maxV, Number(d.cthresh), maxMa, rs);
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
  updateRatingsText(17.7, 50, 158, 10);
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
