#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (v1.4a2) ALIEN's listening proxies over a render's event log (tests/alien_song.c render .. writes OUT.ev: step role a b
# sec bar block stp)
#   chord tones: the share of the bass's and the melody's notes (on the strong steps, and all) that are tones of the chord
#     sounding; in the scale (the chord's scale: an altered chord's tones in it)
#   repetition: the melody's two-bar units, how many repeat an earlier one exactly / by rhythm (motif reuse); the drums'
#     bars against the bar before (a groove repeats, a fill changes it)
#   form: the sections seen in order, the roles each one plays (the arrangement builds and drops)
import sys, collections

def load(path):
    ev = []
    for ln in open(path):
        p = ln.split()
        if len(p) >= 8:
            ev.append(tuple(int(v) for v in p[:6]) + (int(p[7]),))
    return ev

def proxies(path, quiet=False):
    ev = load(path)
    chord = {}
    for s, r, a, b, sec, bar, stp in ev:
        if r == 30:
            chord[s] = (a, b & 0xFFFF, b >> 16)
    def ct(s):
        k = s
        while k >= 0 and k not in chord:
            k -= 1
        return chord.get(k, (0, 0xFFF, 0xFFF))
    res = {}
    for role, name in ((16, 'bass'), (19, 'lead'), (20, 'sung'), (18, 'arp')):
        n = cs = cst = st = sc = 0
        for s, r, a, b, sec, bar, stp in ev:
            if r != role:
                continue
            root, cm, sm = ct(s)
            pc = a % 12
            n += 1
            cs += (cm >> pc) & 1
            sc += (sm >> pc) & 1
            if stp % 4 == 0:
                st += 1
                cst += (cm >> pc) & 1
        if n:
            res[name] = (n, cs / n, cst / max(st, 1), sc / n)
    # chords: each sounding chord's notes in its chord
    n = ok = 0
    for s, r, a, b, sec, bar, stp in ev:
        if r == 17:
            root, cm, sm = ct(s)
            for v in (a & 255, a >> 8, b & 255, b >> 8):
                if v:
                    n += 1
                    ok += (cm >> (v % 12)) & 1
    if n:
        res['chords'] = (n, ok / n, ok / n, 1.0)
    # repetition of the melody's units (2 bars) and the drum bars
    units = collections.OrderedDict()
    for s, r, a, b, sec, bar, stp in ev:
        if r in (19, 20):
            u = (s // 32)
            units.setdefault(u, []).append((s % 32, a))
    seq = list(units.values())
    exact = rhythm = 0
    for i, u in enumerate(seq):
        if any(u == v for v in seq[:i]):
            exact += 1
        if any([x for x, _ in u] == [x for x, _ in v] for v in seq[:i]):
            rhythm += 1
    dbars = collections.OrderedDict()
    for s, r, a, b, sec, bar, stp in ev:
        if r < 9:
            dbars.setdefault(s // 16, []).append((s % 16, r))
    db = list(dbars.values())
    drep = sum(1 for i in range(1, len(db)) if db[i] == db[i - 1])
    # form: sections in order with the roles they play
    secs = []
    roles = collections.defaultdict(set)
    for s, r, a, b, sec, bar, stp in ev:
        if not secs or secs[-1] != sec:
            secs.append(sec)
        if r < 9: roles[sec].add('drums')
        elif r == 16: roles[sec].add('bass')
        elif r == 17: roles[sec].add('chords')
        elif r == 18: roles[sec].add('arp')
        elif r == 19: roles[sec].add('lead')
        elif r == 20: roles[sec].add('sung')
        elif r == 21: roles[sec].add('talk')
    res['units'] = (len(seq), exact, rhythm)
    res['drumbars'] = (len(db), drep)
    res['form'] = [(s, sorted(roles[s])) for s in secs]
    if not quiet:
        for k, v in res.items():
            print(k, v)
    return res

if __name__ == '__main__':
    for p in sys.argv[1:]:
        print('==', p)
        proxies(p)
