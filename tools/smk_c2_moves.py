#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""(V10.9.07, SMK-37) tools/smk_c2_moves.txt from an SMK build: the app slot's functions (.text) that only the second
code segment's code (.c2) calls or names, directly or through other such functions, never the sound's pinned code
(tools/audio_layout_smk37.txt), never one whose address is stored as data. tools/build.py moves them into the segment
in the RAM-only SMK build (SMK_C2_MOVES) and c2_check holds them to the segment's rules. Run it on the ELF of an SMK
build (with or without the list applied: what is already moved stays listed):
  tools/smk_c2_moves.py build/smk37-pro > tools/smk_c2_moves.txt"""
import bisect
import os
import re
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else SRC / "build" / "smk37-pro")
    od = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli" / "toolchain")) / "common" / "bin" / "objdump"
    syms = subprocess.run([od, "-t", out / "felucca.elf"], capture_output=True, text=True, check=True).stdout
    dis = subprocess.run([od, "-d", out / "felucca.elf"], capture_output=True, text=True, check=True).stdout
    sect, size = {}, {}
    for ln in syms.splitlines():
        p = ln.split()
        if len(p) >= 5 and " F " in ln:
            sect[p[-1]], size[p[-1]] = p[-3], int(p[-2], 16)
    pinned = {p[2] for p in (ln.split() for ln in (SRC / "tools" / "audio_layout_smk37.txt").read_text().splitlines())
              if len(p) == 3 and p[1] in ("@", "a", "r", "c")}
    starts = sorted((int(ln.split()[0], 16), int(ln.split()[-2], 16), ln.split()[-1]) for ln in syms.splitlines()
                    if " F " in ln and len(ln.split()) >= 5)
    at = [a for a, _, _ in starts]

    def owner(addr):
        i = bisect.bisect_right(at, addr) - 1
        return starts[i][2] if i >= 0 and addr < starts[i][0] + max(starts[i][1], 1) else None
    graph, cur = {}, None                                # (as build.py c2_check reads the disassembly)
    for ln in dis.splitlines():
        m = re.match(r"^([A-Za-z_$][\w.$]*):$", ln.strip())
        if m:
            cur = m.group(1)
            graph.setdefault(cur, set())
            continue
        if cur is None:
            continue
        for c in re.finditer(r"<([\w.]+)\s*:\s*([0-9a-f]+)\s*>", ln):
            graph[cur].add(c.group(1).split("+")[0])
        m = re.match(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s+.*\b(?:call|goto)\s+(-?\d+)\b", ln)
        if m:
            o = owner(int(m.group(1), 16) + len(m.group(2).split()) + int(m.group(3)))
            if o and o != cur:
                graph[cur].add(o)
    refby = {}
    for f, cs in graph.items():
        for c in cs - {f}:
            refby.setdefault(c, set()).add(f)
    addr = {a: n for a, _, n in starts}
    in_data = set()
    for blob in ("text.bin", "data.bin"):
        b = (out / blob).read_bytes() if (out / blob).exists() else b""
        for o in range(0, len(b) - 3, 2):
            w = int.from_bytes(b[o:o + 4], "little")
            if w in addr:
                in_data.add(addr[w])
    c2 = {f for f, s in sect.items() if s == ".c2"}
    listed = SRC / "tools" / "smk_c2_moves.txt"
    before = {ln.split()[0] for ln in listed.read_text().splitlines() if ln.strip() and not ln.startswith("#")} \
        if listed.exists() else set()
    seg = c2 - before                                    # (the segment's own code: what was moved is a candidate again)
    cand = {f for f, s in sect.items() if (s == ".text" or f in before) and f not in pinned and f not in in_data
            and refby.get(f)}
    changed = True
    while changed:
        changed = False
        for f in list(cand):
            if not refby[f] <= (seg | cand):
                cand.discard(f)
                changed = True
    print("# tools/smk_c2_moves.py: the app's functions only the second code segment calls (SMK-37 RAM-only build,")
    print(f"# tools/build.py SMK_C2_MOVES): {len(cand)} functions, {sum(size[f] for f in cand)} B")
    for f in sorted(cand, key=lambda f: (-size[f], f)):
        print(f"{f} {size[f]}")


if __name__ == "__main__":
    main()
