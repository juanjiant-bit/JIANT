# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""(flashfree) The boot's packed blocks, smaller than LZ4 (tools/lz4blk.py): firmware/src/boot_bz.h unpacks them.

An LZ77 block in the manner of ZX0 (Einar Saukas): a bit stream of Elias gamma codes interleaved with whole bytes,
three kinds of element, the decoder's state machine:

  literals   gamma(n), n bytes                                   (the first element of every block)
             then a bit: 1 a match at a new offset, 0 a match at the last offset
  last off   gamma(n): n bytes from the last offset again
             then a bit: 1 a match at a new offset, 0 literals
  new off    gamma(h), a byte l: offset ((h - 1) << 8 | l) + 1; gamma(n - 1): n >= 2 bytes from there
             then a bit: 1 a match at a new offset, 0 literals

gamma(v), v >= 1, interlaced (ZX0's): for each bit of v below its top one, from the high end, a 0 then that bit; then
a 1. Bits are taken from the top of a byte of the stream (fetched when the last one is used up), in the order the
decoder asks for them, between the whole bytes. A block has no end mark: it ends where its output is full (the
section's size, from the linker), after the element that fills it. No length or offset limit but the block's own.

compress() is an optimal parse over the elements' bit costs (the K cheapest ways to reach each position, by the
offset they leave behind), matches from a hash chain; boot_unpack() is boot_bz.h's boot_bz step for step (build.py
unpacks every block with it before it writes the image)."""

CHAIN = 256          # hash chain candidates per position
K = 8                # ways kept per position and element kind (the parse's width)
LIT_MIN = 64         # literal runs tried at each position (longer ones only up to the next match)

_GB = [0]


def _gb(v):
    """gamma(v)'s bits"""
    while len(_GB) <= v:
        _GB.extend(2 * (x.bit_length() - 1) + 1 for x in range(len(_GB), 2 * len(_GB) + 1))
    return _GB[v]


def _matches(src):
    """per position, ((length, offset), ..) in increasing length, each offset the nearest for its length (>= 2)"""
    n = len(src)
    head, head2, prev, out = {}, {}, [-1] * n, [()] * n
    for i in range(n):
        best = []
        c2 = -1
        if i + 1 < n:
            k2 = src[i:i + 2]
            c2 = head2.get(k2, -1)
            head2[k2] = i
        if i + 2 < n:
            key = src[i:i + 3]
            prev[i] = c = head.get(key, -1)
            head[key] = i
            longest, steps, top = 2, 0, n - i
            while c >= 0 and steps < CHAIN:
                ln = 0
                while ln < top and src[c + ln] == src[i + ln]:
                    ln += 1
                if ln > longest:
                    best.append((ln, i - c))
                    longest = ln
                c, steps = prev[c], steps + 1
        if c2 >= 0 and i - c2 <= 256 and (not best or best[0][1] > i - c2):
            ln = 2
            while i + ln < n and src[c2 + ln] == src[i + ln]:
                ln += 1
            if not best or ln < best[0][0]:
                best.insert(0, (2, i - c2))
        out[i] = tuple(best)
    return out


def _lens(lo, ln):
    return range(lo, ln + 1) if ln <= 34 else (*range(lo, 34), ln)


def _parse(src):
    """the elements, [(kind, at, length, offset)]: kind 'L' literals, 'R' the last offset, 'N' a new offset"""
    n = len(src)
    cands = _matches(src)
    am = [None] * (n + 1)          # after a match (or the start): {last offset: (bits, back)}
    al = [None] * (n + 1)          # after literals
    am[0] = {0: (-1, None)}        # (the first literals have no bit before them)

    def push(a, j, last, c, back):
        d = a[j]
        if d is None:
            a[j] = {last: (c, back)}
        else:
            o = d.get(last)
            if o is None or c < o[0]:
                d[last] = (c, back)

    def prune(d):
        return d if d is None or len(d) <= K else dict(sorted(d.items(), key=lambda kv: kv[1][0])[:K])

    for i in range(n + 1):
        m = am[i] = prune(am[i])
        lt = al[i] = prune(al[i])
        if i == n:
            break
        cd = cands[i]
        if m:
            for last, (c0, _) in m.items():
                c0 += 1
                k, top = 1, n - i
                while k <= top:
                    push(al, i + k, last, c0 + _gb(k) + 8 * k, ('M', i, last))
                    if k >= LIT_MIN and (i + k == n or cands[i + k]):
                        break
                    k += 1
                if i:
                    for ln, off in cd:
                        oc = c0 + _gb(((off - 1) >> 8) + 1) + 8
                        for ln2 in _lens(2, ln):
                            push(am, i + ln2, off, oc + _gb(ln2 - 1), ('M', i, last))
        if lt:
            for last, (c0, _) in lt.items():
                c0 += 1
                if last:
                    ln, top = 0, n - i
                    while ln < top and src[i + ln - last] == src[i + ln]:
                        ln += 1
                    for ln2 in _lens(1, ln):
                        push(am, i + ln2, last, c0 + _gb(ln2), ('L', i, last))
                for ln, off in cd:
                    oc = c0 + _gb(((off - 1) >> 8) + 1) + 8
                    for ln2 in _lens(2, ln):
                        push(am, i + ln2, off, oc + _gb(ln2 - 1), ('L', i, last))
    ends = [(c, 'M', last) for last, (c, _) in (am[n] or {}).items()] + \
           [(c, 'L', last) for last, (c, _) in (al[n] or {}).items()]
    _, kind, last = min(ends)
    ops, j = [], n
    while j:
        c, back = (am if kind == 'M' else al)[j][last]
        pkind, i, plast = back
        if kind == 'L':
            ops.append(('L', i, j - i, 0))
        elif pkind == 'L' and plast == last:          # (cheaper than a new offset that is the same)
            ops.append(('R', i, j - i, last))
        else:
            ops.append(('N', i, j - i, last))
        kind, last, j = pkind, plast, i
    ops.reverse()
    return ops


class _Bits:
    def __init__(self):
        self.out, self.at, self.mask = bytearray(), 0, 0

    def bit(self, b):
        if not self.mask:
            self.out.append(0)
            self.at, self.mask = len(self.out) - 1, 0x80
        if b:
            self.out[self.at] |= self.mask
        self.mask >>= 1

    def gamma(self, v):
        assert v >= 1
        for k in range(v.bit_length() - 2, -1, -1):
            self.bit(0)
            self.bit(v >> k & 1)
        self.bit(1)


def compress(src: bytes) -> bytes:
    if not src:
        return b""
    w, prev = _Bits(), None
    for kind, i, ln, off in _parse(src):
        if prev is not None:
            w.bit(kind == 'N')
        if kind == 'L':
            assert prev in (None, 'R', 'N')
            w.gamma(ln)
            w.out += src[i:i + ln]
        elif kind == 'R':
            assert prev == 'L'
            w.gamma(ln)
        else:
            assert ln >= 2 and prev is not None
            w.gamma(((off - 1) >> 8) + 1)
            w.out.append((off - 1) & 0xFF)
            w.gamma(ln - 1)
        prev = kind
    return bytes(w.out)


def boot_unpack(stream: bytes, at: int, size: int):
    """firmware/src/boot_bz.h's boot_bz, step for step: the block at stream[at:] unpacked into `size` bytes (the
    section's, from the linker); (the bytes, where the next block starts). An error where boot_bz would stop early"""
    out, s, bb, bm, last = bytearray(), at, 0, 0, 1

    def bit():
        nonlocal s, bb, bm
        if not bm:
            bb, bm, s = stream[s], 0x80, s + 1
        b = bb & bm
        bm >>= 1
        return b != 0

    def gamma():
        v = 1
        while not bit():
            v = v << 1 | bit()
        return v

    def copy(n):
        if last > len(out):
            raise ValueError(f"boot_bz: a match {last} back at {len(out)}")
        while n and len(out) < size:
            out.append(out[-last])
            n -= 1

    state = 'L' if size else None
    while state:
        if state == 'L':
            n = gamma()
            while n and len(out) < size:
                out.append(stream[s])
                s, n = s + 1, n - 1
            if len(out) >= size:
                break
            if bit():
                state = 'N'
                continue
            copy(gamma())
        else:
            h = gamma()
            last = ((h - 1) << 8 | stream[s]) + 1
            s += 1
            copy(gamma() + 1)
        if len(out) >= size:
            break
        state = 'N' if bit() else 'L'
    return bytes(out), s
