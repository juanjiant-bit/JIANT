// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// JIANT EYES: a 2D world with physics, driven by the music. An organic ball (a soft body: a ring of masses on springs
// around a pressure) rolls through a forest seen in depth (parallax layers); each kick makes it jump, each snare drops
// objects (parts: transistors, capacitors, chips) that it hits and that bounce, the hats throw sparks, the levels move
// the wind. Everything is drawn in a thermal palette that measures something: the ball's skin and the objects by their
// speed, the trees and the ground by their distance, the sky by the overall level. Input: { levels[6] 0..1, hits
// (bit 0 kick, 1 snare, 2 hat, 3 other), root } as Studio's visuals get it (the emulator, the FM-1, MIDI, any audio).
//   const e = new Eyes(W, H); e.input(t); e.frame(now, { mix, def, react }); ctx.drawImage(e.out, 0, 0)
const HEAT = [[8, 8, 26], [24, 30, 96], [59, 108, 255], [157, 107, 255], [255, 74, 122], [255, 138, 31], [255, 225, 77], [255, 250, 230]];
export function heat(v, a = 1) {
  v = Math.max(0, Math.min(0.999, v)) * (HEAT.length - 1); const i = Math.floor(v), f = v - i, p = HEAT[i], q = HEAT[i + 1];
  return `rgba(${(p[0] + (q[0] - p[0]) * f) | 0},${(p[1] + (q[1] - p[1]) * f) | 0},${(p[2] + (q[2] - p[2]) * f) | 0},${a})`;
}
const rnd = (s) => () => ((s = (s * 16807) % 2147483647) / 2147483647);
export class Eyes {
  constructor(W, H, seed = 7) {
    this.W = W; this.H = H; this.out = document.createElement("canvas"); this.out.width = W; this.out.height = H; this.g = this.out.getContext("2d");
    this.lv = new Float32Array(6); this.wind = 0; this.camX = 0; this.t = 0; this.last = 0; this.flash = 0; this.objs = []; this.sparks = [];
    this.R = 46; this.N = 22; this.pts = [];
    for (let i = 0; i < this.N; i++) { const a = i / this.N * Math.PI * 2, x = 200 + Math.cos(a) * this.R, y = 200 + Math.sin(a) * this.R; this.pts.push({ x, y, px: x, py: y }); }
    this.c = { x: 200, y: 200, px: 200, py: 200 };
    const r = rnd(seed); this.layers = [0.18, 0.32, 0.55, 0.8].map((d) => ({ d, trees: Array.from({ length: 22 }, (_, k) => ({ x: k * 180 / d * 0.55 + r() * 120, h: (90 + r() * 140) * (0.5 + d), seed: (r() * 1e9) | 0, ph: r() * 6 })) }));
  }
  ground(x) { return this.H * 0.8 + Math.sin(x * 0.004) * 26 + Math.sin(x * 0.011 + 1.3) * 12; }
  input(t) {
    if (t.levels) for (let i = 0; i < 6; i++) this.lv[i] = Math.max(this.lv[i] * 0.6, t.levels[i] || 0);
    const h = t.hits | 0; if (!h) return;
    const k = this.react ?? 0.6;
    if (h & 1) {                                                   // a kick: a jump (its speed set, not added: it never flies off)
      const f = (5 + 8 * (this.lv[0] || 0.6)) * (0.5 + k), onGround = this.c.y > this.ground(this.c.x) - this.R * 1.6, up = onGround ? f : f * 0.35;
      for (const p of [...this.pts, this.c]) { const vy = p.y - p.py; p.py = p.y - Math.min(vy, -up); p.px -= 0.8; }
      this.flash = 1;
    }
    if (h & 2) this.spawn(1 + Math.floor((this.mix ?? 0.5) * 3));
    if (h & 4) for (let i = 0; i < 6; i++) { const p = this.pts[(Math.random() * this.N) | 0]; this.sparks.push({ x: p.x, y: p.y, vx: (Math.random() - 0.5) * 9, vy: -Math.random() * 7, life: 1 }); }
    if (h & 8) this.wind += 0.6;
  }
  spawn(n) {
    for (let i = 0; i < n; i++) {
      const kind = (Math.random() * 3) | 0, s = 12 + Math.random() * 16;
      this.objs.push({ kind, x: this.c.x + 120 + Math.random() * this.W * 0.6, y: -40 - Math.random() * 120, vx: -1 - Math.random() * 2, vy: 0, a: Math.random() * 6, va: (Math.random() - 0.5) * 0.2, s, life: 9 });
    }
    if (this.objs.length > 40) this.objs.splice(0, this.objs.length - 40);
  }
  step(dt) {
    const G = 0.55, soft = 0.35 + (1 - (this.def ?? 0.5)) * 0.6, drift = 1.4 + this.lv[1] * 3;
    // the ball: verlet, springs to its neighbours and its centre, a pressure keeping its area
    const all = [...this.pts, this.c];
    for (const p of all) { const vx = (p.x - p.px) * 0.995, vy = (p.y - p.py) * 0.995; p.px = p.x; p.py = p.y; p.x += vx + drift * 0.02; p.y += vy + G; }
    for (let it = 0; it < 4; it++) {
      for (let i = 0; i < this.N; i++) {
        const a = this.pts[i], b = this.pts[(i + 1) % this.N], L = 2 * this.R * Math.sin(Math.PI / this.N);
        this.spring(a, b, L, soft); this.spring(a, this.c, this.R, soft * 0.5);
      }
      for (const p of all) { if (p.y < this.R) { p.y = this.R; p.py = Math.min(p.py, p.y); }   // (the sky's ceiling)
        const gy = this.ground(p.x); if (p.y > gy) { const vy = p.y - p.py; p.y = gy; p.py = gy + vy * 0.55; p.px = p.x - (p.x - p.px) * 0.9; } }
    }
    // the camera follows, a little behind
    this.camX += (this.c.x - this.W * 0.35 - this.camX) * 0.08;
    // the objects: falling, bouncing on the ground and off the ball's skin
    for (const o of this.objs) {
      o.vy += G * 0.8; o.x += o.vx; o.y += o.vy; o.a += o.va; o.life -= dt;
      const gy = this.ground(o.x) - o.s * 0.5; if (o.y > gy) { o.y = gy; o.vy *= -0.45; o.vx *= 0.92; o.va *= 0.9; }
      const dx = o.x - this.c.x, dy = o.y - this.c.y, d = Math.hypot(dx, dy), m = this.R + o.s * 0.6;
      if (d < m && d > 0.01) {
        const nx = dx / d, ny = dy / d, push = (m - d);
        o.x += nx * push; o.y += ny * push; const vn = o.vx * nx + o.vy * ny; if (vn < 0) { o.vx -= 1.6 * vn * nx; o.vy -= 1.6 * vn * ny; } o.va += (Math.random() - 0.5) * 0.3;
        for (const p of this.pts) { const qx = p.x - o.x, qy = p.y - o.y, qd = Math.hypot(qx, qy); if (qd < o.s) { p.x += qx / (qd || 1) * (o.s - qd) * 0.5; p.y += qy / (qd || 1) * (o.s - qd) * 0.5; } }   // a dent in the skin
      }
    }
    this.objs = this.objs.filter((o) => o.life > 0 && o.x > this.camX - 200);
    for (const s of this.sparks) { s.vy += 0.25; s.x += s.vx; s.y += s.vy; s.life -= dt * 1.6; }
    this.sparks = this.sparks.filter((s) => s.life > 0);
    this.wind = this.wind * 0.97 + this.lv[2] * 0.05; this.flash *= 0.9;
    for (let i = 0; i < 6; i++) this.lv[i] *= 0.96;
  }
  spring(a, b, L, k) { const dx = b.x - a.x, dy = b.y - a.y, d = Math.hypot(dx, dy) || 1, f = (d - L) / d * 0.5 * k; a.x += dx * f; a.y += dy * f; b.x -= dx * f; b.y -= dy * f; }
  tree(g, x, y, h, depth, seed, sway) {                            // a fractal tree: its branches by depth, the wind bending them
    const r = rnd(seed); g.lineCap = "round";
    const br = (x0, y0, len, ang, w, lvl) => {
      const bend = sway * (5 - lvl) * 0.04, x1 = x0 + Math.cos(ang + bend) * len, y1 = y0 + Math.sin(ang + bend) * len;
      g.strokeStyle = heat(0.12 + depth * 0.55 + lvl * 0.03, 0.35 + depth * 0.6); g.lineWidth = w; g.beginPath(); g.moveTo(x0, y0); g.lineTo(x1, y1); g.stroke();
      if (lvl < 5 && len > 6) { const n = 2 + (r() < 0.4 ? 1 : 0); for (let k = 0; k < n; k++) br(x1, y1, len * (0.62 + r() * 0.15), ang + (k - (n - 1) / 2) * (0.45 + r() * 0.25), w * 0.66, lvl + 1); }
    };
    br(x, y, h * 0.32, -Math.PI / 2, Math.max(1, h * 0.05), 0);
  }
  frame(now, K = {}) {
    this.mix = K.mix ?? 0.5; this.def = K.def ?? 0.5; this.react = K.react ?? 0.6;
    const dt = Math.min(0.05, (now - (this.last || now)) / 1000) || 0.016; this.last = now; this.t += dt;
    this.step(dt);
    const g = this.g, W = this.W, H = this.H, lvl = Math.max(...this.lv);
    // the sky: the overall level as temperature, a trail of the frame before (afterimage)
    const sky = g.createLinearGradient(0, 0, 0, H); sky.addColorStop(0, heat(0.04 + lvl * 0.25 + this.flash * 0.15, 0.55)); sky.addColorStop(1, heat(0.12 + lvl * 0.2, 0.55));
    g.fillStyle = sky; g.fillRect(0, 0, W, H);
    // the forest, far to near: each layer slower than the camera (parallax), colder and dimmer when far
    for (const L of this.layers) {
      const off = this.camX * L.d, span = 22 * 180 / L.d * 0.55;
      g.fillStyle = heat(0.05 + L.d * 0.12, 0.35 + L.d * 0.4);
      g.beginPath(); g.moveTo(0, H);
      for (let x = 0; x <= W; x += 16) g.lineTo(x, H * (0.62 + (1 - L.d) * -0.12) + Math.sin((x + off) * 0.006 * (1 + L.d)) * 18 * L.d + 40 * L.d);
      g.lineTo(W, H); g.fill();
      for (const tr of L.trees) {
        let x = ((tr.x - off) % span + span) % span - 60; if (x > W + 60) continue;
        const base = H * (0.62 + (1 - L.d) * -0.12) + 40 * L.d;
        this.tree(g, x, base + 4, tr.h, L.d, tr.seed, Math.sin(this.t * (1.2 + L.d) + tr.ph) * (0.6 + this.wind * 3) * (0.4 + L.d));
      }
    }
    // the ground the ball runs on: near, warm by its closeness
    g.fillStyle = heat(0.22, 0.95); g.beginPath(); g.moveTo(0, H);
    for (let x = 0; x <= W; x += 8) g.lineTo(x, this.ground(x + this.camX)); g.lineTo(W, H); g.fill();
    g.strokeStyle = heat(0.45 + lvl * 0.3, 0.8); g.lineWidth = 2; g.beginPath(); for (let x = 0; x <= W; x += 8) { const y = this.ground(x + this.camX); x ? g.lineTo(x, y) : g.moveTo(x, y); } g.stroke();
    g.save(); g.translate(-this.camX, 0);
    // the objects: parts of a circuit, hot as they fly
    for (const o of this.objs) {
      const sp = Math.min(1, Math.hypot(o.vx, o.vy) / 14);
      g.save(); g.translate(o.x, o.y); g.rotate(o.a); g.fillStyle = heat(0.35 + sp * 0.6, Math.min(1, o.life)); g.strokeStyle = heat(0.9, Math.min(1, o.life)); g.lineWidth = 1.5;
      if (o.kind === 0) { g.fillRect(-o.s * 0.5, -o.s * 0.35, o.s, o.s * 0.7); for (const lx of [-0.3, 0, 0.3]) { g.beginPath(); g.moveTo(lx * o.s, o.s * 0.35); g.lineTo(lx * o.s, o.s * 0.8); g.stroke(); } }   // a transistor
      else if (o.kind === 1) { g.beginPath(); g.arc(0, 0, o.s * 0.42, 0, Math.PI * 2); g.fill(); g.beginPath(); g.moveTo(-o.s * 0.15, o.s * 0.4); g.lineTo(-o.s * 0.15, o.s * 0.9); g.moveTo(o.s * 0.15, o.s * 0.4); g.lineTo(o.s * 0.15, o.s * 0.9); g.stroke(); }   // a capacitor
      else { g.fillRect(-o.s * 0.6, -o.s * 0.4, o.s * 1.2, o.s * 0.8); for (let k = -2; k <= 2; k++) { g.beginPath(); g.moveTo(k * o.s * 0.22, -o.s * 0.4); g.lineTo(k * o.s * 0.22, -o.s * 0.6); g.moveTo(k * o.s * 0.22, o.s * 0.4); g.lineTo(k * o.s * 0.22, o.s * 0.6); g.stroke(); } }   // a chip
      g.restore();
    }
    // the ball: its skin, each point coloured by its speed; a glow by the kick
    const pts = this.pts, cx = this.c.x, cy = this.c.y;
    const glow = g.createRadialGradient(cx, cy, 4, cx, cy, this.R * 2.2); glow.addColorStop(0, heat(0.85, 0.35 + this.flash * 0.4)); glow.addColorStop(1, heat(0.5, 0));
    g.fillStyle = glow; g.beginPath(); g.arc(cx, cy, this.R * 2.2, 0, Math.PI * 2); g.fill();
    g.beginPath();
    for (let i = 0; i <= this.N; i++) { const a = pts[i % this.N], b = pts[(i + 1) % this.N], mx = (a.x + b.x) / 2, my = (a.y + b.y) / 2; i ? g.quadraticCurveTo(a.x, a.y, mx, my) : g.moveTo(mx, my); }
    const fill = g.createRadialGradient(cx - this.R * 0.3, cy - this.R * 0.4, 2, cx, cy, this.R * 1.2);
    const sp = Math.min(1, Math.hypot(this.c.x - this.c.px, this.c.y - this.c.py) / 12);
    fill.addColorStop(0, heat(0.75 + sp * 0.25)); fill.addColorStop(1, heat(0.4 + sp * 0.4)); g.fillStyle = fill; g.fill();
    for (let i = 0; i < this.N; i++) { const p = pts[i], v = Math.min(1, Math.hypot(p.x - p.px, p.y - p.py) / 10); g.fillStyle = heat(0.55 + v * 0.45); g.beginPath(); g.arc(p.x, p.y, 2.5 + v * 3, 0, Math.PI * 2); g.fill(); }
    // its eyes, looking where it goes
    const vx = this.c.x - this.c.px, vy = this.c.y - this.c.py;
    for (const s of [-1, 1]) { const ex = cx + s * this.R * 0.32 + vx * 0.6, ey = cy - this.R * 0.2 + vy * 0.6; g.fillStyle = "#fff"; g.beginPath(); g.ellipse(ex, ey, 8, 10 - this.flash * 5, 0, 0, Math.PI * 2); g.fill(); g.fillStyle = "#0b0b1e"; g.beginPath(); g.arc(ex + vx * 0.4, ey + vy * 0.4, 4, 0, Math.PI * 2); g.fill(); }
    for (const s of this.sparks) { g.fillStyle = heat(0.7 + s.life * 0.3, s.life); g.fillRect(s.x, s.y, 3, 3); }
    g.restore();
    // keep the world from running away: the ball's x resets far out, everything with it
    if (this.c.x > 1e6) { const d = this.c.x - 1000; for (const p of [...this.pts, this.c]) { p.x -= d; p.px -= d; } this.camX -= d; for (const o of this.objs) o.x -= d; }
  }
}
/* any audio (a microphone, the FM-1 over USB, an interface): three bands and their onsets as the visuals' input */
export function audioFeed(ac, src, cb) {
  const an = ac.createAnalyser(); an.fftSize = 1024; an.smoothingTimeConstant = 0.2; src.connect(an);
  const f = new Float32Array(an.frequencyBinCount), bin = ac.sampleRate / an.fftSize, prev = [0, 0, 0], avg = [0.05, 0.05, 0.05];
  const band = (lo, hi) => { let s = 0, n = 0; for (let i = Math.floor(lo / bin); i < Math.min(f.length, hi / bin); i++) { s += Math.pow(10, f[i] / 20); n++; } return n ? s / n : 0; };
  const id = setInterval(() => {
    an.getFloatFrequencyData(f);
    const b = [band(30, 150), band(150, 2000), band(5000, 14000)].map((x) => Math.min(1, x * 40)); let hits = 0;
    b.forEach((v, i) => { avg[i] = avg[i] * 0.95 + v * 0.05; if (v - prev[i] > 0.12 && v > avg[i] * 1.4) hits |= [1, 2, 4][i]; prev[i] = v; });
    cb({ levels: [b[0], b[0], b[1], b[1], b[2], b[2]], hits });
  }, 30);
  return () => { clearInterval(id); try { src.disconnect(an); } catch (_) {} };
}
