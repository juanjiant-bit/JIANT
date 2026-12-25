#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(V10.9.66) the engine picker's overflow explained: for each function that grew between two disassemblies of
build/felucca.o (objdump -d: every engine, then some left out), the calls it no longer makes (what got inlined into it)
   tools/seg_grow.py all.dis off.dis"""
import re
import sys


def parse(path):
    fns, cur = {}, None
    for ln in open(path, errors="replace"):
        m = re.match(r"^[0-9a-f]+ <([\w.$]+)>:", ln)
        if m:
            cur = m.group(1)
            fns[cur] = [0, set()]
            continue
        if cur and re.match(r"^\s+[0-9a-f]+:", ln):
            fns[cur][0] += 1
            for c in re.finditer(r"<([\w.$]+?)(?:\+0x[0-9a-f]+)?>", ln):
                if c.group(1) != cur and not c.group(1).startswith(".L"):
                    fns[cur][1].add(c.group(1))
    return fns


a, b = parse(sys.argv[1]), parse(sys.argv[2])
rows = sorted(((b[f][0] - a[f][0], f) for f in a if f in b and b[f][0] > a[f][0]), reverse=True)
for d, f in rows[:25]:
    print(f"{f}: +{d} insns; no longer calls {sorted(a[f][1] - b[f][1])[:10]}; newly calls {sorted(b[f][1] - a[f][1])[:6]}")
print("gone:", sorted(set(a) - set(b))[:60])
