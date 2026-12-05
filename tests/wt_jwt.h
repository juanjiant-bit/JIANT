/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.3b5) the tests' .jwt records (web/wavetables/wt-core.js makeJwt, the converter's): a header of 256 bytes (JWT1,
 * frames, the name, the CRC-32 of bytes 32 .. end, the DRUM-W rows, the gains), then frames x 128 int8 codes. A table
 * made from a seed: harmonics that move across the frames, gains on or off, LINEAR or MULAW. */
#include <stdint.h>
#include <string.h>
static uint32_t tj_crc(uint32_t c, const uint8_t *p, uint32_t n)   /* zlib CRC-32, running (from 0xFFFFFFFF; ~c the CRC) */
{
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u);
    }
    return c;
}
static void tj_le32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
/* a record into r (256 + nf x 128 bytes): its size */
static uint32_t tj_make(uint8_t *r, const char *name, uint32_t nf, uint32_t seed, int gains, uint32_t enc)
{
    uint32_t f, i, n = 256u + nf * 128u;
    memset(r, 0, n);
    memcpy(r, "JWT1", 4);
    r[4] = 1; r[5] = (uint8_t)nf; r[6] = 7; r[7] = 8; r[8] = (uint8_t)(gains ? 4 : 0); r[9] = (uint8_t)enc;
    for (i = 0; i < 12u && name[i]; i++) r[12 + i] = (uint8_t)name[i];
    for (; i < 12u; i++) r[12 + i] = ' ';
    tj_le32(r + 28, nf * 128u);
    for (f = 0; f < 4u; f++) {                           /* the DRUM-W rows: a sine to a saw-ish wave */
        for (i = 0; i < 32u; i++) {
            double ph = 2 * 3.14159265358979 * i / 32, v = sin(ph) * (1 - f / 3.0) + (f / 3.0) * (sin(ph) + sin(2 * ph) / 2 + sin(3 * ph) / 3) * 0.6;
            int c = (int)lround(v * 120 * (seed % 3 + 1) / 3);
            r[32 + f * 33 + i] = (uint8_t)(int8_t)(c > 127 ? 127 : c < -127 ? -127 : c);
        }
        r[32 + f * 33 + 32] = r[32 + f * 33];
    }
    memset(r + 164, 255, 64);
    for (f = 0; f < nf; f++) {
        if (gains) r[164 + f] = (uint8_t)(60 + (f * 37 + seed * 11) % 196);
        for (i = 0; i < 128u; i++) {
            double ph = 2 * 3.14159265358979 * i / 128, a = (double)f / (nf > 1 ? nf - 1 : 1);
            double v = sin(ph + seed) * (1 - a) + a * (sin(2 * ph) * 0.5 + sin(5 * ph + seed) * 0.4) + 0.1 * sin(7 * ph * (seed % 2 + 1));
            int c = (int)lround(v * 118);
            r[256 + f * 128 + i] = (uint8_t)(int8_t)(c > 127 ? 127 : c < -128 ? -128 : c);
        }
    }
    tj_le32(r + 24, ~tj_crc(0xFFFFFFFFu, r + 32, n - 32u));
    return n;
}
