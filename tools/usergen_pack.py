# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""(v1.1b12) FUNC USER's templates packed: tools/usergen_func.txt (the approved ports, holes marked) ->
firmware/src/usergen_tpl.h. python3 tools/usergen_pack.py [--check]

A template stored as its port's text with each hole a marker: a byte 1..6 (F T M K S C), 0x80 + the name's index, the
literal (S: its tonic's value, ':', the notes; C: the options, '|' between), 0x7F. The literals are the port's own, so
a reference seed gives the port's text back exactly. The templates of a family are one boot_bz block (tools/bzblk.py;
firmware/src/boot_bz.h unpacks it, gz.h gz_get into the main loop's gz_buf), split so that none passes GZ_MAX.
The names: their FNV-1a hash (usergen_func.c's draws), their role (r t n e), their factor range (lo Q12, log2(hi/lo)
Q12) and mask bank. --check: the header in the tree is what this makes (tests)."""
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bzblk  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'tools', 'usergen_func.txt')
OUT = os.path.join(ROOT, 'firmware', 'src', 'usergen_tpl.h')
GZ_MAX = 1485
KIND = {'F': 1, 'T': 2, 'M': 3, 'K': 4, 'S': 5, 'C': 6}
FR = {'r_kf': (.8, 1.25), 'r_ks': (.7, 1.4), 'r_kd': (.7, 1.4), 'r_sd': (.7, 1.4), 'r_st': (.8, 1.3), 'r_sf': (.7, 1.5),
      'r_hf': (.75, 1.4), 'r_hc': (.7, 1.3), 'r_hd': (.7, 1.5), 't_bc': (.4, 1.3), 't_be': (.6, 1.6), 't_pw': (.5, 2),
      't_ld': (.6, 1.5), 't_cr': (.5, 2), 't_mc': (.4, 1.2), 't_mr': (.8, 1.6), 't_cd': (.6, 2), 't_cc': (.5, 1.3),
      'e_st': (.4, 1.6), 'e_vb': (.3, 2), 'e_dk': (.6, 1.5), 'e_eg': (.6, 1.3), 'e_dt': (.5, 2), 'e_snd': (.4, 1.5),
      'e_fb': (.7, 1.25), 'e_mix': (.6, 1.2), 'e_rs': (.7, 1.3)}
BANK = {'r_km': 0, 'r_sm': 1, 'r_hm': 2, 'r_lm': 3}
EXTRA = ['e_snd', 'e_fb', 'e_mix', 'e_rs', 'e_db']      # (the piece's own names: sends, delay, reverb)


def fnv(s):
    h = 2166136261
    for c in s.encode():
        h = ((h ^ c) * 16777619) & 0xFFFFFFFF
    return h


def jsround(x):
    return math.floor(x + .5)


def main():
    parts, names = [], []
    for ln in open(SRC, encoding='ascii'):
        if ln.startswith('#') or not ln.strip():
            continue
        head, text = ln.rstrip('\n').split('\t')
        key, fam, name, lvl, dly, rev, pan = head.split()
        out = bytearray()
        pos = 0
        for m in re.finditer(r'~([FTMKSC]):([a-z_]+):([^#]*)#', text):
            out += text[pos:m.start()].encode('ascii')
            if m.group(2) not in names:
                names.append(m.group(2))
            out += bytes([KIND[m.group(1)], 0x80 | names.index(m.group(2))]) + m.group(3).encode('ascii') + b'\x7f'
            pos = m.end()
        out += text[pos:].encode('ascii') + b'\0'
        parts.append((key, fam, name, float(lvl), float(dly), float(rev), float(pan), bytes(out)))
    for n in EXTRA:
        if n not in names:
            names.append(n)
    assert len(names) < 128
    blocks, cur, fam0 = [], [], None                    # (a family's templates a block, split under GZ_MAX)
    for p in parts:
        if cur and (p[1] != fam0 or sum(len(q[7]) for q in cur) + len(p[7]) > GZ_MAX):
            blocks.append(cur)
            cur = []
        fam0 = p[1]
        cur.append(p)
    blocks.append(cur)
    z, blk, ptab = bytearray(), [], []
    for bi, b in enumerate(blocks):
        raw = b''.join(q[7] for q in b)
        packed = bzblk.compress(raw)
        back, _ = bzblk.boot_unpack(bytes(packed), 0, len(raw))
        assert bytes(back) == raw
        off = 0
        for q in b:
            ptab.append((bi, off, q))
            off += len(q[7])
        blk.append((len(z), len(raw)))
        z += packed
    fams = ['def', 'r02', 'r01', 'ks']
    L = []
    L.append('/* SPDX-License-Identifier: GPL-3.0-only\n * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */')
    L.append('/* (v1.1b12) FUNC USER\'s templates (the approved ports, holes marked), made by tools/usergen_pack.py from')
    L.append(' * tools/usergen_func.txt: do not edit. %d templates, %d B as text, %d B packed in %d boot_bz blocks */' %
             (len(parts), sum(len(p[7]) for p in parts), len(z), len(blk)))
    L.append('#define UGF_NPART %du' % len(parts))
    L.append('#define UGF_NNAME %du' % len(names))
    L.append('enum { %s };' % ', '.join('UGN_%s' % n.upper() for n in names))
    L.append('static const uint8_t UGF_Z[%d] = {%s};' % (len(z), ','.join(str(x) for x in z)))
    L.append('static const uint16_t UGF_BLK[%d][2] = {%s};   /* (its place in UGF_Z, its size unpacked) */' %
             (len(blk), ', '.join('{%d, %d}' % b for b in blk)))
    L.append('/* a part: its block, its place there, its family (def r02 r01 ks), level, sends (/100), pan (/100) */')
    L.append('static const struct { uint8_t blk; uint16_t off; uint8_t fam, lvl, dly, rev; int8_t pan; uint32_t h; } UGF_PART[%d] = {' % len(parts))
    for bi, off, q in ptab:
        L.append('    {%d, %d, %d, %d, %d, %d, %d, %du},   /* %s */' % (bi, off, fams.index(q[1]), jsround(q[3] * 100),
                 jsround(q[4] * 100), jsround(q[5] * 100), jsround(q[6] * 100), fnv(q[0]), q[0]))
    L.append('};')
    L.append('/* a name: its hash, its role (0 RITMO 1 TONO 2 NOTAS 3 ESPACIO), its factor range (lo, log2(hi / lo), Q12), its mask bank */')
    L.append('static const struct { uint32_t h; uint8_t role, bank; uint16_t lo, l2; } UGF_NAME[%d] = {' % len(names))
    for n in names:
        lo, hi = FR.get(n, (.75, 1.33))
        L.append('    {%du, %d, %d, %d, %d},   /* %s */' % (fnv(n), 'rtne'.index(n[0]), BANK.get(n, 255), jsround(lo * 4096),
                 jsround(math.log2(hi / lo) * 4096), n))
    L.append('};')
    text = '\n'.join(L) + '\n'
    if '--check' in sys.argv:
        ok = open(OUT).read() == text
        print('usergen_tpl.h', 'ok' if ok else 'STALE')
        return 0 if ok else 1
    open(OUT, 'w').write(text)
    print('usergen_tpl.h: %d templates, %d B text, %d B packed (%d blocks, the largest %d B), %d names' %
          (len(parts), sum(len(p[7]) for p in parts), len(z), len(blk), max(b[1] for b in blk), len(names)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
