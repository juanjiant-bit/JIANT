# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""The output's enable (PC6) order, read from the source (the HAL writes registers: not run on the host).
Power-on (V10.8.19): fm1_audio_init never raises PC6, only fm1_audio_unmute does. The stops (pop-fix): PC6 low
before the DMA goes off (crash screen, UBOOT), and an update's reset stops the audio first."""
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
hal = (root / "firmware/hal/fm1_audio.h").read_text()
ota = (root / "firmware/src/ota_hw.c").read_text()


def body(src, name):
    m = re.search(r"\b" + name + r"\((?:[^()]|\([^()]*\))*\)\s*\{", src)
    if not m:
        return None
    i, depth = m.end(), 1
    while depth:
        depth += {"{": 1, "}": -1}.get(src[i], 0)
        i += 1
    return src[m.end():i - 1]


def code(s):
    return re.sub(r"/\*.*?\*/", "", s or "", flags=re.S)


bad = 0


def check(name, ok):
    global bad
    print(f"audio order: {name:70s} {'ok' if ok else 'FAIL'}")
    bad += not ok


init, unmute, stop = (code(body(hal, n)) for n in ("fm1_audio_init", "fm1_audio_unmute", "fm1_audio_stop"))
commit = code(body(ota, "ota_commit"))
check("power-on: fm1_audio_init never raises PC6", init and "fm1__pc_out(6, 1)" not in init)
check("power-on: fm1_audio_unmute raises it", "fm1__pc_out(6, 1)" in unmute)
pc, dma = stop.find("fm1__pc_out(6, 0)"), stop.find("~0x800u")
check("stop: PC6 low, then the DMA off", 0 <= pc < dma)
check("update: the audio stopped before the reset",
      0 <= commit.find("fm1_audio_stop()") < commit.find("fm1_enter_update("))
sys.exit(1 if bad else 0)
