/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (flashfree) Host test of the boot's unpacker (firmware/src/boot_bz.h, main.c fm1_cstart): the RAM code and the
 * initialised data are tools/bzblk.py blocks in the app image (tools/build.py).
 *   - the build's own blocks (build/boot_bz.bin; when there is a build): unpacked one after the other into the sizes
 *     of build/{ramtext,c1text,hottext,data}.bin they are byte for byte those sections, nothing written past a
 *     section, each block ending where the next starts and the last at the stream's end;
 *   - blocks made here (a greedy packer of this file's own: literals, new offsets near and far, the last offset
 *     again, overlapping matches, long lengths): noise, runs, text-like, long zero runs, empty and tiny inputs, 400;
 *   - broken input (a match before the start) writes nothing outside its section.
 *   cc -O1 -Ifirmware/src tests/boot_bz_test.c -o build/boot_bz_test && build/boot_bz_test */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../firmware/src/boot_bz.h"

static int fails;
static void check(const char *what, int ok)
{
    printf("boot_bz: %-93s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}

/* the writer: bits from the top of a byte placed in the stream when the first of them is written */
static uint8_t *wo, *wbit;
static uint32_t wmask;
static void put_bit(uint32_t b)
{
    if (!wmask) { wbit = wo++; *wbit = 0; wmask = 0x80u; }
    if (b) *wbit |= (uint8_t)wmask;
    wmask >>= 1;
}
static void put_gamma(uint32_t v)
{
    int k = 31;
    while (!(v >> k)) k--;
    while (k-- > 0) { put_bit(0); put_bit(v >> k & 1u); }
    put_bit(1);
}

/* greedy: after a match (or at the start) a match at a new offset when one of 2 or more is there (the longest of a
 * 3-byte hash's last position and 1 .. 4 back), else literals up to the next position with a match of 2 or more
 * 1 .. 4 back (or the end); after literals that match, or the last offset again when it is as long */
static uint32_t near_match(const uint8_t *s, uint32_t n, uint32_t i, uint32_t *off)
{
    uint32_t c, k, m = 0;
    for (c = 1; c <= 4u && c <= i; c++) {
        for (k = 0; i + k < n && s[i - c + k] == s[i + k]; k++) ;
        if (k > m) { m = k; *off = c; }
    }
    return m;
}
static uint32_t pack(const uint8_t *s, uint32_t n, uint8_t *o0)
{
    static int32_t last[65536];
    uint32_t i = 0, k, lastoff = 0, after_match = 0;
    wo = o0; wmask = 0;
    memset(last, -1, sizeof last);
    while (i < n) {
        uint32_t m = 0, off = 0, j;
        if (i) {
            m = near_match(s, n, i, &off);
            if (i + 3u <= n) {
                uint32_t h = (uint32_t)(s[i] | s[i + 1] << 8 | s[i + 2] << 16) * 2654435761u >> 16;
                int32_t c = last[h];
                last[h] = (int32_t)i;
                if (c >= 0) {
                    for (k = 0; i + k < n && s[(uint32_t)c + k] == s[i + k]; k++) ;
                    if (k > m) { m = k; off = i - (uint32_t)c; }
                }
            }
        }
        if (after_match && m >= 2u) {
            put_bit(1);
            put_gamma(((off - 1u) >> 8) + 1u); *wo++ = (uint8_t)(off - 1u); put_gamma(m - 1u);
            i += m; lastoff = off;
            continue;
        }
        for (j = i + 1u; j < n && near_match(s, n, j, &off) < 2u; j++) ;
        if (after_match) put_bit(0);
        put_gamma(j - i);
        memcpy(wo, s + i, j - i); wo += j - i;
        i = j;
        if (i == n) break;
        m = near_match(s, n, i, &off);
        for (k = 0; lastoff && lastoff <= i && i + k < n && s[i - lastoff + k] == s[i + k]; k++) ;
        if (k && k >= m) {
            put_bit(0); put_gamma(k);
            i += k;
        } else {
            put_bit(1);
            put_gamma(((off - 1u) >> 8) + 1u); *wo++ = (uint8_t)(off - 1u); put_gamma(m - 1u);
            i += m; lastoff = off;
        }
        after_match = 1;
    }
    return (uint32_t)(wo - o0);
}

static uint8_t *slurp(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc((size_t)*n + 1u);
    if (fread(b, 1, (size_t)*n, f) != (size_t)*n) { fclose(f); free(b); return NULL; }
    fclose(f);
    return b;
}

int main(void)
{
    static uint8_t src[70000], blk[90000], out[70000 + 64];
    uint32_t r = 12345u, t, i;
    {   /* the build's own */
        static const char *const SECT[4] = {"build/ramtext.bin", "build/c1text.bin", "build/hottext.bin", "build/data.bin"};
        long sn, n[4];
        uint8_t *stream = slurp("build/boot_bz.bin", &sn), *sec[4];
        if (!stream) {
            printf("boot_bz: (no build/boot_bz.bin: the build's blocks not checked)\n");
        } else {
            const uint8_t *z = stream;
            int same = 1;
            uint32_t total = 0;
            for (i = 0; i < 4u; i++) {
                sec[i] = slurp(SECT[i], &n[i]);
                if (!sec[i]) n[i] = 0;
                if (n[i]) {
                    uint8_t *d = malloc((size_t)n[i] + 16u);
                    memset(d, 0xA5, (size_t)n[i] + 16u);
                    z = boot_bz(z, d, d + n[i]);
                    same &= !memcmp(d, sec[i], (size_t)n[i]);
                    for (t = 0; t < 16u; t++) same &= d[n[i] + t] == 0xA5;   /* nothing past the section */
                    free(d);
                }
                total += (uint32_t)n[i];
            }
            check("the build's blocks: the RAM code and .data back byte for byte, nothing past a section", same);
            check("the build's blocks: each ends where the next starts, the last at the stream's end", z == stream + sn);
            printf("boot_bz: (the build: %u B of sections in %ld B)\n", total, sn);
            for (i = 0; i < 4u; i++)
                free(sec[i]);
            free(stream);
        }
    }
    {
        int ok = 1;
        for (t = 0; t < 400u && ok; t++) {
            uint32_t n = t < 20u ? t : (t * 7919u) % 65000u + 1u, kind = t % 4u, nb;
            for (i = 0; i < n; i++) {
                r ^= r << 13; r ^= r >> 17; r ^= r << 5;
                src[i] = kind == 0 ? (uint8_t)r                                   /* noise */
                       : kind == 1 ? (uint8_t)(i / (1u + r % 3u) % 7u)            /* runs */
                       : kind == 2 ? (uint8_t)"the keys of the FM-1 "[(i * 3u + (r & 1u)) % 21u]
                                   : (uint8_t)((r & 7u) ? 0u : r >> 8);           /* mostly zeros: long matches */
            }
            nb = n ? pack(src, n, blk) : 0u;               /* (an empty section: no block, build.py) */
            memset(out, 0x5A, sizeof out);
            if (boot_bz(blk, out, out + n) != blk + nb || memcmp(out, src, n) || out[n] != 0x5A) {
                printf("boot_bz: block %u (%u B, kind %u) not back\n", t, n, kind);
                ok = 0;
            }
        }
        check("400 blocks made here (noise, runs, text, long zero runs; 0 .. 65000 B) back exactly", ok);
    }
    {
        /* by hand: literals 'a' 'b' 'c'; a new offset 3 back, 1000 long (overlapping); literal 'z'; the last offset
         * again, 5 long */
        uint8_t b[64], *e;
        uint32_t n = 3u + 1000u + 1u + 5u;
        static const char WANT[] = "abc";
        wo = b; wmask = 0;
        put_gamma(3); *wo++ = 'a'; *wo++ = 'b'; *wo++ = 'c';
        put_bit(1); put_gamma(1); *wo++ = 2; put_gamma(999);
        put_bit(0); put_gamma(1); *wo++ = 'z';
        put_bit(0); put_gamma(5);
        e = wo;
        memset(out, 0, sizeof out);
        {
            int ok = boot_bz(b, out, out + n) == e;
            for (i = 0; i < 1003u; i++) ok &= out[i] == (uint8_t)WANT[i % 3u];
            ok &= out[1003] == 'z';
            for (i = 0; i < 5u; i++) ok &= out[1004u + i] == out[1001u + i];
            check("literals, an overlapping match 1000 long, a literal, the last offset again", ok);
        }
    }
    {
        uint8_t b1[16], b2[16];
        wo = b1; wmask = 0;                                   /* a match 9 back after 1 byte */
        put_gamma(1); *wo++ = 'a'; put_bit(1); put_gamma(1); *wo++ = 8; put_gamma(3);
        wo = b2; wmask = 0;                                   /* a match 300 back after 1 byte */
        put_gamma(1); *wo++ = 'a'; put_bit(1); put_gamma(2); *wo++ = 43; put_gamma(3);
        memset(out, 0x77, 64);
        boot_bz(b1, out + 8, out + 16);
        boot_bz(b2, out + 24, out + 32);
        check("broken blocks: nothing written outside their section",
              out[7] == 0x77 && out[16] == 0x77 && out[23] == 0x77 && out[32] == 0x77 && out[8] == 'a' && out[24] == 'a'
              && out[9] == 0x77 && out[25] == 0x77);
    }
    printf("boot_bz: %s\n", fails ? "FAILED" : "all ok");
    return fails != 0;
}
