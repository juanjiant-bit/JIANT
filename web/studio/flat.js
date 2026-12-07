// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// JIANT EYES, ten worlds from the owner's references (they replace the first worlds): SCRIBBLE neon lines drawn by hand,
// boiling (redrawn a few times a second); MOSAIC coarse pixel blobs in red, blue, yellow, green and white among tiny
// squiggles; RGB GRID a turning lattice of points smeared into colour bars; TEXT MODE rows of characters and colour bands
// scrolling and glitching; SHAPES grainy gradient shapes floating with white orbits and sparkles; WARP streaks out of a
// white core; APPROACH a vector HUD, squares turning into a tunnel; STRATA shapes stacked in layers, navy to white;
// LOBES soft lobes of light along a line, as a waveform; LIGHT hexagons printed out of register. The music: the six
// levels move their parts, a kick pushes (a jump, a burst, a swell), a snare or a hat adds or glitches.
import { grain } from "./overprint.js";

export const FLAT = ["scribble", "mosaic", "rgbgrid", "textmode", "shapes", "warp", "approach", "strata", "lobes", "hexlight"];
const TAU = Math.PI * 2;
const hsh = (a, b, c) => { const x = Math.sin(a * 127.1 + b * 311.7 + c * 74.7) * 43758.5453; return x - Math.floor(x); };

function init(e) {
  const r = e.r, s = { t: 0, kick: 0, snare: 0, boil: 0, bt: 0 };
  // SCRIBBLE: elements as point lists in -1..1, each with its colour and track
  const el = [], add = (c, tr, pts, w = 1) => el.push({ c, tr, pts, w });
  for (let i = 0; i <= 9; i++) { const x = -0.42 + i * 0.09; add("#2a8fff", i % 6, [[x, -0.2], [x + 0.01, 0.1], [x - 0.01, 0.35], [x + 0.02, 0.58]]); }
  for (let j = 0; j <= 8; j++) { const y = -0.2 + j * 0.095; add("#2a8fff", j % 6, [[-0.44, y], [-0.1, y + 0.01], [0.2, y - 0.01], [0.42, y + 0.02]]); }
  add("#1fa84a", 1, [[-0.6, -0.62], [-0.62, 0], [-0.58, 0.7]]); add("#1fa84a", 2, [[0.62, -0.66], [0.6, 0], [0.64, 0.66]]);
  add("#1fa84a", 3, [[-0.6, -0.62], [0, -0.66], [0.62, -0.66]]);
  const ell = (c, tr, x, y, rx, ry, n = 36, turns = 1) => add(c, tr, Array.from({ length: n * turns + 1 }, (_, i) => { const a = i / n * TAU; return [x + Math.cos(a) * rx, y + Math.sin(a) * ry]; }));
  ell("#ff2e4a", 0, -0.05, -0.28, 0.48, 0.07); ell("#2a8fff", 4, 0.05, 0.75, 0.42, 0.12); ell("#ff2e4a", 5, 0, 0.62, 0.3, 0.06, 36, 2);
  for (let k = 0; k < 3; k++) { const x = -0.3 + k * 0.3; add("#f2ecdc", k, Array.from({ length: 41 }, (_, i) => { const a = i / 40 * TAU; return [x + Math.sin(a) * 0.04, -0.4 + Math.sin(a * 2) * 0.03 + 0.02]; })); }
  for (let k = 0; k < 4; k++) { const x = -0.36 + k * 0.22, y = 0.1 + (k % 2) * 0.12; add("#ff2e4a", k, Array.from({ length: 9 }, (_, i) => [x + (i % 2) * 0.05, y + i * 0.012])); }
  for (let k = 0; k < 3; k++) { const x = -0.5 + k * 0.5, y = 0.38; add("#ff3fbf", k + 2, [[x - 0.05, y - 0.1], [x + 0.05, y - 0.1], [x + 0.02, y], [x, y + 0.08], [x + 0.05, y + 0.12], [x - 0.05, y + 0.12], [x, y + 0.08], [x - 0.02, y], [x - 0.05, y - 0.1]]); }
  add("#f2ecdc", 2, Array.from({ length: 60 }, (_, i) => [-0.5 + i / 59, -0.62 + Math.sin(i * 1.7) * 0.02]));
  add("#8ab4ff", 3, Array.from({ length: 50 }, (_, i) => { const a = i / 49 * TAU * 3, rr = 0.01 + i / 49 * 0.06; return [0.3 + Math.cos(a) * rr, 0.02 + Math.sin(a) * rr]; }));
  s.scr = el;
  // MOSAIC: blobs drifting
  const MC = ["#e8150f", "#2556a6", "#f5b51c", "#1a8a3c", "#ffffff", "#2556a6", "#e8150f", "#f5b51c"];
  s.blobs = Array.from({ length: 14 }, (_, k) => ({ x: 0.1 + r() * 0.8, y: 0.1 + r() * 0.8, R: 0.05 + r() * 0.08, c: MC[k % MC.length], c2: MC[(k + 2) % MC.length], vx: (r() - 0.5) * 0.02, vy: (r() - 0.5) * 0.02, tr: k % 6, ph: r() * TAU }));
  s.squig = Array.from({ length: 420 }, () => ({ x: r(), y: r(), a: r() * TAU, l: 0.006 + r() * 0.012, c: ["#f5b51c", "#ffffff", "#2556a6", "#e8150f", "#f5b51c"][(r() * 5) | 0], ph: r() * TAU }));
  // TEXT MODE
  s.rows = []; s.tm = null;
  // SHAPES
  const SC = [["#ff3b2e", "#ffb21a"], ["#ff5aa8", "#7ad8ff"], ["#ffe14d", "#f2ecdc"], ["#2a6cff", "#7ae0ff"], ["#ff8fd8", "#ffd2a0"], ["#9d5bff", "#ff8fd8"], ["#c8ff2a", "#2affc8"]];
  s.shapes = Array.from({ length: 9 }, (_, k) => ({ kind: k % 6, x: 0.2 + r() * 0.6, y: 0.2 + r() * 0.6, s: 0.06 + r() * 0.12, a: r() * TAU, va: (r() - 0.5) * 0.4, c: SC[k % SC.length], ph: r() * TAU, tr: k % 6 }));
  s.orbits = Array.from({ length: 3 }, () => ({ rx: 0.25 + r() * 0.2, ry: 0.06 + r() * 0.08, a: r() * TAU, va: (r() - 0.5) * 0.2, x: 0.4 + r() * 0.2, y: 0.4 + r() * 0.2 }));
  // WARP
  s.rays = [];
  // STRATA
  s.strata = [{ x: 0.2, sides: 6, tr: 0 }, { x: 0.8, sides: 4, tr: 2 }, { x: 0.5, sides: 40, tr: 4 }];
  // LOBES
  s.lobes = Array.from({ length: 7 }, (_, k) => ({ x: k / 6, h: 0.3, c: k % 2 }));
  return s;
}

function poly(g, x, y, R, n, rot, sq = 1) { g.beginPath(); for (let i = 0; i <= n; i++) { const a = rot + i / n * TAU; const px = x + Math.cos(a) * R, py = y + Math.sin(a) * R * sq; i ? g.lineTo(px, py) : g.moveTo(px, py); } g.closePath(); }
function star(g, x, y, R, n, inner, rot) { g.beginPath(); for (let i = 0; i <= n * 2; i++) { const a = rot + i / (n * 2) * TAU, rr = i % 2 ? R * inner : R; const px = x + Math.cos(a) * rr, py = y + Math.sin(a) * rr; i ? g.lineTo(px, py) : g.moveTo(px, py); } g.closePath(); }
const mixc = (a, b, f) => { const p = (c) => [1, 3, 5].map((i) => parseInt(c.slice(i, i + 2), 16)); const A = p(a), B = p(b); return `rgb(${A.map((v, i) => Math.round(v + (B[i] - v) * f)).join(",")})`; };

export function drawFlat(e, dt) {
  const s = e.flat || (e.flat = init(e)), g = e.og, W = e.W, H = e.H, S = Math.min(W, H), lv = e.lv, h = e.ohits | 0; e.ohits = 0;
  s.t += dt; const t = s.t, r = e.r, sc = e.scene;
  const mood = (lv[0] + lv[1] + lv[2] + lv[3] + lv[4] + lv[5]) / 6;
  if (h & 1) s.kick = 1; if (h & 6) s.snare = 1;
  s.kick *= Math.pow(0.04, dt); s.snare *= Math.pow(0.05, dt);
  for (let i = 0; i < 6; i++) lv[i] *= Math.pow(0.3, dt);
  g.setTransform(1, 0, 0, 1, 0, 0); g.globalAlpha = 1; g.globalCompositeOperation = "source-over"; g.filter = "none"; g.shadowBlur = 0; g.imageSmoothingEnabled = true;
  g.lineCap = "round"; g.lineJoin = "round";
  const cx = W / 2, cy = H * (e.ocy ?? 0.5), LW = Math.max(1.2, S * 0.004);
  const bg = (c) => { g.fillStyle = c; g.fillRect(0, 0, W, H); };

  if (sc === "scribble") {
    bg("#050505");
    s.bt += dt; if (s.bt > 1 / 9) { s.bt = 0; s.boil++; }                   // the boil: nine drawings a second
    const R = S * 0.85, J = 0.008 + mood * 0.012 + s.kick * 0.02;
    for (let k = 0; k < s.scr.length; k++) {
      const E = s.scr[k], sh = lv[E.tr] * 0.03;
      g.strokeStyle = E.c; g.lineWidth = LW * (0.9 + hsh(k, s.boil, 9) * 0.6); g.beginPath();
      E.pts.forEach(([x, y], i) => { const jx = (hsh(k, i, s.boil) - 0.5) * J * 2 + Math.sin(t * 3 + k) * sh, jy = (hsh(i, k, s.boil + 7) - 0.5) * J * 2 - sh * 0.5; const X = cx + (x + jx) * R * 0.8, Y = cy + (y + jy) * R * 0.75; i ? g.lineTo(X, Y) : g.moveTo(X, Y); });
      g.stroke();
    }
    // the yellow lasso: a long line wandering over all of it
    g.strokeStyle = "#ffd21a"; g.lineWidth = LW * 1.2; g.beginPath();
    for (let i = 0; i <= 90; i++) { const u = i / 90, a = u * TAU * 1.5 + t * 0.25, rr = 0.25 + 0.3 * Math.sin(u * 7 + t * 0.4), X = cx + Math.cos(a) * rr * R + (hsh(i, s.boil, 3) - 0.5) * J * R, Y = cy + Math.sin(a * 1.3) * rr * R * 0.8 + (1 + s.kick) * Math.sin(u * 3) * S * 0.04; i ? g.lineTo(X, Y) : g.moveTo(X, Y); }
    g.stroke();
  } else if (sc === "mosaic") {
    bg("#000");
    const C = Math.max(4, Math.round(S / 70)), nx = Math.ceil(W / C), ny = Math.ceil(H / C);
    for (const b of s.blobs) { b.x += b.vx * dt; b.y += b.vy * dt; if (b.x < 0.08 || b.x > 0.92) b.vx = -b.vx; if (b.y < 0.08 || b.y > 0.92) b.vy = -b.vy; b.cur = b.R * (1 + lv[b.tr] * 0.8 + s.kick * 0.35) * (1 + 0.1 * Math.sin(t + b.ph)); }
    const st = Math.floor(t * 3);
    for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) {
      const x = (i + 0.5) * C, y = (j + 0.5) * C; let best = null, bv = 0;
      for (const b of s.blobs) { const dx = x / W - b.x, dy = (y / H - b.y) * H / W, d = Math.hypot(dx, dy) / b.cur; const v = 1 - d + (hsh(i, j, 1) - 0.5) * 0.5; if (v > bv) { bv = v; best = b; } }
      if (!best) { if (hsh(i, j, st) < 0.006 + s.snare * 0.02) { g.fillStyle = hsh(j, i, 2) < 0.5 ? "#f5b51c" : "#2556a6"; g.fillRect(i * C + C * 0.25, j * C + C * 0.25, C * 0.5, C * 0.5); } continue; }
      const q = hsh(i, j, 5);
      g.fillStyle = q < 0.12 ? best.c2 : best.c; g.fillRect(i * C, j * C, C, C);
      if (bv > 0.3 && q > 0.82) { g.strokeStyle = q > 0.92 ? "#ffffff" : best.c2; g.lineWidth = Math.max(1, C * 0.15); g.strokeRect(i * C + C * 0.2, j * C + C * 0.2, C * 0.6, C * 0.6); }
      else if (bv < 0.12 && q > 0.5) { g.fillStyle = "#000"; g.fillRect(i * C + C * 0.3, j * C + C * 0.3, C * 0.4, C * 0.4); }
    }
    g.lineWidth = Math.max(1, S * 0.0018);
    for (const q of s.squig) { const a = q.a + Math.sin(t * 2 + q.ph) * 1.2, x = q.x * W, y = q.y * H, l = q.l * S * (1 + mood); g.strokeStyle = q.c; g.beginPath(); g.moveTo(x, y); g.quadraticCurveTo(x + Math.cos(a + 1) * l, y + Math.sin(a + 1) * l, x + Math.cos(a) * l * 1.6, y + Math.sin(a) * l * 1.6); g.stroke(); }
  } else if (sc === "rgbgrid") {
    bg("#000");
    const N = 7, ry = t * 0.35 + s.kick * 0.4, rx = 0.5 + Math.sin(t * 0.2) * 0.3, R = S * 0.3 * (1 + s.kick * 0.15), px = Math.max(4, Math.round(S / 75));
    const cY = Math.cos(ry), sY = Math.sin(ry), cX = Math.cos(rx), sX = Math.sin(rx), P = [];
    for (let i = 0; i < N; i++) for (let j = 0; j < N; j++) for (let k = 0; k < N; k++) {
      let x = (i / (N - 1) - 0.5) * 2, y = (j / (N - 1) - 0.5) * 2, z = (k / (N - 1) - 0.5) * 2;
      if (x * x + y * y + z * z > 1.15) continue;
      const w = 1 + lv[(i + j + k) % 6] * 0.25; x *= w; y *= w; z *= w;
      const X = x * cY - z * sY, Z0 = x * sY + z * cY, Y = y * cX - Z0 * sX, Z = y * sX + Z0 * cX;
      P.push([X, Y, Z]);
    }
    P.sort((a, b) => a[2] - b[2]);
    g.globalCompositeOperation = "lighter";
    const bars = ["#0024ff", "#00ff60", "#ffff00", "#ff1a00"];
    for (const [X, Y, Z] of P) {
      const f = 2.4 / (2.4 + Z), sx = Math.round((cx + X * R * f) / px) * px, sy = Math.round((cy + Y * R * f) / px) * px, n = Z < -0.3 ? 5 : Z < 0.4 ? 3 : 2, w = px * (1 + Math.abs(Math.sin(ry)) * 2);
      if (Z < -0.6) { g.fillStyle = "#ffffff"; g.fillRect(sx - px, sy - px / 2, px * 2, px); }
      for (let b = 0; b < n; b++) { g.fillStyle = bars[(b + (sx / px | 0)) % 4]; g.fillRect(sx + (b - n / 2) * w * 0.5, sy - px / 2 + (b % 2) * px * 0.5, w * 0.6, px); }
    }
    g.globalCompositeOperation = "source-over";
  } else if (sc === "textmode") {
    if (!s.tm) { s.tm = document.createElement("canvas"); s.tm.width = 320; s.tm.height = 240; }
    const L = s.tm, lg = L.getContext("2d"), cols = 40, rowsN = 30, cw = 8, ch = 8;
    const TC = ["#a65cff", "#7a2bff", "#ff9a3a", "#e8361c", "#9af0c8", "#ffffff", "#ff5a8a"], GL = "2▼◖F@■▄▌/(=Ш3TM#◢♥";
    const fresh = () => ({ mode: (r() * 5) | 0, ch: GL[(r() * GL.length) | 0], c: TC[(r() * TC.length) | 0], c2: TC[(r() * TC.length) | 0], v: (r() - 0.5) * 30, o: 0, seed: (r() * 1e4) | 0 });
    if (!s.rows.length) for (let j = 0; j < rowsN; j++) s.rows.push(fresh());
    if (h) for (let k = 0; k < 2 + (h & 1) * 4; k++) s.rows[(r() * rowsN) | 0] = fresh();
    if (r() < dt * (1 + mood * 6)) s.rows[(r() * rowsN) | 0] = fresh();
    lg.fillStyle = "#000"; lg.fillRect(0, 0, 320, 240); lg.font = "8px monospace"; lg.textBaseline = "top";
    s.rows.forEach((R0, j) => {
      R0.o += R0.v * dt * (1 + lv[j % 6] * 3); const off = ((R0.o % cw) + cw) % cw, shift = Math.floor(R0.o / cw);
      if (R0.mode === 0) { lg.fillStyle = R0.c; for (let i = 0; i < 6; i++) { lg.fillStyle = i % 2 ? R0.c : R0.c2; lg.fillRect(((i * 64 + R0.o * 2) % 384) - 64, j * ch, 64, ch); } return; }
      for (let i = -1; i <= cols; i++) {
        const k = i - shift, x = i * cw + off, y = j * ch;
        let c = R0.ch, col = R0.c;
        if (R0.mode === 2) { c = GL[(hsh(k, j, R0.seed) * GL.length) | 0]; col = TC[(hsh(j, k, R0.seed) * TC.length) | 0]; }
        if (R0.mode === 3 && k % 2) col = R0.c2;
        if (R0.mode === 4) { lg.fillStyle = (k & 1) ? R0.c : R0.c2; lg.fillRect(x, y, cw, ch); col = "#000"; }
        lg.fillStyle = col; lg.fillText(c, x, y);
      }
    });
    g.imageSmoothingEnabled = false; g.drawImage(L, 0, 0, W, H); g.imageSmoothingEnabled = true;
  } else if (sc === "shapes") {
    bg("#0b0a12");
    g.fillStyle = "#14121c"; g.beginPath(); g.arc(cx, cy, S * 0.48, 0, TAU); g.fill();
    for (const o of s.orbits) { o.a += o.va * dt; g.strokeStyle = "#f2ecdc"; g.lineWidth = LW * 0.8; g.beginPath(); g.ellipse(o.x * W, o.y * H, o.rx * S * (1 + s.kick * 0.1), o.ry * S, o.a, 0, TAU); g.stroke(); }
    for (const p of s.shapes) {
      p.a += p.va * dt * (1 + s.kick * 3);
      const x = (p.x + Math.sin(t * 0.2 + p.ph) * 0.05) * W, y = (p.y + Math.cos(t * 0.17 + p.ph) * 0.05) * H, R = p.s * S * (1 + lv[p.tr] * 0.35 + s.kick * 0.1);
      const gr = g.createLinearGradient(x - R, y - R, x + R, y + R); gr.addColorStop(0, p.c[0]); gr.addColorStop(1, p.c[1]); g.fillStyle = gr;
      g.save(); g.translate(x, y); g.rotate(p.a);
      if (p.kind === 0) { g.beginPath(); g.arc(0, 0, R, 0, TAU); g.fill(); }
      else if (p.kind === 1) g.fillRect(-R * 0.8, -R * 0.8, R * 1.6, R * 1.6);
      else if (p.kind === 2) { star(g, 0, 0, R * 1.2, 8, 0.45, 0); g.fill(); }
      else if (p.kind === 3) { g.beginPath(); g.ellipse(-R * 0.35, 0, R * 0.5, R * 0.35, 0.3, 0, TAU); g.ellipse(R * 0.35, -R * 0.2, R * 0.5, R * 0.35, -0.4, 0, TAU); g.fill(); }
      else if (p.kind === 4) { poly(g, 0, 0, R * 0.5, 4, 0, 1.6); g.fill(); }
      else { g.fillRect(-R, -R * 0.12, R * 2, R * 0.24); }
      g.restore();
    }
    g.fillStyle = "#ffffff";
    for (let k = 0; k < 4; k++) { const x = W * hsh(k, 1, 2), y = H * hsh(k, 3, 4), R = S * 0.014 * (0.6 + 0.6 * Math.abs(Math.sin(t * 1.5 + k)) + s.snare); star(g, x, y, R, 4, 0.18, 0); g.fill(); }
    grain(g, W, H, t);
  } else if (sc === "warp") {
    bg("#020205");
    const n = (h & 1 ? 120 : 0) + Math.round(dt * (60 + mood * 300));
    for (let i = 0; i < n; i++) s.rays.push({ a: r() * TAU, d: 0.01 + r() * 0.05, v: 0.4 + r() * 1.4, w: 0.6 + r() * 1.8 });
    s.rays = s.rays.filter((q) => q.d < 1.6).slice(-700);
    const SP = ["#ff2a1a", "#ffb21a", "#fff27a", "#5cf0ff", "#3a5aff", "#ff5ad8"];
    g.globalCompositeOperation = "lighter";
    for (const q of s.rays) {
      q.d += q.v * dt * (0.4 + q.d * 2) * (1 + s.kick * 2);
      const r0 = q.d * S * 0.7, len = r0 * (0.15 + q.d * 0.4), seg = 4;
      for (let k = 0; k < seg; k++) { const a0 = r0 + len * k / seg, a1 = r0 + len * (k + 0.8) / seg; g.strokeStyle = SP[(k + ((q.a * 10) | 0)) % SP.length]; g.lineWidth = q.w * (0.5 + q.d * 2); g.globalAlpha = Math.min(1, q.d * 3); g.beginPath(); g.moveTo(cx + Math.cos(q.a) * a0, cy + Math.sin(q.a) * a0); g.lineTo(cx + Math.cos(q.a) * a1, cy + Math.sin(q.a) * a1); g.stroke(); }
    }
    g.globalAlpha = 1;
    const cr = S * (0.08 + s.kick * 0.08 + mood * 0.05), cg = g.createRadialGradient(cx, cy, 0, cx, cy, cr);
    cg.addColorStop(0, "#ffffff"); cg.addColorStop(0.3, "rgba(255,240,220,.8)"); cg.addColorStop(1, "rgba(0,0,0,0)"); g.fillStyle = cg; g.fillRect(cx - cr, cy - cr, cr * 2, cr * 2);
    g.globalCompositeOperation = "source-over";
  } else if (sc === "approach") {
    bg("#03081a");
    const m = S * 0.04, side = W * 0.2, X0 = m, Y0 = m, X1 = W - m - side, Y1 = H - m;
    g.strokeStyle = "#2a5cff"; g.lineWidth = LW; g.strokeRect(X0, Y0, W - 2 * m, H - 2 * m); g.strokeRect(X1, Y0, side, H - 2 * m); g.strokeRect(X0, Y0, X1 - X0, S * 0.07);
    g.fillStyle = "#6a9cff"; g.font = `700 ${Math.max(9, S * 0.035)}px ui-monospace, monospace`; g.textBaseline = "middle";
    g.fillText("APPROACH PARK ORBIT", X0 + m * 0.6, Y0 + S * 0.035);
    g.font = `${Math.max(8, S * 0.024)}px ui-monospace, monospace`;
    ["TIME FROM", "PRESENT", "POSITION", "ATTITUDE", "CORRECTION", "COMPLETE", "REVERSE", "AUTOCOUNT"].forEach((tx, i) => { g.fillText(tx, X1 + m * 0.4, Y0 + S * 0.05 + i * (H - 2 * m) / 8.5); g.fillText(String(((t * 7 + i * 13) % 99) | 0).padStart(2, "0") + "." + String(((t * 31 + i) % 99) | 0).padStart(2, "0"), X1 + m * 0.4, Y0 + S * 0.08 + i * (H - 2 * m) / 8.5); });
    const tcx = (X0 + X1) / 2, tcy = (Y0 + S * 0.07 + Y1) / 2, base = S * 0.32;
    g.save(); g.beginPath(); g.rect(X0, Y0 + S * 0.07, X1 - X0, Y1 - Y0 - S * 0.07); g.clip();
    g.shadowColor = "#5cffc8"; g.shadowBlur = S * 0.01;
    g.strokeStyle = "#9affd0"; g.setLineDash([S * 0.012, S * 0.01]); g.lineWidth = LW * 0.8;
    for (let k = 0; k < 4; k++) { const a = k / 4 * TAU + 0.785; g.beginPath(); g.moveTo(tcx, tcy); g.lineTo(tcx + Math.cos(a) * base * 2.4, tcy + Math.sin(a) * base * 1.6); g.stroke(); }
    g.setLineDash([]);
    for (let k = 0; k < 12; k++) { const z = ((k / 12 + t * 0.08 * (1 + mood * 2)) % 1), R = base * (0.15 + z * 1.4) * (1 + s.kick * 0.1), rot = z * 1.6 + t * 0.2 + s.kick * 0.3;
      g.strokeStyle = k % 3 ? "#b8ffd8" : "#5cf0ff"; g.lineWidth = LW * (0.6 + z); g.beginPath(); poly(g, tcx + Math.sin(t * 0.3) * z * S * 0.05, tcy, R, 4, rot); g.stroke(); }
    g.strokeStyle = "#ff6a4a"; g.lineWidth = LW; g.beginPath(); for (let i = 0; i <= 40; i++) { const u = i / 40, X = tcx + base * (0.5 + u * 0.4 + Math.sin(t + u * 3) * 0.05), Y = tcy - base * (0.9 - u * 1.4); i ? g.lineTo(X, Y) : g.moveTo(X, Y); } g.stroke();
    g.shadowBlur = 0; g.strokeStyle = "#2a5cff"; g.lineWidth = LW;
    for (const [x, y] of [[tcx - base * 0.9, tcy - base * 0.5], [tcx + base * 0.9, tcy + base * 0.6]]) { const c = S * 0.03; g.beginPath(); g.moveTo(x - c, y); g.lineTo(x + c, y); g.moveTo(x, y - c); g.lineTo(x, y + c); g.stroke(); }
    g.restore();
  } else if (sc === "strata") {
    bg("#000");
    const n = 14, SC = ["#0a0f2a", "#1c2a6a", "#3a4ea8", "#6a6ec0", "#a0587a", "#c8485a", "#e07a7a", "#f0a8a8", "#f8d0c8", "#ffe0d0", "#ffeadc", "#fff4ec", "#ffffff"];
    s.strata.forEach((st, si) => {
      const x = st.x * W, y = cy + Math.sin(t * 0.5 + si) * S * 0.03, R = S * 0.27 * (1 + s.kick * 0.08), sides = st.sides, rot = sides === 4 ? -Math.PI / 2 : sides === 6 ? 0 : Math.PI / 2;
      for (let k = 0; k < n; k++) { const u = k / (n - 1), rr = R * (1 - u * 0.42) * (1 + lv[(st.tr + k) % 6] * 0.05), yo = (1 - u) * R * (0.8 + 0.25 * Math.sin(t * 0.8 + si)) ; g.fillStyle = SC[k]; g.globalAlpha = 0.9; poly(g, x, y + yo - R * 0.55, rr, sides, rot, sides === 4 ? 1.35 : 0.95); g.fill(); }
      g.globalAlpha = 1;
    });
  } else if (sc === "lobes") {
    if (!s.low) { s.low = document.createElement("canvas"); s.low.width = 160; s.low.height = Math.max(60, Math.round(160 * H / W)); }
    const L = s.low, lg = L.getContext("2d"), LWd = L.width, LHd = L.height, mid = LHd * (e.ocy ?? 0.5);
    lg.globalCompositeOperation = "source-over"; lg.fillStyle = "#2a5468"; lg.fillRect(0, 0, LWd, LHd);
    s.lobes.forEach((o, k) => {
      o.x -= dt * 0.03 * (1 + mood); if (o.x < -0.12) { o.x += 1.24; o.c = (o.c + 1) % 2; }
      const tgt = 0.18 + lv[k % 6] * 0.5 + (h & 1 && Math.abs(o.x - 0.5) < 0.2 ? 0.25 : 0); o.h += (tgt - o.h) * Math.min(1, dt * 3);
      const X = o.x * LWd, rx = LWd * 0.075, ry = o.h * LHd;
      const gr = lg.createRadialGradient(X, mid, 0, X, mid, 1); const cs = o.c ? ["#0a0a20", "#ff8a3a", "#ff9ad8", "#3a6aff"] : ["#ffb05a", "#ff7a5a", "#d080ff", "#3a6aff"];
      lg.save(); lg.translate(X, mid); lg.scale(rx, ry);
      const g2 = lg.createRadialGradient(0, 0, 0, 0, 0, 1); g2.addColorStop(0, cs[0]); g2.addColorStop(0.35, cs[1]); g2.addColorStop(0.7, cs[2]); g2.addColorStop(0.92, cs[3]); g2.addColorStop(1, "rgba(42,84,104,0)");
      lg.fillStyle = g2; lg.beginPath(); lg.arc(0, 0, 1, 0, TAU); lg.fill(); lg.restore(); void gr;
    });
    g.imageSmoothingEnabled = true; g.imageSmoothingQuality = "high"; g.filter = `blur(${Math.max(2, S * 0.012)}px)`; g.drawImage(L, 0, 0, W, H); g.filter = "none";
    const ly = H * (e.ocy ?? 0.5); g.fillStyle = "#ffd8f0"; g.fillRect(0, ly - LW * 0.5, W, LW); g.fillStyle = "rgba(255,200,240,.35)"; g.fillRect(0, ly - LW * 2, W, LW * 4);
  } else if (sc === "hexlight") {
    bg("#0b0b10");
    const R = S * 0.11, dx = R * 2.4, dy = R * 2.1, off = S * (0.008 + mood * 0.02 + s.kick * 0.03);
    g.globalCompositeOperation = "source-over";
    let k = 0;
    for (let row = -1; row * dy < H + dy; row++) for (let col = -1; col * dx < W + dx; col++, k++) {
      if (hsh(row, col, 3) < 0.2) continue;
      const x = col * dx + (row % 2 ? dx / 2 : 0) + Math.sin(t * 0.3 + row) * R * 0.2, y = row * dy, rot = Math.PI / 6 + Math.sin(t * 0.4 + k) * 0.15 * (1 + lv[k % 6] * 3), o = off * (0.6 + hsh(row, col, 7));
      const a = hsh(row, col, 9) * TAU + t * 0.5;
      g.globalAlpha = 0.95;
      g.fillStyle = "#1f6bff"; poly(g, x + Math.cos(a) * o, y + Math.sin(a) * o, R, 6, rot); g.fill();
      g.fillStyle = "#ff2a2a"; poly(g, x + Math.cos(a + 2.1) * o, y + Math.sin(a + 2.1) * o, R, 6, rot); g.fill();
      g.fillStyle = "#ffe02a"; poly(g, x + Math.cos(a + 4.2) * o * 0.6, y + Math.sin(a + 4.2) * o * 0.6, R, 6, rot); g.fill();
      g.globalAlpha = 1; g.fillStyle = "#fbfbf6"; poly(g, x, y, R * 0.9, 6, rot); g.fill();
    }
    g.fillStyle = "#e8f0ff"; g.font = `300 ${S * 0.09}px "Helvetica Neue", Arial, sans-serif`; g.textAlign = "right"; if ("letterSpacing" in g) g.letterSpacing = `${S * 0.02}px`;
    g.fillText("LIGHT", W - S * 0.06, H - S * 0.06); g.textAlign = "left"; if ("letterSpacing" in g) g.letterSpacing = "0px";
  }
}
