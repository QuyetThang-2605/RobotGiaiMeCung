#pragma once

#include <pgmspace.h>

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32-S3 — Robot Giải Mê Cung A*</title>
<style>
  :root {
    --bg: #0b0c0e;
    --panel: #111317;
    --control: #191c22;
    --control-hover: #22262f;
    --line: #232730;
    --line-strong: #323846;
    --text: #eceff4;
    --muted: #7f8796;
    --accent: #e5e9f0;
    --run: #10b981;
    --danger: #e11d2e;
    --mono: ui-monospace, "Cascadia Code", "SFMono-Regular", Menlo, Consolas, monospace;
    --sans: "Inter", system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
  }

  * { box-sizing: border-box; }
  html, body {
    margin: 0; padding: 0; height: 100%;
    background: var(--bg); color: var(--text);
    font-family: var(--sans); font-size: 13px; line-height: 1.4;
    -webkit-font-smoothing: antialiased;
  }

  .shell {
    height: 100vh; display: flex; flex-direction: column;
    max-width: 1360px; margin: 0 auto;
    border-left: 1px solid var(--line); border-right: 1px solid var(--line);
  }
  @media (max-width: 920px) { .shell { height: auto; min-height: 100vh; border: none; } }

  /* COMPACT FLAT HEADER */
  .header {
    height: 46px; flex-shrink: 0;
    display: flex; align-items: center; justify-content: space-between;
    padding: 0 16px; gap: 12px;
    background: var(--panel); border-bottom: 1px solid var(--line);
  }
  .brand { display: flex; align-items: baseline; gap: 10px; }
  .brand-name { font-size: 14px; font-weight: 700; letter-spacing: -0.01em; }
  .brand-meta { font-family: var(--mono); font-size: 11px; color: var(--muted); }
  .header-right { display: flex; align-items: center; gap: 12px; }
  .mode-text { font-family: var(--mono); font-size: 11px; color: var(--muted); }
  .mode-text.sim { color: #eab308; }
  .mode-text.real { color: var(--run); }

  .btn-reset {
    background: var(--control); color: var(--text);
    border: 1px solid var(--line-strong); border-radius: 5px;
    font-family: var(--mono); font-size: 11.5px; font-weight: 600;
    padding: 5px 11px; cursor: pointer;
  }
  .btn-reset:hover { background: var(--control-hover); }

  .btn-estop {
    background: transparent; color: #f87171;
    border: 1px solid #5c1c22; border-radius: 5px;
    font-family: var(--mono); font-size: 11.5px; font-weight: 700;
    padding: 5px 11px; cursor: pointer;
  }
  .btn-estop:hover { background: var(--danger); color: #fff; border-color: var(--danger); }

  /* 2-COLUMN WORKBENCH */
  .main {
    flex: 1; min-height: 0;
    display: grid; grid-template-columns: minmax(0, 1fr) 320px;
  }
  @media (max-width: 920px) { .main { grid-template-columns: 1fr; } }

  /* LEFT: STAGE */
  .stage {
    display: flex; flex-direction: column; min-height: 0;
    border-right: 1px solid var(--line); background: var(--bg);
  }
  .stage-head {
    flex-shrink: 0; display: flex; align-items: center; justify-content: space-between;
    gap: 8px; flex-wrap: wrap;
    padding: 8px 14px; border-bottom: 1px solid var(--line);
    background: var(--panel);
  }

  .seg {
    display: inline-flex; background: var(--bg);
    border: 1px solid var(--line); border-radius: 6px; padding: 2px; gap: 2px;
  }
  .seg button {
    border: none; background: transparent; color: var(--muted);
    padding: 4px 10px; border-radius: 4px; font-size: 12px; font-weight: 500;
    font-family: var(--sans); cursor: pointer;
  }
  .seg button:hover { color: var(--text); }
  .seg button.active { background: var(--control-hover); color: var(--text); font-weight: 600; }

  .toolbar-right { display: flex; align-items: center; gap: 2px; }
  .btn-ghost {
    background: transparent; color: var(--muted); border: 1px solid transparent;
    border-radius: 5px; padding: 5px 9px; font-size: 12px; font-weight: 500;
    font-family: var(--sans); cursor: pointer;
  }
  .btn-ghost:hover { color: var(--text); background: var(--control); }

  .canvas-area {
    flex: 1; min-height: 0; padding: 14px 16px 10px;
    display: flex; flex-direction: column; align-items: center; justify-content: center;
  }
  .canvas-frame {
    height: 100%; max-height: 520px; max-width: 520px;
    width: auto; aspect-ratio: 1;
    border-radius: 6px; overflow: hidden; background: #f8fafc;
    border: 1px solid var(--line-strong);
  }
  @media (max-width: 920px) { .canvas-frame { width: 100%; height: auto; } }
  canvas { width: 100%; height: 100%; display: block; cursor: crosshair; }

  .legend {
    margin-top: 10px; display: flex; gap: 14px; flex-wrap: wrap;
    font-size: 11px; color: var(--muted);
  }
  .leg { display: inline-flex; align-items: center; gap: 5px; }
  .sw { width: 9px; height: 9px; border-radius: 2px; display: inline-block; }
  .sw.line { height: 2.5px; width: 12px; }

  .metrics {
    flex-shrink: 0; display: grid; grid-template-columns: repeat(4, 1fr);
    border-top: 1px solid var(--line); background: var(--panel);
  }
  .metric { padding: 8px 14px; border-right: 1px solid var(--line); }
  .metric:last-child { border-right: none; }
  .metric .k { font-size: 11px; color: var(--muted); }
  .metric .v {
    font-family: var(--mono); font-size: 13.5px; font-weight: 600;
    font-variant-numeric: tabular-nums; margin-top: 1px;
  }
  .v.ok { color: var(--run); }
  .v.warn { color: #eab308; }
  .v.err { color: #f87171; }

  /* RIGHT: CLEAN INSPECTOR RAIL */
  .side {
    display: flex; flex-direction: column; min-height: 0;
    background: var(--panel);
  }
  .sec { padding: 12px 14px; border-bottom: 1px solid var(--line); }
  .label {
    font-size: 11px; font-weight: 600; color: var(--muted);
    margin-bottom: 6px; display: flex; justify-content: space-between; align-items: center;
  }
  .seg-full { display: grid; grid-template-columns: 1fr 1fr; width: 100%; }
  .seg-4 { display: grid; grid-template-columns: repeat(4, 1fr); width: 100%; }

  .btn {
    background: var(--control); color: var(--text);
    border: 1px solid var(--line-strong); border-radius: 6px;
    padding: 7px 10px; font-size: 12.5px; font-weight: 600;
    font-family: var(--sans); cursor: pointer;
  }
  .btn:hover { background: var(--control-hover); }
  .btn.primary {
    background: var(--accent); color: #0b0c0e; border-color: var(--accent);
  }
  .btn.primary:hover { background: #ffffff; }
  .btn.run-btn {
    background: var(--control); color: #34d399; border-color: #1f4d3e;
  }
  .btn.run-btn:hover { background: #123328; border-color: var(--run); }

  .actions { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-top: 10px; }
  .link-btn {
    background: none; border: none; padding: 0; color: var(--muted);
    font-size: 11px; font-family: var(--sans); cursor: pointer;
    text-decoration: underline; text-underline-offset: 2px;
  }
  .link-btn:hover { color: var(--text); }

  .cmp-box {
    display: none; margin-top: 8px; padding: 7px 9px;
    background: var(--bg); border: 1px solid var(--line); border-radius: 5px;
    font-family: var(--mono); font-size: 11px;
  }
  .cmp-row { display: flex; justify-content: space-between; padding: 2px 0; }
  .cmp-row.head { color: var(--muted); border-bottom: 1px solid var(--line); padding-bottom: 3px; margin-bottom: 3px; }

  /* COMPACT 2WD JOG */
  .dpad { display: grid; grid-template-columns: repeat(3, 1fr); gap: 5px; }
  .dpad button {
    padding: 6px 4px; font-size: 11.5px; font-family: var(--mono); font-weight: 500;
  }
  .dpad .empty { visibility: hidden; }
  .dpad .stop-sm { color: #f87171; border-color: #4a1d22; }
  .dpad .stop-sm:hover { background: #3b151a; }

  /* LOG SECTION */
  .sec-log { flex: 1; min-height: 0; display: flex; flex-direction: column; }
  .tab-bar { display: flex; border-bottom: 1px solid var(--line); }
  .tab-bar button {
    flex: 1; border: none; border-bottom: 2px solid transparent;
    background: transparent; color: var(--muted);
    padding: 9px 8px; font-size: 12px; font-weight: 600; cursor: pointer;
  }
  .tab-bar button.active { color: var(--text); border-bottom-color: var(--text); }

  .log-wrap { flex: 1; min-height: 0; overflow: auto; padding: 6px 12px 10px; }
  .cmd-list { font-family: var(--mono); font-size: 11.5px; }
  .cmd-item {
    display: flex; justify-content: space-between;
    padding: 4px 6px; border-bottom: 1px solid #181b21; border-radius: 3px;
  }
  .cmd-item.active-step {
    background: rgba(16, 185, 129, 0.16);
    border-left: 2px solid var(--run);
  }
  .cmd-idx { color: var(--muted); }
  .cmd-tag.fwd { color: var(--text); }
  .cmd-tag.turn { color: #eab308; }

  .mat-pre {
    display: none; margin: 0; font-family: var(--mono);
    font-size: 10px; line-height: 1.4; color: var(--muted);
  }
  .cfg-box { display: none; font-size: 11.5px; }
  .cfg-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-bottom: 8px; }
  .cfg-field label { display: block; font-size: 10.5px; color: var(--muted); margin-bottom: 2px; }
  .cfg-field input {
    width: 100%; background: var(--bg); color: var(--text);
    border: 1px solid var(--line-strong); border-radius: 4px;
    padding: 5px 7px; font-family: var(--mono); font-size: 12px;
  }
  .hw-status {
    font-family: var(--mono); font-size: 10.5px; color: var(--muted);
    padding: 6px 8px; background: var(--bg); border: 1px solid var(--line);
    border-radius: 4px; margin-bottom: 8px;
  }
  .ir-bar {
    display: flex; align-items: center; justify-content: space-between;
    gap: 6px; padding: 6px 8px; margin-bottom: 8px;
    background: var(--bg); border: 1px solid var(--line); border-radius: 4px;
    font-family: var(--mono); font-size: 10.5px; color: var(--muted);
  }
  .ir-dots { display: flex; gap: 6px; }
  .ir-dot {
    width: 14px; height: 14px; border-radius: 50%;
    border: 1px solid var(--line-strong); background: #14171f;
    display: inline-block;
  }
  .ir-dot.on { background: var(--run); border-color: var(--run); }
</style>
</head>
<body>
<div class="shell">
  <header class="header">
    <div class="brand">
      <span class="brand-name">Robot Giải Mê Cung A*</span>
      <span class="brand-meta">ESP32-S3</span>
    </div>
    <div class="header-right">
      <span id="modeBadge" class="mode-text"><span>...</span></span>
      <button class="btn-reset" onclick="resetAll()">↻ Reset</button>
      <button class="btn-estop" onclick="stopRobot()">Dừng khẩn</button>
    </div>
  </header>

  <div class="main">
    <section class="stage">
      <div class="stage-head">
        <div class="seg">
          <button id="toolStart" class="active" onclick="setTool('start')">Đặt S</button>
          <button id="toolGoal" onclick="setTool('goal')">Đặt G</button>
        </div>
        <div class="toolbar-right">
          <button class="btn-ghost" onclick="resetPositions(false)">Mặc định</button>
          <button class="btn-ghost" onclick="resetPositions(true)">Đích tâm</button>
        </div>
      </div>

      <div class="canvas-area">
        <div class="canvas-frame">
          <canvas id="mazeCanvas"></canvas>
        </div>
        <div class="legend">
          <span class="leg"><i class="sw line" style="background:#111827"></i>Vạch đen</span>
          <span class="leg"><i class="sw" style="background:#11334d"></i>Đã duyệt</span>
          <span class="leg"><i class="sw line" style="background:#10b981"></i>Ngắn nhất</span>
          <span class="leg"><i class="sw" style="background:#38bdf8"></i>Start</span>
          <span class="leg"><i class="sw" style="background:#f59e0b"></i>Goal</span>
        </div>
      </div>

      <div class="metrics">
        <div class="metric"><div class="k">Trạng thái</div><div id="stStatus" class="v">Sẵn sàng</div></div>
        <div class="metric"><div class="k">Thời gian A*</div><div id="stTime" class="v">—</div></div>
        <div class="metric"><div class="k">Độ dài</div><div id="stPath" class="v">—</div></div>
        <div class="metric"><div class="k">Đã duyệt</div><div id="stExp" class="v">—</div></div>
      </div>
    </section>

    <aside class="side">
      <div class="sec">
        <div class="label">
          <span>Heuristic</span>
          <button class="link-btn" onclick="compareHeuristics()">So sánh M / E</button>
        </div>
        <div class="seg seg-full">
          <button id="hMan" class="active" onclick="setHeuristic(0)">Manhattan</button>
          <button id="hEuc" onclick="setHeuristic(1)">Euclidean</button>
        </div>

        <div class="label" style="margin-top:10px;"><span>Hướng xuất phát</span></div>
        <div class="seg seg-4">
          <button id="hd0" onclick="setHeading(0)">▲ Bắc</button>
          <button id="hd1" class="active" onclick="setHeading(1)">▶ Đông</button>
          <button id="hd2" onclick="setHeading(2)">▼ Nam</button>
          <button id="hd3" onclick="setHeading(3)">◀ Tây</button>
        </div>

        <div class="actions">
          <button class="btn primary" onclick="solveAStar()">Tìm đường A*</button>
          <button class="btn run-btn" onclick="runRobot()">Chạy Robot ▶</button>
        </div>
        <div id="cmpBox" class="cmp-box"></div>
      </div>

      <div class="sec">
        <div class="label"><span>Căn chỉnh bánh xe</span></div>
        <div class="dpad">
          <button class="empty"></button>
          <button class="btn" onclick="testMotor(0)">▲ Tiến</button>
          <button class="empty"></button>
          <button class="btn" onclick="testMotor(1)">◀ Trái</button>
          <button class="btn stop-sm" onclick="stopRobot()">■ Dừng</button>
          <button class="btn" onclick="testMotor(2)">▶ Phải</button>
          <button class="empty"></button>
          <button class="btn" onclick="testMotor(3)">↻ 180°</button>
          <button class="empty"></button>
        </div>
      </div>

      <div class="sec-log">
        <div class="tab-bar">
          <button id="tabCmd" class="active" onclick="setTab('cmd')">Lệnh lái</button>
          <button id="tabMat" onclick="setTab('mat')">Ma trận 0/1</button>
          <button id="tabCfg" onclick="setTab('cfg')">Thông số</button>
        </div>
        <div class="log-wrap">
          <div id="cmdBox" class="cmd-list">
            <div style="color:var(--muted);padding:6px 2px;">Nhấn "Tìm đường A*" để tính lộ trình.</div>
          </div>
          <pre id="matBox" class="mat-pre"></pre>
          <div id="cfgBox" class="cfg-box">
            <div id="hwInfo" class="hw-status">L298N · MPU6050: — · ToF: —</div>
            <div class="ir-bar">
              <span>Hồng ngoại (L2..R2)</span>
              <span class="ir-dots">
                <i id="ir0" class="ir-dot" title="L2 (GPIO10)"></i>
                <i id="ir1" class="ir-dot" title="L1 (GPIO11)"></i>
                <i id="ir2" class="ir-dot" title="C (GPIO12)"></i>
                <i id="ir3" class="ir-dot" title="R1 (GPIO13)"></i>
                <i id="ir4" class="ir-dot" title="R2 (GPIO14)"></i>
              </span>
            </div>
            <div class="cfg-grid">
              <div class="cfg-field"><label>PWM Trái</label><input id="inSL" type="number" min="60" max="255" value="185"></div>
              <div class="cfg-field"><label>PWM Phải</label><input id="inSR" type="number" min="60" max="255" value="185"></div>
              <div class="cfg-field"><label>PWM Quay</label><input id="inST" type="number" min="60" max="255" value="165"></div>
              <div class="cfg-field"><label>Tiến 1 ô (ms)</label><input id="inTC" type="number" min="100" max="3000" value="400"></div>
              <div class="cfg-field"><label>Quay 90° (ms)</label><input id="inT90" type="number" min="80" max="2000" value="260"></div>
              <div class="cfg-field"><label>Quay 180° (ms)</label><input id="inT180" type="number" min="150" max="3000" value="510"></div>
            </div>
            <button class="btn" style="width:100%;" onclick="saveConfig()">Áp dụng thông số</button>
          </div>
        </div>
      </div>
    </aside>
  </div>
</div>

<script>
let ROWS = 13, COLS = 13;
let maze = [];
let startPos = {r: 9, c: 1};
let goalPos  = {r: 3, c: 11};
let robotTarget = {r: 9, c: 1, h: 1};
let robotAnim   = {r: 9, c: 1, angle: 0}; // angle in radians (0 = East)
let heuristic = 0;
let startHeading = 1;
let pathCoords = [];
let exploredCoords = [];
let tool = 'start';
let running = false;
let hoverTarget = null;
let activeCmdIdx = -1;
let cfgLoaded = false;

const CMD_VI = {
  'TIEN 1 O': 'Tiến 1 ô',
  'RE TRAI 90': 'Rẽ trái 90°',
  'RE PHAI 90': 'Rẽ phải 90°',
  'QUAY 180': 'Quay 180°'
};

const HEADING_ANGLES = [-Math.PI / 2, 0, Math.PI / 2, Math.PI];
const canvas = document.getElementById('mazeCanvas');
const ctx = canvas.getContext('2d');

function setStatus(text, cls = '') {
  const el = document.getElementById('stStatus');
  el.textContent = text;
  el.className = 'v ' + cls;
}

function setTool(t) {
  tool = t;
  ['start','goal'].forEach(x => {
    document.getElementById('tool' + x[0].toUpperCase() + x.slice(1)).classList.toggle('active', x === t);
  });
}

function resetPositions(centerGoal) {
  if (running) return;
  startPos = {r: 9, c: 1};
  goalPos  = centerGoal ? {r: 5, c: 5} : {r: 3, c: 11};
  robotTarget = {r: startPos.r, c: startPos.c, h: startHeading};
  robotAnim = {r: startPos.r, c: startPos.c, angle: HEADING_ANGLES[startHeading]};
  pathCoords = []; exploredCoords = [];
  document.getElementById('cmpBox').style.display = 'none';
  setStatus('Sẵn sàng');
}

function setHeuristic(h) {
  heuristic = h;
  document.getElementById('hMan').classList.toggle('active', h === 0);
  document.getElementById('hEuc').classList.toggle('active', h === 1);
}

function setHeading(h) {
  if (running) return;
  startHeading = h;
  for (let i = 0; i < 4; i++) {
    document.getElementById('hd' + i).classList.toggle('active', i === h);
  }
  robotTarget = {r: startPos.r, c: startPos.c, h: startHeading};
}

function setTab(t) {
  document.getElementById('tabCmd').classList.toggle('active', t === 'cmd');
  document.getElementById('tabMat').classList.toggle('active', t === 'mat');
  document.getElementById('tabCfg').classList.toggle('active', t === 'cfg');
  document.getElementById('cmdBox').style.display = (t === 'cmd') ? 'block' : 'none';
  document.getElementById('matBox').style.display = (t === 'mat') ? 'block' : 'none';
  document.getElementById('cfgBox').style.display = (t === 'cfg') ? 'block' : 'none';
}

function updateMatrixText() {
  document.getElementById('matBox').textContent = maze.map(row => row.join(' ')).join('\n');
}

// ============================================================================
// CANVAS RENDERING (HiDPI RETINA MICROMOUSE VISUALIZER)
// ============================================================================
const MAP_W_CM = 59.4;
const MAP_H_CM = 59.4;
const ROBOT_CM = 7.2;

function getLayout() {
  const w = canvas.clientWidth || 520;
  const h = canvas.clientHeight || 520;
  const padL = 26, padT = 24, padR = 14, padB = 14;
  const roomsX = Math.floor(COLS / 2);
  const roomsY = Math.floor(ROWS / 2);
  const scale = Math.min((w - padL - padR) / MAP_W_CM, (h - padT - padB) / MAP_H_CM);
  const mapPxW = MAP_W_CM * scale;
  const mapPxH = MAP_H_CM * scale;
  const cellX = mapPxW / roomsX;
  const cellY = mapPxH / roomsY;
  const cell = Math.min(cellX, cellY);
  const ox = padL + ((w - padL - padR) - mapPxW) / 2;
  const oy = padT + ((h - padT - padB) - mapPxH) / 2;
  return {w, h, ox, oy, roomsX, roomsY, cellX, cellY, cell, scale, mapPxW, mapPxH};
}

function roomCenter(r, c, L) {
  const rx = (c - 1) / 2;
  const ry = (r - 1) / 2;
  return {
    x: L.ox + (rx + 0.5) * L.cellX,
    y: L.oy + (ry + 0.5) * L.cellY
  };
}

function drawMaze() {
  const dpr = window.devicePixelRatio || 1;
  const cw = canvas.clientWidth || 640;
  const ch = canvas.clientHeight || 452;
  if (canvas.width !== Math.round(cw * dpr) || canvas.height !== Math.round(ch * dpr)) {
    canvas.width = Math.round(cw * dpr);
    canvas.height = Math.round(ch * dpr);
  }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

  const L = getLayout();
  // Nền trắng sạch như bản đồ vạch đen in ra
  ctx.fillStyle = '#f8fafc';
  ctx.fillRect(0, 0, L.w, L.h);

  // Coordinate ruler labels
  ctx.fillStyle = '#64748b';
  ctx.font = '600 10px ui-monospace, monospace';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  for (let i = 0; i < L.roomsX; i++) {
    ctx.fillText(String(i), L.ox + (i + 0.5) * L.cellX, L.oy - 11);
  }
  for (let i = 0; i < L.roomsY; i++) {
    ctx.fillText(String(i), L.ox - 13, L.oy + (i + 0.5) * L.cellY);
  }

  // Subtle room center dots
  ctx.fillStyle = 'rgba(15, 23, 42, 0.14)';
  for (let ry = 0; ry < L.roomsY; ry++) {
    for (let rx = 0; rx < L.roomsX; rx++) {
      ctx.beginPath();
      ctx.arc(L.ox + (rx + 0.5) * L.cellX, L.oy + (ry + 0.5) * L.cellY, 1.5, 0, Math.PI * 2);
      ctx.fill();
    }
  }

  // Explored cells (soft sky blue tint trên nền trắng)
  ctx.fillStyle = 'rgba(2, 132, 199, 0.14)';
  for (const [r, c] of exploredCoords) {
    if (r % 2 === 1 && c % 2 === 1) {
      const rx = (c - 1) / 2, ry = (r - 1) / 2;
      ctx.fillRect(L.ox + rx * L.cellX + 3, L.oy + ry * L.cellY + 3, L.cellX - 6, L.cellY - 6);
    }
  }

  // Mê cung vạch đen: vẽ tuyến đen rộng 2 cm dọc theo hành lang thông nhau + ô đích đen đặc
  ctx.save();
  const lw = Math.max(10, 2.0 * L.scale);
  ctx.strokeStyle = '#111827';
  ctx.lineWidth = lw;
  ctx.lineCap = 'square';
  ctx.beginPath();
  for (let r = 1; r < ROWS; r += 2) {
    for (let c = 2; c < COLS - 1; c += 2) {
      if (maze[r] && maze[r][c] === 0) {
        const p1 = roomCenter(r, c - 1, L);
        const p2 = roomCenter(r, c + 1, L);
        ctx.moveTo(p1.x, p1.y); ctx.lineTo(p2.x, p2.y);
      }
    }
  }
  for (let r = 2; r < ROWS - 1; r += 2) {
    for (let c = 1; c < COLS; c += 2) {
      if (maze[r] && maze[r][c] === 0) {
        const p1 = roomCenter(r - 1, c, L);
        const p2 = roomCenter(r + 1, c, L);
        ctx.moveTo(p1.x, p1.y); ctx.lineTo(p2.x, p2.y);
      }
    }
  }
  ctx.stroke();

  // Ô đích đen đặc
  const gp = roomCenter(goalPos.r, goalPos.c, L);
  const gs = L.cell * 0.62;
  ctx.fillStyle = '#111827';
  ctx.fillRect(gp.x - gs / 2, gp.y - gs / 2, gs, gs);
  ctx.restore();

  // Shortest path smooth trajectory polyline
  if (pathCoords.length > 1) {
    ctx.save();
    ctx.strokeStyle = 'rgba(16, 185, 129, 0.28)';
    ctx.lineWidth = Math.max(8, L.cell * 0.24);
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    ctx.beginPath();
    pathCoords.forEach(([r, c], idx) => {
      const p = roomCenter(r, c, L);
      if (idx === 0) ctx.moveTo(p.x, p.y); else ctx.lineTo(p.x, p.y);
    });
    ctx.stroke();

    ctx.strokeStyle = '#10b981';
    ctx.lineWidth = 3;
    ctx.stroke();
    ctx.restore();
  }

  // Start & Goal markers
  const sPt = roomCenter(startPos.r, startPos.c, L);
  const gPt = roomCenter(goalPos.r, goalPos.c, L);

  // Start badge (rõ nét trên nền trắng)
  ctx.fillStyle = 'rgba(2, 132, 199, 0.16)';
  ctx.strokeStyle = '#0284c7';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.arc(sPt.x, sPt.y, L.cell * 0.28, 0, Math.PI * 2);
  ctx.fill(); ctx.stroke();
  ctx.fillStyle = '#0369a1';
  ctx.font = '800 11px ui-monospace, monospace';
  ctx.fillText('S', sPt.x, sPt.y + 0.5);

  // Goal target ring
  ctx.fillStyle = 'rgba(245, 158, 11, 0.25)';
  ctx.strokeStyle = '#d97706';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.arc(gPt.x, gPt.y, L.cell * 0.30, 0, Math.PI * 2);
  ctx.fill(); ctx.stroke();
  ctx.fillStyle = '#fef3c7';
  ctx.font = '800 11px ui-monospace, monospace';
  ctx.fillText('G', gPt.x, gPt.y + 0.5);

  // Khung viền mảnh cho bản đồ vạch đen
  ctx.strokeStyle = '#cbd5e1';
  ctx.lineWidth = 1.5;
  ctx.strokeRect(L.ox, L.oy, L.mapPxW, L.mapPxH);

  // Hover preview (chỉ chọn ô phòng Start / Goal, khóa cứng tường theo bản đồ đã in)
  if (hoverTarget && !running) {
    const {r, c} = hoverTarget;
    if (r % 2 === 1 && c % 2 === 1) {
      const p = roomCenter(r, c, L);
      ctx.strokeStyle = (tool === 'start') ? '#38bdf8' : '#f59e0b';
      ctx.lineWidth = 1.8;
      ctx.strokeRect(p.x - L.cellX * 0.36, p.y - L.cellY * 0.36, L.cellX * 0.72, L.cellY * 0.72);
    }
  }

  // Draw 2WD Wheeled Robot (đúng tỷ lệ thực tế khung 9 cm trên ô 14.0 x 14.85 cm)
  const rp = roomCenter(robotAnim.r, robotAnim.c, L);
  const rad = (ROBOT_CM * L.scale) * 0.5;
  ctx.save();
  ctx.translate(rp.x, rp.y);
  ctx.rotate(robotAnim.angle);

  // Two dark rubber wheels (top & bottom in local frame where +X is forward)
  ctx.fillStyle = '#1e293b';
  ctx.strokeStyle = '#94a3b8';
  ctx.lineWidth = 1;
  ctx.fillRect(-rad * 0.55, -rad * 1.05, rad * 1.05, rad * 0.32);
  ctx.strokeRect(-rad * 0.55, -rad * 1.05, rad * 1.05, rad * 0.32);
  ctx.fillRect(-rad * 0.55, rad * 0.73, rad * 1.05, rad * 0.32);
  ctx.strokeRect(-rad * 0.55, rad * 0.73, rad * 1.05, rad * 0.32);

  // Robot chassis
  ctx.fillStyle = '#facc15';
  ctx.strokeStyle = '#fef08a';
  ctx.lineWidth = 1.5;
  ctx.beginPath();
  ctx.roundRect(-rad * 0.78, -rad * 0.72, rad * 1.56, rad * 1.44, 4);
  ctx.fill(); ctx.stroke();

  // Front direction chevron
  ctx.fillStyle = '#090b0f';
  ctx.beginPath();
  ctx.moveTo(rad * 0.52, 0);
  ctx.lineTo(-rad * 0.15, -rad * 0.36);
  ctx.lineTo(-rad * 0.15, rad * 0.36);
  ctx.closePath();
  ctx.fill();
  ctx.restore();
}

function animLoop() {
  // Smooth lerp position & shortest-angle rotation
  robotAnim.r += (robotTarget.r - robotAnim.r) * 0.25;
  robotAnim.c += (robotTarget.c - robotAnim.c) * 0.25;
  const targetA = HEADING_ANGLES[robotTarget.h] ?? 0;
  let diff = targetA - robotAnim.angle;
  while (diff > Math.PI) diff -= Math.PI * 2;
  while (diff < -Math.PI) diff += Math.PI * 2;
  robotAnim.angle += diff * 0.28;

  drawMaze();
  requestAnimationFrame(animLoop);
}

// Hit-test mouse/touch coordinates -> room cell (khóa cứng tường đã in)
function hitTest(evt) {
  const rect = canvas.getBoundingClientRect();
  const x = evt.clientX - rect.left;
  const y = evt.clientY - rect.top;
  const L = getLayout();

  const gx = (x - L.ox) / L.cellX;
  const gy = (y - L.oy) / L.cellY;
  if (gx < 0 || gx >= L.roomsX || gy < 0 || gy >= L.roomsY) return null;

  return {r: Math.floor(gy) * 2 + 1, c: Math.floor(gx) * 2 + 1};
}

function applyHit(hit) {
  if (!hit || running) return;
  pathCoords = []; exploredCoords = [];
  document.getElementById('cmpBox').style.display = 'none';

  if (tool === 'start') {
    startPos = {r: hit.r, c: hit.c};
    robotTarget = {r: hit.r, c: hit.c, h: startHeading};
    robotAnim.r = hit.r; robotAnim.c = hit.c;
  } else if (tool === 'goal') {
    goalPos = {r: hit.r, c: hit.c};
  }
}

canvas.addEventListener('mousedown', (e) => { applyHit(hitTest(e)); });
canvas.addEventListener('mousemove', (e) => { hoverTarget = hitTest(e); });
canvas.addEventListener('mouseleave', () => { hoverTarget = null; });

// Hỗ trợ cảm ứng (Touch) trên điện thoại
canvas.addEventListener('touchstart', (e) => {
  if (e.touches.length !== 1) return;
  e.preventDefault();
  applyHit(hitTest(e.touches[0]));
}, {passive: false});

// ============================================================================
// MAZE PRESETS & GENERATOR
// ============================================================================
function clearMaze() {
  if (running) return;
  maze = Array.from({length: ROWS}, (_, r) =>
    Array.from({length: COLS}, (_, c) => {
      if (r === 0 || r === ROWS - 1 || c === 0 || c === COLS - 1) return 1;
      if (r % 2 === 0 && c % 2 === 0) return 1;
      return 0;
    })
  );
  pathCoords = []; exploredCoords = [];
  updateMatrixText();
}

function loadPreset(name = 'classic') {
  if (running) return;
  // Cả Map 1 (Tường 3D) và Map 2 (Vạch đen) dùng chung cấu trúc mê cung 6x6 chuẩn theo ảnh mẫu
  const base6x6 = [
    [1,1,1,1,1,1,1,1,1,1,1,1,1],
    [1,0,0,0,1,0,0,0,0,0,0,0,1],
    [1,0,1,0,1,0,1,0,1,1,1,1,1],
    [1,0,1,0,1,0,1,0,1,0,0,0,0],
    [1,0,1,1,1,0,1,0,1,0,1,1,1],
    [1,0,1,0,0,0,1,0,1,0,1,0,1],
    [1,0,1,0,1,1,1,0,1,0,1,0,1],
    [1,0,0,0,0,0,1,0,0,0,1,0,1],
    [1,1,1,1,1,0,1,1,1,1,1,0,1],
    [0,0,0,0,1,0,1,0,0,0,0,0,1],
    [1,1,1,0,1,0,1,1,1,1,1,0,1],
    [1,0,0,0,0,0,0,0,0,0,0,0,1],
    [1,1,1,1,1,1,1,1,1,1,1,1,1]
  ];
  ROWS = base6x6.length;
  COLS = base6x6[0].length;
  maze = base6x6.map(row => row.slice());
  startPos = {r: 9, c: 1};
  goalPos  = (name === 'micromouse') ? {r: 5, c: 5} : {r: 3, c: 11};
  robotTarget = {r: startPos.r, c: startPos.c, h: startHeading};
  robotAnim = {r: startPos.r, c: startPos.c, angle: HEADING_ANGLES[startHeading]};
  pathCoords = []; exploredCoords = [];
  document.getElementById('cmpBox').style.display = 'none';
  setStatus('Sẵn sàng');
  updateMatrixText();
}

function generateRandomMaze() {
  if (running) return;
  maze = Array.from({length: ROWS}, () => Array(COLS).fill(1));
  const visited = Array.from({length: ROWS}, () => Array(COLS).fill(false));
  const stack = [[1, 1]];
  maze[1][1] = 0; visited[1][1] = true;

  const dirs = [[-2, 0], [2, 0], [0, -2], [0, 2]];
  while (stack.length > 0) {
    const [r, c] = stack[stack.length - 1];
    const nb = [];
    for (const [dr, dc] of dirs) {
      const nr = r + dr, nc = c + dc;
      if (nr > 0 && nr < ROWS - 1 && nc > 0 && nc < COLS - 1 && !visited[nr][nc]) {
        nb.push([nr, nc, r + dr / 2, c + dc / 2]);
      }
    }
    if (nb.length > 0) {
      const [nr, nc, wr, wc] = nb[Math.floor(Math.random() * nb.length)];
      maze[wr][wc] = 0; maze[nr][nc] = 0;
      visited[nr][nc] = true; stack.push([nr, nc]);
    } else stack.pop();
  }
  for (let r = 1; r < ROWS - 1; r++) {
    for (let c = 1; c < COLS - 1; c++) {
      if (((r % 2 === 0) !== (c % 2 === 0)) && maze[r][c] === 1 && Math.random() < 0.08) {
        maze[r][c] = 0;
      }
    }
  }
  startPos = {r: 1, c: 1};
  goalPos  = {r: ROWS - 2, c: COLS - 2};
  robotTarget = {r: 1, c: 1, h: startHeading};
  robotAnim = {r: 1, c: 1, angle: HEADING_ANGLES[startHeading]};
  pathCoords = []; exploredCoords = [];
  document.getElementById('cmpBox').style.display = 'none';
  setStatus('Mê cung mới');
  updateMatrixText();
}

// ============================================================================
// API CALLS TO ESP32-S3
// ============================================================================
async function callSolve(hVal) {
  const flat = maze.flat().join('');
  const url = `/api/solve?mode=line&rows=${ROWS}&cols=${COLS}&grid=${flat}&sr=${startPos.r}&sc=${startPos.c}&gr=${goalPos.r}&gc=${goalPos.c}&hd=${startHeading}&h=${hVal}`;
  const res = await fetch(url, {method: 'POST'});
  return res.json();
}

async function solveAStar() {
  const d = await callSolve(heuristic);
  exploredCoords = d.explored || [];
  pathCoords = d.path || [];
  robotTarget = {r: startPos.r, c: startPos.c, h: startHeading};

  setStatus(d.found ? 'Tìm thấy đường' : 'Không có đường', d.found ? 'ok' : 'err');
  document.getElementById('stTime').textContent = d.computeTimeUs + ' µs';
  const steps = d.found ? Math.floor((d.pathLength - 1) / 2) : 0;
  document.getElementById('stPath').textContent = d.found ? `${steps} ô (~${Math.round(steps * 9.9)} cm)` : '—';
  document.getElementById('stExp').textContent  = d.exploredCount + ' nút';

  const box = document.getElementById('cmdBox');
  if (!d.found) {
    box.innerHTML = '<div style="color:#f87171;padding:6px;">Không tồn tại đường đi từ Start đến Goal.</div>';
    return;
  }
  box.innerHTML = d.commands.map((c, i) => {
    const cls = c.startsWith('TIEN') ? 'fwd' : 'turn';
    const label = CMD_VI[c] || c;
    return `<div id="cmdRow${i}" class="cmd-item"><span class="cmd-idx">#${String(i+1).padStart(2,'0')}</span><span class="cmd-tag ${cls}">${label}</span></div>`;
  }).join('');
  activeCmdIdx = -1;
}

function highlightActiveCmd(idx) {
  if (idx === activeCmdIdx) return;
  if (activeCmdIdx >= 0) {
    const prev = document.getElementById('cmdRow' + activeCmdIdx);
    if (prev) prev.classList.remove('active-step');
  }
  activeCmdIdx = idx;
  if (idx >= 0) {
    const cur = document.getElementById('cmdRow' + idx);
    if (cur) {
      cur.classList.add('active-step');
      cur.scrollIntoView({block: 'nearest'});
    }
  }
}

async function saveConfig() {
  const q = new URLSearchParams({
    sl: document.getElementById('inSL').value,
    sr: document.getElementById('inSR').value,
    st: document.getElementById('inST').value,
    tc: document.getElementById('inTC').value,
    t90: document.getElementById('inT90').value,
    t180: document.getElementById('inT180').value
  });
  const res = await fetch('/api/config?' + q.toString(), {method: 'POST'});
  const d = await res.json();
  if (d.ok) setStatus('Đã lưu thông số', 'ok');
}

async function compareHeuristics() {
  const m = await callSolve(0);
  const e = await callSolve(1);
  // Khôi phục lại plan theo heuristic đang chọn
  await solveAStar();

  const box = document.getElementById('cmpBox');
  box.style.display = 'block';
  if (!m.found) {
    box.innerHTML = '<div style="color:#f87171;">Mê cung hiện tại không có đường đi.</div>';
    return;
  }
  box.innerHTML = `
    <div class="cmp-row head"><span>Heuristic</span><span>Số nút duyệt / Thời gian</span></div>
    <div class="cmp-row"><span style="color:#34d399;">Manhattan</span><span>${m.exploredCount} nút · ${m.computeTimeUs} µs</span></div>
    <div class="cmp-row"><span style="color:#38bdf8;">Euclidean</span><span>${e.exploredCount} nút · ${e.computeTimeUs} µs</span></div>
  `;
}

async function runRobot() {
  const res = await fetch('/api/run', {method: 'POST'});
  const d = await res.json();
  if (!d.ok) { alert(d.msg || 'Hãy bấm Tìm đường A* trước!'); return; }
  running = true;
  setStatus('Đang chạy...', 'warn');
}

async function testMotor(cmd) {
  const res = await fetch('/api/test?cmd=' + cmd, {method: 'POST'});
  const d = await res.json();
  if (!d.ok) alert(d.msg || 'Robot đang bận!');
}

async function stopRobot() {
  await fetch('/api/stop', {method: 'POST'});
  running = false;
  setStatus('Đã dừng', 'err');
}

async function resetAll() {
  await fetch('/api/reset', {method: 'POST'});
  running = false;
  pathCoords = [];
  exploredCoords = [];
  activeCmdIdx = -1;
  startPos = {r: 9, c: 1};
  goalPos  = {r: 3, c: 11};
  robotTarget = {r: startPos.r, c: startPos.c, h: startHeading};
  robotAnim   = {r: startPos.r, c: startPos.c, angle: HEADING_ANGLES[startHeading]};
  document.getElementById('cmpBox').style.display = 'none';
  document.getElementById('stTime').textContent = '—';
  document.getElementById('stPath').textContent = '—';
  document.getElementById('stExp').textContent  = '—';
  document.getElementById('cmdBox').innerHTML = '<div style="color:var(--muted);padding:6px 2px;">Nhấn "Tìm đường A*" để tính lộ trình.</div>';
  setStatus('Sẵn sàng');
}

async function pollState() {
  try {
    const res = await fetch('/api/state');
    const d = await res.json();
    const badge = document.getElementById('modeBadge');
    badge.className = 'mode-text ' + (d.sim ? 'sim' : 'real');
    badge.querySelector('span').textContent = d.sim ? 'Mô phỏng' : 'Robot thực';

    const hw = document.getElementById('hwInfo');
    if (hw) {
      const imuStr = d.imu ? `OK (${d.yaw}°)` : 'Chưa cắm';
      const tofStr = d.tof ? 'OK' : 'Chưa cắm';
      hw.textContent = `Dò line IR · MPU6050: ${imuStr} · ToF: ${tofStr}`;
    }
    if (d.ir !== undefined) {
      for (let i = 0; i < 5; i++) {
        const dot = document.getElementById('ir' + i);
        if (dot) dot.classList.toggle('on', ((d.ir >> i) & 1) === 1);
      }
    }
    if (!cfgLoaded && d.sl !== undefined) {
      document.getElementById('inSL').value = d.sl;
      document.getElementById('inSR').value = d.sr;
      document.getElementById('inST').value = d.st;
      document.getElementById('inTC').value = d.tc;
      document.getElementById('inT90').value = d.t90;
      document.getElementById('inT180').value = d.t180;
      cfgLoaded = true;
    }

    highlightActiveCmd(d.running ? (d.cmdIdx ?? -1) : -1);

    if (d.running !== running || d.robotR !== robotTarget.r || d.robotC !== robotTarget.c || d.robotH !== robotTarget.h) {
      running = d.running;
      robotTarget = {r: d.robotR, c: d.robotC, h: d.robotH};
      if (!running && d.finished) setStatus('Đã tới đích!', 'ok');
    }
  } catch (e) {}
}

(async function init() {
  const res = await fetch('/api/state');
  const d = await res.json();
  ROWS = d.rows; COLS = d.cols;
  loadPreset('classic');
  requestAnimationFrame(animLoop);
  setInterval(pollState, 180);
})();
</script>
</body>
</html>
)rawliteral";
