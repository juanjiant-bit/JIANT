// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// (func panel) The FUNC panel itself (func-ui.js) on the firmware (felucca.wasm), its buttons pressed as a person
// presses them: the GENERATE tab the person chose is the one that makes, the one APPLY plays in and the one VARY
// stays in, whatever part is tapped.
//   node web/emu/func_panel_test.mjs build/emu/felucca.wasm
// No browser: a DOM just big enough for the panel (elements, attributes, events), the worklet's processor behind a
// fake port (as formula_test.mjs).
//   - a part tapped (a MATH BYTE one, T6 by default) keeps the tab (FLOAT stays FLOAT)
//   - NEXT on every tab makes the tab's kind: FUNC a func{}, BYTE a bytebeat, FLOAT a floatbeat, MATH (TONAL, the
//     default) MATH USER's generator's floatbeats, not the same as BYTE's
//   - APPLY plays in the tab's mode: FLOAT's bank formula onto T6 (MATH BYTE) makes it MATH FLOAT, BYTE's onto T4
//     MATH BYTE, any length (a bank's text can be longer than USER's 63), FUNC's FUNC; the status says what changed
//   - VARY on FUNC / FLOAT with a bytebeat there gives the tab's kind; on BYTE a bytebeat stays one
import fs from "fs";
import assert from "assert/strict";

const WASM = process.argv[2] || "build/emu/felucca.wasm";
let fails = 0;
const check = (what, ok) => { console.log(`func panel: ${what.padEnd(88)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// ------------------------------------------------------------------ a small DOM
class El {
  constructor(tag) { this.tagName = tag.toUpperCase(); this.attrs = {}; this.children = []; this.on = {}; this.textContent0 = ""; this.disabled = false;
    this.className = ""; this.style = {}; this.selectionStart = 0; this.selectionEnd = 0; this._v = undefined; this.clientWidth = 360; this.clientHeight = 96; }
  setAttribute(k, v) { this.attrs[k] = String(v); if (k === "class") this.className = String(v); }
  getAttribute(k) { return k in this.attrs ? this.attrs[k] : null; }
  append(...k) { for (const c of k) this.children.push(c == null ? Object.assign(new El("#text"), { textContent0: String(c) }) : typeof c === "string" ? Object.assign(new El("#text"), { textContent0: c }) : c); }
  replaceChildren(...k) { this.children = []; this.append(...k); }
  addEventListener(ev, fn) { (this.on[ev] ||= []).push(fn); }
  dispatch(ev, e = {}) { for (const f of this.on[ev] || []) f({ preventDefault() {}, stopPropagation() {}, ...e }); if (this["on" + ev]) this["on" + ev](e); }
  click() { if (!this.disabled) this.dispatch("click"); }
  get textContent() { return this.tagName === "#TEXT" ? this.textContent0 : this.children.length ? this.children.map((c) => c.textContent).join("") : this.textContent0; }
  set textContent(s) { this.children = []; this.textContent0 = String(s); }
  get value() {
    if (this.tagName === "SELECT") { const o = this.children.filter((c) => c.tagName === "OPTION"); return this._v ?? (o.find((c) => "selected" in c.attrs) || o[0])?.attrs.value ?? ""; }
    return this._v ?? this.attrs.value ?? "";
  }
  set value(v) { this._v = String(v); if (this.tagName === "TEXTAREA") this.selectionStart = this.selectionEnd = this._v.length; }
  setSelectionRange(a, b) { this.selectionStart = a; this.selectionEnd = b; }
  getContext() { return new Proxy({}, { get: (_, k) => (k === "fillStyle" || k === "strokeStyle" || k === "font" ? "" : () => {}), set: () => true }); }
  all(pred, out = []) { for (const c of this.children) { if (c.tagName !== "#TEXT") { if (pred(c)) out.push(c); c.all(pred, out); } } return out; }
  querySelector(sel) { const m = /^\[([\w-]+)(?:="([^"]*)")?\]$/.exec(sel); return m ? this.all((c) => m[1] in c.attrs && (m[2] == null || c.attrs[m[1]] === m[2]))[0] || null : null; }
}
globalThis.document = { createElement: (t) => new El(t), getElementById: () => null, head: new El("head"), activeElement: null };
globalThis.requestAnimationFrame = () => 0; globalThis.cancelAnimationFrame = () => {};

// ------------------------------------------------------------------ the emulator behind the panel's env.ask
let Proc = null;
globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => this.out.push(m), onmessage: null }; this.out = []; } };
globalThis.registerProcessor = (name, cls) => { if (name === "felucca") Proc = cls; };
globalThis.currentTime = 0;
await import("./worklet.js");
assert(Proc, "the processor registered");
async function proc(opt = {}) {
  const p = new Proc();
  await p.onMessage({ type: "load", wasm: fs.readFileSync(WASM), sectors: {}, master: 700, ...opt });
  const out = [[new Float32Array(128), new Float32Array(128)]];
  p.run = (n) => { for (let k = 0; k < n; k += 128) { globalThis.currentTime += 128 / 44100; p.process([], out); } };
  p.ask = async (m) => { p.out.length = 0; await p.onMessage(m); return p.out.find((x) => x.type !== "frame"); };
  p.run(97020);
  return p;
}
const emu = await proc(), prev = await proc({ preview: true });
const root = new El("details");
const { mountFunc } = await import("./func-ui.js");
const F = mountFunc(root, { ask: (m) => emu.ask(m), preview: async () => ({ node: null, analyser: null, ask: (m) => prev.ask(m) }) });
const S = F.state;
const idle = async () => { for (let k = 0; k < 400 && S.busy; k++) await sleep(5); await sleep(300); };   // (and the text's check)
const by = (a, v) => root.querySelector(`[${a}="${v}"]`);
const text = () => root.querySelector("[aria-label=\"Formula\"]").value;
const status = () => root.all((c) => c.tagName === "P" && /fu-status/.test(c.className))[0].textContent;
const tab = async (g) => { by("data-gen", g).click(); await idle(); };
const part = async (i) => { by("data-track", String(i)).click(); await idle(); };
const press = async (act) => { by("data-act", act).click(); await idle(); };
const kindOf = async (s) => { const c = await emu.ask({ type: "formula-check", text: s }); return c.rc ? "" : c.func ? "FUNC" : c.float ? "FLOAT" : "BYTE"; };
const trackOf = async (i) => (await emu.ask({ type: "func-get", track: i }));

F.attach(); await idle();
const t6 = await trackOf(5), t4 = await trackOf(3);
check(`the default project: T4 ${t4.engineName} ${t4.kindName}, T6 ${t6.engineName} ${t6.kindName}`, t4.kind === 3 && t6.kind === 2);

// 2: a part tapped keeps the tab
await tab("FLOAT"); await part(5);
check(`FLOAT chosen, T6 (MATH BYTE) tapped: the tab still FLOAT (${S.gen})`, S.gen === "FLOAT" && by("data-gen", "FLOAT").attrs["aria-pressed"] === "true");
await tab("FUNC"); await part(3); await part(5);
check(`FUNC chosen, T4 then T6 tapped: the tab still FUNC (${S.gen})`, S.gen === "FUNC");

// 1: NEXT makes the tab's kind; MATH not BYTE again
const made = {};
for (const g of ["FUNC", "BYTE", "FLOAT", "MATH"]) {
  await tab(g); const ks = [];
  for (let k = 0; k < 4; k++) { await press("next"); ks.push(await kindOf(text())); }
  made[g] = ks;
  const want = g === "MATH" ? ks.filter((x) => x === "FLOAT").length >= 3 : ks.every((x) => x === g);
  check(`NEXT on ${g}: ${ks.join(" ")}`, want && S.gen === g);
}
await tab("MATH"); await press("next");
check(`MATH's status names MATH USER's generator ("${status().slice(0, 60)}…")`, /MATH USER's generator/.test(status()));

// 3: APPLY in the tab's mode, a notice when the mode or engine changes
await part(5); await tab("FLOAT");
let floatBank = null;
for (let k = 0; k < 12 && !floatBank; k++) { await press("next"); if (text().length > 63) floatBank = text(); }
await press("apply");
let r = await trackOf(5);
check(`FLOAT's bank formula (${floatBank && floatBank.length} ch.) APPLY → T6: ${r.engineName} ${r.kindName}`, floatBank && r.kind === 3 && r.text === floatBank);
check(`.. the status says the mode changed ("${status().match(/Mode[^.]*\./)?.[0]}")`, /Mode BYTE → FLOAT/.test(status()));
await part(3); await tab("BYTE");
let byteBank = null;
for (let k = 0; k < 16 && !byteBank; k++) { await press("next"); if (text().length > 63) byteBank = text(); }
await press("apply");
r = await trackOf(3);
check(`BYTE's bank formula (${byteBank && byteBank.length} ch., past USER's 63) APPLY → T4: ${r.kindName}`, byteBank && r.kind === 2 && r.text === byteBank);
await part(5); await tab("FLOAT"); await part(5);
root.querySelector("[aria-label=\"Formula\"]").value = "sin(w)*sin(w*2)*.5"; root.querySelector("[aria-label=\"Formula\"]").dispatch("input"); await idle();
await press("apply"); r = await trackOf(5);
check(`a floatbeat of its own on FLOAT APPLY → T6: MATH ${r.kindName}`, r.kind === 4 && r.float === 1);
await tab("BYTE"); root.querySelector("[aria-label=\"Formula\"]").value = "t*(t>>5|t>>8)"; root.querySelector("[aria-label=\"Formula\"]").dispatch("input"); await idle();
await press("apply"); r = await trackOf(5);
check(`a bytebeat on BYTE APPLY → T6: MATH ${r.kindName}`, r.kind === 4 && r.float === 0);
await tab("FUNC"); await press("next"); await press("apply"); r = await trackOf(5);
check(`FUNC's NEXT APPLY → T6: ${r.engineName} ${r.kindName}, "${status().match(/Engine[^.]*\./)?.[0]}"`, r.kind === 1 && /Engine MATH → FUNC/.test(status()));

// 4: VARY within the tab's kind
for (const g of ["FUNC", "FLOAT"]) {
  root.querySelector("[aria-label=\"Formula\"]").value = "t*(t>>5|t>>8)"; root.querySelector("[aria-label=\"Formula\"]").dispatch("input");
  await tab(g); await press("vary");
  const k = await kindOf(text());
  check(`VARY on ${g} with a bytebeat there: ${k} ("${text().slice(0, 40)}")`, k === g);
}
await tab("BYTE"); root.querySelector("[aria-label=\"Formula\"]").value = "t*(t>>5|t>>8)"; root.querySelector("[aria-label=\"Formula\"]").dispatch("input"); await idle();
await press("vary");
check(`VARY on BYTE with a bytebeat: still a bytebeat, moved ("${text()}")`, (await kindOf(text())) === "BYTE" && text() !== "t*(t>>5|t>>8)");
await tab("FLOAT"); await press("next"); const fl = text(); await press("vary");
check(`VARY on FLOAT with a floatbeat: a floatbeat ("${text().slice(0, 40)}")`, (await kindOf(text())) === "FLOAT" && text() !== fl);

console.log(fails ? `func panel: ${fails} FAILED` : "func panel: all passed");
process.exit(fails ? 1 : 0);
