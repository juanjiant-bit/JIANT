"""(v1.3b8) FELUCCA_REPIN: the merged constants ('c') recorded where the probe puts them once the UI's tables have left
.rodata, not where the first probe had them (the UI's tables still in .rodata): no hole before them on a re-pin."""
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import build

base = build.APP_XIP
# as the first probe records them: the UI's table ('n') still in .rodata, the merged constants 0x8000 B higher
rows = [(0x40, "@", "audio_fn"), (0x1000, "r", "SND_TAB"), (0x1100, "n", "UI_TAB"), (0x9100, "c", "SND_K")]
with TemporaryDirectory() as tmp:
    build.LAYOUT = Path(tmp) / "audio_layout.txt"
    build.LAYOUT_LD = Path(tmp) / "layout.ld"
    build.LAYOUT_CST = Path(tmp) / "layout_cst.ld"
    build.layout_ld(rows)
    assert build.LAYOUT_CST.read_text().strip() == ". = MAX(., 0x9100);"   # (the guard, as a normal build has it)
    guards = []

    def probe():
        guards.append(build.LAYOUT_CST.read_text().strip())
        return "\n".join(f"{base + a:08x} l       .text\t00000010 {n}" for a, n in
                         ((0x40, "audio_fn"), (0x1000, "SND_TAB"), (0x1110, "SND_K")))
    build.layout_rerecord(rows, probe)
    assert guards == [""], guards           # the probe link without the first probe's guard
    got = build.layout_read()
    assert got == [(0x40, "@", "audio_fn"), (0x1000, "r", "SND_TAB"), (0x1100, "n", "UI_TAB"), (0x1110, "c", "SND_K")], got
    build.layout_ld(got)
    assert build.LAYOUT_CST.read_text().strip() == ". = MAX(., 0x1110);"   # the final link's guard: no hole
print("PASS re-pin: merged constants recorded after the shrunk .rodata, the guard without a hole")
