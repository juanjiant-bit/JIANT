// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// (func panel) The FUNC panel's path through the worklet, on the firmware itself (felucca.wasm with formula-api.h):
//   node web/emu/formula_test.mjs build/emu/felucca.wasm
// The worklet's "formulas" / "func-get" / "func-apply" / "formula-*" messages answered as the page sends them (a
// Felucca processor with a fake port), the texts a phone keyboard mangles (smart quotes, dashes, NBSP, CR LF) made
// ASCII, MATH USER and FUNC applied and heard, the generators (fvm_invent / fvm_move, the bank, FUNC's FORMs), the
// preview instance's FREE run playing a formula alone.
import fs from "fs";
import assert from "assert/strict";

const WASM = process.argv[2] || "build/emu/felucca.wasm";
let fails = 0;
const check = (what, ok) => { console.log(`formula: ${what.padEnd(92)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };

// the worklet's processor, without an AudioWorkletGlobalScope: a fake registerProcessor, the messages through a fake port
let Proc = null;
globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => this.out.push(m), onmessage: null }; this.out = []; } };
globalThis.registerProcessor = (name, cls) => { if (name === "felucca") Proc = cls; };
globalThis.currentTime = 0;
const W = await import("./worklet.js");
assert(Proc, "the processor registered");
const normalize = W.asciiFormula;

async function proc(opt = {}) {
  const p = new Proc();
  await p.onMessage({ type: "load", wasm: fs.readFileSync(WASM), sectors: {}, master: 700, ...opt });
  const out = [[new Float32Array(128), new Float32Array(128)]];
  p.run = (n) => { for (let k = 0; k < n; k += 128) { globalThis.currentTime += 128 / 44100; p.process([], out); } return out; };
  p.ask = async (m) => { p.out.length = 0; await p.onMessage(m); return p.out.find((x) => x.type !== "frame"); };
  p.level = (n) => { let e = 0, c = 0; for (let k = 0; k < n; k += 128) { p.run(128); for (const x of out[0][0]) { e += x * x; c++; } } return Math.sqrt(e / c); };
  p.run(97020);
  return p;
}

const emu = await proc();
check("the emulator's processor boots (ready)", emu.ex && emu.out.some((m) => m.type === "ready"));
let r = await emu.ask({ type: "formulas" });
check(`"formulas": six parts, ${r.tracks.filter((t) => t.kind).length} play a formula (${r.tracks.map((t) => t.engineName + ":" + t.kindName).join(" ")})`,
  r.type === "formulas" && r.tracks.length === 6 && r.tracks.every((t) => typeof t.text === "string"));

// a phone keyboard's text
const phone = "func{let x=sin(w) * A;\r\nreturn x–B*“01”[0]*0+x…;}";
check(`asciiFormula: smart quotes, en dash, NBSP, CR LF, ellipsis -> "${normalize(phone)}"`, normalize(phone) === 'func{let x=sin(w) * A; return x-B*"01"[0]*0+x...;}');

r = await emu.ask({ type: "func-apply", track: 1, text: "func{return sin(w)*A;}", run: 0 });
check(`func-apply to T2: applied, NOTE (${r.error || "no error"})`, r.applied && !r.error && r.run === 0);
r = await emu.ask({ type: "func-get", track: 1 });
check(`func-get T2 reads it back, its kind FUNC`, r.text === "func{return sin(w)*A;}" && r.kind === 1);
r = await emu.ask({ type: "func-apply", track: 1, text: "func{return sin(w)*A;", run: 0 });
check(`a broken formula: "${r.error}", nothing applied, the text kept`, !r.applied && /Syntax|Empty|at/.test(r.error) && r.pos >= 0);
r = await emu.ask({ type: "func-apply", track: 1, text: "func{return “hi”[0]*0+sin(w)*A;}", run: 1 });
check(`smart quotes from a phone applied as ASCII quotes (${r.error || "ok"})`, r.applied && r.text.includes('"hi"'));
r = await emu.ask({ type: "formula-apply", track: 2, text: "t*(t>>5|t>>8)" });
check(`MATH USER into T3: applied (${r.error || "ok"}), kind ${r.kindName}`, r.applied && r.kind === 4);
r = await emu.ask({ type: "formula-apply", track: 2, text: "t*(t>>5|t>>8)+t*(t>>5|t>>8)+t*(t>>5|t>>8)+t*(t>>5|t>>8)+t*(t>>5|t>>8)" });
check(`MATH longer than 63 refused: "${r.error}"`, !r.applied && /63/.test(r.error));
r = await emu.ask({ type: "formula-check", text: "sin(t*.01)*A" });
check(`formula-check: a floatbeat (float ${r.float}), no error`, !r.error && r.float);
r = await emu.ask({ type: "formula-gen", engine: "byte", seed: 7, band: 1 });
const g1 = r.text;
r = await emu.ask({ type: "formula-gen", engine: "byte", seed: 7, band: 1 });
check(`formula-gen MATH (fvm_invent) seed 7: "${g1}", the same again`, g1 && g1 === r.text && g1.length <= 63);
r = await emu.ask({ type: "formula-gen", engine: "move", text: g1, seed: 3, vary: 20 });
check(`formula-gen vary (fvm_move 20): "${r.text}"`, typeof r.text === "string" && r.text.length <= 63 && !r.error);
r = await emu.ask({ type: "formula-gen", engine: "bank", float: 1, index: 5 });
check(`formula-gen bank FLOAT 6: "${r.text}"`, r.text && !r.error);
r = await emu.ask({ type: "formula-gen", engine: "form", index: 5 });
check(`formula-gen FUNC FORM 5 "${r.name}": ${r.text.length} characters`, r.name && r.text.startsWith("func"));

// heard: the emulator's part, and the preview alone (a second processor: nothing of the first touched)
const prev = await proc({ preview: true });
r = await prev.ask({ type: "preview", text: "func{return sin(w)*.8;}", note: 60 });
const lv = prev.level(44100);
check(`the preview instance plays a FUNC formula alone (FREE): RMS ${lv.toFixed(4)} (${r.error || "ok"})`, !r.error && lv > 0.003);
r = await prev.ask({ type: "preview", text: "t*(t>>5|t>>8)", note: 60 });
const lb = prev.level(44100);
check(`.. and a MATH bytebeat (a held note): RMS ${lb.toFixed(4)} (${r.error || "ok"})`, !r.error && lb > 0.003);
await prev.ask({ type: "preview", stop: true });
const ls = prev.level(44100 / 2);
check(`.. stopped: RMS ${ls.toFixed(5)}`, ls < 0.002);
r = await emu.ask({ type: "func-get", track: 1 });
check("the emulator's T2 untouched by the preview", r.text.includes('"hi"'));
// onto a device over the editor protocol (formula-dev.js, the real BYTE's path), here the emulator's own answers
const D = await import("./formula-dev.js");
const side = { request: async ([c, a]) => W.edServe(emu.ex, [c, ...a]) };
let d = await D.applyOnDevice(side, 3, "func{return note(n,P%1,A)*.7;}", 1);
let f = W.formulaOf(emu.ex, 3);
check(`over the protocol: T4 (was ${f.engineName}) a func{}: FUNC, PLAY, the text (${d.text.length} ch.)`, f.kind === 1 && f.run === 1 && f.text === "func{return note(n,P%1,A)*.7;}");
d = await D.applyOnDevice(side, 4, "(t>>4|t>>7)*t");
f = W.formulaOf(emu.ex, 4);
emu.run(88200); f = W.formulaOf(emu.ex, 4);   // (the main loop compiles it within a moment)
check(`over the protocol: T5 a bytebeat: MATH USER "${f.text}"`, f.kind === 4 && f.text === "(t>>4|t>>7)*t");
// (funcgen) a bank's formula in its own mode: MATH BYTE / FLOAT, any length (USER takes 63), here and over the protocol
let longB = -1, longText = "";
for (let i = 0; i < 48 && longB < 0; i++) { r = await emu.ask({ type: "formula-gen", engine: "bank", float: 0, index: i }); if (r.text.length > 63) { longB = i; longText = r.text; } }
r = await emu.ask({ type: "formula-check", text: longText });
check(`formula-check names the bank formula: BYTE ${r.bankByte + 1} (${longText.length} ch.)`, r.bankByte === longB && r.bankFloat === -1);
r = await emu.ask({ type: "formula-apply", track: 2, text: longText, mode: "BYTE" });
check(`BYTE's bank formula ${longB + 1} APPLY (mode BYTE) to T3: ${r.engineName} ${r.kindName} (was ${r.was && r.was.kindName}), bank ${r.bank + 1}`, r.applied && r.kind === 2 && r.bank === longB && r.text === longText);
emu.run(8820); emu.ex.web_midi(0x92, 60, 100);
check(`.. it plays (a held C4 on T3's channel)`, emu.level(22050) > 0.001);
emu.ex.web_midi(0x82, 60, 0);
r = await emu.ask({ type: "formula-gen", engine: "bank", float: 1, index: 9 });
const f9 = r.text;
r = await emu.ask({ type: "formula-apply", track: 2, text: f9, mode: "FLOAT" });
check(`FLOAT's bank formula 10 APPLY (mode FLOAT) onto that MATH BYTE part: ${r.kindName}`, r.applied && r.kind === 3 && r.bank === 9);
r = await emu.ask({ type: "formula-apply", track: 2, text: f9, mode: "MATH" });
check(`.. the same text on MATH: its own (${r.kindName})`, f9.length <= 63 ? r.kind === 4 && r.float === 1 : r.kind === 3);
d = await D.applyOnDevice(side, 5, longText, 0, { bank: { float: 0, index: longB } });
emu.run(4410); f = W.formulaOf(emu.ex, 5);
check(`over the protocol: T6 BYTE's bank formula ${longB + 1}: MATH ${f.kindName}, ALGO ${f.bank + 1}`, f.kind === 2 && f.bank === longB && f.text === longText);
d = await D.applyOnDevice(side, 5, f9, 0, { bank: { float: 1, index: 9 } });
emu.run(4410); f = W.formulaOf(emu.ex, 5);
check(`over the protocol: T6 FLOAT's bank formula 10: MATH ${f.kindName}`, f.kind === 3 && f.bank === 9);
r = await prev.ask({ type: "preview", text: longText, note: 60, mode: "BYTE" });
check(`the preview plays a bank formula past 63 characters (${r.error || "ok"})`, r.applied && prev.level(22050) > 0.001);
await prev.ask({ type: "preview", stop: true });
const G = await import("./func-gen.js");
let okN = 0;
for (const st of G.FUNC_STYLES) for (let s = 1; s <= 12; s++) {
  const t = G.funcProgram(s, st), v = G.funcVary(t, s, 0.4);
  if (!W.checkFormula(emu.ex, t).rc && !W.checkFormula(emu.ex, v).rc && t.length <= 255) okN++;
}
check(`func-gen.js: ${okN} of ${G.FUNC_STYLES.length * 12} programs and their variations compile`, okN >= G.FUNC_STYLES.length * 12 * 0.9);
console.log(fails ? `formula: ${fails} FAILED` : "formula: all passed");
process.exit(fails ? 1 : 0);
