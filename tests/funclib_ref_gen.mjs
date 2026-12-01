// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// (v1.1b12 funclib) tests/funclib_ref.h from the design's JS model (tests/funclib_ref.mjs): each library call on
// chosen arguments (raw: FIX Q16.16, INT 32 bits), the stateful ones over a run of samples, the DRUM-W stand-in tables.
//   node tests/funclib_ref_gen.mjs > tests/funclib_ref.h
import { LIB, V, WT } from './funclib_ref.mjs';
let seed = 12345;
const rnd = () => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return seed / 4294967296; };
const Q = x => Math.round(x * 65536) | 0;
const ID = ['nw','sw','pl','ss','hm','fm','fo','cr','ev','du','pe','ag','hx','sq','sx','cd','hz','rf','rh','rb','sl','ds','th','at','ks','dl','wt',
  'y','tw','fb','lg','lz','ca'];
const STR = 'aaaahaaff88dd6655.55haaff88ddiha88';
const out = [];
const rows = [];
const U = (lo, hi) => lo + (hi - lo) * rnd();
function one(nm, args, t, Pq) {
  V.t = t; V.P = Pq / 65536;
  const L = LIB[nm];
  const v = L.f(...args);
  return v | 0;
}
// the stateless calls: arguments, t (44.1 kHz samples), P (Q16 beats)
for (let k = 0; k < 48; k++) {
  const t = Math.floor(U(0, 200000)), P = Math.floor(U(0, 64 * 65536));
  const n = Q(U(20, 100)), n2 = Q(U(24, 90));
  const cases = {
    nw: [n], sw: [n2], pl: [n2, Q(U(0.05, 0.95))], ss: [n2, Q(U(0, 0.6))], hm: [n2, (k % 12) + 1],
    fm: [n2, Q(U(0.5, 4)), Q(U(0, 3))], fo: [Q(U(-1.5, 1.5)), Q(U(0.5, 6))], cr: [Q(U(-1, 1)), Q(U(1, 16))],
    ev: [Q(U(-0.1, 1.2)), Q(U(0.5, 30)), Q(U(0.3, 8))], du: [Q(U(-0.1, 1.2)), Q(U(0.5, 30)), Q(U(0.3, 8))],
    pe: [Q(U(0, 1)), Q(U(1, 40)), Q(U(0.5, 12))],
    ag: [[0x8888, 0x0808, 0x7777, 0xAAAA, 0x0D550D00, 0x0D550D57, 1, 0][k % 8], Q([1, 2, 4, 4][k % 4])],
    hx: [(k * 0x9E37) & 0xFFFF, k], sq: [STR, Q(U(0.25, 4))], sx: [STR, Q(U(-80, 80))], cd: [k & 7, k % 11], hz: [Q(U(0, 127))],
    th: [Q(U(-9, 9))], at: [Q(U(-6, 6))], wt: [k & 15, Q(U(-3, 3)), Q(U(-0.2, 1.2))],
    fb: [Q(U(-40, 40)) * (k & 1 ? 1 : 1 / 4096) | 0, k % 25 - 1],
  };
  for (const nm in cases) rows.push([ID.indexOf(nm), nm, cases[nm], t, P]);
}
const lines = [];
for (const [id, nm, args, t, P] of rows) {
  const v = one(nm, args, t, P);
  const raw = args.map(a => typeof a === 'string' ? 0 : a | 0);
  while (raw.length < 3) raw.push(0);
  lines.push(`    {${id}, {${raw.join(', ')}}, ${t >>> 0}u, ${P >>> 0}u, ${v}}, /* ${nm} */`);
}
// the stateful calls: x a run of samples (a saw and noise), the other arguments moving or still
const SEQ = [];
for (const [nm, mk] of [
  ['rf', i => [Q(Math.sin(i * 0.05) * 0.8 + (rnd() - 0.5) * 0.4), Q(300 + 4000 * (i % 97) / 97), Q(0.6)]],
  ['rh', i => [Q(((i * 0.013) % 1) * 2 - 1), Q(2500), Q(0.85)]],
  ['rb', i => [Q(rnd() * 2 - 1), Q(1700), Q(0.2)]],
  ['rf', i => [Q(i % 40 < 20 ? 0.3 : -0.3), Q(9000 / (1 + (i % 50) * 0.4) + 30), Q(0.9)]],
  ['sl', i => [Q(i % 60 < 30 ? 1 : -1), Q(0.02)]],
  ['ds', i => [Q(Math.sin(i * 0.1)), Q(3000)]],
  ['ks', i => [Q(i < 20 ? rnd() * 2 - 1 : 0), Q(64.5), Q(0.995)]],
  ['dl', i => [Q(i < 30 ? Math.sin(i * 0.3) : 0), Q(7.5), Q(0.6)]],
  ['tw', i => [Q(Math.sin(i * 0.02) * 3 - 0.5)]],
  ['lg', i => [Q(3.4 + (i % 100) * 0.006)]],
  ['lz', i => [Q(i < 200 ? 1 : 2.5), Q(10), Q(28 + (i % 50) * 0.1)]],
  ['ca', i => [[30, 90, 110, 184][i >> 7 & 3], (i * 37) >>> 2]],
]) {
  const L = LIB[nm], S = new Float64Array(64), line = new Int16Array(768), ys = [], xs = [];
  for (let i = 0; i < 400; i++) {
    const a = mk(i);
    V.t = i * 2;
    const y = L.f(...a, S, 0, line, 683) | 0;   // (lz's beta: 683 / 256, the C's seq run)
    xs.push(a); ys.push(y);
  }
  SEQ.push({ id: ID.indexOf(nm), nm, xs, ys });
}
let o = `/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.1b12 funclib) the design's JS model's answers (tests/funclib_ref.mjs), for tests/funclib_test.c: made by
 * \`node tests/funclib_ref_gen.mjs > tests/funclib_ref.h\`. Do not edit by hand */
#define FLR_STR "${STR}"
typedef struct { uint8_t id; int32_t a[3]; uint32_t t, P; int32_t y; } flr_t;
static const flr_t FLR[] = {
${lines.join('\n')}
};
typedef struct { uint8_t id; int32_t x[400][3]; int32_t y[400]; } flr_seq_t;
static const flr_seq_t FLR_SEQ[${SEQ.length}] = {
`;
for (const s of SEQ) {
  o += `    {${s.id}, /* ${s.nm} */ {` + s.xs.map(a => `{${[...a, 0, 0].slice(0, 3).join(',')}}`).join(',') + '},\n     {' + s.ys.join(',') + '}},\n';
}
o += `};
static const int8_t FLR_WT[16][4][33] = {
` + WT.map(k => '    {' + k.map(f => '{' + Array.from(f).join(',') + '}').join(', ') + '}').join(',\n') + `
};
`;
process.stdout.write(o);
