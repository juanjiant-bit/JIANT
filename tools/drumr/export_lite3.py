# DRUM-R lite kit for a small MCU: one round robin, <= 8 modes (16-bit), the attack 10 ms in mu-law 8 bit, the texture
# in 12 bands (power-summed from the 24) in 0.5 dB steps, dense for its first 12 frames (70 ms) then every 4th
import json, struct, numpy as np
from scipy.signal import stft
SR = 44100; B12 = np.geomspace(80, 19000, 13)
def synth(M, n, gl):
    t = np.arange(n) / SR; y = np.zeros(n)
    for f, d, a, p in M:
        ph = 2 * np.pi * f * t
        if gl and gl[0] > 0 and f < 3.2 * M[0][0]:
            g, tau = gl; ph = 2 * np.pi * f * (t + g * tau * (1 - np.exp(-t / tau)))
        y += a * np.exp(-d * t) * np.cos(ph + p)
    return y
def env12(r):
    f, tt, Z = stft(r, SR, nperseg=1024, noverlap=768, boundary=None, padded=False); P = np.abs(Z) ** 2
    E = []
    for b in range(12):
        k = (f >= B12[b]) & (f < B12[b + 1])
        if not k.any(): k = np.abs(f - np.sqrt(B12[b] * B12[b + 1])) == np.abs(f - np.sqrt(B12[b] * B12[b + 1])).min()
        E.append(np.sqrt(P[k].mean(0) + 1e-20))
    E = np.array(E).T; keep = np.where(E.max(1) > E.max() * 10 ** (-60 / 20))[0]
    return E[: keep[-1] + 1] if len(keep) else E[:1]
A = json.load(open('an2.json'))
def R(ins, vls): return [[f'{ins}_vl{v}_rr1'] for v in vls]
TGT = [0.95, 0.85, 0.6, 0.4, 0.42, 0.75, 0.5, 0.45]   # each lane's loudest hit's peak, as DRUM-R v1's
K = [(0, [R('ks', [2, 4, 6])]), (3, [R('sc', [2, 4, 6]), R('se', [2, 3, 5])]), (0, [[['Cl_va'], ['Cl_vb']]]),
     (2, [R('ht', [2, 4, 6]), R('hc', [1, 2, 4]), R('hl', [1, 2, 4])]), (2, [R('hh', [1, 2, 4]), R('ho', [1, 3, 5])]),
     (1, [R('tl', [2, 3, 5]), R('tm', [2, 3, 5]), R('th', [2, 3, 5])]), (0, [R('ss', [1, 2, 4])]),
     (3, [[[f'Ob{s}_v{v}'] for v in ['03', '06', '095']] for s in range(4)])]
RAW_MS = 7; DENSE = 12; STEP = 4
# the texture's stored frames (256-sample frames): dense for 70 ms, then sparser and sparser (a tail is smooth)
def FT(n):
    t = list(range(min(12, n))); x = 12
    for step, upto in [(4, 44), (12, 140), (24, 284), (48, 10 ** 6)]:
        while x < min(upto, n): t.append(x); x += step
    return t
def mulaw(x):
    mu = 255; y = np.sign(x) * np.log1p(mu * np.abs(x)) / np.log1p(mu); return np.clip(np.round(y * 127), -127, 127).astype(np.int8)
out = bytearray(b'DRM3'); out += struct.pack('<B', len(K)); n = 0
for li_, (sel, arts) in enumerate(K):
    out += struct.pack('<BB', sel, len(arts))
    for art in arts:
        out += struct.pack('<B', 1)
        lo, hi = art[0][0], art[-1][0]
        # the force's model: the softest layer against the loudest, 12 bands over their first 200 ms, fitted as a
        # level (dB) and a tilt (dB / octave about 1 kHz): what a soft hit is against a hard one
        def lev(nm):
            x = np.load('mix_' + nm + '.npy')[:int(0.2 * SR)]; F = np.fft.rfftfreq(len(x), 1 / SR); S = np.abs(np.fft.rfft(x)) ** 2
            return np.array([10 * np.log10(S[(F >= B12[b]) & (F < B12[b + 1])].sum() + 1e-12) for b in range(12)]), S
        Llo, Slo = lev(lo); Lhi, Shi = lev(hi); w = np.array([Shi[(np.fft.rfftfreq(int(0.2 * SR), 1 / SR) >= B12[b]) & (np.fft.rfftfreq(int(0.2 * SR), 1 / SR) < B12[b + 1])].sum() for b in range(12)])
        w = np.sqrt(w / w.max()) + 1e-3; xo = np.log2(np.sqrt(B12[:-1] * B12[1:]) / 1000)
        s_, a_ = np.polyfit(xo, Llo - Lhi, 1, w=w) if lo != hi else (0.0, 0.0)
        out += struct.pack('<bb', int(np.clip(round(a_), -60, 0)), int(np.clip(round(s_ * 4), -60, 20)))   # dB, dB/oct x4
        pk = np.abs(np.load('mix_' + hi + '.npy')).max(); out += struct.pack('<H', int(np.clip(round(TGT[li_] / pk * 256), 1, 65535)))   # its level, Q8
        print(hi, 'soft: %.1f dB, %.1f dB/oct' % (a_, s_))
        for layer in [art[-1]]:
            a = A[layer[0]]
            M = sorted(sorted(a['modes'], key=lambda m: -m[2])[:8], key=lambda m: m[0]); g = a['glide'] or [0.0, 0.01]
            nr_full = len(a['raw']); nr = min(nr_full, int(RAW_MS * 44.1))
            x = np.load('mix_' + layer[0] + '.npy').astype(float); gl = a['glide']
            r = x - synth(M, len(x), gl); raw = r[:nr]; st = max(nr - 384, 0)
            E12 = env12(r[st:])                                  # the texture from just before the short attack's end
            idx = FT(len(E12))
            rs = max(np.abs(raw).max(), 1e-6)
            Eq = np.clip(np.round(-2 * 20 * np.log10(E12[idx] / a['peak'] + 1e-9)), 0, 255).astype(np.uint8)   # 0.5 dB under the peak
            # the texture's frames start at st (nraw_full - 384) in the analysis: kept as it was
            out += struct.pack('<fBffHHfH', a['peak'], len(M), g[0], g[1], nr, nr, rs, len(idx))
            for f, d, am, p in M: out += struct.pack('<HHhh', int(round(f * 4)), int(round(min(max(d, 0), 6000) * 8)), int(np.clip(round(20 * np.log10(am / a['peak'] + 1e-9) * 256), -32767, 32767)), int(round(np.angle(np.exp(1j * p)) / np.pi * 32767)))
            out += mulaw(raw / rs).tobytes()
            # the dense frames as they are (0.5 dB steps), the rest as 4-bit steps of 1 dB from the frame before (error fed back)
            out += Eq[:DENSE].tobytes(); prev = Eq[min(DENSE, len(Eq)) - 1].astype(int).copy(); nib = []
            for row in Eq[DENSE:].astype(int):
                for b in range(12):
                    dq = int(np.clip(np.round((row[b] - prev[b]) / 2), -8, 7)); prev[b] = int(np.clip(prev[b] + 2 * dq, 0, 255)); nib.append(dq & 15)
            if len(nib) & 1: nib.append(0)
            out += bytes((nib[i] | nib[i + 1] << 4) for i in range(0, len(nib), 2)); n += 1
open('/tmp/drumr/drumr_lite3.bin', 'wb').write(out); print(n, 'hits', len(out), 'bytes')
