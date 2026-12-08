#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(flash audit) Per-subsystem flash / RAM budgets and the build's reserves (tools/flash_budget.json).

build.py calls report() after its checks. Each function and object of the image is given to the source file that
defines it (a -g IR of felucca.c, the optimiser off: ~2 s, DISubprogram / DIGlobalVariable), each file to a
subsystem (the json's "subsystems", first match), and each byte to its region:
  flash  .text (the slot) + .c2 (the second segment) + .btapp (the app's part of the Bluetooth segment)
  ramcode  .ram_text .c1_text .hot_text, raw (in the slot packed by boot_bz, ~0.78 of it)
  ram    .data + .bss
String literals: from build/felucca_hot.ll, each to the file of the first function that names it.
FELUCCA_BUDGET=enforce (CI): an exceeded budget or a reserve under its floor fails the build; warn (default): printed.
build/budget.csv: the table, for a CI job to diff against the base branch's.
  flash_budget.py            print the table of the last build (build/)"""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
OUT = SRC / "build"
CFG = SRC / "tools" / "flash_budget.json"
REGION = {".text": "flash", ".c2": "flash", ".bt": "flash", ".ram_text": "ramcode", ".c1_text": "ramcode",
          ".hot_text": "ramcode", ".data": "ram", ".bss": "ram"}


def owners(tc):
    """{symbol: source file} from a -g IR of the unity build (statics in a function: fn.var)"""
    ll = OUT / "budget_dbg.ll"
    subprocess.run([str(tc / "pi32v2/bin/clang"), "-target", "pi32v2", "-Os", "-ffunction-sections", "-fno-builtin",
                    "-w", "-Ifirmware/hal", "-Ifirmware/src", "-Ibuild/gen", '-DFELUCCA_ID="FM-1_909"',
                    "-DFELUCCA_HOTRAM=1", "-g", "-S", "-emit-llvm", "-Xclang", "-disable-llvm-optzns", "-c",
                    "firmware/src/felucca.c", "-o", str(ll)], cwd=SRC, check=True)
    text = ll.read_text()
    files = {m[1]: m[2] for m in re.finditer(r'^!(\d+) = !DIFile\(filename: "([^"]+)"', text, re.M)}
    sp, own = {}, {}
    for m in re.finditer(r'^!(\d+) = distinct !DISubprogram\(name: "([^"]+)",(?: linkageName: "([^"]+)",)? '
                         r'scope: !\d+, file: !(\d+)', text, re.M):
        sp[m[1]] = m[2]
        own[m[3] or m[2]] = files.get(m[4], "?")
    for m in re.finditer(r'^!(\d+) = distinct !DIGlobalVariable\(name: "([^"]+)",(?: linkageName: "[^"]+",)? '
                         r'scope: !(\d+), file: !(\d+)', text, re.M):
        own.setdefault(sp[m[3]] + "." + m[2] if m[3] in sp else m[2], files.get(m[4], "?"))
    ll.unlink()
    return own


def strings(own):
    """[(size, file, section)] of the string literals (no ELF symbol of their own once merged)"""
    ir = (OUT / "felucca_hot.ll").read_text()
    size = {m[1]: (int(m[2]), m[3] or ".rodata.str") for m in re.finditer(
        r'^@"?(\.str[.\d]*)"? = [^\n]*?constant \[(\d+) x i8\][^\n]*?(?:section "([^"]+)")?[^\n]*$', ir, re.M)}
    who, cur = {}, None
    for line in ir.splitlines():
        if line.startswith("define "):
            m = re.search(r'@"?([\w.]+)"?\(', line)
            cur = m[1] if m else None
        elif line.startswith("}"):
            cur = None
        elif cur and ".str" in line:
            for s in re.findall(r'@"?(\.str[.\d]*)"?', line):
                who.setdefault(s, cur)
    return [(n, own.get(who.get(s, ""), "?"), sec) for s, (n, sec) in size.items()]


def table(syms, tc):
    cfg = json.loads(CFG.read_text())
    subs = [(name, re.compile(pat)) for name, pat in cfg["subsystems"]]

    def sub_of(f):
        return next((n for n, p in subs if p.search(f)), "other")
    own = owners(tc)
    use = {n: {"flash": 0, "ramcode": 0, "ram": 0} for n, _ in subs}
    use["other"] = {"flash": 0, "ramcode": 0, "ram": 0}
    btapp = int(re.search(r"\.btapp\.text\s+0x([0-9a-f]+)", (OUT / "felucca.map").read_text())[1], 16)
    seen, rows = set(), []
    for ln in syms.splitlines():
        m = re.match(r"^([0-9a-f]{8}) (.{7}) (\S+)\t\t? ?([0-9a-f]{8}) (.*)$", ln)
        if not m or m[3] not in REGION or "d" in m[2][5:6]:
            continue
        addr, size, name = int(m[1], 16), int(m[4], 16), m[5].strip()
        if not size or name.startswith(".L.str") or (m[3], addr) in seen:
            continue
        if m[3] == ".bt" and addr < btapp:          # the Bluetooth stack (bt_seg.o): not the app's
            continue
        seen.add((m[3], addr))
        rows.append((m[3], addr, size, name))
    named = {(s, a) for s, a, _, n in rows if not n.startswith(".L_Merged")}
    for sect, addr, size, name in rows:
        if name.startswith(".L_Merged") and any((sect, a) in named for a in range(addr + 1, addr + size)):
            continue                                # (a merged block whose named statics are counted)
        use[sub_of(own.get(name, "?"))][REGION[sect]] += size
    for size, f, sec in strings(own):
        use[sub_of(f)]["flash"] += size
    return cfg, use


def report(syms, img_len, app_slot, c2_len, bt_len, pool_spare, ram_left, tc):
    """(errors, notes); prints the table"""
    cfg, use = table(syms, tc)
    errors, lines = [], []
    lines.append(f"{'subsystem':24s} {'flash':>8s} {'budget':>8s} {'ramcode':>8s} {'budget':>8s} {'ram':>7s} {'budget':>7s}")
    with open(OUT / "budget.csv", "w") as fh:
        fh.write("subsystem,flash,flash_budget,ramcode,ramcode_budget,ram,ram_budget\n")
        for name, u in sorted(use.items(), key=lambda kv: -kv[1]["flash"]):
            b = cfg["budgets"].get(name, {})
            mark = ""
            for k in ("flash", "ramcode", "ram"):
                if k in b and u[k] > b[k]:
                    errors.append(f"budget: {name} {k} {u[k]} B > {b[k]} B (tools/flash_budget.json; a feature "
                                  "states its cost and what pays for it, CONTRIBUTING.md)")
                    mark = "  OVER"
            fh.write(f"{name},{u['flash']},{b.get('flash', '')},{u['ramcode']},{b.get('ramcode', '')},{u['ram']},"
                     f"{b.get('ram', '')}\n")
            lines.append(f"{name:24s} {u['flash']:8d} {b.get('flash', '-'):>8} {u['ramcode']:8d} "
                         f"{b.get('ramcode', '-'):>8} {u['ram']:7d} {b.get('ram', '-'):>7}{mark}")
    import fm1pkg_make                     # (v1.4b3: the second segment 40 KiB, fm1pkg_make.C2_END; was 32)
    seg2 = fm1pkg_make.C2_END - fm1pkg_make.C2_BASE
    free = {"slot": app_slot - img_len, "seg2": seg2 - c2_len if c2_len else None, "bt": 0x12000 - bt_len,
            "pool_spare": pool_spare, "ram": ram_left}
    for k, floor in cfg["reserves"].items():
        if free.get(k) is not None and free[k] < floor:
            errors.append(f"reserve: {k} {free[k]} B free < {floor} B (tools/flash_budget.json reserves)")
    lines.append("free: " + ", ".join(f"{k} {v} B (floor {cfg['reserves'].get(k, 0)})" for k, v in free.items()
                                      if v is not None))
    print("budget (tools/flash_budget.json):\n  " + "\n  ".join(lines), flush=True)
    if os.environ.get("FELUCCA_BUDGET", "warn") != "enforce":
        for e in errors:
            print("  WARN ", e, "(FELUCCA_BUDGET=enforce fails the build)", flush=True)
        return [], []
    return errors, []


if __name__ == "__main__":
    tc = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli/toolchain"))
    s = subprocess.run([str(tc / "common/bin/objdump"), "-t", str(OUT / "felucca.elf")], capture_output=True,
                       text=True, check=True).stdout
    _, use = table(s, tc)
    for n, u in sorted(use.items(), key=lambda kv: -kv[1]["flash"]):
        print(f"{n:24s} {u['flash']:8d} {u['ramcode']:8d} {u['ram']:7d}")
    sys.exit(0)
