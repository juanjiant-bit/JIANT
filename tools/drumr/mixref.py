# kit-mix references from the CC0 Gogodze Phu Vol II multi-mic samples: close mic + overhead, onsets aligned
import wave, numpy as np, glob, os, sys, json
S = '/home/claude/sfzinstruments/karoryfer.gogodze-phu-vol-ii/Samples/'
CLOSE = {'ks': 'kick_mic', 'sc': 'snare_mic', 'se': 'snare_mic', 'ss': 'snare_mic'}
def rd(p):
    w = wave.open(p); x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float32) / 32768; return x
def onset(x):
    a = np.abs(x); return int(np.argmax(a > 0.15 * a.max()))
out = {}
for f in sorted(glob.glob(S + 'oh_mic/*.wav')):
    n = os.path.basename(f); ins = n.split('_')[0]
    oh = rd(f); fr = rd(S + 'front_mic/' + n)
    parts = [(oh, 0.7), (fr, 0.5)]
    if ins in CLOSE: parts.append((rd(S + CLOSE[ins] + '/' + n), 1.0))
    o0 = min(onset(p) for p, _ in parts); L = max(len(p) for p, _ in parts) + 2000
    m = np.zeros(L, np.float32)
    ref = parts[-1][0]; ro = onset(ref)
    for p, g in parts:
        d = onset(p) - ro                        # align each mic's onset to the closest mic's
        seg = p[max(d, 0):]; m[:len(seg)] += g * seg
    st = max(ro - 64, 0); m = m[st:]
    np.save('mix_' + n.replace('.wav', '.npy'), m)
print('ok', len(glob.glob('mix_*.npy')))
