// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// The wavetable converter's checks (wt-core.js), run by web/test_web.mjs (or alone: node web/wavetables/test_wt.mjs):
// - the period of synthetic signals (sine, saw, a weak fundamental, low and high notes, 48 and 96 kHz, a manual length)
// - the cycles, the 128-point band-limited frames, phase lock, DC, the spread over 32 frames, normalising
// - each 8-bit encoder with its decoder (linear, mu-law, the gain per frame, the shaped error, dither), the error
// - the .jwt record round trip, its CRC and its refusals
// - Serum's 2048-sample WAV out and in, a single-cycle WAV, a smpl loop
// - the JS frame reader against C: eng_wave.c's own wf_read / wf_mix / wf_map (taken from the firmware's source) and
//   design.md §4.6's frame build (wt_pt, wt_user_frame), compiled with cc (skipped without one)

import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, writeFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import * as C from "./wt-core.js";

const HERE = new URL(".", import.meta.url).pathname;
const TAU = 2 * Math.PI;
const sig = (rate, sec, fn) => Float32Array.from({ length: Math.round(rate * sec) }, (_, i) => fn(i / rate));
const saw = (f, nh = 40) => (t) => { let s = 0; for (let h = 1; h <= nh; h++) s += Math.sin(TAU * f * h * t) / h; return 0.4 * s; };

function periods(ok) {
  const near = (got, want, tol) => Math.abs(got / want - 1) < tol;
  const cases = [
    ["a sine at 220 Hz", 44100, sig(44100, 1, (t) => 0.8 * Math.sin(TAU * 220 * t)), 220],
    ["a saw at 110.3 Hz (fractional period 399.8)", 44100, sig(44100, 1, saw(110.3)), 110.3],
    ["a weak fundamental (150 Hz under 300 and 450)", 44100,
      sig(44100, 1, (t) => 0.05 * Math.sin(TAU * 150 * t) + 0.5 * Math.sin(TAU * 300 * t + 1) + 0.4 * Math.sin(TAU * 450 * t + 2)), 150],
    ["a low E1 (41.2 Hz)", 44100, sig(44100, 1, (t) => Math.sin(TAU * 41.2 * t) + 0.3 * Math.sin(TAU * 82.4 * t)), 41.2],
    ["a high 1500 Hz", 44100, sig(44100, 1, (t) => Math.sin(TAU * 1500 * t)), 1500],
    ["a saw at 48 kHz", 48000, sig(48000, 1, saw(87.3)), 87.3],
    ["a saw at 96 kHz", 96000, sig(96000, 1, saw(65.4, 20)), 65.4],
  ];
  for (const [what, rate, x, f0] of cases) {
    const d = C.detectPeriod(x, rate);
    ok(near(d.f0, f0, 1e-4) && d.clarity > 0.9, `wt: the period of ${what}`);
  }
  const noisy = sig(44100, 1, (t) => saw(196)(t) + 0.05 * (Math.sin(t * 91234.5) * Math.sin(t * 7777.1)));
  ok(near(C.detectPeriod(noisy, 44100).f0, 196, 1e-3), "wt: the period with noise added");
  ok(C.detectPeriod(new Float32Array(44100), 44100).period === 0, "wt: silence has no period");
  const d = C.detectPeriod(sig(44100, 2, saw(110.3)), 44100, { from: 22050, to: 66150 });
  ok(near(d.f0, 110.3, 1e-4) && d.track.length > 10 && d.track.every((t) => t.at >= 22050), "wt: the period of a region, its track");
  ok(C.noteName(110) === "A2" && C.noteName(261.63) === "C4" && C.noteName(0) === "--", "wt: note names");
}

function frames(ok) {
  const rate = 44100, f0 = 110.3, P = rate / f0;
  /* one cycle of a known spectrum, read at a fractional period: the harmonics come back */
  const x = sig(rate, 0.5, (t) => 0.3 + 0.5 * Math.cos(TAU * f0 * t) + 0.25 * Math.sin(TAU * 3 * f0 * t) + 0.1 * Math.sin(TAU * 90 * f0 * t));
  const H = C.cycleHarmonics(x, 0, P);
  ok(Math.abs(H.re[0] - 0.3) < 1e-3 && Math.abs(Math.hypot(H.re[1], H.im[1]) - 0.25) < 1e-3 &&
     Math.abs(Math.hypot(H.re[3], H.im[3]) - 0.125) < 1e-3 && H.re.length === C.NH + 1,
     "wt: a fractional cycle's harmonics (DC, h1, h3; h90 left out)");
  const f = C.synth(H);
  ok(f.length === C.N && Math.abs(f[0] - (0.3 + 0.5)) < 0.01, "wt: resampled to 128 points");
  /* the cycles: starts a period apart, the first at the fundamental's upward zero crossing */
  const s = sig(rate, 1, (t) => Math.sin(TAU * f0 * t + 1.1));
  const st = C.sliceCycles(s, P, 1000, 40000);
  const lin = (a, t) => a[Math.floor(t)] + (a[Math.floor(t) + 1] - a[Math.floor(t)]) * (t - Math.floor(t));
  ok(st.length === Math.floor((39000 - (st[0] - 1000)) / P) && Math.abs(st[1] - st[0] - P) < 1e-9 &&
     Math.abs(lin(s, st[0])) < 0.01 && lin(s, st[0] + 2) > lin(s, st[0]), "wt: cycles sliced at the fractional period, zero-crossing aligned");
  /* the table: 32 frames, DC gone, peak 1, phase locked, keys spread */
  const sweep = sig(rate, 2, (t) => { let v = 0.2; const b = 1 + t * 10; for (let h = 1; h < 50; h++) v += Math.exp(-h / b) * Math.sin(TAU * f0 * h * t + 0.7 * h) / h; return v; });
  const r = C.framesFromAudio(sweep, P, 0, sweep.length, { keys: 8, removeDc: true, phaseLock: true, normalise: "table" });
  const fr = r.frames, mean = (a) => a.reduce((p, q) => p + q, 0) / a.length;
  ok(fr.length === C.NF && fr.every((a) => a.length === C.N), "wt: 32 frames of 128 points");
  ok(fr.every((a) => Math.abs(mean(a)) < 1e-9), "wt: DC removed");
  ok(Math.abs(Math.max(...fr.map((a) => Math.max(...a.map(Math.abs)))) - 1) < 1e-9, "wt: normalised to the table's peak");
  ok(fr.every((a) => { const h = C.frameHarmonics(a); return Math.abs(Math.atan2(h.im[1], h.re[1])) < 1e-6; }), "wt: phase locked (h1 at phase 0)");
  ok(r.picked.length === 8 && r.picked[0] === 0 && r.picked[7] === r.cycles.length - 1, "wt: 8 keys picked evenly");
  const bright = (a) => { const h = C.frameHarmonics(a); let lo = 0, hi = 0; for (let k = 1; k <= 63; k++) (k < 6 ? (lo += Math.hypot(h.re[k], h.im[k])) : (hi += Math.hypot(h.re[k], h.im[k]))); return hi / lo; };
  ok(bright(fr[31]) > bright(fr[16]) && bright(fr[16]) > bright(fr[0]), "wt: the spread keeps the sound's evolution");
  /* frame 4 of 32 from 8 keys: between keys 0.9 and 1.1 (u = 4 x 7 / 31) */
  const per = C.framesFromAudio(sweep, P, 0, sweep.length, { keys: 8, normalise: "frame" }).frames;
  ok(per.every((a) => Math.abs(Math.max(...a.map(Math.abs)) - 1) < 1e-9), "wt: normalised per frame");
  const sm = C.buildFrames([C.frameHarmonics(Float64Array.from({ length: 128 }, (_, i) => Math.sin(TAU * i / 128))),
    C.frameHarmonics(Float64Array.from({ length: 128 }, (_, i) => Math.sin(TAU * 5 * i / 128)))], { smooth: 0.5, phaseLock: false });
  const raw = C.buildFrames([C.frameHarmonics(Float64Array.from({ length: 128 }, (_, i) => Math.sin(TAU * i / 128))),
    C.frameHarmonics(Float64Array.from({ length: 128 }, (_, i) => Math.sin(TAU * 5 * i / 128)))], { smooth: 0, phaseLock: false });
  const jump = (fs) => Math.max(...fs.slice(1).map((a, j) => Math.max(...a.map((v, i) => Math.abs(v - fs[j][i])))));
  ok(jump(sm) <= jump(raw) + 1e-9, "wt: smoothing between frames never adds a jump");
  const soft = C.buildFrames([C.frameHarmonics(C.synth({ re: Float64Array.from({ length: 64 }, (_, h) => (h ? 1 / h : 0)), im: new Float64Array(64) }))], { soften: 1, normalise: "table" });
  const sh = C.frameHarmonics(soft[0]);
  ok(Math.hypot(sh.re[40], sh.im[40]) / Math.hypot(sh.re[1], sh.im[1]) < 0.1 / 40 && Math.hypot(sh.re[2], sh.im[2]) / Math.hypot(sh.re[1], sh.im[1]) > 0.45, "wt: soften lowers the top harmonics, keeps the low ones");
  /* BY CHANGE: more keys where the spectrum moves */
  const steps = sig(rate, 2, (t) => (t < 1.6 ? Math.sin(TAU * f0 * t) : saw(f0, 30)(t) * (1 + Math.sin(TAU * 3 * t))));
  const ch = C.framesFromAudio(steps, P, 0, steps.length, { keys: 8, pick: "change" });
  const n = ch.cycles.length;
  ok(ch.picked.filter((i) => i > 0.8 * n).length > ch.picked.filter((i) => i <= 0.8 * n).length - 2, "wt: BY CHANGE picks where the sound changes");
  /* DRUM-W rows */
  const rows = C.drumRows(fr);
  ok(rows.length === 132 && [0, 1, 2, 3].every((k) => rows[k * 33 + 32] === rows[k * 33]) && Math.max(...rows) <= 127, "wt: 4 DRUM-W rows of 32 + guard, int8");
}

function encoders(ok) {
  const rate = 44100;
  const pluck = sig(rate, 2, (t) => { let s = 0; for (let h = 1; h < 30; h++) s += Math.exp(-t * (1 + h * 0.8)) * Math.sin(TAU * 130.8 * h * t) / h; return s * Math.exp(-t * 1.5); });
  const fr = C.framesFromAudio(pluck, rate / 130.8, 0, pluck.length, { keys: 32 }).frames;
  const lin = C.LUT[C.ENC_LINEAR], mu = C.LUT[C.ENC_MULAW];
  ok(lin[127 + 128] === C.FULL && lin[-128 + 128] === -32768 && mu[127 + 128] === C.FULL && mu[128] === 0 &&
     mu.every((v, i) => !i || v >= mu[i - 1]) && [...Array(127).keys()].every((c) => mu[128 + c + 1] === -mu[128 - c - 1]),
     "wt: the decode tables (linear, mu-law: full scale, monotonic, symmetric)");
  ok(mu[129] - mu[128] < 256 / 3 && mu[255] - mu[254] > 256, "wt: mu-law: finer steps near zero, coarser at the top");
  ok(C.decodePoint(lin, -5, 255) === -1280 && C.decodePoint(lin, 100, 127) === 12800 && C.decodePoint(lin, -3, 0) === -3,
     "wt: the device's point decode (LUT x (g + 1) >> 8)");
  /* each encoder with its decoder: what decodeTable gives is what the encoder measured */
  const res = {};
  for (const [name, o] of Object.entries({
    plain: C.ENCODE_PLAIN, round: { enc: 0, gain: false, shape: false }, gain: { enc: 0, gain: true, shape: false },
    shaped: C.ENCODE_SMOOTH, mu: { enc: 1, gain: false, shape: false }, muShaped: { enc: 1, gain: true, shape: true } })) {
    const e = C.encodeTable(fr, o);
    const dec = C.decodeTable({ codes: e.codes, gains: e.gains, enc: e.enc, frames: C.NF });
    ok(dec.every((v, i) => v === e.decoded[i]), `wt: ${name}: decoded as the device decodes`);
    res[name] = e;
  }
  const maxErr = (e) => Math.max(...fr.flatMap((f, j) => [...f].map((v, i) => Math.abs(e.decoded[j * 128 + i] - v * C.FULL))));
  ok(maxErr(res.round) <= 128.5, "wt: linear rounding: within half a step");
  ok(res.gain.gains.some((g) => g < 128) && maxErr(res.gain) <= 128.5 && res.gain.err.snr > res.round.err.snr + 6,
     "wt: a gain per frame: quiet frames finer (a decaying pluck)");
  ok(res.gain.gains.every((g, j) => (g + 1) * 127 >= Math.max(...fr[j].map(Math.abs)) * 256 * 127 - 1e-6), "wt: each frame's gain reaches its peak");
  ok(res.shaped.err.band < res.gain.err.band - 2 && res.shaped.err.weighted < res.gain.err.weighted, "wt: shaping moves the error out of harmonics 1..20");
  ok(res.shaped.err.band < res.plain.err.band - 10, "wt: SMOOTHED against PLAIN: at least 10 dB less error in h 1..20 (a pluck)");
  ok(res.mu.err.snr > res.round.err.snr, "wt: mu-law beats plain linear on a quiet tail without gains");
  const again = C.encodeTable(fr, C.ENCODE_PLAIN);
  ok(again.codes.every((v, i) => v === res.plain.codes[i]), "wt: the dither repeats (seeded)");
  /* a 16-bit reference: exact to the rounding */
  const ref = C.referenceTable(fr);
  ok(ref.every((v, j) => Math.abs(v - fr[j >> 7][j & 127] * C.FULL) <= 0.5), "wt: the 16-bit reference");
  /* single frames: a full-scale sine, each encoder within its step */
  const sine = Float64Array.from({ length: 128 }, (_, i) => Math.sin(TAU * i / 128) * C.FULL);
  const cl = C.quantiseFrame(sine, { lut: lin, g: 255 }), cm = C.quantiseFrame(sine, { lut: mu, g: 255 });
  ok(cl.every((c, i) => Math.abs(c * 256 - sine[i]) <= 128) && cm.every((c, i) => {
    const v = C.decodePoint(mu, c, 255), up = C.decodePoint(mu, Math.min(c + 1, 127), 255), dn = C.decodePoint(mu, Math.max(c - 1, -128), 255);
    return Math.abs(v - sine[i]) <= Math.max(up - v, v - dn) / 2 + 1; }), "wt: a sine: linear and mu-law nearest codes");
  return res;
}

function jwt(ok, res) {
  const rate = 44100, x = sig(rate, 1, saw(110));
  const fr = C.framesFromAudio(x, rate / 110, 0, x.length, { keys: 32 }).frames;
  const e = C.encodeTable(fr, C.ENCODE_SMOOTH), dw = C.drumRows(fr);
  const b = C.makeJwt({ name: "vox ah ñ long name", frames: 32, enc: e.enc, flags: e.flags | C.FL_PHASE, codes: e.codes, gains: e.gains, dw });
  ok(b.length === 256 + 4096 && String.fromCharCode(...b.subarray(0, 4)) === "JWT1" && b[4] === 1 && b[5] === 32 && b[6] === 7 && b[7] === 8,
     "wt: .jwt: 256 B header + 4096 B, magic, version, frames, log2len, bits");
  const p = C.parseJwt(b);
  ok(p.name === "VOX AH  LONG" && p.frames === 32 && p.flags === (e.flags | C.FL_PHASE) && p.enc === 0, "wt: .jwt: name (ASCII, 12, upper case), flags, enc");
  ok(p.codes.every((v, i) => v === e.codes[i]) && p.gains.every((v, i) => v === e.gains[i]) && p.dw.every((v, i) => v === dw[i]), "wt: .jwt: codes, gains, rows back");
  const dec = C.decodeTable(p);
  ok(dec.every((v, i) => v === e.decoded[i]), "wt: .jwt: decodes to the same frames");
  const dv = new DataView(b.buffer);
  ok(dv.getUint32(24, true) === C.crc32(b, 32) && dv.getUint32(28, true) === 4096, "wt: .jwt: the CRC-32 covers bytes 32..end, data bytes");
  ok(C.crc32(new TextEncoder().encode("123456789")) === 0xcbf43926, "wt: CRC-32 is zlib's");
  const bad = (f, what) => { const c = Uint8Array.from(b); f(c); try { C.parseJwt(c); ok(false, `wt: .jwt: refuses ${what}`); } catch { ok(true, `wt: .jwt: refuses ${what}`); } };
  bad((c) => { c[300] ^= 1; }, "a flipped data bit (CRC)");
  bad((c) => { c[40] ^= 1; }, "a flipped DRUM-W bit (CRC)");
  bad((c) => { c[170] ^= 1; }, "a flipped gain (CRC)");
  bad((c) => { c[0] = 0x58; }, "a wrong magic");
  bad((c) => { c[4] = 2; }, "an unknown version");
  bad((c) => { c[7] = 12; }, "12 bits");
  ok((() => { try { C.parseJwt(b.subarray(0, 4000)); return false; } catch { return true; } })(), "wt: .jwt: refuses a short file");
  const g0 = C.makeJwt({ name: "x", codes: res.round.codes, gains: null, enc: 0, flags: 0 });
  ok(C.parseJwt(g0).gains.every((g) => g === 255) && g0.subarray(164, 228).every((v) => v === 255), "wt: .jwt: no gains: 255 (x1)");
  const m = C.makeJwt({ name: "MU", codes: res.muShaped.codes, gains: res.muShaped.gains, enc: 1, flags: res.muShaped.flags });
  ok(C.decodeTable(C.parseJwt(m)).every((v, i) => v === res.muShaped.decoded[i]), "wt: .jwt: a mu-law table round trip");
  const c16 = Int16Array.from({ length: 2048 }, (_, i) => (i * 37) - 30000);
  const h16 = C.makeJwt({ name: "HQ", frames: 16, bits: 16, codes: c16 });
  const p16 = C.parseJwt(h16);
  ok(h16.length === 256 + 4096 && p16.bits === 16 && C.decodeTable(p16).every((v, i) => v === c16[i]), "wt: .jwt: a 16-bit table reads back");
}

function wavs(ok) {
  /* Serum: out (2048-sample frames, float, clm) and in again */
  const fr = Array.from({ length: 32 }, (_, j) => Float64Array.from({ length: 128 }, (_, i) =>
    (Math.sin(TAU * i / 128) + (j / 31) * 0.5 * Math.sin(TAU * 7 * i / 128 + 0.3)) / 1.5));
  const dec = C.referenceTable(fr);
  const w = C.serumWav(dec);
  const p = C.parseWav(w);
  ok(p.clm === 2048 && p.length === 32 * 2048 && p.float && p.rate === 44100, "wt: Serum .wav out: 32 x 2048, float, the clm chunk");
  const t = C.tableFromWav(p, "table.wav");
  ok(t && t.kind === "serum" && t.count === 32 && t.frameLen === 2048, "wt: Serum .wav in: detected by its clm chunk");
  const back = C.referenceTable(t.frames), pk = (a) => Math.max(...a.map(Math.abs)), k = pk(dec) / pk(back);
  ok(back.every((v, i) => Math.abs(v * k - dec[i]) <= 40), "wt: Serum round trip: the same frames (within 0.15 %)");
  /* a Serum table of 256 frames without clm, named as a wavetable: spread to 32 */
  const big = new Float32Array(256 * 2048);
  for (let k = 0; k < 256; k++) for (let i = 0; i < 2048; i++) big[k * 2048 + i] = Math.sin(TAU * i / 2048) * (k < 128 ? 1 : 0.5) + (k / 255) * 0.3 * Math.sin(TAU * 3 * i / 2048);
  const t2 = C.tableFromWav(C.parseWav(C.makeWav(big, 44100, { bits: 16 })), "Basic Shapes wavetable.wav");
  ok(t2 && t2.kind === "serum" && t2.count === 256 && t2.frames.length === 32, "wt: a 256-frame Serum table (by name, 16-bit): 32 frames");
  const h31 = C.frameHarmonics(t2.frames[31]), h0 = C.frameHarmonics(t2.frames[0]);
  ok(Math.hypot(h31.re[3], h31.im[3]) / Math.hypot(h31.re[1], h31.im[1]) > Math.hypot(h0.re[3], h0.im[3]) / Math.hypot(h0.re[1], h0.im[1]) + 0.3,
     "wt: its evolution kept (h3 grows)");
  /* a plain single cycle (600 samples, 24-bit stereo): one frame spread */
  const one = new Float32Array(600).map((_, i) => 0.5 * Math.sin(TAU * i / 600) + 0.25 * Math.sin(TAU * 2 * i / 600));
  const st = new Uint8Array(44 + 600 * 6);
  const dv = new DataView(st.buffer);
  const put = (o, s) => [...s].forEach((ch, i) => { st[o + i] = ch.charCodeAt(0); });
  put(0, "RIFF"); dv.setUint32(4, st.length - 8, true); put(8, "WAVE"); put(12, "fmt "); dv.setUint32(16, 16, true);
  dv.setUint16(20, 1, true); dv.setUint16(22, 2, true); dv.setUint32(24, 48000, true); dv.setUint32(28, 48000 * 6, true);
  dv.setUint16(32, 6, true); dv.setUint16(34, 24, true); put(36, "data"); dv.setUint32(40, 600 * 6, true);
  one.forEach((v, i) => { const s = Math.round(v * 8388607); for (const c of [0, 1]) { const o = 44 + i * 6 + c * 3; st[o] = s & 255; st[o + 1] = (s >> 8) & 255; st[o + 2] = (s >> 16) & 255; } });
  const ps = C.parseWav(st);
  ok(ps.channels === 2 && ps.bits === 24 && ps.rate === 48000 && Math.abs(ps.data[150] - one[150]) < 1e-6, "wt: a 24-bit stereo WAV, mixed to mono");
  const s1 = C.tableFromWav(ps, "cycle.wav");
  const hs = C.frameHarmonics(s1.frames[0]);
  ok(s1.kind === "single" && s1.frames.every((f) => f.every((v, i) => Math.abs(v - s1.frames[0][i]) < 1e-12)) &&
     Math.abs(Math.hypot(hs.re[2], hs.im[2]) / Math.hypot(hs.re[1], hs.im[1]) - 0.5) < 1e-6, "wt: a single-cycle WAV: one frame, its harmonics");
  ok(C.tableFromWav(C.parseWav(C.makeWav(new Float32Array(44100), 44100, { bits: 16 })), "voice.wav") === null, "wt: a plain recording is audio, not a table");
  /* a smpl loop of one cycle in a longer file */
  const longW = C.makeWav(sig(44100, 0.5, (t) => Math.sin(TAU * 441 * t)), 44100, { bits: 16 });
  const smpl = new Uint8Array(8 + 60), sv = new DataView(smpl.buffer);
  [..."smpl"].forEach((ch, i) => { smpl[i] = ch.charCodeAt(0); }); sv.setUint32(4, 60, true); sv.setUint32(8 + 28, 1, true);
  sv.setUint32(8 + 36 + 8, 1000, true); sv.setUint32(8 + 36 + 12, 1099, true);
  const withLoop = new Uint8Array(longW.length + smpl.length); withLoop.set(longW); withLoop.set(smpl, longW.length);
  new DataView(withLoop.buffer).setUint32(4, withLoop.length - 8, true);
  const lw = C.parseWav(withLoop), tl = C.tableFromWav(lw, "loop.wav");
  ok(lw.loop && lw.loop.start === 1000 && tl && tl.kind === "single" && tl.frameLen === 100, "wt: a smpl loop of one cycle: a single cycle");
  ok((() => { try { C.parseWav(new Uint8Array(40)); return false; } catch { return true; } })(), "wt: not a WAV: refused");
}

/* the JS reader against C: eng_wave.c's wf_read / wf_mix / wf_map as the firmware has them, design.md's frame build */
function reader(ok) {
  let cc = "cc";
  try { execFileSync(cc, ["--version"], { stdio: "ignore" }); } catch { console.log("wt: the C reference (no cc)".padEnd(64), "skip"); return; }
  const src = readFileSync(join(HERE, "../../firmware/src/eng_wave.c"), "utf8");
  const fn = (head) => {                       /* the definition (not a declaration: the next char is not ';') */
    for (let i = src.indexOf(head); i >= 0; i = src.indexOf(head, i + 1))
      if (src[i + head.length] !== ";") return src.slice(i, src.indexOf("\n}\n", i) + 3);
    throw new Error(`eng_wave.c: ${head} not found`);
  };
  const design = readFileSync(join(HERE, "wt-device.h"), "utf8");
  const dir = mkdtempSync(join(tmpdir(), "wtref-"));
  try {
    writeFileSync(join(dir, "ref.c"), `#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define WF_N 128u
#define MC_CPU() 0u
#define WT_DEVICE_TEST 1
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
typedef struct { int32_t g0, gs, rq; uint8_t na; } wf_t;
static int16_t wf_row[2][WF_N];
${fn("static const int16_t *wf_mix(")}
${fn("static void wf_read(")}
${fn("static int32_t wf_map(const wf_t *f, int32_t q)")}
${design}
static int rd(void *p, size_t n) { return fread(p, 1, n, stdin) == n; }
int main(void) {
  int32_t kind;
  while (rd(&kind, 4)) {
    if (kind == 0) {            /* wf_read: F[1024], n, fi, dfi, stp, W[n] -> y[n] */
      int16_t F[1024]; int32_t n, fi, dfi, stp; uint32_t W[64], y[64];
      rd(F, sizeof F); rd(&n, 4); rd(&fi, 4); rd(&dfi, 4); rd(&stp, 4); rd(W, 4u * (uint32_t)n);
      wf_read(F, W, (uint32_t)n, fi, dfi, (uint32_t)stp, y); fwrite(y, 4, (size_t)n, stdout);
    } else if (kind == 1) {     /* wf_mix: F, fi -> 128 */
      int16_t F[1024]; int32_t fi; rd(F, sizeof F); rd(&fi, 4); fwrite(wf_mix(F, fi), 2, 128, stdout);
    } else if (kind == 2) {     /* wf_map: g0 gs rq na q -> Q12 */
      wf_t f; int32_t na, q, r; rd(&f.g0, 4); rd(&f.gs, 4); rd(&f.rq, 4); rd(&na, 4); rd(&q, 4); f.na = (uint8_t)na;
      r = wf_map(&f, q); fwrite(&r, 4, 1, stdout);
    } else {                    /* wt_user_frame: lut[256], nf, codes[nf*128], gains[nf], pq -> 128 */
      static int16_t lut[256]; static int8_t codes[64 * 128]; static uint8_t gains[64]; int32_t nf, pq; int16_t out[128];
      rd(lut, sizeof lut); rd(&nf, 4); rd(codes, (size_t)nf * 128u); rd(gains, (size_t)nf); rd(&pq, 4);
      wt_user_frame(codes, gains, lut, (uint32_t)nf, pq, out); fwrite(out, 2, 128, stdout);
    }
  }
  return 0;
}
`);
    execFileSync(cc, ["-O1", "-std=c99", "-Wall", "-Wno-unused-function", "-I", HERE, "-o", join(dir, "ref"), join(dir, "ref.c")]);
    const R = C.rng(7), ri = (lo, hi) => lo + Math.floor(R() * (hi - lo + 1));
    const parts = [], expect = [];
    const i32 = (...v) => parts.push(Buffer.from(Int32Array.from(v).buffer));
    /* wf_read: random frames (full int16), phases, frame ramps, STEP */
    const reads = [];
    for (let k = 0; k < 400; k++) {
      const F = Int16Array.from({ length: 1024 }, () => ri(-32768, 32767)), n = ri(1, 64);
      const fi = k % 5 === 0 ? ri(0, 7) * 4096 : ri(0, 7 * 4096), dfi = k % 3 === 0 ? 0 : ri(-200, 200), stp = k % 7 === 0 ? 1 : 0;
      const W = Uint32Array.from({ length: n }, () => (R() * 4294967296) >>> 0);
      i32(0); parts.push(Buffer.from(F.buffer)); i32(n, fi, dfi, stp); parts.push(Buffer.from(W.buffer));
      const y = new Int32Array(n); C.wfRead(F, W, n, fi, dfi, stp, y); reads.push(y);
    }
    const mixes = [];
    for (let k = 0; k < 50; k++) {
      const F = Int16Array.from({ length: 1024 }, () => ri(-32768, 32767)), fi = ri(0, 8 * 4096 - 1);
      i32(1); parts.push(Buffer.from(F.buffer)); i32(fi); mixes.push(C.wfMix(F, fi));
    }
    const maps = [];
    for (let k = 0; k < 300; k++) {
      const base = ri(0, 127) << 8, lo = Math.max(0, base - ri(0, 127 << 8)), hi = Math.min(127 << 8, base + ri(0, 127 << 8));
      const g = C.userGrid(base, lo, hi), q = ri(-(4 << 16), 131 << 16);
      i32(2, g.g0, g.gs, g.rq, g.na, q); maps.push(C.wfMap(g, q));
    }
    const builds = [];
    for (let k = 0; k < 200; k++) {
      const enc = k & 1, nf = [1, 2, 8, 32, 64][k % 5], codes = Int8Array.from({ length: nf * 128 }, () => ri(-128, 127));
      const gains = Uint8Array.from({ length: nf }, () => (k % 4 === 0 ? 255 : ri(0, 255))), pq = k % 9 === 0 ? (k % 2 ? 127 << 8 : 0) : ri(0, 127 << 8);
      i32(3); parts.push(Buffer.from(C.LUT[enc].buffer)); i32(nf); parts.push(Buffer.from(codes.buffer)); parts.push(Buffer.from(gains)); i32(pq);
      builds.push(C.userFrame(C.decodeTable({ codes, gains, enc, frames: nf }), nf, pq));
    }
    const out = execFileSync(join(dir, "ref"), { input: Buffer.concat(parts), maxBuffer: 1 << 26 });
    let o = 0, bad = 0;
    for (const y of reads) { const c = new Int32Array(out.buffer.slice(out.byteOffset + o, out.byteOffset + o + 4 * y.length)); o += 4 * y.length; if (!c.every((v, i) => v === y[i])) bad++; }
    ok(!bad, "wt: JS wf_read = eng_wave.c's wf_read (400 runs: ramps, STEP, one frame)");
    bad = 0;
    for (const m of mixes) { const c = new Int16Array(out.buffer.slice(out.byteOffset + o, out.byteOffset + o + 256)); o += 256; if (!c.every((v, i) => v === m[i])) bad++; }
    ok(!bad, "wt: JS wf_mix = eng_wave.c's wf_mix");
    bad = 0;
    for (const m of maps) { const c = out.readInt32LE(o); o += 4; if (c !== m) bad++; }
    ok(!bad, "wt: JS wf_map + the user grid = eng_wave.c's wf_map");
    bad = 0;
    for (const b of builds) { const c = new Int16Array(out.buffer.slice(out.byteOffset + o, out.byteOffset + o + 256)); o += 256; if (!c.every((v, i) => v === b[i])) bad++; }
    ok(!bad && o === out.length, "wt: JS decode + frame build = design.md's C (linear, mu-law, gains)");
  } finally { rmSync(dir, { recursive: true, force: true }); }
}

/* (phase 3) the firmware's own frame build (firmware/src/wt_play.c, built alone: WT_PURE) against the JS preview: its
 * MULAW table, its grid (wave_block's for a user table), its frames from a stored table (codes and gains in place, as
 * through the FM-1's XIP window); then, with the host tests' headers there (build/gen), WAVE itself: the firmware's
 * engine built for the host (tests/wavetable_play_test.c dump) plays a .jwt made here, its RAM frames dumped */
function firmware(ok) {
  let cc = "cc";
  try { execFileSync(cc, ["--version"], { stdio: "ignore" }); } catch { console.log("wt: the firmware's reader (no cc)".padEnd(64), "skip"); return; }
  const play = readFileSync(join(HERE, "../../firmware/src/wt_play.c"), "utf8");
  const mu = play.slice(play.indexOf("WT_MU[128] = {") + 14, play.indexOf("};", play.indexOf("WT_MU[128] = {"))).split(",").map((v) => +v);
  ok(mu.length === 128 && mu.every((v, c) => v === C.LUT[1][c + 128] && -v === C.LUT[1][128 - c]) && C.LUT[1][0] === -32768,
     "wt: the firmware's MULAW table = wt-core.js LUT[1]");
  const dir = mkdtempSync(join(tmpdir(), "wtfw-"));
  try {
    writeFileSync(join(dir, "fw.c"), `#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define WT_PURE 1
static uint8_t nor[0x100000];
#define WT_XIP(off) (nor + (off))
#include "wt_play.c"
static int rd(void *p, size_t n) { return fread(p, 1, n, stdin) == n; }
int main(void) {
  int32_t kind;
  while (rd(&kind, 4)) {
    if (kind == 0) {            /* the MULAW table: 128 int16 */
      rd(wt_mu, sizeof wt_mu);
    } else if (kind == 1) {     /* wt_grid: base lo hi nb -> na g0 gs */
      int32_t b, lo, hi, nb, g0, gs, na; rd(&b, 4); rd(&lo, 4); rd(&hi, 4); rd(&nb, 4);
      na = (int32_t)wt_grid(b, lo, hi, (uint32_t)nb, &g0, &gs); fwrite(&na, 4, 1, stdout); fwrite(&g0, 4, 1, stdout); fwrite(&gs, 4, 1, stdout);
    } else {                    /* wt_uframe: a .jwt record (its size, its bytes), pq -> 128 */
      static uint8_t r[256 + 4096]; int32_t n, pq; int16_t out[128];
      rd(&n, 4); rd(r, (size_t)n); rd(&pq, 4);
      memcpy(nor + 0xDA100u + 3u * 256u, r, 256); memcpy(nor + 0xD0000u + 5u * 4096u, r + 256, (size_t)n - 256u);
      wt_m.dir = 0xDA100u; wt_m.sec[3] = 5; wt_m.nf[3] = r[5]; wt_m.enc[3] = r[9]; wt_m.gf[3] = (uint8_t)(r[8] >> 2 & 1u);
      wt_uframe(3, pq, out); fwrite(out, 2, 128, stdout);
    }
  }
  return 0;
}
`);
    execFileSync(cc, ["-O1", "-std=c99", "-Wall", "-Wno-unused-function", "-I", join(HERE, "../../firmware/src"), "-o", join(dir, "fw"), join(dir, "fw.c")]);
    const R = C.rng(11), ri = (lo, hi) => lo + Math.floor(R() * (hi - lo + 1));
    const parts = [], i32 = (...v) => parts.push(Buffer.from(Int32Array.from(v).buffer));
    i32(0); parts.push(Buffer.from(Int16Array.from(mu).buffer));
    const grids = [];
    for (let k = 0; k < 300; k++) {
      const base = ri(0, 127) << 8, lo = k % 7 === 0 ? base : Math.max(0, base - ri(0, 127 << 8)), hi = k % 7 === 0 ? base : Math.min(127 << 8, base + ri(0, 127 << 8));
      i32(1, base, lo, hi, 0); grids.push(C.userGrid(base, lo, hi));
    }
    const builds = [];
    for (let k = 0; k < 160; k++) {
      const enc = k & 1, nf = [1, 2, 5, 17, 32][k % 5], codes = Int8Array.from({ length: nf * 128 }, () => ri(-128, 127));
      const gains = k % 4 === 0 ? null : Uint8Array.from({ length: nf }, () => ri(0, 255));
      const jwt = C.makeJwt({ name: `T${k}`, frames: nf, enc, flags: gains ? C.FL_GAIN : 0, codes, gains, dw: new Int8Array(132) });
      const t = C.parseJwt(jwt), pq = k % 9 === 0 ? (k % 2 ? 127 << 8 : 0) : ri(-300, (127 << 8) + 300);
      i32(2, jwt.length); parts.push(Buffer.from(jwt)); i32(pq);
      builds.push(C.userFrame(C.decodeTable(t), nf, pq));
    }
    const out = execFileSync(join(dir, "fw"), { input: Buffer.concat(parts), maxBuffer: 1 << 26 });
    let o = 0, bad = 0;
    for (const g of grids) { const na = out.readInt32LE(o), g0 = out.readInt32LE(o + 4), gs = out.readInt32LE(o + 8); o += 12; if (na !== g.na || g0 !== g.g0 || gs !== g.gs) bad++; }
    ok(!bad, "wt: the firmware's user grid (wt_play.c wt_grid) = wt-core.js userGrid");
    bad = 0;
    for (const b of builds) { const c = new Int16Array(out.buffer.slice(out.byteOffset + o, out.byteOffset + o + 256)); o += 256; if (!c.every((v, i) => v === b[i])) bad++; }
    ok(!bad && o === out.length, "wt: the firmware's frame build (wt_play.c wt_uframe, from a .jwt in place) = the JS preview's");
    /* WAVE itself, as the host tests build the firmware */
    const root = join(HERE, "../..");
    let gen = true;
    try { readFileSync(join(root, "build/gen/felucca_tables.h")); } catch { gen = false; }
    if (!gen) { console.log("wt: WAVE playing a .jwt (no build/gen: the host tests' headers)".padEnd(64), "skip"); return; }
    execFileSync(cc, ["-std=gnu99", "-O1", "-w", "-I", join(root, "build/gen"), "-I", join(root, "firmware/src"), "-I", join(root, "tests"),
                      "-o", join(dir, "play"), join(root, "tests/wavetable_play_test.c"), "-lm"]);
    const fr = Array.from({ length: 32 }, (_, j) => Float64Array.from({ length: 128 }, (_, i) =>
      0.8 * (Math.sin(TAU * i / 128) * (1 - j / 31) + (j / 31) * Math.sin(TAU * 3 * i / 128 + j * 0.2) * 0.7)));
    let all = 0, cases = 0;
    for (const [enc, pos, lfo] of [[C.ENCODE_SMOOTH, 70, 0], [C.ENCODE_SMOOTH, 64, 50], [{ ...C.ENCODE_PLAIN, enc: C.ENC_MULAW }, 20, 30], [{ ...C.ENCODE_SMOOTH, enc: C.ENC_MULAW }, 127, 63]]) {
      const e = C.encodeTable(fr, { ...enc, rnd: C.rng(5) });
      const jwt = C.makeJwt({ name: "E2E", frames: 32, enc: e.enc, flags: e.flags, codes: e.codes, gains: e.gains, dw: C.drumRows(fr) });
      writeFileSync(join(dir, "t.jwt"), jwt);
      const d = JSON.parse(execFileSync(join(dir, "play"), ["dump", join(dir, "t.jwt"), String(pos), String(lfo)], { env: { ...process.env, FVM_NO_COST: "1" } }).toString());
      const g = C.userGrid(d.base, d.lo, d.hi), F = C.buildGrid(C.decodeTable(C.parseJwt(jwt)), 32, g);
      cases++;
      all += d.use && d.na === g.na && d.g0 === g.g0 && d.gs === g.gs && d.frames.length === g.na * 128 && d.frames.every((v, i) => v === F[i]) ? 1 : 0;
    }
    ok(all === cases, `wt: WAVE playing a .jwt on the host firmware: its RAM frames = the JS preview's grid, bit for bit (${all}/${cases})`);
  } finally { rmSync(dir, { recursive: true, force: true }); }
}

/* the preview's voice: a grid over a moving POS, the block ramp, the read: what a voice plays, sample for sample */
function voice(ok) {
  const fr = Array.from({ length: 32 }, (_, j) => Float64Array.from({ length: 128 }, (_, i) => Math.sin(TAU * i / 128 + j * 0.1) * (0.5 + j / 62)));
  const dec = C.referenceTable(fr);
  const g = C.userGrid(64 << 8, 0, 127 << 8);
  ok(g.na === 8 && g.g0 <= 0 && g.g0 + 7 * g.gs >= 127 << 8, "wt: a full sweep: eight grid frames cover POS 0..127");
  const F = C.buildGrid(dec, 32, g);
  const at = (pq) => C.userFrame(dec, 32, pq);
  ok(F.subarray(0, 128).every((v, i) => v === at(g.g0)[i]) && C.userGrid(40 << 8, 40 << 8, 40 << 8).na === 1, "wt: grid frames are user frames; at rest one");
  ok(at(127 << 8).every((v, i) => v === dec[31 * 128 + i]) && at(0).every((v, i) => v === dec[i]), "wt: POS 0 and 127 are frames 0 and 31 exactly");
  const mid = at(Math.round((127 << 8) * 15.5 / 31));
  ok(mid.every((v, i) => Math.abs(v - (dec[15 * 128 + i] + dec[16 * 128 + i]) / 2) <= 2), "wt: halfway between two stored frames");
  const { fa, dfa } = C.blockRamp(g, 30 << 8, 34 << 8, 32);
  ok(fa > C.wfMap(g, (30 << 16)) && fa + dfa * 31 <= C.wfMap(g, 34 << 16) + 31, "wt: the block ramp glides POS across the block");
}

/* the page: every word in English and Spanish, the links in */
function page(ok) {
  const ui = readFileSync(join(HERE, "wt-ui.js"), "utf8"), html = readFileSync(join(HERE, "index.html"), "utf8");
  const keys = (name) => { const a = ui.indexOf(`const ${name} = {`), b = ui.indexOf("\n};", a); return [...ui.slice(a, b).matchAll(/\b(\w+): "/g)].map((m) => m[1]).sort(); };
  const en = keys("EN"), es = keys("ES"), used = [...new Set([...html.matchAll(/data-t="(\w+)"/g)].map((m) => m[1]))];
  ok(en.length > 80 && en.join() === es.join(), "wt: the page: every word in English and Spanish");
  ok(used.every((k) => en.includes(k)), "wt: the page: every data-t has its words");
  const emu = readFileSync(join(HERE, "../emu/index.html"), "utf8"), site0 = readFileSync(join(HERE, "../make_site.py"), "utf8");
  ok(/id="sendfm" data-t="bSendFm"/.test(html) && /id="sendemu" data-t="bSendEmu"/.test(html) && !/disabled data-t="bSend/.test(html) &&
     ["wtList", "wtWrite", "wtRead", "wtOp"].every((f) => ui.includes(`BK.${f}(`)) && /new BroadcastChannel\("jiant-wt"\)/.test(ui) &&
     /new BroadcastChannel\("jiant-wt"\)/.test(emu) && /edport/.test(emu.slice(emu.indexOf('"jiant-wt"'))) &&
     /fm1backup\.js", wt \/ "fm1backup\.js"/.test(site0), "wt: the page: send to the FM-1 / the emulator, list, read, rename, move, delete (phase 2)");
  ok(/if \(D\.list && S\.slot >= D\.list\.nslot\) \{ say\(t\("devNoSlot"/.test(ui) && /U1\.\.U6/.test(html) && !/U1\.\.U8/.test(html),
     "wt: the page: the device's slot count (BYTE v1.4b3: 6): a library slot past it (U7, U8) not sent, said; U1..U6 in the words");
  const site = readFileSync(join(HERE, "../make_site.py"), "utf8"), land = readFileSync(join(HERE, "../landing/index.html"), "utf8");
  ok(/"index.html", "wt-core.js", "wt-ui.js"/.test(site) && /href="webapp\/wavetables\/"/.test(land) &&
     /webapp\/wavetables\//.test(readFileSync(join(HERE, "../emu/index.html"), "utf8")), "wt: the page: published (make_site.py), linked from home and the emulator");
}

export async function wtTests(ok) {
  page(ok);
  periods(ok);
  frames(ok);
  const res = encoders(ok);
  jwt(ok, res);
  wavs(ok);
  reader(ok);
  firmware(ok);
  voice(ok);
}

if (import.meta.url === `file://${process.argv[1]}`) {
  let failed = 0;
  await wtTests((cond, what) => { console.log(`${what.padEnd(64)} ${cond ? "ok" : "FAIL"}`); if (!cond) failed++; });
  process.exit(failed ? 1 : 0);
}
