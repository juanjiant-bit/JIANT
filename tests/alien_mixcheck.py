#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (v14d) the objective checks on a clip (mp3 / wav / raw s16 stereo 44.1 kHz): the spectrum's tilt against pink, the
# energy in four bands, LUFS, the loudest 50 ms against the mix's RMS (glitch / static spikes), and (BPM given) the
# onsets in the kick and snare bands folded onto the 32-step grid.
#   python3 tests/alien_mixcheck.py CLIP [BPM]
import subprocess
import sys

import numpy as np
from scipy import signal

FS = 44100


def load(path):
    if path.endswith(".raw"):
        x = np.fromfile(path, dtype="<i2").astype(np.float64)
    else:
        x = np.frombuffer(subprocess.run(["ffmpeg", "-loglevel", "error", "-i", path, "-f", "s16le", "-ac", "2", "-ar",
                                          str(FS), "-"], capture_output=True, check=True).stdout, dtype="<i2").astype(np.float64)
    return x.reshape(-1, 2) / 32768.0


def lufs(path):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", path, "-af", "ebur128", "-f", "null", "-"]
                       if not path.endswith(".raw") else
                       ["ffmpeg", "-hide_banner", "-nostats", "-f", "s16le", "-ar", str(FS), "-ac", "2", "-i", path, "-af",
                        "ebur128", "-f", "null", "-"], capture_output=True, text=True)
    for ln in r.stderr.splitlines()[::-1]:
        if ln.strip().startswith("I:"):
            return float(ln.split()[1])
    return float("nan")


def main():
    path = sys.argv[1]
    bpm = float(sys.argv[2]) if len(sys.argv) > 2 else 0
    st = load(path)
    m = st.mean(axis=1)
    f, p = signal.welch(m, FS, nperseg=8192)
    sel = (f >= 60) & (f <= 12000)
    slope = np.polyfit(np.log2(f[sel]), 10 * np.log10(p[sel] + 1e-20), 1)[0]
    s2 = (f >= 60) & (f <= 4000)
    slope4 = np.polyfit(np.log2(f[s2]), 10 * np.log10(p[s2] + 1e-20), 1)[0]
    tot = p.sum()
    bands = [p[(f >= a) & (f < b)].sum() / tot * 100 for a, b in ((0, 150), (150, 2000), (2000, 6000), (6000, 30000))]
    rms = np.sqrt((m ** 2).mean())
    w = int(0.05 * FS)
    sh = np.sqrt(np.convolve(m ** 2, np.ones(w) / w, mode="valid"))
    spike = 20 * np.log10(sh.max() / rms)
    hp = signal.sosfilt(signal.butter(4, 4000, "hp", fs=FS, output="sos"), m)
    hsh = np.sqrt(np.convolve(hp ** 2, np.ones(w) / w, mode="valid"))
    hf_spike = 20 * np.log10(hsh.max() / rms)
    print(f"{path.split('/')[-1]}: LUFS {lufs(path):.1f}  PSD tilt {slope:+.1f} dB/oct 60 Hz-12 kHz, {slope4:+.1f} to 4 kHz (pink -3)  energy <150 {bands[0]:.0f}% "
          f"150-2k {bands[1]:.0f}% 2-6k {bands[2]:.0f}% >6k {bands[3]:.1f}%  loudest 50 ms {spike:+.1f} dB over the RMS, "
          f"its >4 kHz part {hf_spike:+.1f} dB")
    if bpm:
        step = FS * 60 / bpm / 4
        for name, lo, hi in (("kick 40-120 Hz", 40, 120), ("snare 180-300 Hz + 2-5 kHz", 180, 300)):
            b = signal.sosfilt(signal.butter(4, [lo, hi], "bp", fs=FS, output="sos"), m)
            if lo == 180:
                b = b + 0.5 * signal.sosfilt(signal.butter(4, [2000, 5000], "bp", fs=FS, output="sos"), m)
            hop = 256
            e = np.sqrt(np.convolve(b ** 2, np.ones(hop), mode="valid")[::hop])
            flux = np.maximum(np.diff(np.log(e + 1e-6)), 0)
            pk, _ = signal.find_peaks(flux, height=np.percentile(flux, 97), distance=int(step / hop * 0.8))
            grid = np.zeros(32, int)
            for k in pk:
                grid[int(round(k * hop / step)) % 32] += 1
            print(f"  onsets {name}: {len(pk)}; on the 2-bar grid: " + "".join(
                "X" if g > grid.max() * 0.5 else "x" if g > grid.max() * 0.2 else "." for g in grid))


main()
