# DRUM-R's BELL lane: four struck objects of its own (no JIANT ROOM): modal bodies hit by a stick, three forces each
import numpy as np
SR = 44100
OBJ = {  # name: (base Hz, [(ratio, t60 s, gain)], contact ms, noise)
    'madera': (520, [(1, .09, 1), (2.76, .05, .55), (5.40, .03, .3), (8.93, .02, .18)], 0.9, .5),
    'placa':  (310, [(1, .9, 1), (1.59, .7, .7), (2.14, .6, .55), (2.30, .55, .5), (2.65, .45, .4), (3.16, .4, .3), (4.1, .3, .25), (5.2, .25, .2)], 0.5, .25),
    'vidrio': (1180, [(1, 1.6, 1), (2.32, 1.1, .5), (4.25, .7, .3), (6.63, .45, .2)], 0.25, .15),
    'gota':   (640, [(1, .12, 1), (2.9, .04, .2)], 1.2, .1),
}
def hit(name, vel, seed):
    f0, modes, cms, nz = OBJ[name]; rng = np.random.default_rng(seed); n = int(SR * 2.2); t = np.arange(n) / SR
    w = max(8, int(cms / 1000 * SR * vel ** -0.25)); ex = np.zeros(n); ex[:w] = np.sin(np.pi * np.arange(w) / w) ** 2 * vel
    ex[:w * 3] += rng.standard_normal(w * 3) * nz * vel ** 1.5 * 0.3 * np.exp(-np.arange(w * 3) / w)
    X = np.fft.rfft(ex); F = np.fft.rfftfreq(n, 1 / SR); Y = np.zeros_like(X)
    for i, (r, t60, g) in enumerate(modes):
        f = f0 * r; d = 6.91 / t60; s = 2j * np.pi * F
        if name == 'gota':                                   # a drop: its cavity's pitch rises as the bubble closes
            ph = 2 * np.pi * f * (t + 1.1 * 0.03 * (1 - np.exp(-t / 0.03)) * 0 + 0.9 * (t - 0.03 * (1 - np.exp(-t / 0.03))))
            y_t = g * np.exp(-d * t) * np.sin(ph) * vel * (vel ** (0.6 * i))
            Y += np.fft.rfft(np.convolve(ex, [1])[:n] * 0) + np.fft.rfft(y_t) * (np.abs(X[0]) + 1e-9) / (np.abs(X[0]) + 1e-9) * 0.02
            continue
        H = g * (vel ** (0.7 * i)) / (s * s + 2 * d * s + (2 * np.pi * f) ** 2 + d * d) * (2 * np.pi * f)
        Y += X * H
    y = np.fft.irfft(Y, n); y /= max(np.abs(y).max(), 1e-9); y *= 0.2 + 0.8 * vel
    a = np.abs(y); o = max(int(np.argmax(a > 0.15 * a.max())) - 64, 0); return y[o:]
for s, name in enumerate(['madera', 'placa', 'vidrio', 'gota']):
    for v, vel in [('03', 0.3), ('06', 0.6), ('095', 0.95)]:
        np.save(f'mix_Ob{s}_v{v}.npy', hit(name, vel, s * 10 + len(v)))
print('ok')
