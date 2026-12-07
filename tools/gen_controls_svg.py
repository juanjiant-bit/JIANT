#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""The control layouts of the ports (JIANT FM V10.8.92 "JIANT BIO" line: the SMK-37 installer's build, release
ports-V10.8.92-mpc1): a schematic top view of each device, every control with
the name printed on it (cream) and what it is in JIANT (orange), and the modes' legends.

  docs/smk37-controls.svg        the M-VAVE SMK-37 Pro / Elite (docs/SMK37.md: Rhythmer's layout)
  docs/mpc-sample-controls.svg   the Akai MPC Sample (ports/mpc-sample/src/jiant/panel_map.h, sample_browser.h)
  web/studio/smk37/controls.svg  the SMK's again, for the installer page (its folder is published as it is)

  python3 tools/gen_controls_svg.py           write them
  python3 tools/gen_controls_svg.py --check   exit 1 if the committed files differ

Plain shapes in the places the controls have on the units (as web/emu/devices.html draws them), not the makers'
artwork, no logos. System font stacks only (no web fonts); the text is at least 11 px when the drawing is shown 900 px
wide. When a mapping changes in the docs above, change it here too.
"""
import sys
from pathlib import Path
from xml.sax.saxutils import escape

R = Path(__file__).resolve().parents[1]

BG, BODY, FACE, EDGE = "#050409", "#0d0b14", "#17151f", "rgba(239,230,200,.42)"
CREAM, DIM, ORG, VIO, CYAN = "#efe6c8", "#a39cba", "#ff7a1a", "#b870ff", "#3fe0e6"
MONO = "ui-monospace,SFMono-Regular,Menlo,Consolas,'DejaVu Sans Mono','Liberation Mono',monospace"
SANS = "system-ui,-apple-system,'Segoe UI',Roboto,'Helvetica Neue',Arial,sans-serif"


class Svg:
    def __init__(self, w, h, title, desc):
        self.w, self.h, self.out = w, h, []
        self.head = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" '
                     f'role="img" aria-labelledby="t d">\n<title id="t">{escape(title)}</title>\n'
                     f'<desc id="d">{escape(desc)}</desc>\n'
                     f'<style>text{{font-family:{MONO}}}.s{{font-family:{SANS}}}.b{{font-weight:700}}</style>\n'
                     f'<rect width="{w}" height="{h}" rx="18" fill="{BG}"/>\n')

    def add(self, s):
        self.out.append(s)

    def rect(self, x, y, w, h, rx=5, fill=FACE, stroke=EDGE, sw=1.4, extra=""):
        self.add(f'<rect x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" rx="{rx:g}" fill="{fill}" '
                 f'stroke="{stroke}" stroke-width="{sw:g}"{extra}/>')

    def circle(self, cx, cy, r, fill=FACE, stroke=EDGE, sw=1.4, extra=""):
        self.add(f'<circle cx="{cx:g}" cy="{cy:g}" r="{r:g}" fill="{fill}" stroke="{stroke}" stroke-width="{sw:g}"{extra}/>')

    def line(self, x1, y1, x2, y2, stroke=DIM, sw=1, op=1):
        self.add(f'<line x1="{x1:g}" y1="{y1:g}" x2="{x2:g}" y2="{y2:g}" stroke="{stroke}" stroke-width="{sw:g}" '
                 f'stroke-opacity="{op:g}"/>')

    def text(self, x, y, s, size, fill=CREAM, anchor="middle", cls="", ls=0):
        c = f' class="{cls}"' if cls else ""
        sp = f' letter-spacing="{ls:g}"' if ls else ""
        self.add(f'<text x="{x:g}" y="{y:g}" font-size="{size:g}" fill="{fill}" text-anchor="{anchor}"{c}{sp}>'
                 f'{escape(s)}</text>')

    def lines(self, x, y, rows, size, fill=CREAM, anchor="middle", cls="", lh=None):
        lh = lh or size * 1.08
        y0 = y - (len(rows) - 1) * lh / 2
        for k, s in enumerate(rows):
            self.text(x, y0 + k * lh, s, size, fill, anchor, cls)

    def legend(self, x, y, w, title, rows, size, tcol=ORG, lh=None):
        """a box: its title, then rows of (text, colour) or text"""
        lh = lh or round(size * 1.42, 1)
        h = 22 + size * 1.5 + len(rows) * lh + 8
        self.rect(x, y, w, h, rx=10, fill="#0a0910", stroke="rgba(184,112,255,.35)", sw=1.2)
        self.text(x + 16, y + 14 + size * 1.2, title, size + 1, tcol, "start", "b")
        for k, r in enumerate(rows):
            s, col = (r, CREAM) if isinstance(r, str) else r
            self.text(x + 16, y + 22 + size * 1.5 + (k + 0.8) * lh, s, size, col, "start")
        return h

    def done(self):
        return self.head + "\n".join(self.out) + "\n</svg>\n"


def key_names(lo_midi, n):
    names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
    return [names[(lo_midi + i) % 12] + str((lo_midi + i) // 12 - 1) for i in range(n)]


# ------------------------------------------------------------------------------------------------ SMK-37 ---
def smk():
    W, H = 1200, 1012
    F, FT = 15, 14.7             # text sizes: 15 (11.25 px at 900 px wide), 14.7 for the tightest (11 px)
    s = Svg(W, H, "M-VAVE SMK-37: JIANT FM V10.8.92 (JIANT BIO) control layout",
            "A top view of the SMK-37 Pro / Elite: each control with its printed name and, in orange, what it does "
            "in JIANT FM V10.8.92 \"JIANT BIO\" (Rhythmer's layout), with legends for KNOB BANK, FADER BANK and the combos. "
            "No generator on the SMK-37 (GEN, RADIO, TRACK GEN).")
    s.text(28, 40, "M-VAVE SMK-37 Pro / Elite · JIANT FM V10.8.92 BIO", 24, CREAM, "start", "s b")
    s.text(28, 64, "PRINTED NAME", F, CREAM, "start", "b")
    s.text(152, 64, "JIANT FUNCTION", F, ORG, "start", "b")
    s.text(W - 28, 64, "Rhythmer's layout · docs/SMK37.md", F, DIM, "end")
    # the body
    s.rect(16, 80, W - 32, 556, rx=16, fill=BODY, stroke="rgba(239,230,200,.18)", sw=1.5)

    # PITCH and MOD wheels
    for x, name, fn in ((36, "PITCH", "BEND"), (104, "MOD", "MOD CC1")):
        cx = x + 24
        s.text(cx, 114, name, F)
        s.rect(x, 124, 48, 110, rx=7, fill="#07060b", stroke="rgba(239,230,200,.3)")
        for i in range(1, 11):
            s.line(x + 9, 124 + i * 10, x + 39, 124 + i * 10, CREAM, 1, .09)
        s.rect(x + 6, 176 if name == "PITCH" else 222, 36, 5, rx=2, fill=CREAM, stroke="none")
        s.text(cx, 256, fn, F, ORG, cls="b")
    # the six small buttons under the wheels
    left = [(("KNOB", "BANK"), "PADS"), (("FADER", "BANK"), "FADERS"), (("◀",), "PAGE −"), (("▶",), "PAGE +"),
            (("OCTAVE", "−"), "OCT −"), (("OCTAVE", "+"), "OCT +")]
    for k, (pr, fn) in enumerate(left):
        x, y = 30 + (k % 2) * 74, 272 + (k // 2) * 66
        s.rect(x, y, 66, 40)
        s.lines(x + 33, y + 25, pr, FT if len(pr) > 1 else 18, lh=15.5)
        s.text(x + 33, y + 57, fn, F, ORG, cls="b")
    # the screen
    s.rect(188, 104, 156, 156, rx=6, fill="#030206", stroke="rgba(184,112,255,.5)", sw=1.5)
    s.rect(196, 112, 140, 140, rx=2, fill="#000", stroke="none")
    s.text(266, 178, "JIANT", 18, ORG, cls="s b")
    s.text(266, 200, "240 × 240", F, DIM)
    s.text(266, 282, "screen", F, DIM)
    s.lines(266, 330, ["its texts name", "the FM-1's", "controls (HOME,", "SCL, KNOB 1)"], F, DIM, lh=19)

    # K1..K8: endless encoders in one row, JIANT's name in two staggered rows
    kfn = ["MASTER", "SELECT", "ALGO", "PRESETS", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"]
    for i, fn in enumerate(kfn):
        cx = 380 + i * 58
        s.text(cx, 116, f"K{i + 1}", F)
        s.circle(cx, 148, 21, fill="#100f17", stroke="rgba(239,230,200,.5)", sw=1.6)
        s.line(cx, 148, cx, 131, CREAM, 2.2, .9)
        if i % 2:
            s.line(cx, 172, cx, 188, ORG, 1, .6)
            s.text(cx, 206, fn, F, ORG, cls="b")
        else:
            s.text(cx, 188, fn, F, ORG, cls="b")
    # the 16 pads, 1..8 on top; in PLAY the FM-1's white keys F3..G5
    white = ["F3", "G3", "A3", "B3", "C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5", "D5", "E5", "F5", "G5"]
    s.rect(343, 218, 474, 134, rx=8, fill="#050409", stroke="rgba(184,112,255,.4)", sw=1.4)
    for p in range(16):
        x, y = 354 + (p % 8) * 58, 228 + (p // 8) * 60
        s.rect(x, y, 52, 52, rx=6, fill="#1b1826", stroke="rgba(184,112,255,.55)")
        s.text(x + 26, y + 21, str(p + 1), F, CREAM)
        s.text(x + 26, y + 42, white[p], F, ORG, cls="b")
    s.text(343, 380, "16 pads · number = STEPS step", F, DIM, "start")
    s.text(343, 402, "orange = the note in PLAY", F, ORG, "start")
    s.text(343, 424, "KNOB BANK picks PLAY or STEPS", F, DIM, "start")

    # F1..F4 and the 12 buttons under them
    fx = [875, 961, 1047, 1133]
    ffn = ["T1 / T5", "T2 / T6", "T3", "T4"]
    for i, cx in enumerate(fx):
        s.text(cx, 114, f"F{i + 1}", F)
        for t in range(11):
            s.line(cx - 26, 128 + t * 10.2, cx - (21 if t % 5 else 17), 128 + t * 10.2, CREAM, 1.1, .45 if t % 5 == 0 else .2)
        s.rect(cx - 2.5, 124, 5, 110, rx=2, fill="#1c1a25", stroke="none")
        s.rect(cx - 17, 160, 34, 18, rx=3, fill="#15141d", stroke="rgba(239,230,200,.55)", sw=1.2)
        s.rect(cx - 11, 168, 22, 2, rx=1, fill=ORG, stroke="none")
        s.text(cx, 256, ffn[i], F, ORG, cls="b")
    s.text(1004, 280, "LEVEL · PAN · REVERB · DELAY", F, DIM)
    right = [(("ARP",), "ARP"), (("NOTE", "REPEAT"), "LFO"), (("SCALE",), "SCL"), (("CHORD",), "ENV"),
             (("GLOBE",), "GLO"), (("BT",), "SAVE"),
             (("PATCH",), "HOME"), (("PARA",), "EDIT"), (("FX",), "FX"), (("SEQ",), "SEQ"),
             (("SEQ", "PLAY"), "PLAY"), (("SEQ", "REC"), "REC")]
    for k, (pr, fn) in enumerate(right):
        x, y = 832 + (k % 6) * 57.6, 298 + (k // 6) * 74
        s.rect(x, y, 54, 44, stroke="rgba(255,59,47,.7)" if fn == "REC" else "rgba(95,224,138,.6)" if fn == "PLAY" else EDGE)
        s.lines(x + 27, y + 27, pr, FT, lh=15.5)
        s.text(x + 27, y + 61, fn, F, ORG, cls="b")

    # the 37 keys C3..C6 (MIDI 48..84 at OCT 0): the central 27 F3..G5 are the FM-1's, the outer ten extra notes
    kx, ky, kw, kh = 30, 474, (W - 60) / 22, 148
    names = key_names(48, 37)
    wi = 0
    whites = []
    for i, n in enumerate(names):
        if "#" not in n:
            whites.append((i, n, kx + wi * kw))
            wi += 1
    outer = lambda i: i < 5 or i > 31  # noqa: E731
    for i, n, x in whites:
        s.rect(x, ky, kw - 2, kh, rx=4, fill="#c9b8ef" if outer(i) else "#e9e3d3", stroke="#050409", sw=1)
        if n in ("C3", "F3", "C4", "C5", "G5", "C6"):
            s.text(x + (kw - 2) / 2, ky + kh - 12, n, F, "#2a2238", cls="b")
    for i, n in enumerate(names):
        if "#" in n:
            prev = [x for j, _, x in whites if j == i - 1][0]
            s.rect(prev + kw - 1 - 15, ky, 30, kh * 0.6, rx=3, fill="#3b2f5c" if outer(i) else "#16141c", stroke="#050409", sw=1)
    # what the keys are, under the body
    x_f3, x_a5 = kx + 3 * kw, kx + 19 * kw
    x_gs5 = x_a5 - 16
    for a, b, rows, col in ((kx, x_f3 - 4, ["C3–E3", "extra notes"], VIO),
                            (x_f3 + 2, x_gs5 - 4, ["F3–G5: the FM-1's 27 keys (notes, shortcuts, NAME, DRUM grid)"], ORG),
                            (x_gs5 + 2, W - 30, ["G#5–C6", "extra notes"], VIO)):
        s.line(a, 648, b, 648, col, 2)
        s.line(a, 642, a, 654, col, 2)
        s.line(b, 642, b, 654, col, 2)
        s.lines((a + b) / 2, 676 + (len(rows) - 1) * 8.5, rows, F, col if col == VIO else ORG, lh=17)

    # the legends
    y, bw = 712, (W - 32 - 2 * 16) / 3
    s.legend(16, y, bw, "KNOB BANK · the pads", [
        ("PLAY (LED dark)", CYAN),
        "pad n = the n-th white key F3…G5,",
        "with velocity: what the FM-1's",
        "white keys do on each page",
        ("STEPS (LED lit)", CYAN),
        "pad n = step n of the SEQ page",
        "empty step: write · full: clear",
        "hold a pad + K5–K8: a p-lock",
    ], F)
    s.legend(16 + bw + 16, y, bw, "FADER BANK · F1–F4", [
        ("LEVEL › PAN › REVERB › DELAY", CYAN),
        "(LED lit on PAN, REVERB, DELAY)",
        "F1–F4 = the bank's value of T1–T4",
        ("T5 or T6 selected:", CYAN),
        "F1 = T5, F2 = T6 (F3, F4 nothing)",
        "pick-up: a fader moves the value",
        "once it meets it (PICK UP: UP /",
        "DOWN on the screen)",
    ], F)
    s.legend(16 + 2 * (bw + 16), y, bw, "Held, pedal, MIDI", [
        "PATCH held ~0.7 s: the MENU",
        "OCT − + OCT + at power-on:",
        "\u00a0\u00a0HARDWARE CALIBRATION",
        "OCT − + OCT + held 5 s: update mode",
        "SUSTAIN pedal: sustain + CC64",
        "wheels: the selected track",
        "TRS MIDI OUT: as MENU › CONTROL",
        "\u00a0\u00a0› MIDI OUT, track n = channel n",
    ], F)
    s.text(W / 2, H - 44, "NO GENERATOR ON THE SMK-37 (GEN, RADIO, TRACK GEN, SEQ EDIT's GENERATE): "
           "the room JIANT BIO needs there", F, VIO, cls="b")
    s.text(W / 2, H - 14, "A drawing of where the controls are, not the product's look. M-VAVE and SMK-37 are "
           "trademarks of their owners.", 13.5, DIM)
    return s.done()


# ------------------------------------------------------------------------------------------- MPC Sample ---
def mpc():
    W, H = 1000, 1456
    F, FS = 14, 13               # 14 / 13 (12.6 / 11.7 px at 900 px wide)
    SC, OX, OY = 0.9, 55, 92     # web/emu/devices.html's MPC coordinates (990 x 1194), scaled into this drawing
    X = lambda v: OX + SC * v    # noqa: E731
    Y = lambda v: OY + SC * v    # noqa: E731
    D = lambda v: SC * v         # noqa: E731
    s = Svg(W, H, "Akai MPC Sample: JIANT FM V10.8.92 (JIANT BIO) control layout",
            "A top view of the MPC Sample: each control with its printed name and, in orange, what it does in "
            "JIANT FM V10.8.92 \"JIANT BIO\" (release ports-V10.8.92-mpc1), with legends for PAD BANK, SHIFT and the SAMPLE browser.")
    s.text(28, 38, "Akai MPC Sample · JIANT FM V10.8.92 BIO", 24, CREAM, "start", "s b")
    s.text(28, 64, "PRINTED NAME", F, CREAM, "start", "b")
    s.text(146, 64, "JIANT FUNCTION", F, ORG, "start", "b")
    s.text(282, 64, "● also in the SAMPLE browser", F, CYAN, "start")
    s.text(W - 28, 64, "ports-V10.8.92-mpc1", F, DIM, "end")
    s.rect(X(0), Y(0), D(990), D(1194), rx=16, fill=BODY, stroke="rgba(239,230,200,.18)", sw=1.5)
    s.rect(X(15), Y(27), D(960), D(306), rx=8, fill="#040307", stroke="rgba(184,112,255,.3)", sw=1.4)

    def button(x, y, w, h, printed, fn, fcol=ORG, browser=False, edge=EDGE, above=False):
        s.rect(X(x), Y(y), D(w), D(h), stroke=edge)
        if printed:
            s.lines(X(x + w / 2), Y(y + h / 2) + FS * 0.36, printed, FS, lh=14)
        if fn:
            s.text(X(x + w / 2), Y(y) - 8 if above else Y(y + h) + 17, fn, F, fcol, cls="b" if fcol == ORG else "")
        if browser:
            s.circle(X(x + w) - 7, Y(y) + 7, 3.6, fill=CYAN, stroke="none")

    def caption(x1, x2, y, name):
        w = len(name) * 8 + 18
        s.text(X((x1 + x2) / 2), Y(y) + 4.5, name, FS, DIM, ls=1.5)
        s.line(X(x1), Y(y), X((x1 + x2) / 2) - w / 2, Y(y), DIM, 1, .5)
        s.line(X((x1 + x2) / 2) + w / 2, Y(y), X(x2), Y(y), DIM, 1, .5)

    def knob(cx, cy, r, inside, fn, fy):
        s.circle(X(cx), Y(cy), D(r), fill="#100f17", stroke="rgba(239,230,200,.5)", sw=1.6)
        s.line(X(cx), Y(cy - r) + 4, X(cx), Y(cy - r * .45), CREAM, 2.2, .9)
        if inside:
            s.text(X(cx), Y(cy) + 9, inside, FS, CREAM)
        s.text(X(cx), fy, fn, F, ORG, cls="b")

    # the band: VOLUME, the screen with the three keys above it, the meter and the speaker
    knob(126, 180, 40, "", "MASTER", Y(292))
    s.text(X(126), Y(262), "VOLUME", FS, CREAM)
    for i, fn in enumerate(("HOME", "EDIT", "GLO")):
        button(380 + i * 88, 62, 64, 30, None, fn, browser=True, above=True)
    sx, sy, sw_, sh = 369, 125, 262, 196.5
    s.rect(X(sx - 8), Y(sy - 8), D(sw_ + 16), D(sh + 16), rx=4, fill="#000", stroke="rgba(184,112,255,.5)", sw=1.5)
    edge = sw_ * 40 / 320
    s.rect(X(sx + edge), Y(sy), D(sw_ - 2 * edge), D(sh), rx=1, fill="#06050a", stroke="rgba(239,230,200,.25)", sw=1)
    s.text(X(sx + edge / 2), Y(sy + 50), "A", 20, ORG, cls="s b")
    s.text(X(sx + sw_ / 2), Y(sy + sh / 2) - 4, "JIANT", 18, ORG, cls="s b")
    s.text(X(sx + sw_ / 2), Y(sy + sh / 2) + 18, "240 × 240", FS, DIM)
    s.text(X(244), Y(176), "screen", FS, DIM)
    s.text(X(244), Y(198), "left edge:", FS, DIM)
    s.text(X(244), Y(220), "pad bank", FS, DIM)
    for x in (688, 714):
        for r in range(5):
            s.rect(X(x), Y(128 + r * 38), D(16), D(26), rx=2, fill=VIO, stroke="none", extra=' opacity=".22"')
    s.rect(X(766), Y(112), D(190), D(196), rx=6, fill="#07060b", stroke="rgba(239,230,200,.14)", sw=1)
    for r in range(9):
        for c in range(9):
            s.circle(X(788 + c * 18.5), Y(130 + r * 19), 2.2, fill="#2a2636", stroke="none")

    # the left column: MODE, SHIFT and PAD BANK, the fader, ERASE and NOTE REPEAT
    L, L2, R_, R2, BW = 45, 144, 780, 879, 81
    caption(45, 225, 354, "MODE")
    caption(780, 960, 354, "PAD PLAY")
    button(L, 374, BW, 42, ("SAMPLE",), "BROWSER", browser=True)
    button(L2, 374, BW, 42, ("SEQ",), "SEQ")
    button(L, 446, BW, 42, ("PAD FX",), "FX")
    button(L2, 446, BW, 42, ("KNOB FX",), "LFO")
    button(L, 530, BW, 62, ("SHIFT",), "SHIFT", fcol=CYAN)
    button(L2, 530, BW, 42, ("PAD", "BANK"), "PADS A–D")
    button(L, 946, BW, 42, ("ERASE",), "unused", fcol=DIM, browser=True)
    button(L2, 946, BW, 42, ("NOTE", "REPEAT"), "unused", fcol=DIM)
    # the fader: KNOB 4
    fx, fy, fw, fh = 98, 626, 66, 262
    s.rect(X(fx), Y(fy), D(fw), D(fh), rx=5, fill="#07060b", stroke="rgba(239,230,200,.2)")
    s.rect(X(fx + fw / 2 - 2), Y(fy + 18), D(4), D(fh - 36), rx=2, fill="#1c1a25", stroke="none")
    s.rect(X(fx + 6), Y(fy + 120), D(fw - 12), D(34), rx=4, fill="#15141d", stroke="rgba(239,230,200,.55)", sw=1.2)
    s.rect(X(fx + 14), Y(fy + 136), D(fw - 28), 2, rx=1, fill=ORG, stroke="none")
    s.text(X(fx + fw / 2), Y(fy + fh) + 17, "FADER", FS, CREAM)
    s.text(X(fx + fw / 2), Y(fy + fh) + 35, "KNOB 4", F, ORG, cls="b")

    # the right column: PAD PLAY, SAMPLE SELECT and TAP TEMPO, the wheel, − +, the transport
    button(R_, 374, BW, 42, ("CHOP",), "ENV")
    button(R2, 374, BW, 42, ("MUTE",), "unused", fcol=DIM)
    button(R_, 446, BW, 42, ("LOOP",), "ARP")
    button(R2, 446, BW, 42, ("16", "LEVELS"), "SCL")
    button(R_, 530, BW, 42, ("SAMPLE", "SELECT"), "SAVE", browser=True)
    button(R2, 530, BW, 42, ("TAP", "TEMPO"), "unused", fcol=DIM)
    wx, wy, wr = 852, 676, 60
    s.circle(X(wx), Y(wy), D(wr), fill="#0e0d15", stroke="rgba(239,230,200,.35)", sw=1.5)
    s.circle(X(wx), Y(wy), D(wr - 22), fill="none", stroke="rgba(63,224,230,.3)", sw=1)
    s.text(X(wx), Y(wy) + 5, "WHEEL", FS, CREAM)
    s.circle(X(wx + wr) - 4, Y(wy - wr) + 4, 3.6, fill=CYAN, stroke="none")
    s.text(X(wx), Y(wy + wr) + 17, "SELECT", F, ORG, cls="b")
    button(R_, 782, BW, 36, ("−",), "OCT −")
    button(R2, 782, BW, 36, ("+",), "OCT +")
    button(R_, 852, BW, 50, ("SAMPLE", "REC"), "REC", browser=True, edge="rgba(255,59,47,.7)")
    button(R2, 852, BW, 50, ("SEQ", "REC"), "REC", edge="rgba(255,59,47,.7)")
    button(R_, 930, BW, 50, ("STOP",), "STOP")
    button(R2, 930, BW, 50, ("PLAY",), "PLAY", edge="rgba(95,224,138,.6)")

    # K1..K3 over the pads
    for i, x in enumerate((312, 495, 678)):
        knob(x, 428, 30, f"K{i + 1}", f"KNOB {i + 1}", Y(484))
    # the pads: 1 bottom left, 16 top right; orange the key in PAD BANK A
    names = key_names(53, 16)      # the FM-1's keys from F3
    s.rect(X(240), Y(502), D(510), D(510), rx=6, fill="#050409", stroke="rgba(184,112,255,.45)", sw=1.4)
    for p in range(16):
        c, r = p % 4, 3 - p // 4
        x, y = 257 + c * 121, 519 + r * 121
        s.rect(X(x), Y(y), D(108), D(108), rx=7, fill="#1b1826", stroke="rgba(184,112,255,.55)", sw=1.4,
               extra="" if p else "")
        s.text(X(x) + 9, Y(y) + 20, str(p + 1), FS, CREAM, "start")
        s.text(X(x + 54), Y(y + 54) + 12, names[p], 17, ORG, cls="b")
    s.circle(X(750) - 8, Y(502) + 8, 3.6, fill=CYAN, stroke="none")
    # the palm rest
    s.rect(X(30), Y(1028), D(930), D(140), rx=8, fill="#050409", stroke="rgba(239,230,200,.12)", sw=1.4)
    s.text(X(495), Y(1098) - 4, "pads: bank A shown (orange) · PAD BANK moves the window", F, DIM)
    s.text(X(495), Y(1098) + 18, "MIDI in from the DIN and USB ports: channels 1–6 play T1–T6", F, DIM)

    # the legends
    y, bw = 1196, (W - 32 - 2 * 14) / 3
    s.legend(16, y, bw, "PAD BANK · the pads", [
        "pads 1–16: 16 of the FM-1's",
        "27 keys, in four windows:",
        ("A F3–G#4\u00a0\u00a0\u00a0\u00a0B A3–C5", CYAN),
        ("C C#4–E5\u00a0\u00a0\u00a0\u00a0D E4–G5", CYAN),
        "PAD BANK: the next window",
        "SHIFT + PAD BANK: the one before",
        "the letter: the screen's left edge",
    ], FS)
    s.legend(16 + bw + 14, y, bw, "SHIFT and the rest", [
        "SHIFT + WHEEL: PRESETS",
        "SHIFT + K1: ALGORITHM",
        "STOP: stops while playing",
        "SAMPLE REC or SEQ REC: REC",
        "WHEEL push: back to the stock",
        "\u00a0\u00a0MPC app (until power-off)",
        "the pages are the FM-1's (manual)",
    ], FS)
    s.legend(16 + 2 * (bw + 14), y, bw, "● SAMPLE · the browser", [
        "SAMPLE: open / close it",
        "pads: pick the slot 1–16",
        "WHEEL: the files in JIANT/Samples",
        "keys above the screen:",
        "\u00a0\u00a0CLOSE · AUDITION · LOAD",
        "ERASE: clear the slot",
        "SAMPLE SELECT: the source (LINE,",
        "\u00a0\u00a0MIC, USB, RESAMPLE)",
        "SAMPLE REC: record (again: stop)",
    ], FS, tcol=CYAN)
    s.text(W / 2, H - 14, "A drawing of where the controls are, not the product's look. Akai and MPC are trademarks "
           "of their owners.", FS, DIM)
    return s.done()


OUT = {
    "docs/smk37-controls.svg": smk,
    "docs/mpc-sample-controls.svg": mpc,
    "web/studio/smk37/controls.svg": smk,
}

if __name__ == "__main__":
    check = "--check" in sys.argv
    bad = 0
    for rel, fn in OUT.items():
        text, p = fn(), R / rel
        if check:
            if not p.is_file() or p.read_text(encoding="utf-8") != text:
                print(f"{rel}: differs from tools/gen_controls_svg.py (run it)")
                bad = 1
        else:
            p.write_text(text, encoding="utf-8")
            print(rel, len(text))
    sys.exit(bad)
