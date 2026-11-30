// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// (generator panel) The formula generator (func-ui.js, gen-terms.js) on the firmware (felucca.wasm), its buttons pressed
// as a person presses them:
//   node web/emu/func_panel_test.mjs build/emu/felucca.wasm
// No browser: a DOM just big enough for the panel (elements, attributes, events), the worklet's processor behind a fake
// port (as formula_test.mjs), a second one as the preview's, the editor protocol's side on the first (presets, projects).
//   - every tab generates; every text (FUNC, BYTE, FLOAT, over many seeds and settings) compiles in the firmware's fvm,
//     within its limit (255 / 63) and of its kind; WAVE / DRUM-W knobs in their ranges, their tables WAVE_BANK's
//   - APLICAR lands on the right engine and mode: FUNC CUSTOM with RUN and ROOT, MATH USER (INT / FIX) with the text,
//     WAVE's eight knobs and the LFO on SHP, DRUM-W's pad in the kit; a bank formula typed by hand to its bank mode
//   - a term FIJADO survives GENERAR (BYTE, FUNC, WAVE); OTRO changes only its term
//   - the history goes back and forward; a favorite and the history come back after a reload (localStorage)
//   - SOLO / MUTE: what ESCUCHAR plays and "aplicar lo que suena" are the terms that sound; ESCUCHAR is heard
//   - ENVIAR: off on DRUM-W; formula-dev.js sends WAVE's knobs and FUNC's ROOT over the protocol (the emulator's side)
//   - GUARDAR: WAVE into a user preset (UP_LIST shows it), FUNC into the project
import fs from "fs";
import assert from "assert/strict";

const WASM = process.argv[2] || "build/emu/felucca.wasm";
let fails = 0;
const check = (what, ok) => { console.log(`gen panel: ${what.padEnd(96)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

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
globalThis.document = { createElement: (t) => new El(t), getElementById: () => null, head: new El("head"), activeElement: null };
globalThis.requestAnimationFrame = () => 0; globalThis.cancelAnimationFrame = () => {};

// ------------------------------------------------------------------ the emulator behind the panel's env
let Proc = null;
globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => this.out.push(m), onmessage: null }; this.out = []; } };
globalThis.registerProcessor = (name, cls) => { if (name === "felucca") Proc = cls; };
globalThis.currentTime = 0;
const W = await import("./worklet.js");
const G = await import("./gen-terms.js");
const D = await import("./formula-dev.js");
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
const env = { ask: (m) => emu.ask(m), preview: async () => ({ analyser: null, ask: (m) => { previews.push(m); return prev.ask(m); } }), edSide: () => side };
const { mountFunc } = await import("./func-ui.js");
let root = new El("details"), F = mountFunc(root, env), S = F.state;
const idle = async () => { await sleep(20); for (let k = 0; k < 800 && S.busy; k++) await sleep(5); await sleep(260); };
const q = (a, v) => root.querySelector(v == null ? `[${a}]` : `[${a}="${v}"]`);
const press = async (a, v) => { const b = q(a, v); assert(b, `no [${a}="${v}"]`); b.click(); await idle(); };
const tab = (k) => press("data-tab", k);
const cur = () => F.cur();
const text = () => G.textOf(cur());
const parts = async () => (await emu.ask({ type: "gen-parts" }));
const kindOf = async (s) => { const c = await emu.ask({ type: "formula-check", text: s }); return c.rc ? "" : c.func ? "FUNC" : c.float ? "FLOAT" : "BYTE"; };
const sheetOpen = () => !!S.sheetOpen;
const chooseTrack = async (i) => { await press("data-act", "dest"); await press("data-track", String(i)); };
const confirm = async (which = "full") => { if (sheetOpen()) await press("data-choice", which); };

F.attach(); await idle();
check(`attach: the project's six parts (${S.parts.map((t) => t.engineName).join(" ")}), the tempo ${S.bpm}`, S.parts.length === 6 && S.parts.every((t) => t.engineName));

// 1: every tab generates; its text compiles, within its limit, of its kind
for (const [k] of G.TABS) {
  await tab(k);
  const seen = new Set();
  let ok = true;
  for (let n = 0; n < 6; n++) {   // (six: FLOAT's defaults give two alike in four now and then)
    await press("data-act", "gen"); seen.add(text());
    if (G.ENGINES[k].limit) {
      const kk = await kindOf(text());
      ok = ok && kk === (k === "FUNC" ? "FUNC" : k) && text().length <= G.ENGINES[k].limit;
    } else {
      const kn = G.ENGINES[k].knobs(cur());
      ok = ok && (k === "WAVE" ? kn.e.every((v, i) => v >= 0 && v <= (i === 2 ? 9 : 127)) && kn.e[0] < 16 && kn.e[4] < 16 && cur().terms.find((t) => t.slot === "A").d === `a=${G.WAVE_BANK[kn.e[0]]}`
        : kn.arr.length === 31 && kn.arr[0] < 16 && kn.arr[1] < 16 && kn.arr.every((v) => v >= 0 && v <= 127));
    }
  }
  check(`GENERAR on ${k}: ${seen.size} different, each ${G.ENGINES[k].limit ? "compiles as " + k + " within " + G.ENGINES[k].limit : "knobs in range"} ("${text().slice(0, 44)}…")`, ok && seen.size >= 3 && S.eng === k);
}

// 2: the generators over many seeds and settings: every text compiles in the firmware's fvm
{
  const chk = (t) => W.checkFormula(emu.ex, t);
  for (const k of ["FUNC", "BYTE", "FLOAT"]) {
    let ok = 0, n = 0, bad = "";
    for (let seed = 1; seed <= 160; seed++) {
      const P = G.ENGINES[k].defaults();
      if (k === "FUNC") { P.style = G.FUNC_STYLE_NAMES[seed % 7]; P.len = [16, 32, 64][seed % 3]; P.scale = Object.keys(G.SCALES)[seed % 5]; P.root = seed % 12; for (const [p] of G.FUNC_PARTS) P.parts[p] = (seed >> G.FUNC_PARTS.findIndex(([x]) => x === p)) % 3 !== 0; }
      if (k === "BYTE") { P.size = 1 + seed % 4; P.chaos = seed % 4; P.rhythm = 9 + seed % 6; P.oct = [-1, 0, 1, 2][seed % 4]; if (seed % 5 === 0) P.ops = ["*", ">>", "&"]; if (seed % 7 === 0) P.ops = ["^", ">>"]; if (seed % 11 === 0) P.ops = ["+"]; }
      if (k === "FLOAT") { P.osc = 1 + seed % 3; P.fm = seed % 5; P.env = ["sostenida", "golpe", "crece", "pulso"][seed % 4]; P.envLen = 9 + seed % 6; P.scale = Object.keys(G.FLOAT_SCALES)[seed % 5]; P.lfo = ["ninguno", "fm", "vol"][seed % 3]; P.lfoRate = ["lento", "medio", "rápido"][seed % 3]; }
      const s = G.snapNew(k, seed * 7919 + 13, P);
      await G.fitSnap(s, chk);
      const t = G.textOf(s), c = chk(t), kind = c.rc ? "" : c.func ? "FUNC" : c.float ? "FLOAT" : "BYTE";
      n++;
      if (!c.rc && !s.bad && t.length <= G.ENGINES[k].limit && kind === k && s.terms.some((x) => x.kind === "voz")) ok++; else if (!bad) bad = `${t} ${c.error}`;
    }
    check(`${k}: ${ok} of ${n} generated texts compile in the fvm, within ${G.ENGINES[k].limit}, of their kind${bad ? " (" + bad.slice(0, 40) + ")" : ""}`, ok === n);
  }
}

// 3: FIJAR survives GENERAR; OTRO changes only its term
await tab("BYTE");
let mel = cur().terms.find((t) => t.slot === "mel");
q("data-slot", "mel").querySelector("[data-term=\"lock\"]").click(); await idle();
for (let n = 0; n < 3; n++) await press("data-act", "gen");
let mel2 = cur().terms.find((t) => t.slot === "mel");
check(`BYTE: MELODÍA fijada, three GENERAR later the same ("${mel2.d}") and still fija`, mel2.d === mel.d && mel2.locked && text().includes(mel.d));
const before = cur().terms.filter((t) => t.slot !== "bajo" && t.slot !== "mel").map((t) => t.d).join("|"), bajo = cur().terms.find((t) => t.slot === "bajo");
if (bajo) { q("data-slot", "bajo").querySelector("[data-term=\"other\"]").click(); await idle(); }
check(`BYTE: OTRO on BAJO keeps the others${bajo ? ` (${bajo.d} → ${(cur().terms.find((t) => t.slot === "bajo") || {}).d})` : " (no bajo)"}`, !bajo || cur().terms.filter((t) => t.slot !== "bajo" && t.slot !== "mel").map((t) => t.d).join("|") === before);
await tab("FUNC");
const bass = cur().terms.find((t) => t.slot === "bass" || t.slot === "kick");
q("data-slot", bass.slot).querySelector("[data-term=\"lock\"]").click(); await idle();
for (let n = 0; n < 3; n++) await press("data-act", "gen");
check(`FUNC: ${bass.name} fijado survives three GENERAR`, cur().terms.some((t) => t.slot === bass.slot && t.d === bass.d && t.locked));
await tab("WAVE");
const A = cur().params.cfg.A;
q("data-slot", "A").querySelector("[data-term=\"lock\"]").click(); await idle();
for (let n = 0; n < 4; n++) await press("data-act", "gen");
check(`WAVE: TABLA A fijada (${G.WAVE_NAMES[A]}) survives four GENERAR`, cur().params.cfg.A === A && cur().terms.find((t) => t.slot === "A").locked);

// 4: the history; favorites; both kept after a reload
await tab("FLOAT");
await press("data-act", "gen"); const t1 = text(), id1 = cur().id;
await press("data-act", "gen"); const t2 = text();
await press("data-act", "back");
check(`history: back gives the one before ("${text().slice(0, 30)}")`, cur().id === id1 && text() === t1);
await press("data-act", "fwd");
check(`history: forward again ("${text().slice(0, 30)}"), the position ${q("data-act", "back") && root.all((c) => /gp-pos/.test(c.className))[0].textContent}`, text() === t2);
await press("data-act", "star");
check(`★: a favorite of FLOAT listed (${root.querySelectorAll("[data-fav]").length})`, root.querySelectorAll("[data-fav]").length >= 1);
await sleep(300);
{
  const r2 = new El("details"), F2 = mountFunc(r2, env);
  check(`a reload (localStorage): the tab, the history (${F2.state.hist.FLOAT.list.length}) and the favorite come back`, F2.state.eng === "FLOAT" && F2.state.hist.FLOAT.list.length === S.hist.FLOAT.list.length && F2.state.favs.length === S.favs.length && G.textOf(F2.cur()) === t2);
}

// 5: APLICAR lands on the right engine and mode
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
}

// 6: SOLO / MUTE: ESCUCHAR plays the firmware, the terms that sound; "aplicar lo que suena"
await tab("BYTE"); await press("data-act", "gen");
await press("data-act", "play");
check(`ESCUCHAR: the preview instance plays the formula (level ${prev.level(22050).toFixed(4)})`, S.playing && prev.level(22050) > 0.001 && previews.some((m) => m.type === "gen-preview" && m.text === text()));
const voices = cur().terms.filter((t) => t.kind === "voz");
q("data-slot", voices[0].slot).querySelector("[data-term=\"solo\"]").click(); await idle(); await sleep(200);
const heard = G.textOf(cur(), G.actFn(cur().terms, S.ms.BYTE));
const lastPv = previews.filter((m) => m.type === "gen-preview" && m.text).pop();
check(`SOLO ${voices[0].name}: ESCUCHAR plays "${lastPv && lastPv.text}" (the soloed voice${voices.length > 1 ? ", not the others" : ""})`, lastPv && lastPv.text === heard && heard.includes(voices[0].d) && (voices.length < 2 || !heard.includes(voices[1].d)));
await chooseTrack(4); await press("data-act", "apply");
check(`APLICAR with a SOLO: asks "lo que suena" or the whole formula`, sheetOpen() && !!q("data-choice", "heard") && !!q("data-choice", "full"));
await press("data-choice", "heard"); p = (await parts()).tracks[4];
check(`.. "lo que suena" → T5 is the soloed text`, p.text === heard);
q("data-slot", voices[0].slot).querySelector("[data-term=\"solo\"]").click(); await idle();
await tab("WAVE");
q("data-slot", "B").querySelector("[data-term=\"mute\"]").click(); await idle(); await sleep(200);
const lw = previews.filter((m) => m.type === "gen-preview" && m.knobs && m.knobs.engine === 13).pop();
check(`WAVE MUTE B: the preview's knobs MIX 0 (${lw && lw.knobs.e[5]}), heard (${prev.level(22050).toFixed(4)})`, lw && lw.knobs.e[5] === 0 && prev.level(22050) > 0.001);
q("data-slot", "B").querySelector("[data-term=\"mute\"]").click(); await idle();
await tab("DRUM"); await sleep(300);
check(`DRUM-W: ESCUCHAR plays the pad in its pattern (${prev.level(44100).toFixed(4)})`, prev.level(44100) > 0.0005);
await press("data-act", "play");
check(`PARAR: the preview silent`, !S.playing && prev.level(4410) === 0);

// 7: ENVIAR: off on DRUM-W; formula-dev.js over the protocol (the emulator's side as the device)
check(`ENVIAR is off on DRUM-W, saying why ("${q("data-act", "send").getAttribute("title")}")`, q("data-act", "send").disabled && /USB/.test(q("data-act", "send").getAttribute("title")));
{
  const k = G.ENGINES.WAVE.knobs(S.hist.WAVE.list[S.hist.WAVE.i]);
  await D.applyKnobsOnDevice(side, 0, k);
  const got = [0, 1, 2, 3, 4, 5, 6, 7].map((i) => emu.ex.web_trk_param(0, e0 + i, 0, 0));
  check(`formula-dev applyKnobsOnDevice: T1 ${W.engineName(emu.ex.web_trk_engine(0, -1))}, its knobs over TRACK_PARAM ${got.join(",")}`, W.engineName(emu.ex.web_trk_engine(0, -1)) === "WAVE" && got.join() === k.e.join());
  const ft = G.textOf(S.hist.FUNC.list[S.hist.FUNC.i]);
  await D.applyOnDevice(side, 1, ft, 1, { root: -2 });
  check(`formula-dev applyOnDevice FUNC with ROOT -2: T2 FUNC, ROOT ${emu.ex.web_trk_param(1, e0 + 6, 0, 0)}`, emu.ex.web_trk_param(1, e0 + 6, 0, 0) === -2 && W.formulaOf(emu.ex, 1).text === ft);
  let refused = false; try { await D.applyKnobsOnDevice(side, 2, G.ENGINES.DRUM.knobs(cur())); } catch (_) { refused = true; }
  check(`formula-dev refuses DRUM-W's kit (no command reaches it)`, refused);
}

// 8: GUARDAR: WAVE into a user preset, FUNC into the project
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

console.log(fails ? `gen panel: ${fails} FAILED` : "gen panel: all passed");
process.exit(fails ? 1 : 0);
