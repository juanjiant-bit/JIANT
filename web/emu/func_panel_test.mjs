// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// (generator panel) The formula generator (func-ui.js, gen-terms.js, generator v2: gen2-core.js) on the firmware
// (felucca.wasm), its buttons pressed as a person presses them:
//   node web/emu/func_panel_test.mjs build/emu/felucca.wasm
// No browser: a DOM just big enough for the panel (elements, attributes, events), the worklet's processor behind a fake
// port (as formula_test.mjs), a second one as the preview's, the editor protocol's side on the first (presets, projects).
// The panel's seeds come from env.random, here a fixed series: every run the same.
//   - every tab generates; every text (FUNC, BYTE, FLOAT, from GENERAR, the dice, VARIAR, MORPH, over many seeds and
//     CAOS) compiles in the firmware's fvm, within its limit (255 / MATH USER's 63), of its kind, MATH within 2 states
//   - FUNC's section dice change only their section, a row's die only its row; FIJAR (a section, a part) holds through
//     GENERAR; a locked section's die is off
//   - VARIAR: 0 % the same, more percent more rows changed; MORPH: 0 % is A, 100 % is B, the middle compiles
//   - MATH families: GENERAR keeps to the marked ones; OTRA ASÍ / OTRA FAMILIA / FIJAR
//   - FUNC's budget: over 200 GENERAR (CAOS at random) under 2 % of the parts left out (the tiers first)
//   - "10 seguidos", the panel's own: in at least 9 of 10 runs a engine, all 45 pairs at 0.20 or more
//   - APLICAR lands on the right engine and mode (FUNC CUSTOM with RUN and ROOT, MATH USER INT / FIX, WAVE's knobs and
//     its LFO on SHP, DRUM-W's pad); a bank formula typed by hand to its bank mode
//   - the history, favorites and the history after a reload (localStorage); SOLO / MUTE what ESCUCHAR plays and
//     "aplicar lo que suena"; ENVIAR (formula-dev.js) and GUARDAR (a WAVE preset, FUNC into the project)
import fs from "fs";
import assert from "assert/strict";

const WASM = process.argv[2] || "build/emu/felucca.wasm";
const QUICK = process.env.GEN_QUICK === "1";          // (development: fewer runs of the long checks)
let fails = 0;
const check = (what, ok) => { console.log(`gen panel: ${what.padEnd(100)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const warned = [];
const warn0 = console.warn, err0 = console.error;
console.warn = (...a) => { warned.push(a.join(" ")); warn0(...a); };
console.error = (...a) => { warned.push(a.join(" ")); err0(...a); };

// ------------------------------------------------------------------ a small DOM (and a localStorage)
class El {
  constructor(tag) { this.tagName = tag.toUpperCase(); this.attrs = {}; this.children = []; this.on = {}; this.textContent0 = ""; this._dis = false;
    this.className = ""; this.style = {}; this.selectionStart = 0; this.selectionEnd = 0; this._v = undefined; this.clientWidth = 360; this.clientHeight = 96; this.width = 0; this.height = 0; }
  setAttribute(k, v) { this.attrs[k] = String(v); if (k === "class") this.className = String(v); }
  getAttribute(k) { return k in this.attrs ? this.attrs[k] : null; }
  removeAttribute(k) { delete this.attrs[k]; }
  get disabled() { return this._dis || "disabled" in this.attrs; } set disabled(v) { this._dis = !!v; if (!v) delete this.attrs.disabled; }
  get hidden() { return "hidden" in this.attrs; } set hidden(v) { if (v) this.attrs.hidden = ""; else delete this.attrs.hidden; }
  append(...k) { for (const c of k) this.children.push(typeof c === "string" || typeof c === "number" ? Object.assign(new El("#text"), { textContent0: String(c) }) : c); }
  replaceChildren(...k) { this.children = []; this.append(...k); }
  addEventListener(ev, fn) { (this.on[ev] ||= []).push(fn); }
  dispatch(ev, e = {}) { for (const f of this.on[ev] || []) f({ preventDefault() {}, stopPropagation() {}, target: this, ...e }); }
  click() { if (!this.disabled) this.dispatch("click"); }
  get textContent() { return this.tagName === "#TEXT" ? this.textContent0 : this.children.length ? this.children.map((c) => c.textContent).join("") : this.textContent0; }
  set textContent(s) { this.children = []; this.textContent0 = String(s); }
  get value() { return this._v ?? this.attrs.value ?? ""; }
  set value(v) { this._v = String(v); }
  getContext() { return new Proxy({}, { get: (_, k) => (k === "fillStyle" || k === "strokeStyle" || k === "font" ? "" : k === "measureText" ? () => ({ width: 50 }) : () => {}), set: () => true }); }
  all(pred, out = []) { for (const c of this.children) { if (c.tagName !== "#TEXT") { if (pred(c)) out.push(c); c.all(pred, out); } } return out; }
  querySelector(sel) { return this.querySelectorAll(sel)[0] || null; }
  querySelectorAll(sel) { const m = /^\[([\w-]+)(?:="([^"]*)")?\]$/.exec(sel); return m ? this.all((c) => m[1] in c.attrs && (m[2] == null || c.attrs[m[1]] === m[2])) : []; }
}
const store = new Map();
globalThis.localStorage = { getItem: (k) => store.get(k) ?? null, setItem: (k, v) => store.set(k, String(v)), removeItem: (k) => store.delete(k) };
globalThis.document = { createElement: (t) => new El(t), createElementNS: (_, t) => new El(t), getElementById: () => null, head: new El("head"), activeElement: null };
globalThis.requestAnimationFrame = () => 0; globalThis.cancelAnimationFrame = () => {};

// ------------------------------------------------------------------ the emulator behind the panel's env
let Proc = null;
globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => this.out.push(m), onmessage: null }; this.out = []; } };
globalThis.registerProcessor = (name, cls) => { if (name === "felucca") Proc = cls; };
globalThis.currentTime = 0;
const W = await import("./worklet.js");
const G = await import("./gen-terms.js");
const D = await import("./formula-dev.js");
const { GEN, FVM } = G;
assert(Proc, "the processor registered");
async function proc(opt = {}) {
  const p = new Proc();
  await p.onMessage({ type: "load", wasm: fs.readFileSync(WASM), sectors: {}, master: 700, ...opt });
  const out = [[new Float32Array(128), new Float32Array(128)]];
  p.run = (n) => { for (let k = 0; k < n; k += 128) { globalThis.currentTime += 128 / 44100; p.process([], out); } };
  p.level = (n) => { let e = 0, c = 0; for (let k = 0; k < n; k += 128) { p.run(128); for (const x of out[0][0]) { e += x * x; c++; } } return Math.sqrt(e / c); };
  p.ask = async (m) => { p.out.length = 0; await p.onMessage(m); p.run(1280); return p.out.find((x) => x.type !== "frame"); };
  p.run(97020);
  return p;
}
const emu = await proc(), prev = await proc({ preview: true });
const side = { kind: "emu", request: async ([cmd, args]) => { const r = W.edServe(emu.ex, [cmd, ...args]); emu.run(1280); return r; }, pm: async (op, n, name) => W.pmServe(emu.ex, { pm: op, n, name }) };
const previews = [];
/* the seeds: a fixed series (mulberry32) */
const series = (seed) => { let a = seed >>> 0; return () => { a = (a + 0x6D2B79F5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; };
const env = { ask: (m) => emu.ask(m), preview: async () => ({ analyser: null, ask: (m) => { previews.push(m); return prev.ask(m); } }), edSide: () => side, random: series(20261130) };
const { mountFunc } = await import("./func-ui.js");
let root = new El("details"), F = mountFunc(root, env), S = F.state;
const idle = async () => { await sleep(20); for (let k = 0; k < 6000 && S.busy; k++) await sleep(5); await sleep(260); };
const q = (a, v) => root.querySelector(v == null ? `[${a}]` : `[${a}="${v}"]`);
const press = async (a, v) => { const b = q(a, v); assert(b, `no [${a}="${v}"]`); b.click(); await idle(); };
const slide = async (lab, v) => { const r = q("data-range", lab); assert(r, `no range ${lab}`); r.value = v; r.dispatch("input"); r.dispatch("change"); await idle(); };
const tab = (k) => press("data-tab", k);
const cur = () => F.cur();
const text = () => G.textOf(cur());
const parts = async () => (await emu.ask({ type: "gen-parts" }));
const real = (t) => W.checkFormula(emu.ex, t);
const takes = (eng, t) => G.refusal(eng, t, real(t)) === "";
const sheetOpen = () => !!S.sheetOpen;
const chooseTrack = async (i) => { await press("data-act", "dest"); await press("data-track", String(i)); };
const confirm = async (which = "full") => { if (sheetOpen()) await press("data-choice", which); };
const SECS = ["timbre", "ritmo", "melodia", "armonia"];
const J = (x) => JSON.stringify(x);

F.attach(); await idle();
check(`attach: the project's six parts (${S.parts.map((t) => t.engineName).join(" ")}), the tempo ${S.bpm}`, S.parts.length === 6 && S.parts.every((t) => t.engineName));

// 1: every tab generates; its text compiles in the firmware, within its limit, of its kind
for (const [k] of G.TABS) {
  await tab(k);
  const seen = new Set();
  let ok = true;
  for (let n = 0; n < 6; n++) {
    await press("data-act", "gen"); seen.add(text());
    if (G.ENGINES[k].limit) ok = ok && takes(k, text()) && !cur().bad;
    else {
      const kn = G.ENGINES[k].knobs(cur());
      ok = ok && (k === "WAVE" ? kn.e.every((v, i) => v >= 0 && v <= (i === 2 ? 9 : 127)) && kn.e[0] < 16 && kn.e[4] < 16 && cur().terms.find((t) => t.slot === "A").d === `a=${G.WAVE_BANK[kn.e[0]]}`
        : kn.arr.length === 31 && kn.arr[0] < 16 && kn.arr[1] < 16 && kn.arr.every((v) => v >= 0 && v <= 127));
    }
  }
  check(`GENERAR on ${k}: ${seen.size} different, each ${G.ENGINES[k].limit ? "taken by the firmware as " + k + " within " + G.ENGINES[k].limit : "knobs in range"} ("${text().slice(0, 40)}…")`, ok && seen.size >= 5 && S.eng === k);
}

// 2: the generators over many seeds and CAOS, through the firmware's compiler: GENERAR's candidates, the dice, VARIAR, MORPH
{
  let n = 0, ok = 0, bad = "", maxIns = 0, maxLen = 0;
  let P = { ...G.funcDefaults(), caos: 0 }, prevP = null;
  for (let seed = 1; seed <= (QUICK ? 40 : 120); seed++) {
    P.caos = (seed * 37) % 101;
    const b = GEN.generateFunc(P, seed * 7919 + 13, seed % 3 ? SECS : [SECS[seed % 4]], [], 12);
    const outs = [b.P, GEN.varyFunc(b.P, (seed % 5) / 4, seed), ...(prevP ? [GEN.morphFunc(prevP, b.P, (seed % 7) / 6)] : [])];
    for (const Q of outs) {
      const f = GEN.fitFunc(Q), t = f.text, c = FVM.compile(t);
      n++; maxIns = Math.max(maxIns, c.n); maxLen = Math.max(maxLen, t.length);
      if (takes("FUNC", t) && !c.rc) ok++; else if (!bad) bad = t;
    }
    prevP = b.P; P = b.P;
  }
  check(`FUNC: ${ok} of ${n} programs (GENERAR, dice, VARIAR, MORPH) taken by the firmware (≤ ${maxIns} instr., ≤ ${maxLen} car.)${bad ? " (" + bad.slice(0, 40) + ")" : ""}`, ok === n && maxIns <= 64 && maxLen <= 255);
  for (const eng of ["BYTE", "FLOAT"]) {
    let n2 = 0, ok2 = 0, bad2 = "", prevG = null;
    const fams = G.FAMS[eng].map((f) => f[0]);
    for (let seed = 1; seed <= (QUICK ? 80 : 300); seed++) {
      const Pm = { fams: seed % 4 ? fams : [fams[seed % fams.length]], caos: (seed * 29) % 101, bank: true };
      const g = GEN.genMath(eng, Pm, seed * 104729 + 7);
      const outs = [g.text, GEN.join(GEN.mathSegs(eng, g.terms.map((t) => ({ ...t, d: GEN.varyMathText(t.d, (seed % 5) / 4, seed) }))))];
      if (prevG) outs.push(GEN.morphMath(eng, prevG, g, (seed % 9) / 8, 63).text);
      for (const t of outs) {
        if (t === outs[1] && (FVM.compile(t).rc || t.length > 63)) continue;   // (a raw nudge VARIAR throws away: it keeps only one that compiles within 63)
        n2++; if (takes(eng, t)) ok2++; else if (!bad2) bad2 = `${G.refusal(eng, t, real(t))} ${t}`;
      }
      prevG = g;
    }
    check(`${eng}: ${ok2} of ${n2} formulas (families, VARIAR's nudges, MORPH) taken by the firmware as MATH USER ${eng}, ≤ 63${bad2 ? " (" + bad2.slice(0, 50) + ")" : ""}`, ok2 === n2);
  }
}

// 3: FUNC's dice and locks
await tab("FUNC");
for (const sec of SECS) {
  const A = cur().params;
  let changed = false, others = true;
  for (let k = 0; k < 4 && !changed; k++) {
    await press("data-dice", sec);
    const B = cur().params;
    changed = J(A[sec]) !== J(B[sec]);
    others = SECS.filter((x) => x !== sec).every((x) => J(A[x]) === J(B[x])) && A.caos === B.caos && A.bpm === B.bpm && A.root === B.root;
    if (!others) break;
  }
  check(`the die of ${sec.toUpperCase()} changes ${sec} and nothing else`, changed && others);
}
{
  const diffs = (A, B) => { const d = []; for (const x of SECS) { if (x === "timbre") { for (const p of Object.keys(A.timbre)) for (const k of Object.keys(A.timbre[p])) if (A.timbre[p][k] !== B.timbre[p][k]) d.push(`timbre.${p}.${k}`); } else for (const k of Object.keys(A[x])) if (A[x][k] !== B[x][k]) d.push(`${x}.${k}`); } return d; };
  let ok = true; const seen = [];
  for (const [key, want] of [["melodia:escala", "melodia.escala"], ["ritmo:kick", "ritmo.kick"], ["armonia:prog", "armonia.prog"]]) {
    const A = G.clone(cur().params); await press("data-rowdie", key); const d = diffs(A, cur().params); seen.push(d.join(",") || "none");
    ok = ok && d.length === 1 && d[0] === want;
  }
  await press("data-part", "lead"); { const A = G.clone(cur().params); await press("data-rowdie", "timbre:tim"); const d = diffs(A, cur().params); seen.push(d.join(",")); ok = ok && d.length === 1 && d[0] === "timbre.lead.tim"; }
  check(`a row's die changes only its row (${seen.join(" · ")})`, ok);
}
{
  await press("data-lock", "ritmo"); await press("data-lock", "armonia");
  const A = G.clone(cur().params); let held = true, moved = 0;
  for (let k = 0; k < 4; k++) { await press("data-act", "gen"); const B = cur().params; held = held && J(A.ritmo) === J(B.ritmo) && J(A.armonia) === J(B.armonia); if (J(A.melodia) !== J(B.melodia) || J(A.timbre) !== J(B.timbre)) moved++; }
  check(`FIJAR RITMO and ARMONÍA: four GENERAR later both the same, the rest moved (${moved} of 4)`, held && moved >= 3);
  check(`a locked section's die is off (RITMO: ${q("data-dice", "ritmo").disabled})`, q("data-dice", "ritmo").disabled && !q("data-dice", "melodia").disabled);
  await press("data-lock", "ritmo"); await press("data-lock", "armonia");
  await press("data-part", "bajo"); await press("data-partlock", "bajo");
  const bajo = J(cur().params.timbre.bajo); let same = true;
  for (let k = 0; k < 3; k++) { await press("data-act", "gen"); same = same && J(cur().params.timbre.bajo) === bajo; }
  const v0 = cur(); S.vary = 100; await press("data-act", "vary"); same = same && J(cur().params.timbre.bajo) === bajo;
  check(`FIJAR PARTE (BAJO) holds through three GENERAR and a VARIAR 100 %; its term shows FIJO`, same && cur().params.partLocks.bajo && (!cur().terms.find((t) => t.slot === "bajo") || cur().terms.find((t) => t.slot === "bajo").locked) && v0 !== cur());
  await press("data-partlock", "bajo");
  /* a part's term FIJAR (the term card) is the part's lock; a definition's is its section's */
  const voz = cur().terms.find((t) => t.kind === "voz"), def = cur().terms.find((t) => t.kind === "def" && t.sec !== "timbre");
  q("data-slot", voz.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
  q("data-slot", def.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
  check(`FIJAR on the term ${voz.name} locks the part, on ${def.name} its section (${def.sec})`, !!cur().params.partLocks[voz.slot] && !!cur().params.locks[def.sec]);
  q("data-slot", voz.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
  q("data-slot", def.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
  check(`.. and FIJAR again lets both go`, !cur().params.partLocks[voz.slot] && !cur().params.locks[def.sec]);
}

// 4: VARIAR (FUNC and MATH)
{
  const rows = (a, b) => { let n = 0; for (const x of ["ritmo", "melodia", "armonia"]) for (const k of Object.keys(a[x])) n += a[x][k] !== b[x][k]; for (const p of Object.keys(a.timbre)) for (const k of Object.keys(a.timbre[p])) n += a.timbre[p][k] !== b.timbre[p][k]; return n; };
  await press("data-act", "gen");
  const base = cur(), hh = S.hist.FUNC, out = {};
  let comp = true;
  for (const amt of [0, 10, 50, 100]) {
    let tot = 0;
    for (let i = 0; i < 6; i++) { hh.i = hh.list.indexOf(base); S.vary = amt; await press("data-act", "vary"); tot += rows(base.params, cur().params); comp = comp && takes("FUNC", text()); }
    out[amt] = +(tot / 6).toFixed(1);
  }
  check(`VARIAR FUNC: rows changed at 0/10/50/100 %: ${out[0]}/${out[10]}/${out[50]}/${out[100]}; all taken by the firmware`, out[0] === 0 && out[10] < out[50] && out[50] < out[100] && comp);
  S.vary = 30;
  for (const eng of ["BYTE", "FLOAT"]) {
    await tab(eng); await press("data-act", "gen");
    const t0 = text(); let ok = true, moved = 0;
    for (let i = 0; i < 5; i++) { S.hist[eng].i = S.hist[eng].list.length - 1 - i * 0; S.vary = 50; await press("data-act", "vary"); ok = ok && takes(eng, text()); if (text() !== t0) moved++; }
    check(`VARIAR ${eng} 50 %: ${moved} of 5 moved, each taken by the firmware ("${text().slice(0, 40)}")`, ok && moved >= 4);
  }
}

// 5: MORPH (0 % A, 100 % B, the middle compiles)
{
  await tab("FUNC");
  const M = F.morphOf("FUNC");
  const res = {};
  for (const m of [0, .5, 1]) { await F.morphAt(m); await idle(); res[m] = { P: G.clone(cur().params), t: text() }; }
  const eqSec = (P, Q) => SECS.every((x) => J(P[x]) === J(Q[x]));
  check(`MORPH FUNC: 0 % is A, 100 % is B, 50 % taken by the firmware and in between`, eqSec(res[0].P, M.A.params) && eqSec(res[1].P, M.B.params) && takes("FUNC", res[.5].t)
    && !eqSec(res[.5].P, M.A.params) && !eqSec(res[.5].P, M.B.params) && res[0].t === G.textOf(M.A) && res[1].t === G.textOf(M.B));
  for (const eng of ["BYTE", "FLOAT"]) {
    await tab(eng);
    const Mm = F.morphOf(eng), out = [];
    for (const m of [0, .25, .5, .75, 1]) { await F.morphAt(m); await idle(); out.push(text()); }
    check(`MORPH ${eng}: 0 % is A ("${G.textOf(Mm.A).slice(0, 24)}…"), 100 % is B, the middle three taken (≤ 63)`, out[0] === G.textOf(Mm.A) && out[4] === G.textOf(Mm.B) && out.every((t) => takes(eng, t)));
  }
  /* A ← ESTA takes the one playing */
  await press("data-act", "gen"); await press("data-morph", "B");
  check(`MORPH: B ← ESTA takes the one playing`, G.textOf(F.morphOf("FLOAT").B) === text());
}

// 6: MATH families
for (const eng of ["BYTE", "FLOAT"]) {
  await tab(eng);
  const all = G.FAMS[eng].map((f) => f[0]);
  check(`${eng}: ${all.length} families (${all.join(" ")})`, all.length === (eng === "BYTE" ? 7 : 8));
  const want = all[2];
  for (const f of all) if (f !== want && cur().params.fams.includes(f)) await press("data-fam", f);
  const got = [];
  for (let k = 0; k < 4; k++) { await press("data-act", "gen"); got.push(cur().fam); }
  check(`${eng}: only ${want} marked, four GENERAR all ${want} (${got.join(" ")})`, got.every((f) => f === want) && cur().params.fams.length === 1);
  for (const f of all) if (!cur().params.fams.includes(f)) await press("data-fam", f);
  const f0 = cur().fam; await press("data-dice", "other");
  const f1 = cur().fam; await press("data-dice", "same");
  check(`${eng}: OTRA FAMILIA moves (${f0} → ${f1}), OTRA ASÍ keeps it (${cur().fam})`, f1 !== f0 && cur().fam === f1 && cur().params.fams.length === all.length);
  await press("data-lock", "familia");
  const fl = cur().fam, kept = [];
  for (let k = 0; k < 3; k++) { await press("data-act", "gen"); kept.push(cur().fam); }
  check(`${eng}: FIJAR the family, three GENERAR all ${fl} (${kept.join(" ")})`, kept.every((f) => f === fl));
  await press("data-lock", "familia");
}

// 7: FUNC's budget: tiers, not parts left out
{
  let want = 0, dropped = 0, deg = 0, progs = 0;
  const N = QUICK ? 40 : 200, r = series(777);
  for (let i = 0; i < N; i++) {
    const P = G.funcDefaults(); P.caos = Math.floor(r() * 101);
    const b = GEN.generateFuncNovel(P, Math.floor(r() * 1e9), SECS, [], []);
    want += GEN.PARTS.filter(([p]) => b.P.timbre[p].on).length; dropped += b.f.dropped.length; if (b.f.dropped.length) progs++; if (b.f.steps) deg++;
  }
  const rate = dropped / want;
  check(`FUNC budget over ${N} GENERAR: ${(rate * 100).toFixed(2)} % of ${want} parts left out (${progs} programs), ${deg} went down a tier`, rate < .02);
}

// 8: "10 seguidos", the panel's own, ten runs a engine: all 45 pairs at 0.20 or more in at least 9 of 10
for (const eng of ["FUNC", "BYTE", "FLOAT"]) {
  await tab(eng);
  if (eng === "FUNC") { await slide("CAOS", 30); }
  const runs = QUICK ? 3 : 10, mins = [];
  for (let k = 0; k < runs; k++) {
    S.recent[eng] = []; S.recentF[eng] = [];
    const box = await F.tenInARow();
    const pairs = []; for (let i = 0; i < 10; i++) for (let j = i + 1; j < 10; j++) pairs.push(box.D[i][j]);
    mins.push(Math.min(...pairs));
  }
  const good = mins.filter((m) => m >= .2).length;
  check(`"10 seguidos" ${eng}: ${good} of ${runs} runs all pairs ≥ 0.20 (closest pair per run: ${mins.map((m) => m.toFixed(2)).join(" ")})`, good >= Math.ceil(runs * .9));
  check(`.. its verdict drawn (${q("data-verdict") && q("data-verdict").getAttribute("data-verdict")})`, !!q("data-verdict"));
}

// 9: OTRO, FIJAR on MATH terms and WAVE; a FUNC definition's MUTE refused
await tab("BYTE"); await press("data-act", "gen");
{
  const v = cur().terms.find((t) => t.kind === "voz");
  q("data-slot", v.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
  for (let n = 0; n < 3; n++) await press("data-act", "gen");
  const v2 = cur().terms.find((t) => t.slot === v.slot);
  check(`BYTE: ${v.name} fijado, three GENERAR later the same ("${v2 && v2.d}") and still fijo`, v2 && v2.d === v.d && v2.locked && text().includes(v.d));
  q("data-slot", v.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
  let other = null;
  for (let k = 0; k < 6 && !other; k++) { await press("data-act", "gen"); other = cur().terms.find((t) => t.slot !== v.slot && !t.locked && cur().terms.length > 1); }
  if (other) {
    const before = cur().terms.filter((t) => t.slot !== other.slot).map((t) => t.d).join("|");
    q("data-slot", other.slot).querySelector("[data-term=\"other\"]").click(); await idle();
    check(`BYTE: OTRO on ${other.name} keeps the others (${other.d} → ${(cur().terms.find((t) => t.slot === other.slot) || {}).d})`, cur().terms.filter((t) => t.slot !== other.slot).map((t) => t.d).join("|") === before && takes("BYTE", text()));
  } else check("BYTE: OTRO (no formula of two terms in six)", false);
}
await tab("WAVE");
{
  const A = cur().params.cfg.A;
  q("data-slot", "A").querySelector("[data-term=\"lock\"]").click(); await idle();
  for (let n = 0; n < 4; n++) await press("data-act", "gen");
  check(`WAVE: TABLA A fijada (${G.WAVE_NAMES[A]}) survives four GENERAR`, cur().params.cfg.A === A && cur().terms.find((t) => t.slot === "A").locked);
}
await tab("FUNC");
{
  const def = cur().terms.find((t) => t.kind === "def");
  q("data-slot", def.slot).querySelector("[data-term=\"mute\"]").click(); await idle();
  check(`FUNC: ${def.name} (a definition) has no MUTE or SOLO`, q("data-slot", def.slot).querySelector("[data-term=\"mute\"]").disabled && q("data-slot", def.slot).querySelector("[data-term=\"solo\"]").disabled && !(S.ms.FUNC[def.slot] || {}).mute);
}

// 10: the history; favorites; both kept after a reload
await tab("FLOAT");
await press("data-act", "gen"); const t1 = text(), id1 = cur().id;
await press("data-act", "gen"); const t2 = text();
await press("data-act", "back");
check(`history: back gives the one before ("${text().slice(0, 30)}")`, cur().id === id1 && text() === t1);
await press("data-act", "fwd");
check(`history: forward again ("${text().slice(0, 30)}")`, text() === t2);
await press("data-act", "star");
check(`★: a favorite of FLOAT listed (${root.querySelectorAll("[data-fav]").length})`, root.querySelectorAll("[data-fav]").length >= 1);
await tab("FUNC"); await press("data-act", "star"); await tab("FLOAT");
await sleep(300);
{
  const r2 = new El("details"), F2 = mountFunc(r2, { ...env, random: series(1) });
  check(`a reload (localStorage): the tab, the history (${F2.state.hist.FLOAT.list.length}, FUNC ${F2.state.hist.FUNC.list.length}) and the favorites (${F2.state.favs.length}) come back`,
    F2.state.eng === "FLOAT" && F2.state.hist.FLOAT.list.length === S.hist.FLOAT.list.length && F2.state.hist.FUNC.list.length === S.hist.FUNC.list.length && F2.state.favs.length === S.favs.length && G.textOf(F2.cur()) === t2
    && G.textOf(F2.state.hist.FUNC.list[F2.state.hist.FUNC.i]) === G.textOf(S.hist.FUNC.list[S.hist.FUNC.i]));
  /* a broken store (or none that can be read): the panel opens with its examples */
  store.set("jiant-byte-gen-v2", "{not json");
  const r3 = new El("details"), F3 = mountFunc(r3, { ...env, random: series(2) });
  check(`a broken localStorage: the panel opens anyway (${F3.state.eng}, "${G.textOf(F3.cur()).slice(0, 30)}…")`, !!G.textOf(F3.cur()));
  const saved = globalThis.localStorage; globalThis.localStorage = { getItem() { throw new Error("blocked"); }, setItem() { throw new Error("blocked"); } };
  let okNo = true; try { const r4 = new El("details"); mountFunc(r4, { ...env, random: series(3) }); } catch (_) { okNo = false; }
  globalThis.localStorage = saved;
  check(`no localStorage at all (it throws): the panel opens anyway`, okNo);
  /* v1's store: its WAVE and DRUM-W come back, its FUNC / BYTE / FLOAT (another generator's) do not */
  store.delete("jiant-byte-gen-v2");
  store.set("jiant-byte-gen-v1", JSON.stringify({ hist: { WAVE: S.hist.WAVE, FUNC: { list: [{ eng: "FUNC", terms: [], params: { style: "GROOVE" } }], i: 0 } }, favs: [], eng: "WAVE" }));
  const r5 = new El("details"), F5 = mountFunc(r5, { ...env, random: series(4) });
  check(`the v1 store: WAVE's history comes back (${F5.state.hist.WAVE.list.length}), v1's FUNC does not (the example instead)`, F5.state.hist.WAVE.list.length === S.hist.WAVE.list.length && !!F5.state.hist.FUNC.list[0].params.timbre);
  store.delete("jiant-byte-gen-v1");
  await sleep(300);
}

// 11: APLICAR lands on the right engine and mode
const applyTo = async (k, track) => { await tab(k); await chooseTrack(track); await press("data-act", "apply"); await confirm(); return (await parts()).tracks[track]; };
await tab("FUNC"); await press("data-opt", "RUN al aplicar:2"); await press("data-opt", "TÓNICA (la tecla n):3");
let p = await applyTo("FUNC", 4);
const e0 = emu.ex.web_p_e0();
check(`FUNC → T5: ${p.engineName} ${p.detail}, ROOT ${emu.ex.web_trk_param(4, e0 + 6, 0, 0)}, the text the generated one`, p.kind === 1 && p.run === 2 && /CUSTOM/.test(p.detail) && emu.ex.web_trk_param(4, e0 + 6, 0, 0) === 3 && p.text === G.textOf(cur()));
p = await applyTo("BYTE", 4);
check(`BYTE → T5 (was FUNC): MATH ${p.kindName}, its text "${p.text}"`, p.engineName === "MATH" && p.kind === 4 && !p.float && p.text === text());
p = await applyTo("FLOAT", 3);
check(`FLOAT → T4: MATH ${p.kindName} (${p.detail})`, p.engineName === "MATH" && p.kind === 4 && p.float === 1 && p.text === text());
await tab("WAVE"); await press("data-opt", "VELOCIDAD:0.5");
p = await applyTo("WAVE", 3);
{
  const k = G.ENGINES.WAVE.knobs(cur()), got = [0, 1, 2, 3, 4, 5, 6, 7].map((i) => emu.ex.web_trk_param(3, e0 + i, 0, 0));
  check(`WAVE → T4 (was MATH): ${p.engineName} ${p.detail}, its eight knobs ${got.join(",")}, LFO → SHP ${emu.ex.web_trk_param(3, 15, 0, 0)} at RATE ${emu.ex.web_trk_param(3, 9, 0, 0)}`,
    p.engineName === "WAVE" && got.join() === k.e.join() && emu.ex.web_trk_param(3, 15, 0, 0) === cur().params.cfg.depth && emu.ex.web_trk_param(3, 9, 0, 0) === G.lfoVal(.5));
}
await tab("DRUM"); await press("data-pad", "CH"); await press("data-act", "gen");
p = await applyTo("DRUM", 2);
{
  const k = G.ENGINES.DRUM.knobs(cur()), kit = (await parts()).kit[3];
  check(`DRUM-W pad CH → T3: ${p.engineName}, the kit's pad 4 is the generated one`, p.engineName === "DRUM-W" && kit.join() === k.arr.join());
}
await tab("BYTE");
{
  emu.ex.web_fvm_bank(0, 5);
  const b = new Uint8Array(emu.ex.memory.buffer, emu.ex.web_func_buffer(), 256); let bank = ""; for (let i = 0; b[i]; i++) bank += String.fromCharCode(b[i]);
  await press("data-act", "edit"); q("data-edit").value = bank; await press("data-act", "use");
  check(`EDITAR: a hand-typed bank formula is one term "A MANO"`, cur().hand && cur().terms.length === 1 && text() === bank);
  p = await applyTo("BYTE", 5);
  check(`.. APLICAR → T6 plays it in its bank mode: MATH ${p.detail}`, p.kind === 2 && p.bank === 5);
  await chooseTrack(4); await press("data-act", "read");
  check(`LEER T5: the BYTE formula applied there, by hand ("${text().slice(0, 30)}")`, cur().hand && text() === (await parts()).tracks[4].text);
  await press("data-act", "gen");
  check(`GENERAR after a hand one: the generator again (${cur().fam})`, !cur().hand && !!cur().fam && takes("BYTE", text()));
}

// (v1.1b12) FUNC's library beside EDITAR's text: its 37 calls listed (B2: y tw fb lg lz ca; dk; SWARM: bt bn bh), a click writes the name and ( at the cursor, a
// program using them compiled by the firmware and taken by hand
await tab("FUNC");
{
  await press("data-act", "edit");
  const ta = q("data-edit"), calls = root.querySelectorAll("[data-call]");
  ta.value = "func{return *.5;}"; ta.selectionStart = ta.selectionEnd = 12;
  q("data-call", "sw").click(); await idle();
  check(`EDITAR FUNC: the library listed (${calls.length} calls), a click writes "sw(" at the cursor (${ta.value})`, calls.length === 37 && ta.value === "func{return sw(*.5;}");
  const on = q("data-bt-sim"), hand = q("data-bt-hand"), info = q("data-bt-info");
  on.checked = true; on.onchange(); await sleep(300);
  const t1 = info.textContent;
  hand.value = "100"; hand.oninput(); await sleep(300);
  const t2 = info.textContent;
  on.checked = false; on.onchange(); await sleep(300);
  check(`EDITAR FUNC: the simulated Bluetooth swarm on (${t1}), the hand holding the first near (${t2}), off (${info.textContent})`,
    /^[23] cerca/.test(t1) && /100 % \(mano\)/.test(t2) && /apagado/.test(info.textContent));
  ta.value = "func{let z=ag(0x8888,4);return rf(sw(n+sx(\"0c07\",P*2)),900,.8)*du(z,4,3)*.5;}"; await press("data-act", "use");
  check(`.. a program with the library's calls compiles in the firmware and is taken by hand`, cur().hand && text().startsWith("func{let z=ag("));
}

// 12: SOLO / MUTE: ESCUCHAR plays the firmware, the terms that sound; "aplicar lo que suena"
await tab("FUNC");
{
  let k = 0; while (cur().terms.filter((t) => t.kind === "voz").length < 2 && k++ < 8) await press("data-act", "gen");
  await press("data-act", "play");
  check(`ESCUCHAR FUNC: the preview instance plays the program (level ${prev.level(22050).toFixed(4)})`, S.playing && prev.level(22050) > 0.001 && previews.some((m) => m.type === "gen-preview" && m.text === text() && m.mode === "FUNC"));
  const vs = cur().terms.filter((t) => t.kind === "voz");
  q("data-slot", vs[0].slot).querySelector("[data-term=\"solo\"]").click(); await idle(); await sleep(200);
  const heard = G.textOf(cur(), G.actFn(cur().terms, S.ms.FUNC)), last = previews.filter((m) => m.type === "gen-preview" && m.text).pop();
  check(`SOLO ${vs[0].name}: ESCUCHAR plays the program with that part alone (${heard.length} car.), the firmware takes it`, last && last.text === heard && !heard.includes(vs[1].d) && takes("FUNC", heard));
  q("data-slot", vs[0].slot).querySelector("[data-term=\"solo\"]").click(); await idle();
  q("data-slot", vs[1].slot).querySelector("[data-term=\"mute\"]").click(); await idle(); await sleep(200);
  const heard2 = G.textOf(cur(), G.actFn(cur().terms, S.ms.FUNC)), last2 = previews.filter((m) => m.type === "gen-preview" && m.text).pop();
  check(`MUTE ${vs[1].name}: ESCUCHAR plays the others`, last2 && last2.text === heard2 && !heard2.includes(vs[1].d) && heard2.includes(vs[0].d));
  q("data-slot", vs[1].slot).querySelector("[data-term=\"mute\"]").click(); await idle();
}
await tab("BYTE");
{
  let k = 0; await press("data-act", "gen"); while (cur().terms.filter((t) => t.kind === "voz").length < 2 && k++ < 10) await press("data-act", "gen");
  const vs = cur().terms.filter((t) => t.kind === "voz");
  q("data-slot", vs[0].slot).querySelector("[data-term=\"solo\"]").click(); await idle(); await sleep(200);
  const heard = G.textOf(cur(), G.actFn(cur().terms, S.ms.BYTE)), last = previews.filter((m) => m.type === "gen-preview" && m.text).pop();
  check(`SOLO ${vs[0].name} (BYTE): ESCUCHAR plays "${last && last.text}"`, last && last.text === heard && heard.includes(vs[0].d) && (vs.length < 2 || !heard.includes(vs[1].d)));
  await chooseTrack(4); await press("data-act", "apply");
  check(`APLICAR with a SOLO: asks "lo que suena" or the whole formula`, sheetOpen() && !!q("data-choice", "heard") && !!q("data-choice", "full"));
  await press("data-choice", "heard"); p = (await parts()).tracks[4];
  check(`.. "lo que suena" → T5 is the soloed text`, p.text === heard);
  q("data-slot", vs[0].slot).querySelector("[data-term=\"solo\"]").click(); await idle();
}
await tab("WAVE");
q("data-slot", "B").querySelector("[data-term=\"mute\"]").click(); await idle(); await sleep(200);
{
  const lw = previews.filter((m) => m.type === "gen-preview" && m.knobs && m.knobs.engine === 13).pop();
  check(`WAVE MUTE B: the preview's knobs MIX 0 (${lw && lw.knobs.e[5]}), heard (${prev.level(22050).toFixed(4)})`, lw && lw.knobs.e[5] === 0 && prev.level(22050) > 0.001);
}
q("data-slot", "B").querySelector("[data-term=\"mute\"]").click(); await idle();
await tab("DRUM"); await sleep(300);
check(`DRUM-W: ESCUCHAR plays the pad in its pattern (${prev.level(44100).toFixed(4)})`, prev.level(44100) > 0.0005);
await press("data-act", "play");
check(`PARAR: the preview silent`, !S.playing && prev.level(4410) === 0);

// 13: ENVIAR: off on DRUM-W; formula-dev.js over the protocol (the emulator's side as the device)
check(`ENVIAR is off on DRUM-W, saying why ("${q("data-act", "send").getAttribute("title")}")`, q("data-act", "send").disabled && /USB/.test(q("data-act", "send").getAttribute("title")));
{
  const k = G.ENGINES.WAVE.knobs(S.hist.WAVE.list[S.hist.WAVE.i]);
  await D.applyKnobsOnDevice(side, 0, k);
  const got = [0, 1, 2, 3, 4, 5, 6, 7].map((i) => emu.ex.web_trk_param(0, e0 + i, 0, 0));
  check(`formula-dev applyKnobsOnDevice: T1 ${W.engineName(emu.ex.web_trk_engine(0, -1))}, its knobs over TRACK_PARAM ${got.join(",")}`, W.engineName(emu.ex.web_trk_engine(0, -1)) === "WAVE" && got.join() === k.e.join());
  const ft = G.textOf(S.hist.FUNC.list[S.hist.FUNC.i]);
  await D.applyOnDevice(side, 1, ft, 1, { root: -2 });
  check(`formula-dev applyOnDevice FUNC (a v2 program) with ROOT -2: T2 FUNC, ROOT ${emu.ex.web_trk_param(1, e0 + 6, 0, 0)}`, emu.ex.web_trk_param(1, e0 + 6, 0, 0) === -2 && W.formulaOf(emu.ex, 1).text === ft);
  const bt = G.textOf(S.hist.BYTE.list[S.hist.BYTE.i]);
  await D.applyOnDevice(side, 2, bt, 0, {});
  check(`formula-dev applyOnDevice BYTE (a v2 family): T3 MATH USER "${W.formulaOf(emu.ex, 2).text}"`, W.formulaOf(emu.ex, 2).text === bt);
  let refused = false; try { await D.applyKnobsOnDevice(side, 2, G.ENGINES.DRUM.knobs(cur())); } catch (_) { refused = true; }
  check(`formula-dev refuses DRUM-W's kit (no command reaches it)`, refused);
}

// 14: GUARDAR: WAVE into a user preset, FUNC into the project
await tab("WAVE"); await chooseTrack(3); await press("data-act", "save");
q("data-name").value = "GEN TEST"; await press("data-slot-n", "30"); await press("data-choice", "save");
{
  const a = W.edServe(emu.ex, [16, 30, 1]), z = a.indexOf(0, 5), nm = String.fromCharCode(...a.slice(5, z));
  check(`GUARDAR WAVE → user preset U31 "${nm}" (engine ${a[4]}): "${S.lastToast}"`, a[3] === 1 && nm === "GEN TEST" && a[4] === 13);
}
await tab("FUNC"); await press("data-act", "save");
check(`GUARDAR on FUNC: the project, with the caveat (presets keep no FUNC program)`, sheetOpen() && /proyecto/.test(root.all((c) => c.tagName === "H3")[0].textContent) && /FUNC: SAVE THE PROJECT/.test(root.all((c) => /gp-pan/.test(c.className))[0].textContent));
await press("data-choice", "save");
check(`.. saved: "${S.lastToast}"`, /Proyecto guardado/.test(S.lastToast));
check(`.. and T${S.track + 1} plays the program saved`, (await parts()).tracks[S.track].text === text());

check(`no errors or warnings logged by the panel (${warned.length})`, warned.length === 0);
console.log(fails ? `gen panel: ${fails} FAILED` : "gen panel: all passed");
process.exit(fails ? 1 : 0);
