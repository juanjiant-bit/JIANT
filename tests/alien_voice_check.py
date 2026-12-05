#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (v1.4a2) ALIEN's singer against real vowels: a voice-only render (ALS_MUTE=15 build/alien_song render ..) and its
# events (role 20: a sung note, b its vowel | onset << 8; the 7th column its time in blocks); each sung vowel's middle measured (LPC, order 12 at 11 kHz:
# the formants F1 F2 from the poles), against the phoneme's targets (eng_alien.c AL_PH, adult male; a female voice
# x 1.125) and against the human ranges (Peterson & Barney 1952, Hillenbrand et al. 1995, men to women: F1 250 .. 1000,
# F2 600 .. 3000 Hz)
#   alien_voice_check.py RAW BPM SKIP FEMALE
import sys, numpy as np
from scipy.signal import resample_poly, lfilter

PH = {1: (810, 1350), 2: (510, 1880), 3: (300, 2250), 4: (540, 940), 5: (330, 800), 6: (350, 1250), 7: (420, 2000),
      8: (610, 1820), 9: (700, 1750), 10: (780, 1150), 11: (610, 900), 12: (450, 1050), 13: (680, 1250), 14: (480, 1350),
      15: (500, 1450)}

def lpc(x, order):
    r = np.correlate(x, x, 'full')[len(x) - 1:len(x) + order]
    a = np.zeros(order + 1); a[0] = 1; e = r[0]
    for i in range(1, order + 1):
        k = -(r[i] + np.dot(a[1:i], r[i - 1:0:-1])) / e
        a[1:i + 1] = a[1:i + 1] + k * a[i - 1::-1][:i]
        e *= 1 - k * k
    return a

def formants(seg, fs):
    seg = lfilter([1, -0.9], [1], seg) * np.hamming(len(seg))
    a = lpc(seg, 12)
    rts = [r for r in np.roots(a) if np.imag(r) > 0]
    fr = sorted((np.angle(r) * fs / (2 * np.pi), -fs / np.pi * np.log(abs(r))) for r in rts)
    return [f for f, b in fr if f > 180 and b < 500]

def main():
    raw, bpm, skip, fem = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), int(sys.argv[4])
    x = np.fromfile(raw, dtype=np.int16).astype(float).reshape(-1, 2)[:, 0]
    fs = 11025
    y = resample_poly(x, 1, 4)
    step = 60.0 / bpm / 4
    blk = 64 / 44100.0
    ev = [list(map(int, l.split())) for l in open(raw + '.ev')]
    sung = [e for e in ev if e[1] == 20]
    sc = 1.125 if fem else 1.0
    n = ok1 = ok2 = human = 0
    err1 = []; err2 = []
    for i, e in enumerate(sung):
        t = e[6] * blk
        nxt = sung[i + 1][6] * blk if i + 1 < len(sung) else t + 0.5
        v = e[3] & 255
        if v not in PH or t < 0 or nxt - t < 0.22:
            continue
        a, b = int((t + 0.10) * fs), int((t + min(nxt - t - 0.05, 0.30)) * fs)
        if b - a < 0.06 * fs or b > len(y):
            continue
        f = formants(y[a:b], fs)
        if len(f) < 2:
            continue
        t1, t2 = PH[v][0] * sc, PH[v][1] * sc
        f1 = f[0]; f2 = min(f[1:], key=lambda q: abs(q - t2))
        n += 1
        err1.append(abs(f1 - t1) / t1); err2.append(abs(f2 - t2) / t2)
        ok1 += abs(f1 - t1) / t1 < 0.2
        ok2 += abs(f2 - t2) / t2 < 0.2
        human += 200 <= f1 <= 1100 and 600 <= f2 <= 3200
    print(f"vowels measured {n}: F1 within 20% of its target {ok1}/{n}, F2 {ok2}/{n}, both in the human ranges {human}/{n}; "
          f"median error F1 {np.median(err1)*100:.0f}% F2 {np.median(err2)*100:.0f}%")

main()
