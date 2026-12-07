// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// JIANT EYES, the first worlds redrawn flat (the owner: no drawings, no shadow effects, everything flat, dots or waving
// lines). Each keeps its idea and its palette, at full resolution, on a clean ground every frame: no dither, no glow, no
// gradient, no trails that fade. FOREST grass as waving strokes in layers and a ball that jumps on the kick; NIGHT stars,
// ridges and fireflies as dots; CAVE / CORRIDOR rings of line coming toward the eye; LINES ridgelines; CLOUD a turning
// sphere of dots; MICRO cells as closed waving lines with cilia; TRAILS threads in a current; BLOCK a halftone of dots;
// RADAR dotted rings and a sweep; TUNNEL rings of dots; LIFE the game of life in dots; SCOPE an oscilloscope's lines;
// ORBIT dots on their orbits. The music: the levels move them, a kick pushes, a snare or a hat adds.
export const FLAT = ["forest", "night", "cave", "corridor", "lines", "cloud", "micro", "trails", "block", "radar", "tunnel", "life", "scope", "orbit"];
const TAU = Math.PI * 2;

function init(e) {
  const r = e.r, s = { t: 0, kick: 0, snare: 0, ball: { y: 0, vy: 0 }, x: 0 };
  s.stars = Array.from({ length: 140 }, () => ({ x: r(), y: r() * 0.62, ph: r() * TAU, s: 0.5 + r() }));
  s.flies = Array.from({ length: 40 }, () => ({ x: r(), y: 0.2 + r() * 0.6, vx: 0, vy: 0, ph: r() * TAU }));
  s.blades = Array.from({ length: 5 }, (_, l) => Array.from({ length: 60 + l * 12 }, () => ({ x: r(), h: 0.4 + r() * 0.6, ph: r() * TAU })));
  s.sphere = Array.from({ length: 420 }, (_, i) => { const y = 1 - (i + 0.5) / 210, rr = Math.sqrt(Math.max(0, 1 - y * y)), a = i * 2.39996; return [Math.cos(a) * rr, y, Math.sin(a) * rr]; }).filter((p) => Math.abs(p[1]) <= 1);
  s.cells = Array.from({ length: 5 }, (_, k) => ({ x: 0.2 + r() * 0.6, y: 0.2 + r() * 0.6, vx: (r() - 0.5) * 0.02, vy: (r() - 0.5) * 0.02, R: 0.06 + r() * 0.06, ph: r() * TAU, k,
    dots: Array.from({ length: 10 }, () => ({ a: r() * TAU, d: r() * 0.8, w: (r() - 0.5) * 0.6 })) }));
  s.threads = Array.from({ length: 34 }, (_, k) => ({ pts: [], x: r(), y: r(), c: k }));
  s.blips = [];
  s.rings = Array.from({ length: 16 }, (_, i) => ({ z: i / 16 }));
  s.planets = Array.from({ length: 7 }, (_, k) => ({ R: 0.08 + k * 0.055, a: r() * TAU, w: (0.5 + r()) * (k % 2 ? 1 : -1) / (1 + k * 0.4), s: 0.006 + r() * 0.01, tilt: 0.35 + r() * 0.2, moons: (r() * 3) | 0 }));
  const GW = 48, GH = 27; s.GW = GW; s.GH = GH; s.grid = new Uint8Array(GW * GH).map(() => (r() < 0.28 ? 1 : 0)); s.age = new Float32Array(GW * GH); s.lt = 0;
  return s;
}

export function drawFlat(e, dt) {
  const s = e.flat || (e.flat = init(e)), g = e.og, W = e.W, H = e.H, S = Math.min(W, H), lv = e.lv, h = e.ohits | 0; e.ohits = 0;
  s.t += dt; const t = s.t, r = e.r;
  const P = e.P, bg = P[0], fg = P.slice(1), col = (i) => fg[((i % fg.length) + fg.length) % fg.length], top = fg[fg.length - 1];
  const mood = (lv[0] + lv[1] + lv[2] + lv[3] + lv[4] + lv[5]) / 6, k = e.react ?? 0.6;
  if (h & 1) s.kick = 1; if (h & 6) s.snare = 1;
  s.kick *= Math.pow(0.04, dt); s.snare *= Math.pow(0.05, dt);
  for (let i = 0; i < 6; i++) lv[i] *= Math.pow(0.3, dt);
  g.setTransform(1, 0, 0, 1, 0, 0); g.globalAlpha = 1; g.globalCompositeOperation = "source-over"; g.filter = "none"; g.shadowBlur = 0;
  g.fillStyle = bg; g.fillRect(0, 0, W, H);
  g.lineCap = "round"; g.lineJoin = "round";
  const LW = Math.max(1.2, S * 0.0045), cx = W / 2, cy = H * (e.ocy ?? 0.5);
  const dot = (x, y, rad, c) => { g.fillStyle = c; g.beginPath(); g.arc(x, y, Math.max(0.6, rad), 0, TAU); g.fill(); };
  const sc = e.scene;

  // the ball: one dot that jumps on the kick (the old worlds' soft ball, now flat)
  const ball = (gy) => { const b = s.ball; if (h & 1) b.vy = -S * (0.9 + 0.8 * k) * (0.6 + lv[0]); b.vy += S * 2.6 * dt; b.y += b.vy * dt; if (b.y > 0) { b.y = 0; b.vy *= -0.35; }
    const R = S * 0.035 * (1 + s.kick * 0.15), sq = b.y === 0 ? 1 + s.kick * 0.25 : 1; g.fillStyle = top; g.beginPath(); g.ellipse(W * 0.33, gy + b.y - R / sq, R * sq, R / sq, 0, 0, TAU); g.fill(); };

  if (sc === "forest" || sc === "night") {
    s.x += dt * (0.03 + mood * 0.08);
    const night = sc === "night";
    if (night) { for (const st of s.stars) dot(st.x * W, st.y * H, S * 0.0028 * st.s * (0.6 + 0.4 * Math.sin(t * 2 + st.ph) + s.snare * 0.5), col(fg.length - 1)); dot(W * 0.78, H * 0.18, S * 0.05, top); }
    const layers = s.blades.length;
    for (let l = 0; l < layers; l++) {
      const d = (l + 1) / layers, base = H * (night ? 0.6 + l * 0.08 : 0.55 + l * 0.09), c = col(night ? l % Math.max(1, fg.length - 1) : l);
      const gy = (x) => base + Math.sin(x * 0.006 + l * 1.7 + s.x * 3 * d) * S * 0.03 * (night ? 2.2 - l * 0.3 : 1);
      if (night) {                                                    // a ridge: a waving line, filled flat below
        g.fillStyle = c; g.beginPath(); g.moveTo(0, H); for (let x = 0; x <= W; x += 8) g.lineTo(x, gy(x)); g.lineTo(W, H); g.fill();
      } else {
        g.strokeStyle = c; g.lineWidth = LW * (0.6 + d);
        const wind = (0.15 + lv[2] * 0.8 + s.kick * 0.3) * S * 0.04 * d;
        g.beginPath();
        for (const b of s.blades[l]) {
          const x = ((b.x - s.x * d * 0.5) % 1 + 1) % 1 * (W + 40) - 20, y0 = gy(x), hh = b.h * S * (0.08 + d * 0.12), sw = Math.sin(t * (1.2 + d) + b.ph + x * 0.01) * wind;
          g.moveTo(x, y0); g.quadraticCurveTo(x + sw * 0.4, y0 - hh * 0.5, x + sw, y0 - hh);
        }
        g.stroke();
      }
      if (l === layers - 2) ball(gy(W * 0.33));
    }
    for (const f of s.flies) {
      f.vx += (r() - 0.5) * 0.02 * dt * 60; f.vy += (r() - 0.5) * 0.02 * dt * 60; f.vx *= 0.96; f.vy *= 0.96;
      f.x = (f.x + f.vx * dt + 1) % 1; f.y = Math.max(0.1, Math.min(0.9, f.y + f.vy * dt));
      const on = Math.max(0, Math.sin(t * 1.3 + f.ph)) ** 4 * (0.6 + lv[1]);
      if (on > 0.05) dot(f.x * W, f.y * H, S * 0.006 * (0.5 + on), night ? top : col(1));
    }
  } else if (sc === "cave" || sc === "corridor") {
    const sp = 0.12 + mood * 0.4 + s.kick * 0.6;
    for (const q of s.rings) { q.z -= dt * sp; if (q.z <= 0.02) q.z += 1; }
    s.rings.sort((a, b) => b.z - a.z);
    for (const q of s.rings) {
      const z = q.z, sz = S * 0.06 / z, c = col(Math.floor(z * 7 + t)); g.strokeStyle = c; g.lineWidth = LW * Math.min(3, 0.4 / z);
      const ox = Math.sin(t * 0.5 + z * 3) * S * 0.08 * z, oy = Math.cos(t * 0.4 + z * 2) * S * 0.05 * z;
      g.beginPath();
      if (sc === "corridor") g.rect(cx + ox - sz * 1.6, cy + oy - sz, sz * 3.2, sz * 2);
      else for (let i = 0; i <= 64; i++) { const a = i / 64 * TAU, w = 1 + 0.12 * Math.sin(a * 5 + t * 2 + z * 9) + 0.08 * lv[0] * Math.sin(a * 9 - t * 3); const x = cx + ox + Math.cos(a) * sz * 1.4 * w, y = cy + oy + Math.sin(a) * sz * w; i ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
    }
  } else if (sc === "lines") {
    const n = 26, x0 = W * 0.12, x1 = W * 0.88, y0 = H * 0.18, gap = (H * 0.68) / n;
    for (let i = 0; i < n; i++) {
      const y = y0 + i * gap, amp = S * (0.04 + lv[i % 6] * 0.12 + s.kick * 0.06 * Math.sin(i * 0.7));
      g.beginPath(); g.moveTo(x0, y);
      for (let x = x0; x <= x1; x += 4) { const u = (x - x0) / (x1 - x0), env = Math.exp(-((u - 0.5) ** 2) / 0.03); g.lineTo(x, y - env * amp * (0.5 + 0.5 * Math.sin(u * 23 + t * 1.5 + i * 1.3) * Math.sin(u * 7 - t + i))); }
      g.lineTo(x1, y); g.lineTo(x1, H); g.lineTo(x0, H); g.closePath(); g.fillStyle = bg; g.fill();
      g.strokeStyle = col(i % 3 === 0 ? fg.length - 1 : i); g.lineWidth = LW; g.stroke();
    }
  } else if (sc === "cloud") {
    const rot = t * 0.3, cs = Math.cos(rot), sn = Math.sin(rot), tl = 0.4, ct = Math.cos(tl), st = Math.sin(tl), R = S * 0.32 * (1 + s.kick * 0.12);
    const pts = s.sphere.map(([x, y, z], i) => { const w = 1 + 0.18 * lv[i % 6] * Math.sin(i * 0.37 + t * 3); let X = x * cs - z * sn, Z = x * sn + z * cs; const Y = y * ct - Z * st; Z = y * st + Z * ct; return [X * w, Y * w, Z, i]; }).sort((a, b) => a[2] - b[2]);
    for (const [X, Y, Z, i] of pts) dot(cx + X * R, cy + Y * R, S * 0.004 * (1.4 + Z), col(Z > 0.3 ? fg.length - 1 : i % 3 + (Z > -0.3 ? 1 : 0)));
  } else if (sc === "micro") {
    for (const c of s.cells) {
      c.vx += (r() - 0.5) * 0.002; c.vy += (r() - 0.5) * 0.002; if (h & 1) { c.vx += (c.x - 0.5) * 0.05; c.vy += (c.y - 0.5) * 0.05; }
      c.vx *= 0.98; c.vy *= 0.98; c.x += c.vx * dt * 6; c.y += c.vy * dt * 6;
      if (c.x < 0.12 || c.x > 0.88) c.vx = -c.vx, c.x = Math.max(0.12, Math.min(0.88, c.x)); if (c.y < 0.15 || c.y > 0.85) c.vy = -c.vy, c.y = Math.max(0.15, Math.min(0.85, c.y));
      const X = c.x * W, Y = c.y * H, R = c.R * S * (1 + lv[c.k % 6] * 0.3), cc = col(c.k + 1);
      g.strokeStyle = cc; g.lineWidth = LW; g.beginPath();
      for (let i = 0; i <= 72; i++) { const a = i / 72 * TAU, w = 1 + 0.07 * Math.sin(a * 6 + t * 2 + c.ph); const x = X + Math.cos(a) * R * w, y = Y + Math.sin(a) * R * w; i ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
      g.beginPath(); for (let i = 0; i < 28; i++) { const a = i / 28 * TAU, beat = Math.sin(t * 6 + i * 0.9 + c.ph) * 0.5, x = X + Math.cos(a) * R * 1.07, y = Y + Math.sin(a) * R * 1.07; g.moveTo(x, y); g.lineTo(x + Math.cos(a + beat) * R * 0.25, y + Math.sin(a + beat) * R * 0.25); } g.lineWidth = LW * 0.6; g.stroke();
      for (const d of c.dots) { d.a += d.w * dt; dot(X + Math.cos(d.a) * R * d.d * 0.8, Y + Math.sin(d.a) * R * d.d * 0.8, S * 0.006, col(c.k + 3)); }
      dot(X + Math.cos(t * 0.3 + c.ph) * R * 0.2, Y + Math.sin(t * 0.3) * R * 0.2, R * 0.22, cc);
    }
  } else if (sc === "trails") {
    const sp = S * (0.08 + mood * 0.3 + s.kick * 0.5);
    for (const th of s.threads) {
      const a = Math.sin(th.x * 4 + t * 0.3) * 2 + Math.cos(th.y * 5 - t * 0.2) * 2 + th.c * 0.05;
      th.x += Math.cos(a) * sp * dt / W; th.y += Math.sin(a) * sp * dt / H;
      if (th.x < 0 || th.x > 1 || th.y < 0 || th.y > 1) { th.x = r(); th.y = r(); th.pts = []; }
      th.pts.push([th.x * W, th.y * H]); if (th.pts.length > 40) th.pts.shift();
      if (th.pts.length > 1) { g.strokeStyle = col(th.c); g.lineWidth = LW; g.beginPath(); th.pts.forEach(([x, y], i) => (i ? g.lineTo(x, y) : g.moveTo(x, y))); g.stroke(); const [x, y] = th.pts[th.pts.length - 1]; dot(x, y, LW * 1.3, col(th.c)); }
    }
  } else if (sc === "block") {
    const n = 26, cell = Math.max(W, H) / n;
    for (let y = cell / 2; y < H; y += cell) for (let x = cell / 2; x < W; x += cell) {
      const d = Math.hypot(x - cx, y - cy) / S, v = 0.5 + 0.5 * Math.sin(d * 12 - t * 2.5 - s.kick * 3) * (0.6 + mood) + Math.sin(x * 0.02 + t) * 0.15;
      dot(x, y, cell * 0.42 * Math.max(0.08, Math.min(1, v)), col(Math.floor(d * 6 + t * 0.3)));
    }
  } else if (sc === "radar") {
    const R = S * 0.42, a0 = t * 1.3;
    for (let i = 1; i <= 4; i++) { const n = 30 + i * 16; for (let j = 0; j < n; j++) { const a = j / n * TAU; dot(cx + Math.cos(a) * R * i / 4, cy + Math.sin(a) * R * i / 4, LW * 0.6, col(Math.floor(fg.length / 2))); } }
    g.strokeStyle = top; g.lineWidth = LW; g.beginPath(); g.moveTo(cx, cy); g.lineTo(cx + Math.cos(a0) * R, cy + Math.sin(a0) * R); g.stroke();
    if (h) for (let i = 0; i < 1 + (h & 1) * 2; i++) { const a = a0 - r() * 0.3, d = 0.2 + r() * 0.75; s.blips.push({ x: cx + Math.cos(a) * R * d, y: cy + Math.sin(a) * R * d, life: 1, c: (r() * 5) | 0 }); }
    for (const b of s.blips) { b.life -= dt * 0.35; dot(b.x, b.y, S * 0.014 * Math.max(0, b.life), col(b.c + 1)); }
    s.blips = s.blips.filter((b) => b.life > 0);
    dot(cx, cy, LW * 1.5, top);
  } else if (sc === "tunnel") {
    const sp = 0.15 + mood * 0.5 + s.kick * 0.8;
    for (const q of s.rings) { q.z -= dt * sp; if (q.z <= 0.03) q.z += 1; }
    for (const q of s.rings) {
      const z = q.z, R = S * 0.07 / z, n = 24, tw = t * 0.5 + z * 2, c = col(Math.floor(z * 6 - t * 0.5));
      for (let j = 0; j < n; j++) { const a = j / n * TAU + tw; dot(cx + Math.cos(a) * R * 1.3 + Math.sin(t + z * 4) * S * 0.05 * z, cy + Math.sin(a) * R, Math.min(S * 0.02, LW * 0.5 / z), c); }
    }
  } else if (sc === "life") {
    const GW = s.GW, GH = s.GH, G = s.grid; s.lt += dt;
    if (s.lt > 0.12 - mood * 0.06) { s.lt = 0; const N = new Uint8Array(GW * GH);
      for (let y = 0; y < GH; y++) for (let x = 0; x < GW; x++) { let n = 0; for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) if (i || j) n += G[((y + j + GH) % GH) * GW + ((x + i + GW) % GW)]; const a = G[y * GW + x]; N[y * GW + x] = n === 3 || (a && n === 2) ? 1 : 0; }
      s.grid = N; }
    if (h) { const X = (r() * GW) | 0, Y = (r() * GH) | 0; for (let i = 0; i < 14; i++) s.grid[((Y + ((r() * 5) | 0)) % GH) * GW + ((X + ((r() * 5) | 0)) % GW)] = 1; }
    const cw = W / GW, ch = H / GH;
    for (let y = 0; y < GH; y++) for (let x = 0; x < GW; x++) { const i = y * GW + x; s.age[i] = s.grid[i] ? Math.min(1, s.age[i] + dt * 4) : Math.max(0, s.age[i] - dt * 3);
      if (s.age[i] > 0.02) dot((x + 0.5) * cw, (y + 0.5) * ch, Math.min(cw, ch) * 0.4 * s.age[i], col(s.grid[i] ? (x + y) % 3 + 1 : 0)); }
  } else if (sc === "scope") {
    for (let k2 = 0; k2 < 4; k2++) {
      const y0 = H * (0.2 + k2 * 0.2), amp = S * (0.03 + lv[k2] * 0.12 + s.kick * 0.05);
      g.strokeStyle = col(k2 + 1); g.lineWidth = LW; g.beginPath();
      for (let x = 0; x <= W; x += 3) { const u = x / W; const y = y0 + Math.sin(u * TAU * (2 + k2) + t * (2 + k2 * 0.7)) * amp + Math.sin(u * TAU * 9 - t * 5) * amp * 0.25 * lv[(k2 + 2) % 6]; x ? g.lineTo(x, y) : g.moveTo(x, y); }
      g.stroke();
    }
    const R = S * 0.22; g.strokeStyle = top; g.lineWidth = LW * 1.3; g.beginPath();
    for (let i = 0; i <= 400; i++) { const u = i / 400 * TAU; const x = cx + Math.sin(u * 3 + t * 0.7) * R * (1 + lv[0] * 0.3), y = cy + Math.sin(u * 2) * R; i ? g.lineTo(x, y) : g.moveTo(x, y); }
    g.stroke();
  } else if (sc === "orbit") {
    dot(cx, cy, S * 0.04 * (1 + s.kick * 0.3), top);
    for (const p of s.planets) {
      p.a += p.w * dt * (0.6 + mood * 1.5 + s.kick);
      const R = p.R * S * 1.25, ry = R * p.tilt; g.strokeStyle = col(Math.floor(fg.length / 2) - 1); g.lineWidth = LW * 0.6; g.beginPath(); g.ellipse(cx, cy, R, ry, 0, 0, TAU); g.stroke();
      const x = cx + Math.cos(p.a) * R, y = cy + Math.sin(p.a) * ry, ps = p.s * S * 1.6;
      dot(x, y, ps, col(p.moons + 1 + (p.R * 40 | 0)));
      for (let m = 0; m < p.moons; m++) { const a = t * (2 + m) + m * 2; dot(x + Math.cos(a) * ps * 2.6, y + Math.sin(a) * ps * 1.4, ps * 0.35, top); }
    }
  }
}
