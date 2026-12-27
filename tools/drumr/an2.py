# DRUM-R analysis v2: ESPRIT on the decimated body (modes with their own decay), the fundamental's glide, the attack raw,
# band envelopes of the rest (wires, cymbal, room)
import numpy as np, json, glob
from scipy.signal import resample_poly, stft
SR = 44100
def esprit(y, K, fs):
    N = len(y); L = N // 2
    H = np.lib.stride_tricks.sliding_window_view(y, L)[: N - L + 1]
    U, s, Vt = np.linalg.svd(H, full_matrices=False)
    Us = U[:, :K]; Phi = np.linalg.lstsq(Us[:-1], Us[1:], rcond=None)[0]
    z = np.linalg.eigvals(Phi)
    z = z[(np.abs(z) < 1.0) & (np.angle(z) > 1e-4)]           # decaying, positive frequency
    n = np.arange(N); V = z[None, :] ** n[:, None]
    V2 = np.hstack([V, np.conj(V)]); c = np.linalg.lstsq(V2, y.astype(complex), rcond=None)[0][:len(z)]
    M = []
    for zi, ci in zip(z, c):
        f = np.angle(zi) * fs / (2 * np.pi); d = -np.log(np.abs(zi)) * fs
        M.append([f, d, 2 * np.abs(ci), np.angle(ci)])
    return M
def body(x, fs_d, t0, dur, K, fmin, fmax):
    q = SR // fs_d; y = resample_poly(x, 1, q)[int(t0 * fs_d): int((t0 + dur) * fs_d)]
    M = esprit(y, K, fs_d)
    M = [[f, d, a * np.exp(d * t0), p - 2 * np.pi * f * t0] for f, d, a, p in M if fmin < f < fmax and d < 200]
    return sorted(M, key=lambda m: m[0])
def glide(x, f1):
    t = np.arange(int(0.08 * SR)) / SR; seg = x[:len(t)]
    # instantaneous frequency from zero crossings of the low-passed signal
    from scipy.signal import butter, sosfiltfilt
    sos = butter(4, min(f1 * 4, 2000) / (SR / 2), output='sos'); y = sosfiltfilt(sos, x[:int(0.15 * SR)])[:len(t)]
    z = np.where((y[:-1] < 0) & (y[1:] >= 0))[0]
    if len(z) < 3: return None
    tz = z[1:] / SR; fz = SR / np.diff(z)
    best = None
    for tau in [0.002, 0.003, 0.005, 0.008, 0.012, 0.018, 0.025, 0.035]:
        k = np.exp(-tz / tau); g = max(0.0, np.sum((fz / f1 - 1) * k) / np.sum(k * k))
        e = np.sum((fz - f1 * (1 + g * k)) ** 2)
        if best is None or e < best[2]: best = (g, tau, e)
    return [float(min(best[0], 5.0)), float(best[1])]
def synth(M, n, gl):
    t = np.arange(n) / SR; y = np.zeros(n)
    for f, d, a, p in M:
        ph = 2 * np.pi * f * t
        if gl and f < 3.2 * M[0][0]:
            g, tau = gl; ph = 2 * np.pi * f * (t + g * tau * (1 - np.exp(-t / tau)))
        y += a * np.exp(-d * t) * np.cos(ph + p)
    return y
NB = 24
BANDS = np.geomspace(80, 19000, NB + 1)
def BI(f, b):
    k = (f >= BANDS[b]) & (f < BANDS[b + 1])
    if not k.any(): k = np.zeros(len(f), bool); k[np.argmin(np.abs(f - np.sqrt(BANDS[b] * BANDS[b + 1])))] = True
    return k
def bandenv(r, a0):
    f, tt, Z = stft(r[a0:], SR, nperseg=1024, noverlap=1024 - 256, boundary=None, padded=False)
    P = np.abs(Z) ** 2; E = np.array([np.sqrt(P[BI(f, b)].mean(0) + 1e-20) for b in range(NB)]).T
    keep = np.where(E.max(1) > E.max() * 10 ** (-60 / 20))[0]
    return E[: keep[-1] + 1] if len(keep) else E[:1]
CFG = {   # decimated rate, t0, dur, K, fmin, fmax, raw ms, glide
    'ks': (2205, 0.010, 0.45, 16, 25, 900, 25, 1), 'tl': (4410, 0.012, 0.5, 16, 40, 1500, 25, 1),
    'tm': (4410, 0.012, 0.5, 16, 50, 1500, 25, 1), 'th': (4410, 0.012, 0.5, 16, 60, 1500, 25, 1),
    'sc': (11025, 0.008, 0.25, 20, 100, 4000, 30, 0), 'se': (11025, 0.008, 0.25, 20, 100, 4000, 30, 0),
    'ss': (11025, 0.006, 0.15, 16, 150, 4000, 25, 0)}
HATS = ['hc', 'hh', 'hl', 'ho', 'hf', 'ht']
CFG['ks'] = (2205, 0.010, 0.45, 16, 25, 900, 40, 1); CFG['sc'] = (11025, 0.008, 0.25, 20, 100, 4000, 40, 0)
CFG['se'] = CFG['sc']
ROOM = {'Rr0': CFG['ks'], 'Rr13': CFG['sc'], 'Rr1': (11025, 0.006, 0.4, 20, 60, 5000, 25, 0), 'Rr2': (11025, 0.004, 0.2, 16, 80, 5000, 25, 0),
        'Rr3': (22050, 0.004, 0.3, 20, 300, 10000, 20, 0), 'Rr8': (22050, 0.004, 0.2, 12, 200, 10000, 20, 0),
        'Rr4': (22050, 0.004, 0.2, 12, 200, 10000, 20, 0)}
def strongest(M, k):
    return sorted(sorted(M, key=lambda m: -m[2] / max(m[1], 1) ** 0.5)[:k], key=lambda m: m[0])
res = {}
for fn in sorted(glob.glob('mix_*.npy')):
    name = fn[4:-4]; ins = name.split('_')[0]; x = np.load(fn).astype(float)
    c = ROOM.get(ins, CFG.get(ins))
    if c:
        fs_d, t0, dur, K, fmin, fmax, raw_ms, g = c
        M = strongest(body(x, fs_d, t0, dur, K, fmin, fmax), 8 if ins in ('ks', 'tl', 'tm', 'th', 'ss', 'Rr0', 'Rr2') else 12)
        gl = glide(x, M[0][0]) if g and M else None
    else:
        M, gl, raw_ms = [], None, 12
    y = synth(M, len(x), gl); r = x - y; nr = int(raw_ms * SR / 1000)
    res[name] = dict(modes=M, glide=gl, raw=r[:nr].tolist(), env=bandenv(r, nr - 384 if nr > 384 else 0).tolist(),
                     peak=float(np.abs(x).max()), n=len(x))
json.dump(res, open('an2.json', 'w'))
for k in ['ks_vl6_rr1', 'ks_vl2_rr1', 'sc_vl6_rr1', 'tm_vl5_rr1']:
    a = res[k]; print(k, 'glide', a['glide'], 'frames', len(a['env']), [(round(m[0]), round(m[1], 1), round(m[2], 3)) for m in a['modes']])
