// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
// Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// fm1backup.js against a simulated device: 7-bit packing, CRC, manifest checks, a full capture,
// validation before the first write, restore order (live music last) and abort on a failed chunk.
import { BACKUP_IDS, BACKUP_IDS_8, songsNotRestored, BACKUP_CMD, bkU32, bkR32, bkPack, bkUnpack, bkCrc, bkManifest, readBackup, captureBackup, restoreBackup,
         WT_CMD, wtList, wtRead, wtWrite, wtOp, wtRecordId } from "./fm1backup.js";

let fails = 0;
const ok = (c, what) => { console.log(`${what.padEnd(72)} ${c ? "ok" : "FAIL"}`); if (!c) fails++; };
const throws = (f) => { try { f(); return false; } catch { return true; } };
const athrows = async (f) => { try { await f(); return false; } catch { return true; } };

const rnd = (n, seed) => Uint8Array.from({ length: n }, (_, i) => (i * 131 + seed * 17 + (i >> 3)) & 255);
ok(bkR32(bkU32(0xdeadbeef)) === 0xdeadbeef && bkCrc(new TextEncoder().encode("123456789")) === 0xcbf43926, "backup: numbers and CRC-32");
const b = rnd(1000, 1);
ok(bkUnpack(bkPack(b), b.length).every((v, i) => v === b[i]), "backup: 7-bit pack / unpack round trip");
ok(throws(() => bkUnpack([...bkPack(b.subarray(0, 14)), 0], 14)), "backup: trailing bytes refused");

/* a device: objects by id, the order of writes */
function device(objs, opt = {}) {
  const d = { objs: new Map(objs), log: [], staged: null };
  d.request = async ([cmd, a]) => {
    if (cmd === BACKUP_CMD.LIST) {
      const ids = opt.ids || BACKUP_IDS, out = [1, 0, ids.length];
      for (const id of ids) { const v = d.objs.get(id) || new Uint8Array(0); out.push(id, ...bkU32(v.length), ...bkU32(v.length ? bkCrc(v) : 0)); }
      return out;
    }
    if (cmd === BACKUP_CMD.GET) {
      const id = a[0], off = bkR32(a, 1), n = a[6] | a[7] << 7, v = d.objs.get(id);
      if (opt.changeOnGet === id && off === 0) v[0] ^= 1;
      return [id, 0, ...bkU32(off), n & 127, n >> 7, ...bkPack(v.subarray(off, off + n))];
    }
    if (cmd === BACKUP_CMD.PUT) {
      const [op, id] = a;
      if (op === 0 && id > (opt.maxId ?? 63)) { d.log.push(`refused ${id}`); return [op, id, 1]; }   // (an older firmware)
      if (op === 0) { d.staged = { id, size: bkR32(a, 2), crc: bkR32(a, 7), bytes: [] }; return [op, id, 0]; }
      if (op === 1) {
        if (opt.failChunk === id) return [op, id, 2];
        const off = bkR32(a, 2), p = a.slice(7), n = Math.min(256, d.staged.size - off);
        d.staged.bytes.push(...bkUnpack(p, n)); return [op, id, 0];
      }
      if (op === 2) { const s = Uint8Array.from(d.staged.bytes); const rc = bkCrc(s) === d.staged.crc ? 0 : 2; if (!rc) { d.objs.set(id, s); d.log.push(id); } return [op, id, rc]; }
      if (op === 3) { d.log.push(`abort ${id}`); return [op, id, 0]; }
    }
    throw new Error(`unexpected ${cmd}`);
  };
  return d;
}
const objs = [[0, rnd(3388, 2)], [1, rnd(1200, 3)], [2, rnd(3388, 4)], [6, rnd(3080, 5)]];
const dev = device(objs);
const file = await captureBackup(dev.request, "TEST");
ok(file.objects.length === BACKUP_IDS.length && file.objects[0].size === 3388 && file.objects[3].size === 0, "backup: capture lists every object, empty ones as 0");
ok(readBackup(JSON.stringify(file)).objects[2].bytes.every((v, i) => v === objs[2][1][i]), "backup: capture -> file -> bytes round trip");
ok(await athrows(() => captureBackup(device(objs.map(([i, v]) => [i, v.slice()]), { changeOnGet: 2 }).request, "TEST")), "backup: a device that changes during capture fails the capture");

const bad = JSON.parse(JSON.stringify(file)); bad.objects[2].crc ^= 1;
ok(throws(() => readBackup(bad)), "backup: a damaged file is refused");
const noRun = JSON.parse(JSON.stringify(file)); noRun.objects[0] = { ...noRun.objects[0], size: 0, crc: 0, data: "" };
ok(throws(() => readBackup(noRun)), "backup: a file without the current music is refused");
ok(throws(() => bkManifest([1, 0, 3])), "backup: a short manifest is refused");
{ // a device still on Felucca lists its user sample slots (ids 32..34, up to 80 KiB each): left out, the rest kept
  const ids = [...BACKUP_IDS, 32, 33, 34], a = [1, 0, ids.length];
  for (const id of ids) a.push(id, ...bkU32(id >= 32 && id <= 34 ? 81920 : 100 + id), ...bkU32(id + 1));
  const m = bkManifest(a);
  ok(m.length === BACKUP_IDS.length && m.skipped === 3 && m.every((o, i) => o.id === BACKUP_IDS[i] && o.size === 100 + o.id),
     "backup: a Felucca manifest with sample slots: they are skipped, the rest kept");
}

const target = device([]);
const damaged = JSON.parse(JSON.stringify(file)); damaged.objects[6].crc ^= 1;
ok(await athrows(() => restoreBackup(target.request, damaged)) && target.log.length === 0, "backup: restore validates every byte before the first write");
await restoreBackup(target.request, file);
const order = target.log.filter((x) => typeof x === "number");
ok(order.at(-1) === 0 && order.at(-2) === 1 && order.indexOf(2) < order.indexOf(1), "backup: restore order: projects, banks, settings, live music last");
ok([0, 1, 2, 6].every((id) => target.objs.get(id).every((v, i) => v === objs.find((o) => o[0] === id)[1][i])), "backup: restored objects equal the source");
{   /* the FM6 patch bank (id 8) and the archives of firmware before it (8 objects, no id 8) */
  ok(BACKUP_IDS.length === 35 && file.objects.some((o) => o.id === 8) && file.objects.some((o) => o.id === 9) &&
     file.objects.some((o) => o.id === 10) && file.objects.filter((o) => o.id >= 40).length === 24 &&
     !file.objects.some((o) => o.id >= 32 && o.id <= 34) && Math.max(...BACKUP_IDS) === 63,
     "backup: 35 objects: id 8 (the retired FM6 bank), 9 (user presets' FM6 patches), 10 the song index, 40..63 the 6 songs");
  const v3 = JSON.parse(JSON.stringify(file)); v3.objects = v3.objects.filter((o) => o.id <= 9);
  ok(readBackup(v3).objects.length === 10, "backup: an archive of Felucca 1.0.3 .. JIANT 0.2 (10 objects, no songs) still reads");
  const v2 = JSON.parse(JSON.stringify(v3)); v2.objects = v2.objects.filter((o) => o.id !== 9);
  ok(readBackup(v2).objects.length === 9, "backup: an archive of 1.0..1.0.2 (9 objects, the bank as id 8) still reads");
  const old = JSON.parse(JSON.stringify(v3)); old.objects = old.objects.filter((o) => o.id !== 8 && o.id !== 9);
  ok(readBackup(old).objects.length === 8, "backup: an archive of the 8 objects before FM6 still reads");
  const odd = JSON.parse(JSON.stringify(file)); odd.objects = odd.objects.filter((o) => o.id !== 5);
  ok(throws(() => readBackup(odd)), "backup: an archive missing another object is refused");
}
{   /* archives with the retired user sample slots (ids 32..34, any content): those entries are skipped */
  const smp = (id, n) => { const v = rnd(n, id); let s = ""; for (const x of v) s += String.fromCharCode(x);
    return { id, size: n, crc: n ? bkCrc(v) : 0, data: btoa(s) }; };
  const withSmp = (f) => { const c = JSON.parse(JSON.stringify(f)); c.objects.push(smp(32, 5000), smp(33, 0), smp(34, 90000)); return c; };
  const f10 = JSON.parse(JSON.stringify(file)); f10.objects = f10.objects.filter((o) => o.id <= 9);
  const a13 = withSmp(f10), r13 = readBackup(a13);
  ok(r13.objects.length === 10 && r13.objects.every((o, i) => o.id === BACKUP_IDS[i]), "backup: an archive with sample slots (13 objects) reads, ids 32..34 skipped");
  const v2 = JSON.parse(JSON.stringify(f10)); v2.objects = v2.objects.filter((o) => o.id !== 9);
  const old = JSON.parse(JSON.stringify(f10)); old.objects = old.objects.filter((o) => o.id !== 8 && o.id !== 9);
  ok(readBackup(withSmp(v2)).objects.length === 9 && readBackup(withSmp(old)).objects.length === 8,
    "backup: 12- and 11-object archives with sample slots read too");
  const to = device([]);
  await restoreBackup(to.request, a13);
  ok(!to.log.some((x) => typeof x === "number" && x >= 32) && to.log.at(-1) === 0 && [0, 1, 2, 6].every((id) => to.objs.has(id)),
    "backup: restoring it writes no sample slot, the rest restored");
  const short = withSmp(file); short.objects = short.objects.filter((o) => o.id !== 5);
  ok(throws(() => readBackup(short)), "backup: an archive with sample slots but missing another object is refused");
}
{   /* 1.0.3: an old archive with a bank restores its id 8 (after 6, 7); a new archive onto 1.0.2 skips id 9 */
  const bankBytes = rnd(3472, 8), patches = rnd(3728, 9);
  const v2dev = device([...objs, [8, bankBytes]]);
  const v2file = await captureBackup(async ([cmd, a]) => {   // (a 1.0.2 device: 9 objects)
    const r = await v2dev.request([cmd, a]);
    if (cmd !== BACKUP_CMD.LIST) return r;
    const n = r[2], keep = [];
    for (let i = 0; i < n; i++) if (r[3 + i * 11] <= 8) keep.push(...r.slice(3 + i * 11, 14 + i * 11));
    return [1, 0, keep.length / 11, ...keep];
  }, "1.0.2");
  const to103 = device([]);
  await restoreBackup(to103.request, v2file);
  const lg = to103.log.filter((x) => typeof x === "number");
  ok(v2file.objects.length === 9 && lg.indexOf(8) > lg.indexOf(7) && lg.indexOf(7) > lg.indexOf(6) &&
     to103.objs.get(8).every((v, i) => v === bankBytes[i]), "backup: a 1.0.2 archive (id 8, the bank) restores, its bank after the user presets");
  const newFile = await captureBackup(device([...objs, [9, patches]]).request, "1.0.3");
  const to102 = device([], { maxId: 8 });
  await restoreBackup(to102.request, newFile);
  ok(to102.log.includes("refused 9") && !to102.objs.has(9) && to102.log.at(-1) === 0,
    "backup: a 1.0.3 archive onto older firmware: id 9 skipped, the rest restored");
  const to103b = device([]);
  await restoreBackup(to103b.request, newFile);
  ok(to103b.objs.get(9).every((v, i) => v === patches[i]), "backup: a 1.0.3 archive restores id 9");
  const songs = await captureBackup(device([...objs, [10, rnd(1328, 10)], [45, rnd(3840, 11)]]).request, "0.3");
  const to02 = device([], { maxId: 9 });
  await restoreBackup(to02.request, songs);
  ok(to02.log.includes("refused 10") && to02.log.includes("refused 45") && to02.objs.has(2) && to02.log.at(-1) === 0,
    "backup: a JIANT archive with songs onto older firmware: the songs skipped, the rest restored");
  const to03 = device([]);
  await restoreBackup(to03.request, songs);
  ok(to03.objs.get(10).length === 1328 && to03.objs.get(45).every((v, i) => v === rnd(3840, 11)[i]),
    "backup: the song index (10) and a song's section (45: song 2, section B) restore");
}
{   /* (V10.6p) 6 songs: a device still on 8 (an older JIANT, before the update) backs up all 43 objects, songs 7-8
     * included; that archive onto 6 songs: 1..6 restored, 7-8 refused (nothing written) and reported; onto 8 songs all */
  const s7 = rnd(3840, 21), s8 = rnd(3840, 22), s6 = rnd(3840, 23);
  const old8 = device([...objs, [10, rnd(1328, 10)], [60, s6], [65, s7], [71, s8]], { ids: BACKUP_IDS_8, maxId: 71 });
  const f8 = await captureBackup(old8.request, "V10.6o");
  ok(f8.objects.length === 43 && f8.objects.find((o) => o.id === 65).size === 3840 && readBackup(JSON.stringify(f8)).objects.length === 43,
    "6 songs: a backup on 8-song firmware keeps all 43 objects, songs 7-8 included");
  const to6 = device([]), r6 = await restoreBackup(to6.request, f8);
  ok(to6.log.includes("refused 65") && to6.log.includes("refused 71") && !to6.objs.has(65) && to6.objs.get(60).every((v, i) => v === s6[i]) &&
     to6.objs.has(10) && to6.log.at(-1) === 0 && JSON.stringify(r6.notRestored) === "[65,71]" &&
     JSON.stringify(songsNotRestored(r6.notRestored)) === "[7,8]",
    "6 songs: an 8-song archive restores songs 1-6, songs 7-8 refused and reported");
  const to8 = device([], { maxId: 71 }), r8 = await restoreBackup(to8.request, f8);
  ok(to8.objs.get(65).every((v, i) => v === s7[i]) && !r8.notRestored.length, "6 songs: the same archive onto 8-song firmware restores all");
  const f6 = await captureBackup(device(objs).request, "V10.6p"), back8 = device([], { maxId: 71 });
  await restoreBackup(back8.request, f6);
  ok(f6.objects.length === 35 && back8.log.at(-1) === 0 && !songsNotRestored([10, 9]).length,
    "6 songs: a 6-song archive (35 objects) restores onto 8-song firmware (a downgrade)");
}
{   /* (v1.3b5) the user wavetables in the full backup: a device with them (editor protocol 1.7, 101..106) */
  const jwt = (seed, nf = 32) => {                     // a .jwt record (wt-core.js makeJwt's layout)
    const r = rnd(256 + nf * 128, seed);
    r.set([0x4a, 0x57, 0x54, 0x31, 1, nf, 7, 8, 4, seed & 1], 0);
    for (let i = 0; i < 12; i++) r[12 + i] = "TABLE ".charCodeAt(i) || 0x20;
    r[12 + 6] = 0x30 + (seed % 10); for (let i = 7; i < 12; i++) r[12 + i] = 0x20;
    const dv = new DataView(r.buffer); dv.setUint32(28, nf * 128, true); dv.setUint32(24, bkCrc(r.subarray(32)), true);
    return r;
  };
  /* the device: wt[slot] a record, the order of its writes in log; old: no wavetables (no reply: a timeout) */
  function wtDevice(objs0, tabs, opt = {}) {
    const d = device(objs0), base = d.request, wt = new Map(tabs), x = {};
    d.wt = wt;
    d.request = async ([cmd, a], o) => {
      if (cmd < WT_CMD.LIST || cmd > WT_CMD.GET) return base([cmd, a], o);
      if (opt.old) { const e = new Error("timed out"); e.timeout = true; throw e; }
      if (cmd === WT_CMD.LIST) {
        const ns = opt.nslot || 8, out = [1, 0, ns, ns, ns - wt.size];
        for (let k = 0; k < ns; k++) {
          const r = wt.get(k);
          out.push(r ? 1 : 0, r ? r[5] : 0, r ? 8 : 0, r ? r[9] : 0, r ? r[8] : 0, 0, 1, 0, ...bkU32(r ? wtRecordId(r) : 0),
                   ...Array.from({ length: 12 }, (_, i) => (r ? r[12 + i] : 0x20)));
        }
        return out;
      }
      if (cmd === WT_CMD.GET) {
        const k = a[0], off = bkR32(a, 1), n = a[6] | a[7] << 7, r = wt.get(k);
        if (!r) return [k, 6, ...bkU32(0), 0, 0];
        return [k, 0, ...bkU32(off), n & 127, n >> 7, ...bkPack(r.subarray(off, off + n))];
      }
      if (cmd === WT_CMD.BEGIN) {
        if (a[0] >= (opt.nslot || 8)) { d.log.push(`wt past ${a[0]}`); return [a[0], 1]; }   /* (as the firmware: rc 1) */
        x.k = a[0]; x.size = bkR32(a, 1); x.crc = bkR32(a, 6); x.b = []; return [a[0], 0];
      }
      if (cmd === WT_CMD.DATA) { const off = bkR32(a, 1), n = Math.min(256, x.size - off); x.b.push(...bkUnpack(a.slice(6), n)); return [a[0], 0, ...bkU32(off + n)]; }
      if (cmd === WT_CMD.END) {
        if (a[1] === 1) { d.log.push(`wt abort ${a[0]}`); return [a[0], 0, ...bkU32(0)]; }
        const r = Uint8Array.from(x.b);
        if (bkCrc(r) !== x.crc) return [a[0], 2, ...bkU32(0)];
        wt.set(x.k, r); d.log.push(`wt ${x.k}`); return [a[0], 0, ...bkU32(wtRecordId(r))];
      }
      if (cmd === WT_CMD.OP) {
        if (a[0] === 0) wt.delete(a[1]);
        if (a[0] === 2) { const p = wt.get(a[1]), q = wt.get(a[2]); if (q) wt.set(a[1], q); else wt.delete(a[1]); if (p) wt.set(a[2], p); else wt.delete(a[2]); }
        return [a[0], 0];
      }
      throw new Error(`unexpected ${cmd}`);
    };
    return d;
  }
  const T0 = jwt(1), T3 = jwt(4, 9), T7 = jwt(7, 1);
  const src = wtDevice(objs, [[0, T0], [3, T3], [7, T7]]);
  const wf = await captureBackup(src.request, "BYTE v1.3b5");
  ok(wf.wavetables.length === 3 && wf.wavetables.map((w) => w.slot).join() === "0,3,7" && wf.wavetables[1].size === 256 + 9 * 128 &&
     wf.version === 1 && wf.objects.length === BACKUP_IDS.length, "backup: the user wavetables captured (U1, U4, U8), the file still version 1");
  const back = readBackup(JSON.stringify(wf));
  ok(back.wavetables[0].bytes.every((v, i) => v === T0[i]) && back.wavetables[2].id === wtRecordId(T7), "backup: a table round trip: file -> bytes");
  const dst = wtDevice([], [[3, jwt(9)], [5, jwt(5)]]);
  const done = await restoreBackup(dst.request, wf);
  const lg = dst.log;
  ok(dst.wt.get(0).every((v, i) => v === T0[i]) && dst.wt.get(3).every((v, i) => v === T3[i]) && dst.wt.get(7).length === 256 + 128 &&
     dst.wt.has(5) && !done.wavetablesNotRestored.length, "backup: restored into their slots (U4 replaced), a slot the file has none for kept");
  ok(lg.indexOf("wt 7") < lg.indexOf(0) && lg.indexOf("wt 0") < lg.indexOf(2) && lg.at(-1) === 0, "backup: the tables first, the music (which names them) after, live last");
  const onOld = wtDevice([], [], { old: true }), r2 = await restoreBackup(onOld.request, wf);
  ok(JSON.stringify(r2.wavetablesNotRestored) === "[0,3,7]" && onOld.objs.has(0) && onOld.log.at(-1) === 0,
     "backup: onto firmware without wavetables: they are left out and said, the rest restored");
  const on6 = wtDevice([], [], { nslot: 6 }), r6w = await restoreBackup(on6.request, wf);
  ok(JSON.stringify(r6w.wavetablesNotRestored) === "[7]" && on6.wt.has(0) && on6.wt.has(3) && !on6.wt.has(7) && on6.log.at(-1) === 0,
     "backup: onto a device with 6 slots (JIANT FM): U8 left out and said, U1 U4 and the rest restored");
  /* (BYTE v1.4b3) six slots: what it lists is what a backup holds; a file of an 8-slot device onto it: U7, U8 never sent */
  const b6 = wtDevice(objs, [[0, T0], [5, T3]], { nslot: 6 }), f6 = await captureBackup(b6.request, "BYTE v1.4b2");
  ok(f6.wavetables.map((w) => w.slot).join() === "0,5" && (await wtList(b6.request)).nslot === 6 &&
     (await wtList(b6.request)).slots.length === 6, "backup: from a 6-slot BYTE (v1.4b3): its U1..U6 captured, nslot 6");
  const t6 = wtDevice([], [[1, jwt(3)]], { nslot: 6 }), r6 = await restoreBackup(t6.request, wf);
  ok(JSON.stringify(r6.wavetablesNotRestored) === "[7]" && !t6.log.some((x) => String(x).startsWith("wt past")) &&
     t6.wt.get(0).every((v, i) => v === T0[i]) && t6.wt.get(3).every((v, i) => v === T3[i]) && t6.wt.has(1) && t6.log.at(-1) === 0,
     "backup: an 8-slot file onto a 6-slot BYTE: U1 U4 restored, U8 said and never sent, U2 kept, the music after");
  ok(await athrows(() => wtWrite(t6.request, 6, T0)) && t6.log.at(-1) === "wt past 6" && !t6.wt.has(6),
     "wavetables: a write past the device's slots (U7 on 6) refused by it (rc 1), nothing stored");
  const fromOld = await captureBackup(wtDevice(objs, [], { old: true }).request, "BYTE v1.3b3");
  ok(fromOld.wavetables === undefined && readBackup(fromOld).objects.length === BACKUP_IDS.length,
     "backup: from firmware without wavetables: no \"wavetables\" (the file as before)");
  const oldFile = JSON.parse(JSON.stringify(file)), to = wtDevice([], [[2, T3]]), r3 = await restoreBackup(to.request, oldFile);
  ok(!to.log.some((x) => String(x).startsWith("wt")) && to.wt.get(2) === T3 && r3.wavetablesNotRestored.length === 0 && to.log.at(-1) === 0,
     "backup: an old backup (no wavetables) restores as before, the device's tables untouched");
  const bad1 = JSON.parse(JSON.stringify(wf)); bad1.wavetables[1].data = bad1.wavetables[0].data;
  const bad2 = JSON.parse(JSON.stringify(wf)); bad2.wavetables.push({ ...bad2.wavetables[0] });
  const bad3 = JSON.parse(JSON.stringify(wf)); bad3.wavetables[0].slot = 8;
  const t2 = wtDevice([], []);
  ok(throws(() => readBackup(bad1)) && throws(() => readBackup(bad2)) && throws(() => readBackup(bad3)) &&
     await athrows(() => restoreBackup(t2.request, bad1)) && !t2.log.length, "backup: a damaged table, a slot twice, a slot past U8: refused before any write");
  /* the protocol helpers (the converter's): list, read, write, rename, move, delete */
  const dv = wtDevice([], []);
  const id = await wtWrite(dv.request, 2, T3), l1 = await wtList(dv.request);
  ok(id === wtRecordId(T3) && l1.slots[2].state === 1 && l1.slots[2].frames === 9 && l1.free === 7 && l1.slots[2].name === "TABLE 4",
     "wavetables: write, then LIST: the slot, its frames, its name, its id");
  const rb = await wtRead(dv.request, 2);
  ok(rb.length === T3.length && rb.every((v, i) => v === T3[i]), "wavetables: read back byte for byte");
  await wtOp(dv.request, "move", 2, 6); await wtOp(dv.request, "delete", 6, 0);
  ok(!dv.wt.size && throws(() => wtRecordId(new Uint8Array(300))), "wavetables: move, delete; a record that is no table refused");
  const bad = T0.slice(), n0 = dv.log.length; bad[400] ^= 1;
  ok(await athrows(() => wtWrite(dv.request, 1, bad)) && dv.log.length === n0 && !dv.wt.has(1), "wavetables: a record whose CRC is wrong is not sent");
}
const failing = device([], { failChunk: 2 });
ok(await athrows(() => restoreBackup(failing.request, file)) && failing.log.includes("abort 2") && !failing.log.includes(0), "backup: a refused chunk aborts that object and stops before the live music");

console.log(fails ? `BACKUP WEB TESTS FAILED (${fails})` : "backup web tests passed");
process.exit(fails ? 1 : 0);
