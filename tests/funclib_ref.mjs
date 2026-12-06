// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// (v1.1b12 funclib) The approved design's JS model, kept as the reference of firmware/src/fvm_lib.c: its LIB is what
// tests/funclib_ref_gen.mjs evaluates into tests/funclib_ref.h, checked by tests/funclib_test.c. As it was approved but
// for the exports (WT) and this note.
//
// FUNCLIB prototype: the FUNC language of JIANT BYTE (fvm.c / fvm_func_compile.c) re-implemented in JS with the
// same types (INT uint32, FIX Q16.16 raw int32), the same compile limits and instruction count, plus the proposed
// sound-design library. Not firmware code: a model to hear and cost the design before writing C.
//
// Device model: the formula runs at FS/2 = 22050 Hz (BYTE 0.16: MATH/FUNC at half rate; the new native ops are
// block-safe and rate-aware, so a program using them stays at half rate), linear interpolation to 44.1 kHz, the
// voice's clamp + soft knee, part LEVEL / PAN, a MONO delay bus and a MONO reverb bus (fx.c: "Mono buses, stereo dry
// mix"), master soft clip.
export const FS = 44100, SRV = 22050;
const TWO32 = 4294967296;

// ---------------------------------------------------------------- limits (docs/funcbeat.md, fvm.c)
export const LIM = { chars: 255, ins: 64, pool: 32, locals: 6, fns: 2, depth: 12, args: 3, stateWords: 16, userState: 2, mathChars: 63 };

// ---------------------------------------------------------------- cost model (cycles per rendered sample, block mode)
// Calibrated on report.md: BYTE/FLOAT ~1.8 % and FUNC simple (~18 instructions) ~3.7 % of a 360 MHz core, rendering
// at 22.05 kHz: voice overhead ~200 cycles + ~20 cycles an ordinary instruction. Native costs: estimated from their
// inner loops on pi32v2 at -Os from flash (+-50 %).
export const OVERHEAD = 200, CPU_HZ = 360e6;
export const COST = {
  push: 20, alu: 20, mulf: 24, mulif: 22, div: 70, sel: 24, tab: 22, save: 18,
  sin: 24, cos: 26, tri: 22, saw: 20, sqr: 20, abs: 20, min: 20, max: 20, floor: 20, int: 20, fix: 20, rnd: 22, sat: 26, clip: 30,
  ph: 26, lp: 30, hp: 30,
  // the proposed library
  nw: 35, sw: 55, pl: 75, ss: 360, hm: 30 /* +12 a harmonic */, fm: 70, fo: 32, cr: 40,
  ev: 45, du: 40, pe: 60, ag: 40, sq: 32, sx: 30, hx: 20, cd: 24, hz: 30,
  rf: 55, rh: 58, rb: 58, sl: 25, ds: 30, th: 30, at: 35, ks: 60, dl: 50, wt: 45,
};
export const cpuPct = cyc => (OVERHEAD + cyc) * SRV / CPU_HZ * 100;

// ---------------------------------------------------------------- the library: name -> {args (F fix, I int, S string), state words, fn}
const toF = r => (r | 0) / 65536;
const fx = y => { if (!isFinite(y)) return 0; y = Math.round(y * 65536); y = ((y % TWO32) + TWO32) % TWO32; return y | 0; };
const fixWrap = r => r | 0;
const mtof = n => 440 * Math.pow(2, (n - 69) / 12);
const frac = x => x - Math.floor(x);
const sineQ = x => Math.round(Math.sin(2 * Math.PI * x) * 32767) / 32767;        // sine_i, Q15
const tanhQ = x => { const a = Math.abs(x); const y = a >= 2 ? Math.tanh(2) : Math.round(32767 * Math.tanh(Math.floor(a * 128) / 128)) / 32767; return x < 0 ? -y : y; };
function blep(ph, dt) { if (ph < dt) { const t = ph / dt; return t + t - t * t - 1; } if (ph > 1 - dt) { const t = (ph - 1) / dt; return t * t + t + t + 1; } return 0; }
const b36 = c => c >= 48 && c <= 57 ? c - 48 : c >= 65 && c <= 90 ? c - 55 : c >= 97 && c <= 122 ? c - 87 : -1;  // '.' ' ' rest
// the voice's clock, set per sample by the renderer
export const V = { t: 0, sh: 1 };
// chord table cd(k, j): k type, j tone (4 a chord, j >= 4 the next octave)
const CHORDS = [[0, 4, 7, 12], [0, 3, 7, 12], [0, 4, 7, 10], [0, 3, 7, 10], [0, 4, 7, 11], [0, 5, 7, 12], [0, 3, 7, 14], [0, 7, 12, 19]];
// the part's free COMB line: 768 int16 (see report: comb_buf 2048 B - 8 voices x 64 B of state)
const LINE = 768;
export const LIB = {
  // ---- oscillators, stateless, phase exact from the voice clock (t x pitch_inc(n), 64-bit): time-shift safe
  nw: { a: 'F', f: (n) => { n = toF(n); return fx(frac(V.t * mtof(n) / FS)); } },
  sw: { a: 'F', f: (n) => { n = toF(n); if (n < 0) return 0; const f = mtof(n), dt = f / SRV, p = frac(V.t * f / FS); return fx(2 * p - 1 - blep(p, dt)); } },
  pl: { a: 'FF', f: (n, d) => { n = toF(n); if (n < 0) return 0; d = Math.min(.98, Math.max(.02, toF(d))); const f = mtof(n), dt = f / SRV, p = frac(V.t * f / FS);
        let y = p < d ? 1 : -1; y += blep(p, dt); y -= blep(frac(p - d + 1), dt); return fx(y); } },
  ss: { a: 'FF', f: (n, d) => { n = toF(n); if (n < 0) return 0; d = toF(d); const K = [-1, -.62, -.31, 0, .29, .6, 1], G = [.6, .7, .8, 1, .8, .7, .6]; let s = 0;
        for (let k = 0; k < 7; k++) { const f = mtof(n + K[k] * d), dt = f / SRV, p = frac(V.t * f / FS + k * .137); s += (2 * p - 1 - blep(p, dt)) * G[k]; } return fx(s / 3.2); } },
  hm: { a: 'FI', cost: (k) => 12 * k, f: (n, k) => { n = toF(n); if (n < 0) return 0; const f = mtof(n), x = frac(V.t * f / FS); let s = 0; k = Math.min(32, k >>> 0);
        for (let j = 1; j <= k && j * f < SRV / 2; j++) s += Math.sin(2 * Math.PI * j * x) / j; return fx(s * .55); } },
  fm: { a: 'FFF', f: (n, r, i) => { n = toF(n); if (n < 0) return 0; const x = V.t * mtof(n) / FS; return fx(sineQ(frac(x + toF(i) * sineQ(frac(x * toF(r)))))); } },
  fo: { a: 'FF', f: (x, g) => { let y = toF(x) * toF(g) * .25 + .25; y = frac(y); return fx(y < .5 ? 4 * y - 1 : 3 - 4 * y); } },
  cr: { a: 'FF', f: (x, k) => { k = Math.max(1, toF(k)); return fx(Math.round(toF(x) * k) / k); } },
  // ---- envelopes, stateless (ages in beats, rates per beat)
  ev: { a: 'FFF', f: (a, r, c) => { a = toF(a); if (a < 0) return 0; const x = 1 - Math.min(a * toF(r), 1); return fx(Math.pow(x, toF(c))); } },
  du: { a: 'FFF', f: (a, r, c) => { a = toF(a); if (a < 0) return 0; return fx(Math.pow(Math.min(a * toF(r), 1), toF(c))); } },
  pe: { a: 'FFF', f: (a, r, c) => { a = toF(a); r = toF(r); c = toF(c); if (a < 0 || r <= 0) return 0; const x = Math.min(a * r, 1);
        return fx((1 - Math.pow(1 - x, c + 1)) / (r * (c + 1))); } },
  // ---- structure
  ag: { a: 'IF', f: (m, r) => { r = toF(r); m >>>= 0; const L = m > 0xFFFF ? 32 : 16; const P = V.P * r, s = Math.floor(P), st = ((s % L) + L) % L;
        for (let k = 0; k < L; k++) { const j = (st - k + L) % L; if ((m >>> (L - 1 - j)) & 1) return fx((P - s + k) / r); } return fx(1000); } },
  hx: { a: 'II', f: (m, i) => ((m & 0xFFFF) >> (15 - (i & 15))) & 1, ty: 'I' },
  sq: { a: 'SF', f: (s, r) => { const i = Math.floor(V.P * toF(r)); const v = b36(s.charCodeAt(((i % s.length) + s.length) % s.length)); return fx(v < 0 ? -99 : v); } },
  sx: { a: 'SF', f: (s, i) => { i = Math.floor(toF(i)); const v = b36(s.charCodeAt(((i % s.length) + s.length) % s.length)); return fx(v < 0 ? -99 : v); } },
  cd: { a: 'II', f: (k, j) => { const c = CHORDS[k & 7]; return fx(c[j & 3] + 12 * (j >> 2)); } },
  hz: { a: 'F', f: (n) => fx(mtof(toF(n))) },
  // ---- filters with state (Hz, rate-aware; ref02's m1/m2 form: m1 += k (x - m1 + z (m1 - m2)), m2 += k (m1 - m2))
  rf: { a: 'FFF', st: 2, f: (x, f, q, S, o) => res2(x, f, q, S, o, 0) },
  rh: { a: 'FFF', st: 2, f: (x, f, q, S, o) => res2(x, f, q, S, o, 1) },
  rb: { a: 'FFF', st: 2, f: (x, f, q, S, o) => res2(x, f, q, S, o, 2) },
  sl: { a: 'FF', st: 1, f: (x, r, S, o) => { const d = toF(x) - S[o], m = toF(r); S[o] += Math.max(-m, Math.min(m, d)); return fx(S[o]); } },
  ds: { a: 'FF', st: 2, f: (x, f, S, o) => { S[o] += toF(f) / SRV; if (S[o] >= 1) { S[o] -= Math.floor(S[o]); S[o + 1] = toF(x); } return fx(S[o + 1]); } },
  // ---- saturation
  th: { a: 'F', f: (x) => { x = toF(x); const a = Math.abs(x), y = a < 8 ? Math.round(Math.tanh(a) * 32767) / 32767 : 1; return fx(x < 0 ? -y : y); } },
  at: { a: 'F', f: (x) => fx(Math.atan(toF(x)) * 2 / Math.PI) },
  // ---- space: the part's free COMB line (one voice: RUN PLAY / FREE)
  ks: { a: 'FFF', st: 1, line: 1, f: (x, n, g, S, o, L) => { const d = Math.min(LINE - 2, Math.max(2, SRV / mtof(toF(n)))); return fx(lineRW(L, S, o, toF(x), d, toF(g), 1)); } },
  dl: { a: 'FFF', st: 1, line: 1, f: (x, ms, g, S, o, L) => { const d = Math.min(LINE - 2, Math.max(1, toF(ms) * SRV / 1000)); return fx(lineRW(L, S, o, toF(x), d, toF(g), 0)); } },
  // ---- samples: DRUM-W / WAVE tables (16 x 4 frames x 32 int8 points), modelled with stand-in tables
  wt: { a: 'IFF', f: (k, x, m) => fx(wtRead(k & 15, toF(x), toF(m))) },
  // ---- (B2, the owner's addition: "errors are material") integer models of firmware/src/fvm_lib.c, bit for bit: raw
  // Q16 / INT in, raw out; V.sh the rate's shift (the model's 22050 Hz: 1). y is the program's last result (the runner's)
  y: { a: '', st: 1, f: (S, o) => S[o] | 0 },
  tw: { a: 'F', st: 1, ty: 'I', f: (r, S, o) => { S[o] = (S[o] + (r >> 8) * (1 << V.sh)) | 0; return S[o] >> 8; } },
  fb: { a: 'FI', f: (x, b) => { b = Math.max(0, Math.min(23, b | 0)); let m = Math.abs(x | 0) >>> 0;
    if (m) { const k = 31 - Math.clz32(m); if (k > b) m = (m & ~((2 ** (k - b)) - 1)) >>> 0; } return x < 0 ? -m | 0 : m | 0; } },
  lg: { a: 'F', st: 1, f: (r, S, o) => { let y = S[o] > 0 && S[o] < 65536 ? S[o] : 24576; r = Math.max(0, Math.min(4 * 65536, r | 0));
    y = Math.floor(Math.floor(r * y / 65536) * (65536 - y) / 65536); S[o] = y; return y; } },
  lz: { a: 'FFFN', st: 3, f: (s, a, b, S, o, L, c) => { const fl = v => Math.floor(v / 65536), cl = v => Math.max(-6553600, Math.min(6553600, v));
    if (!(S[o] || S[o + 1] || S[o + 2])) S[o] = 65536;
    const h = Math.max(0, Math.min(983, fl((s | 0) * 328) * (1 << V.sh))), x = S[o], w = S[o + 1], z = S[o + 2];
    a = cl(a | 0); b = cl(b | 0); c = (c << 16) >> 16;   // (sigma rho +-100, beta Q8.8 signed: each product in 32 bits)
    S[o] = cl(x + fl(fl(a * (w - x)) * h)); S[o + 1] = cl(w + fl((fl(x * (b - z)) - w) * h));
    S[o + 2] = cl(z + fl((fl(x * w) - fl(z * (c * 256))) * h)); return fl(x * 3277); } },
  ca: { a: 'II', st: 2, ty: 'I', f: (r, x, S, o) => { const g = ((x >>> 5) + 1) >>> 0; let q = S[o] ? S[o] >>> 0 : 65536;
    if ((S[o + 1] >>> 0) !== g) { if (S[o + 1]) { let n = 0; for (let j = 0; j < 32; j++) {
      const i = ((q >>> ((j + 1) & 31)) & 1) << 2 | ((q >>> j) & 1) << 1 | ((q >>> ((j + 31) & 31)) & 1); n |= ((r >>> i) & 1) << j; }
      q = n ? n >>> 0 : 65536; } S[o + 1] = g; } S[o] = q | 0; return (q >>> (x & 31)) & 1; } },
};
function res2(x, f, q, S, o, mode) {
  x = toF(x); f = Math.max(10, Math.min(SRV * .45, toF(f))); q = Math.max(0, Math.min(.98, toF(q)));
  const k = Math.min(.99, 1 - Math.exp(-2 * Math.PI * f / SRV)), z = q + q / (1 - k);
  let m1 = S[o], m2 = S[o + 1];
  m1 += k * (x - m1 + z * (m1 - m2)); m2 += k * (m1 - m2);
  m1 = Math.max(-64, Math.min(64, m1)); m2 = Math.max(-64, Math.min(64, m2));            // Q16 headroom, as the C would clamp
  S[o] = m1; S[o + 1] = m2;
  return fx(mode === 0 ? m2 : mode === 1 ? x - m2 : m1 - m2);
}
function lineRW(L, S, o, x, d, g, ks) {      // int16 line, fractional read, write x + g * (avg) (ks) or x + g * y (comb)
  const w = S[o] | 0, rp = w - d, i0 = Math.floor(rp), fr = rp - i0;
  const a = L[((i0 % LINE) + LINE) % LINE] / 32767, b = L[(((i0 + 1) % LINE) + LINE) % LINE] / 32767;
  const y = a + (b - a) * fr;
  const yp = L[(((i0 - 1) % LINE) + LINE) % LINE] / 32767;
  const fb = ks ? (y + yp) * .5 * g : y * g;
  L[w % LINE] = Math.max(-32767, Math.min(32767, Math.round((x + fb) * 32767)));
  S[o] = (w + 1) % LINE;
  return ks ? y : x + y;
}
// stand-in DRUM-W tables (the device draws them from WAVE's bank: here sine..saw..square..noise-ish)
export const WT = Array.from({ length: 16 }, (_, k) => Array.from({ length: 4 }, (_, f) => Int8Array.from({ length: 33 }, (_, i) => {
  const x = (i % 32) / 32, m = f / 3; let y = Math.sin(2 * Math.PI * x) * (1 - m) + (2 * x - 1) * m * (k & 1 ? 1 : .5) + (k & 2 ? Math.sign(Math.sin(2 * Math.PI * x)) * m * .5 : 0);
  return Math.round(Math.max(-1, Math.min(1, y)) * 127); })));
function wtRead(k, x, m) { m = Math.max(0, Math.min(1, m)) * 3; const f = Math.min(2, Math.floor(m)), mf = m - f, p = frac(x) * 32, i = Math.floor(p), pf = p - i;
  const r = F => (WT[k][F][i] + (WT[k][F][i + 1] - WT[k][F][i]) * pf) / 127; return r(f) + (r(f + 1) - r(f)) * mf; }

// existing FVM calls (fvm.c FVM_CALLS) that the ports may use
const OLD1 = { sin: 1, cos: 1, tri: 1, saw: 1, sqr: 1, abs: 1, floor: 1, int: 1, fix: 1, rnd: 1, sat: 1, clip: 1, ph: 1 };
const OLD2 = { min: 2, max: 2, lp: 2, hp: 2 };

// ---------------------------------------------------------------- the compiler
const VARS = { t: ['I', 't'], w: ['F', 'w'], T: ['F', 'T'], P: ['F', 'P'], p: ['F', 'p'], n: ['I', 'n'], v: ['I', 'v'], s: ['I', 's'],
  a: ['I', 'a'], b: ['I', 'b'], c: ['I', 'c'], d: ['I', 'd'], A: ['F', 'A'], B: ['F', 'B'], C: ['F', 'C'], D: ['F', 'D'], freq: ['F', 'freq'], o: ['I', 'o'] };
class CErr extends Error {}
export function compile(src, opt = {}) {
  let i = 0; const s = src;
  const err = m => { throw new CErr(m + ' at ' + i + ': ' + s.slice(Math.max(0, i - 12), i) + '^' + s.slice(i, i + 12)); };
  const ws = () => { while (i < s.length && /\s/.test(s[i])) i++; };
  const peek = t => { ws(); return s.startsWith(t, i); };
  const eat = t => { ws(); if (!s.startsWith(t, i)) return false;
    if (t.length === 1 && i + 1 < s.length) { const n = s[i + 1]; if ((t === '<' || t === '>') && (n === t || n === '=')) return false; if ((t === '&' || t === '|') && n === t) return false; if ((t === '=' || t === '!') && n === '=') return false; }
    i += t.length; return true; };
  const ident = () => { ws(); const m = /^[A-Za-z_][A-Za-z_0-9]*/.exec(s.slice(i)); if (!m) err('name'); if (m[0].length > 7) err('name too long'); i += m[0].length; return m[0]; };
  const P = { textStr: 0, pool: '', locals: [], states: [], fns: [], stateWords: 0, userState: 0, lineUsers: 0, usesO: false };
  const N = (kind, ty, x) => Object.assign({ kind, ty }, x);
  const num = (ty, v) => N('num', ty, { v });
  const isNum = n => n.kind === 'num';
  // op semantics on raw values
  const U = v => v >>> 0, I = v => v | 0;
  const mulf = (a, b) => { a = I(a); b = I(b); const ah = a >> 16, al = a & 0xFFFF; return I(ah * b + Math.floor(al * b / 65536)); };
  const OPS = {
    ADD: (a, b) => U(a + b), SUB: (a, b) => U(a - b), MUL: (a, b) => U(Math.imul(a, b)), DIVU: (a, b) => b ? U(Math.floor(U(a) / U(b))) : 0, MODU: (a, b) => b ? U(U(a) % U(b)) : 0,
    AND: (a, b) => U(a & b), OR: (a, b) => U(a | b), XOR: (a, b) => U(a ^ b), SHL: (a, b) => U(a << (b & 31)), SHR: (a, b) => U(a) >>> (b & 31),
    LTU: (a, b) => +(U(a) < U(b)), LEU: (a, b) => +(U(a) <= U(b)), GTU: (a, b) => +(U(a) > U(b)), GEU: (a, b) => +(U(a) >= U(b)), EQ: (a, b) => +(U(a) === U(b)), NE: (a, b) => +(U(a) !== U(b)),
    LTS: (a, b) => +(I(a) < I(b)), LES: (a, b) => +(I(a) <= I(b)), GTS: (a, b) => +(I(a) > I(b)), GES: (a, b) => +(I(a) >= I(b)),
    LAND: (a, b) => +(!!a && !!b), LOR: (a, b) => +(!!a || !!b),
    MINU: (a, b) => U(a) < U(b) ? U(a) : U(b), MAXU: (a, b) => U(a) > U(b) ? U(a) : U(b), MINS: (a, b) => I(a) < I(b) ? I(a) : I(b), MAXS: (a, b) => I(a) > I(b) ? I(a) : I(b),
    MULF: (a, b) => mulf(a, b), MULIF: (a, b) => I(Math.imul(U(a), I(b))),
    DIVF: (a, b) => I(b) ? I(Math.trunc(I(a) * 65536 / I(b))) : 0, DIVFI: (a, b) => I(b) ? I(Math.trunc(I(a) / I(b))) : 0, MODF: (a, b) => I(b) ? I(I(a) % I(b)) : 0,
    NEG: a => U(-I(a)), NOT: a => U(~a), LNOT: a => +!a, ITOF: a => I(a << 16), FTOI: a => U(I(a) >> 16), ABS: a => I(a) < 0 ? U(-I(a)) : a, FLOOR: a => I(a & 0xFFFF0000),
    SINI: a => U(Math.floor((sineQ((a & 255) / 256) * 32767 + 32768) / 256)), SINF: a => I(Math.round(sineQ((a & 0xFFFF) / 65536) * 65536)),
    TRII: a => (a & 128) ? 255 - ((a & 127) << 1) : (a & 127) << 1, TRIF: a => (a & 0x8000) ? I(196608 - 4 * (a & 0xFFFF)) : I(4 * (a & 0xFFFF) - 65536),
    SAWI: a => a & 255, SAWF: a => I(2 * (a & 0xFFFF) - 65536), SQRI: a => (a & 128) ? 0 : 255, SQRF: a => (a & 0x8000) ? -65536 : 65536,
    RNDI: a => hash(a), RNDF: a => I(hash(a)) >> 15, SAT: a => I(Math.round(tanhQ(I(a) / 65536) * 65536)),
  };
  const cost = { ADD: 'alu', SUB: 'alu', MUL: 'alu', DIVU: 'div', MODU: 'div', DIVF: 'div', DIVFI: 'div', MODF: 'div', MULF: 'mulf', MULIF: 'mulif',
    SINI: 'sin', SINF: 'sin', TRII: 'tri', TRIF: 'tri', SAWI: 'saw', SAWF: 'saw', SQRI: 'sqr', SQRF: 'sqr', RNDI: 'rnd', RNDF: 'rnd', SAT: 'sat' };
  const un = (op, a, ty) => isNum(a) ? num(ty, OPS[op](a.v)) : N('op1', ty, { op, a });
  const bin = (op, a, b, ty) => isNum(a) && isNum(b) ? num(ty, OPS[op](a.v, b.v)) : N('op2', ty, { op, a, b });
  const tofix = a => a.ty === 'F' ? a : un('ITOF', a, 'F');
  const toint = a => a.ty === 'I' ? a : un('FTOI', a, 'I');
  function binop(tk, a, b) {
    switch (tk) { case '&': return bin('AND', toint(a), toint(b), 'I'); case '|': return bin('OR', toint(a), toint(b), 'I'); case '^': return bin('XOR', toint(a), toint(b), 'I');
      case '<<': return bin('SHL', toint(a), toint(b), 'I'); case '>>': case '>>>': return bin('SHR', toint(a), toint(b), 'I');
      case '&&': return bin('LAND', a, b, 'I'); case '||': return bin('LOR', a, b, 'I'); }
    if (a.ty === 'I' && b.ty === 'I') return bin({ '+': 'ADD', '-': 'SUB', '*': 'MUL', '/': 'DIVU', '%': 'MODU', '<': 'LTU', '<=': 'LEU', '>': 'GTU', '>=': 'GEU', '==': 'EQ', '!=': 'NE', min: 'MINU', max: 'MAXU' }[tk], a, b, 'I');
    if (tk === '*' && a.ty !== b.ty) { if (a.ty === 'F') [a, b] = [b, a]; return bin('MULIF', a, b, 'F'); }
    if (tk === '/' && a.ty === 'F' && b.ty === 'I') return bin('DIVFI', a, b, 'F');
    a = tofix(a); b = tofix(b);
    const op = { '+': 'ADD', '-': 'SUB', '*': 'MULF', '/': 'DIVF', '%': 'MODF', '<': 'LTS', '<=': 'LES', '>': 'GTS', '>=': 'GES', '==': 'EQ', '!=': 'NE', min: 'MINS', max: 'MAXS' }[tk];
    return bin(op, a, b, ['<', '<=', '>', '>=', '==', '!='].includes(tk) ? 'I' : 'F');
  }
  const LV = [['*', '/', '%'], ['+', '-'], ['<<', '>>>', '>>'], ['<=', '>=', '<', '>'], ['==', '!='], ['&'], ['^'], ['|'], ['&&'], ['||']];
  let bind = {}, inFn = null, depth = 0;
  function level(lv) {
    let a = lv ? level(lv - 1) : unary();
    for (;;) { const tk = LV[lv].find(t => eat(t)); if (!tk) return a; a = binop(tk, a, lv ? level(lv - 1) : unary()); }
  }
  function unary() {
    if (++depth > 16) err('deep'); try {
      if (eat('-')) { const a = unary(); return un('NEG', a, a.ty); } if (eat('+')) return unary();
      if (eat('~')) return un('NOT', toint(unary()), 'I'); if (eat('!')) return un('LNOT', unary(), 'I'); return primary();
    } finally { depth--; }
  }
  function cond() { const q = level(9); if (!eat('?')) return q; let x = expr(); if (!eat(':')) err('syntax'); let y = cond(); if (x.ty !== y.ty) { x = tofix(x); y = tofix(y); }
    if (isNum(q)) return q.v ? x : y; return N('sel', x.ty, { a: q, b: x, c: y }); }
  function expr() { let a = cond(); while (eat(',')) a = cond(); return a; }
  function strlit(inText) { ws(); const q = s[i]; i++; let j = s.indexOf(q, i); if (j < 0) err('string'); const str = s.slice(i, j); i = j + 1;
    if (inText) { P.textStr += str.length; return str; } let at = P.pool.indexOf(str); if (at < 0) { at = P.pool.length; P.pool += str; } if (P.pool.length > LIM.pool) err('pool > 32 B'); return str; }
  function primary() {
    ws(); const ch = s[i];
    if (/[0-9]/.test(ch) || (ch === '.' && /[0-9]/.test(s[i + 1]))) { const m = /^(0[xX][0-9a-fA-F]+|[0-9]*\.?[0-9]*)/.exec(s.slice(i)); i += m[0].length;
      if (m[0].includes('.')) return num('F', I(Math.round(parseFloat(m[0]) * 65536))); return num('I', U(parseInt(m[0]))); }
    if (ch === '(') { i++; const k = expr(); if (!eat(')')) err('syntax )'); return k; }
    if (ch === '"' || ch === "'") { const str = strlit(); if (!eat('[')) err('['); const ix = toint(expr()); if (!eat(']')) err(']');
      if (isNum(ix)) return num('I', str.charCodeAt(ix.v % str.length)); return N('tab', 'I', { a: ix, str }); }
    if (ch === '[' && opt.inReturn) { i++; const l = tofix(cond()); if (!eat(',')) err(','); const r = tofix(cond()); if (!eat(']')) err(']'); return N('pair', 'F', { a: l, b: r }); }
    const nm = ident();
    if (eat('(')) {
      const ar = []; if (!eat(')')) { do { if (ar.length >= 3) err('args > 3'); ws();
          if ((s[i] === '"' || s[i] === "'") && LIB[nm] && LIB[nm].a[ar.length] === 'S') ar.push(N('str', 'S', { str: strlit(true) })); else ar.push(cond()); } while (eat(',')); if (!eat(')')) err('syntax'); }
      return call(nm, ar);
    }
    if (inFn && nm === inFn.arg) return N('arg', 'F', { fn: inFn });
    if (bind[nm]) return N(bind[nm].kind, bind[nm].ty, { b: bind[nm] });
    if (nm === 'sr') return num('I', SRV);
    if (nm === 'PI') return num('F', 205887);
    if (VARS[nm]) { if (nm === 'o') P.usesO = true; return N('var', VARS[nm][0], { v: VARS[nm][1] }); }
    err('unknown name ' + nm);
  }
  function call(nm, ar) {
    const fnd = P.fns.find(f => f.name === nm);
    if (fnd) { if (ar.length !== 1) err('args'); return N('call', fnd.root.ty, { fn: fnd, a: tofix(ar[0]) }); }
    if (OLD1[nm] || OLD2[nm]) {
      if (ar.length !== (OLD1[nm] || OLD2[nm])) err('args ' + nm);
      const a = ar[0], F = a.ty === 'F';
      switch (nm) {
        case 'sin': return F ? un('SINF', a, 'F') : un('SINI', a, 'I');
        case 'cos': return F ? un('SINF', bin('ADD', a, num('F', 16384), 'F'), 'F') : un('SINI', bin('ADD', a, num('I', 64), 'I'), 'I');
        case 'tri': return F ? un('TRIF', a, 'F') : un('TRII', a, 'I'); case 'saw': return F ? un('SAWF', a, 'F') : un('SAWI', a, 'I');
        case 'sqr': return F ? un('SQRF', a, 'F') : un('SQRI', a, 'I'); case 'abs': return un('ABS', a, a.ty);
        case 'min': return binop('min', a, ar[1]); case 'max': return binop('max', a, ar[1]);
        case 'floor': return F ? un('FLOOR', a, 'F') : a; case 'int': return toint(a); case 'fix': return tofix(a);
        case 'rnd': return F ? un('RNDF', a, 'F') : un('RNDI', a, 'I'); case 'sat': return un('SAT', tofix(a), 'F');
        case 'clip': return bin('MAXS', bin('MINS', tofix(a), num('F', 65536), 'F'), num('F', -65536), 'F');
        case 'ph': P.stateWords++; return N('nat', 'F', { nm: 'ph', args: [tofix(a)], so: P.stateWords - 1 });
        case 'lp': case 'hp': P.stateWords++; return N('nat', 'F', { nm, args: [tofix(a), tofix(ar[1])], so: P.stateWords - 1 });
      }
    }
    const L = LIB[nm]; if (!L) err('unknown call ' + nm);
    if (ar.length !== L.a.length) err('args ' + nm + ' wants ' + L.a.length);
    const args = ar.map((x, k) => L.a[k] === 'S' ? x : L.a[k] === 'I' ? toint(x) : tofix(x));
    let so = -1; if (L.st) { so = P.stateWords; P.stateWords += L.st; }
    if (L.line) P.lineUsers++;
    return N('nat', L.ty || 'F', { nm, args, so });
  }
  // ---- statements
  const ret = { l: null, r: null };
  ws(); const isFunc = s.startsWith('func', i);
  if (isFunc) { if (s.length > LIM.chars) err('text > 255 chars'); i += 4; if (!eat('{')) err('{'); }
  else if (s.length > LIM.mathChars) err('MATH text > 63 chars');
  const stmts = [];
  if (!isFunc) { ret.l = expr(); }
  else for (;;) {
    if (peek('return') && !/[A-Za-z0-9_]/.test(s[i + 6])) { i += 6; opt.inReturn = true; let e = expr(); opt.inReturn = false;
      if (e.kind === 'pair') { ret.l = e.a; ret.r = e.b; } else ret.l = tofix(e); if (!eat(';') || !eat('}')) err('; }'); break; }
    if (peek('fn ')) { i += 2; if (P.fns.length >= LIM.fns) err('fns > 2'); const name = ident(); if (!eat('(')) err('('); const arg = ident(); if (!eat(')') || !eat('=')) err('fn syntax');
      const f = { name, arg }; inFn = f; f.root = expr(); inFn = null; if (!eat(';')) err(';'); P.fns.push(f); continue; }
    const isState = peek('state ') && (i += 6, true), isLet = !isState && peek('let ') && (i += 4, true);
    const nm = ident();
    if (isState) { if (P.userState >= LIM.userState) err('state > 2'); bind[nm] = { kind: 'st', ty: 'F', slot: P.userState++ }; if (eat('=')) expr(); if (!eat(';')) err(';'); continue; }
    if (!eat('=')) err('=');
    let root = expr();
    if (isLet) { if (P.locals.length >= LIM.locals) err('locals > 6'); const b = { kind: 'loc', ty: root.ty, slot: P.locals.length }; P.locals.push(b); bind[nm] = b; stmts.push({ b, root }); }
    else { const b = bind[nm]; if (!b) err('assign to unknown ' + nm); root = b.ty === 'F' ? tofix(root) : toint(root); stmts.push({ b, root }); }
    if (!eat(';')) err(';');
  }
  ws(); if (i < s.length) err('trailing');
  if (P.stateWords > LIM.stateWords) err('state words > 16');
  if (P.lineUsers > 1) err('one ks()/dl() a part (one line)');
  // ---- o dependence (stereo): a node depends on o if any child does
  const depO = n => { if (!n || typeof n !== 'object') return false; if ('_o' in n) return n._o; let r = false;
    if (n.kind === 'var') r = n.v === 'o'; else if (n.kind === 'loc') r = !!n.b._o; else if (n.kind === 'arg') r = !!n.fn._argo;
    else if (n.kind === 'call') { r = depO(n.a) || usesO(n.fn.root); }
    for (const k of ['a', 'b', 'c']) if (n[k] && n.kind !== 'loc' && n.kind !== 'call' && depO(n[k])) r = true;
    if (n.args) for (const x of n.args) if (depO(x)) r = true;
    n._o = r; return r; };
  function usesO(n) { if (!n || typeof n !== 'object') return false; if (n.kind === 'var') return n.v === 'o'; if (n.kind === 'loc') return !!n.b._o;
    for (const k of ['a', 'b', 'c']) if (n[k] && usesO(n[k])) return true; if (n.args) for (const x of n.args) if (usesO(x)) return true; return false; }
  for (const st of stmts) { st.b._o = depO(st.root) || st.b._o; if (st.b.kind === 'st' && st.b._o) err('state from o'); }
  // ---- instruction count (fvm_gen's rules: a leaf on the right is the instruction's own operand)
  let nins = 0, sp = 0, maxsp = 0, cyc = 0, cycO = 0; const callDepth = [0];
  const push = (d) => { sp += d; if (sp > maxsp) maxsp = sp; };
  const leaf = n => ['num', 'var', 'loc', 'st'].includes(n.kind);
  const commut = op => ['ADD', 'MUL', 'AND', 'OR', 'XOR', 'EQ', 'NE', 'LAND', 'LOR', 'MINU', 'MAXU', 'MINS', 'MAXS', 'MULF'].includes(op);
  const mirr = { LTU: 'GTU', GTU: 'LTU', LEU: 'GEU', GEU: 'LEU', LTS: 'GTS', GTS: 'LTS', LES: 'GES', GES: 'LES' };
  function ins(c, o) { nins++; const w = COST[c] ?? 20; cyc += w; if (o) cycO += w; }
  function gen(n) {
    const o = !!n._o;
    switch (n.kind) {
      case 'num': case 'var': case 'loc': case 'st': ins('push', o); push(1); return;
      case 'arg': ins('push', o); push(1); return;
      case 'str': return;
      case 'call': gen(n.a); ins('save', o); push(-1); gen(n.fn.root); return;
      case 'op1': gen(n.a); ins(cost[n.op] || 'alu', o); return;
      case 'tab': gen(n.a); ins('tab', o); return;
      case 'sel': gen(n.a); gen(n.b); gen(n.c); ins('sel', o); push(-2); return;
      case 'pair': gen(n.a); gen(n.b); return;
      case 'op2': { let l = n.a, r = n.b; if (!leaf(r) && leaf(l) && (commut(n.op) || mirr[n.op])) [l, r] = [r, l]; gen(l); if (!leaf(r)) { gen(r); push(-1); } ins(cost[n.op] || 'alu', o); return; }
      case 'nat': { const a = n.args.filter(x => x.kind !== 'str'); a.forEach((x, k) => { if (k === a.length - 1 && k > 0 && leaf(x)) return; gen(x); });
        const pushed = a.filter((x, k) => !(k === a.length - 1 && k > 0 && leaf(x))).length; push(1 - pushed);
        let c = COST[n.nm] ?? 30; const L = LIB[n.nm]; if (L && L.cost) { const k = n.args[1]; c += L.cost(k.kind === 'num' ? k.v : 16); }
        nins++; cyc += c; if (o) cycO += c; return; }
    }
  }
  for (const st of stmts) { gen(st.root); ins('save', st.root._o); push(-1); }
  gen(ret.l); if (ret.r) { gen(ret.r); }
  // stereo: the o-dependent part runs twice
  const stats = { chars: s.length, ins: nins, depth: maxsp, pool: P.pool.length, textStr: P.textStr, locals: P.locals.length, fns: P.fns.length, stateWords: P.stateWords + P.userState, line: P.lineUsers,
    cycles: cyc + (P.usesO ? cycO : 0), stereo: !!ret.r || P.usesO };
  if (nins > LIM.ins) err(`instructions ${nins} > 64`);
  if (maxsp > LIM.depth) err(`stack ${maxsp} > 12`);
  stats.cpu = cpuPct(stats.cycles);
  // ---- evaluation (closures); pass 0 = left (o=0) and shared, pass 1 = right (o=1): shared nodes cached
  const ENV = { vars: {}, loc: new Array(8).fill(0), st: new Float64Array(64), ust: new Int32Array(2), line: new Int16Array(LINE), pass: 0, args: [] };
  let cacheN = 0;
  function mk(n, nc) {
    let f;
    switch (n.kind) {
      case 'num': { const v = n.v; return () => v; }
      case 'var': { const k = n.v; f = () => ENV.vars[k]; break; }
      case 'loc': { const sl = n.b.slot; return () => ENV.loc[sl]; }
      case 'st': { const sl = n.b.slot; return () => ENV.ust[sl]; }
      case 'arg': { const fn = n.fn; return () => fn._v; }
      case 'call': { const a = mk(n.a, nc), fn = n.fn; if (!fn._f) fn._f = mk(fn.root, true); const body = fn._f; f = () => { const old = fn._v; fn._v = a(); const r = body(); fn._v = old; return r; }; break; }
      case 'op1': { const a = mk(n.a, nc), op = OPS[n.op]; f = () => op(a()); break; }
      case 'op2': { const a = mk(n.a, nc), b = mk(n.b, nc), op = OPS[n.op]; f = () => op(a(), b()); break; }
      case 'sel': { const a = mk(n.a, nc), b = mk(n.b, nc), c = mk(n.c, nc); f = () => { const q = a(), x = b(), y = c(); return q ? x : y; }; break; }
      case 'tab': { const a = mk(n.a, nc), str = n.str; f = () => str.charCodeAt(a() % str.length); break; }
      case 'nat': {
        const L = LIB[n.nm], args = n.args.map(x => x.kind === 'str' ? (() => x.str) : mk(x, nc)), so = n.so, o = n._o;
        if (nc && so >= 0) throw new CErr('a native with state inside fn (prototype: one state a call site)');
        if (n.nm === 'ph') { f = () => { const v = args[0](); const k = so + (o && ENV.pass ? 32 : 0); ENV.st[k] = (ENV.st[k] + toF(v) / SRV) % 1; return fx(ENV.st[k]); }; break; }
        if (n.nm === 'lp' || n.nm === 'hp') { const hp = n.nm === 'hp'; f = () => { const x = args[0]() | 0, kk = Math.max(0, Math.min(65536, args[1]() | 0)); const k = so + (o && ENV.pass ? 32 : 0);
            let y = ENV.st[k]; y += Math.floor((x - y) * kk / 65536); ENV.st[k] = y; return hp ? I(x - y) : I(y); }; break; }
        const fn = L.f;
        if (L.st) f = () => { const v = args.map(g => g()); return fn(...v, ENV.st, so + (o && ENV.pass ? 32 : 0), ENV.line); };
        else f = () => fn(...args.map(g => g()));
        break;
      }
    }
    if (n._o || nc) return f;
    const slot = cacheN++;               // shared: computed on pass 0, reused on pass 1
    const C = ENV.cache || (ENV.cache = []);
    return () => ENV.pass ? C[slot] : (C[slot] = f());
  }
  const runs = stmts.map(st => { const r = mk(st.root), b = st.b; return b.kind === 'st' ? () => { ENV.ust[b.slot] = r(); } : () => { ENV.loc[b.slot] = r(); }; });
  const L0 = mk(ret.l), R0 = ret.r ? mk(ret.r) : null;
  const run = () => {
    ENV.pass = 0; ENV.vars.o = 0; for (const r of runs) r(); const l = L0(); let r = l;
    if (R0) r = R0(); else if (P.usesO) { ENV.pass = 1; ENV.vars.o = 1; for (const q of runs) q(); r = L0(); }
    return [l, r];
  };
  return { stats, run, ENV, src };
}
function hash(h) { h = Math.imul(h >>> 0, 0x9E3779B1); h ^= h >>> 15; h = Math.imul(h, 0x85EBCA77); return (h ^ (h >>> 13)) >>> 0; }

// ---------------------------------------------------------------- the device render (parts -> mix -> buses)
// part: { src, lvl (0..1), pan (-1..1), dly (send 0..1), rev (send 0..1), n (note), knobs {A,B,C,D} }
// song: { bpm, dly: { beats, fb, lp }, rev: { size, damp }, sec }
export function render(song, parts, sec, from = 0) {
  const progs = parts.map(p => ({ p, c: compile(p.src) }));
  const N = Math.round(sec * FS), N2 = Math.ceil((sec + from) * SRV) + 2, skip = Math.round(from * SRV);
  const bps = song.bpm / 60;
  const outs = progs.map(() => [new Float32Array(N2 - skip), new Float32Array(N2 - skip)]);
  progs.forEach(({ p, c }, pi) => {
    const E = c.ENV; const note = p.n ?? 60, fq = mtof(note);
    Object.assign(E.vars, { n: note >>> 0, v: 100, A: fx(p.A ?? .5), B: fx(p.B ?? .5), C: fx(p.C ?? .5), D: fx(p.D ?? .5), a: 127, b: 127, c: 127, d: 127, freq: fx(fq), s: 0 });
    for (let j = 0; j < N2; j++) {
      const t44 = 2 * j; V.t = t44; V.P = t44 / FS * bps;
      E.vars.t = t44 >>> 0; E.vars.T = fx(t44 / FS); E.vars.P = fx(V.P) & 0x7FFFFFFF; E.vars.p = E.vars.P; E.vars.w = fx(frac(t44 * fq / FS)); E.vars.s = Math.floor(V.P * 4) >>> 0;
      const [l, r] = c.run();
      if (j < skip) continue;
      const cl = x => { x = I32(x) / 65536; x = Math.max(-1, Math.min(1, x)); return knee(x); };
      outs[pi][0][j - skip] = cl(l); outs[pi][1][j - skip] = cl(r);
    }
  });
  // upsample (linear, voice_half's), pan, buses
  const L = new Float32Array(N), R = new Float32Array(N), dsend = new Float32Array(N), rsend = new Float32Array(N);
  progs.forEach(({ p }, pi) => {
    const [a, b] = outs[pi], lv = p.lvl ?? .7, pan = p.pan ?? 0, gl = Math.cos((pan + 1) * Math.PI / 4) * Math.SQRT2, gr = Math.sin((pan + 1) * Math.PI / 4) * Math.SQRT2;
    for (let k = 0; k < N; k++) { const j = k >> 1, fr = (k & 1) * .5;
      const x = (a[j] + (a[j + 1] - a[j]) * fr) * lv, y = (b[j] + (b[j + 1] - b[j]) * fr) * lv;
      L[k] += x * Math.min(1, gl); R[k] += y * Math.min(1, gr); const m = (x + y) / 2; dsend[k] += m * (p.dly || 0); rsend[k] += m * (p.rev || 0); }
  });
  // the delay bus: mono line, tempo time, feedback, a low-pass in the loop (fx.c's: modelled)
  if (song.dly) { const D = Math.round(song.dly.beats / bps * FS), buf = new Float32Array(D + 1); let w = 0, lp = 0; const k = 1 - Math.exp(-2 * Math.PI * (song.dly.lp || 5000) / FS);
    for (let i = 0; i < N; i++) { const y = buf[w]; lp += k * (y - lp); buf[w] = dsend[i] + lp * song.dly.fb; w = (w + 1) % D; const dk = song.duck ? song.duck(i / FS * bps) : 1; L[i] += lp * (song.dly.mix ?? .8) * dk; R[i] += lp * (song.dly.mix ?? .8) * dk; } }
  // the reverb bus: a 4-line FDN (ROOM's shape: 919 997 1061 1119) + damping
  if (song.rev) { const lens = [919, 997, 1061, 1119].map(x => Math.round(x * (song.rev.size || 1.5))), bufs = lens.map(n => new Float32Array(n)), ws = [0, 0, 0, 0], lps = [0, 0, 0, 0];
    const g = song.rev.fb ?? .8, dmp = song.rev.damp ?? .4;
    for (let i = 0; i < N; i++) { const y = bufs.map((b, q) => b[ws[q]]); for (let q = 0; q < 4; q++) lps[q] += (1 - dmp) * (y[q] - lps[q]);
      const h = [lps[0] + lps[1] + lps[2] + lps[3], lps[0] - lps[1] + lps[2] - lps[3], lps[0] + lps[1] - lps[2] - lps[3], lps[0] - lps[1] - lps[2] + lps[3]].map(v => v * .5 * g);
      for (let q = 0; q < 4; q++) { bufs[q][ws[q]] = rsend[i] + h[q]; ws[q] = (ws[q] + 1) % lens[q]; }
      const dk = song.duck ? song.duck(i / FS * bps) : 1; L[i] += (lps[0] + lps[2]) * (song.rev.mix ?? .5) * dk; R[i] += (lps[1] + lps[3]) * (song.rev.mix ?? .5) * dk; } }
  for (let i = 0; i < N; i++) { L[i] = Math.tanh(L[i] * (song.master ?? 1)); R[i] = Math.tanh(R[i] * (song.master ?? 1)); }
  return { L, R, stats: progs.map(({ p, c }) => ({ name: p.name, ...c.stats })) };
}
const I32 = v => v | 0;
function knee(x) { const k = .976, a = Math.abs(x); if (a <= k) return x; const y = k + Math.tanh((a - k) * 2) / 2 * (1 - k); return Math.sign(x) * y; }
export function wav(_p, L, R, sr = FS) { const n = L.length, b = Buffer.alloc(44 + n * 4);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * 4, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(sr, 24); b.writeUInt32LE(sr * 4, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 4, 40);
  for (let i = 0; i < n; i++) { b.writeInt16LE(Math.max(-32767, Math.min(32767, Math.round(L[i] * 32767))), 44 + i * 4); b.writeInt16LE(Math.max(-32767, Math.min(32767, Math.round(R[i] * 32767))), 46 + i * 4); }
  return b; }
