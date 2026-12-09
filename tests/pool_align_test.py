#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""The linked images' word-accessed overlays on narrower arrays: each must sit on a 4-byte boundary, or the AC79 takes a
misaligned word access (EMU_MSG bit 0, the crash screen's "MA-01"). ui.c anim_st (uint32_t fields) lives in gfx.c
dc_hash's last 64 B, a uint16_t array: the SMK-37 build of V10.8.92 linked it at 0x01C65D4E and crashed on its first
frame, right after the splash (anim_sync). Reads the ELF's symbol table itself (no toolchain).
(JIANT BYTE: the same pattern is BYTE's, since v1.4.2 aligned(4) on every board, gfx.c dc_hash; checked here with the
other type-punned arrays tools/build.py PUNNED names, on the FM-1's ELF and both SMK-37 ELFs: the SMK links them
elsewhere.)
  pool_align_test.py ELF..."""
import struct
import sys

WORD = {"dc_hash": "ui.c anim_st at dc_hash + DC_USE (uint32_t off, tk, nkey, px..)",
        # (BYTE, tools/build.py PUNNED) arrays of narrow elements read as words too
        "comb_buf": "voice.c comb_buf: HIVE's bodies (eng_hive.c hv_bd_t) and the COMB lines' states",
        "drum_kit": "eng_drum.c drum_kit: the kit's words",
        "proj_scratch": "project.c proj_scratch: a project_t read and written as words",
        "fx_gt": "fx.c fx_gt: the gate's words"}


def symbols(path):
    d = open(path, "rb").read()
    if d[:4] != b"\x7fELF" or d[4] != 1:
        raise SystemExit(f"{path}: not a 32-bit ELF")
    e = "<" if d[5] == 1 else ">"
    shoff, = struct.unpack_from(e + "I", d, 0x20)
    shentsize, shnum = struct.unpack_from(e + "HH", d, 0x2E)
    sh = [struct.unpack_from(e + "IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    out = {}
    for s in sh:
        if s[1] != 2:                                  # SHT_SYMTAB
            continue
        stro = sh[s[6]][4]
        for k in range(s[5] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(e + "IIIBBH", d, s[4] + 16 * k)
            n = d[stro + name:d.index(b"\0", stro + name)].decode()
            if n in WORD:
                out[n] = value
    return out


failed = 0
for p in sys.argv[1:]:
    s = symbols(p)
    for n, why in WORD.items():
        ok = n in s and s[n] % 4 == 0
        print(f"pool align: {p}: {n} at {s.get(n, 0):#010x} on 4 ({why}) {'ok' if ok else 'FAIL'}")
        failed += not ok
sys.exit(1 if failed or not sys.argv[1:] else 0)
