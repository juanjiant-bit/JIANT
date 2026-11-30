/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (flashfree) The RAM code's and the initialised data's load images, packed in the app image smaller than LZ4
 * (boot_lz4.h, V10.6z5 .. BYTE 1.1b9: ~5.8 KB more flash): tools/bzblk.py's blocks, an LZ77 in the manner of ZX0 (Einar
 * Saukas): Elias gamma codes in a bit stream, interleaved with whole bytes; literals, a match at a new offset, a match
 * at the last one (the format: tools/bzblk.py). tools/build.py stores the four, .ram_text, .c1_text, .hot_text, .data,
 * one after the other from _etext on (the end of .text); main.c fm1_cstart unpacks them with boot_bz below into their
 * sections. What is in RAM after the start is byte for byte what the copy put there (tools/build.py unpacks every
 * block with the same algorithm in Python and compares before it writes the image; tests/boot_bz_test.c runs this C
 * code on the build's own sections). (gz.h's packed tables are its blocks too.)
 *
 * A block ends where its output is full (its section's size, from the linker's symbols): after the element that
 * reaches d_end nothing more is read. Runs before .data is set up (fm1_cstart): only locals, no tables, no calls.
 * Out-of-range input (a match before the section's start, a run past its end) stops at the section's end: nothing is
 * written outside [d, d_end). Returns where the next block starts. */
#pragma once
#include <stdint.h>

/* the next bit (bit byte bb, its next bit bm; a new byte from s when used up), an interlaced Elias gamma code */
#define BOOT_BZ_BIT(b) do { if (!bm) { bb = *s++; bm = 0x80u; } (b) = bb & bm; bm >>= 1; } while (0)
#define BOOT_BZ_GAMMA(v) do { uint32_t g_; (v) = 1u; for (;;) { BOOT_BZ_BIT(g_); if (g_) break; BOOT_BZ_BIT(g_); \
                                  (v) = (v) << 1 | (g_ != 0u); } } while (0)

static const uint8_t *boot_bz(const uint8_t *s, uint8_t *d, uint8_t *d_end)
{
    uint8_t *const d0 = d;
    const uint8_t *r;
    uint32_t bb = 0, bm = 0, b, n, last = 1u;
    if (d >= d_end)
        return s;
lit:                                        /* literals: gamma(n), n bytes */
    BOOT_BZ_GAMMA(n);
    while (n-- && d < d_end)
        *d++ = *s++;
    if (d >= d_end)
        return s;
    BOOT_BZ_BIT(b);
    if (b)
        goto off;
    BOOT_BZ_GAMMA(n);                       /* the last offset again: gamma(n) */
copy:
    if (last > (uint32_t)(d - d0))
        return s;                           /* a broken block: nothing outside the section (build.py never makes one) */
    r = d - last;
    while (n-- && d < d_end)                /* (byte by byte: a match may overlap what it writes) */
        *d++ = *r++;
    if (d >= d_end)
        return s;
    BOOT_BZ_BIT(b);
    if (!b)
        goto lit;
off:                                        /* a new offset: gamma(high + 1), its low byte; gamma(n - 1) */
    BOOT_BZ_GAMMA(n);
    last = ((n - 1u) << 8 | *s++) + 1u;
    BOOT_BZ_GAMMA(n);
    n++;
    goto copy;
}
