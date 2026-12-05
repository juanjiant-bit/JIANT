/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 *
 * User wavetables: the device's decoder, as specified for phase 3 (design.md §4.6). Not built into the firmware yet:
 * web/wavetables/test_wt.mjs compiles it next to eng_wave.c's wf_read and checks the converter's JS against it, so the
 * browser preview decodes exactly as the FM-1 will.
 *
 * A stored point is an int8 code. Its int16 value is one table read and one multiply:
 *     v = (lut[code + 128] * (gain + 1)) >> 8         (an arithmetic shift)
 * lut is one of two 256-entry int16 tables in .rodata (enc 0 LINEAR: code x 256; enc 1 MULAW, mu 7, the same full
 * scale 127 -> 32512); gain is the frame's byte from the .jwt header (255: none, x 1). It runs at frame-build time
 * (wf_build's user step, the main loop's or the audio's once a block), never per sample: the per-sample read stays
 * wf_read on int16 RAM frames. */
#ifndef WT_DEVICE_H
#define WT_DEVICE_H
#include <stdint.h>

#ifndef WF_N
#define WF_N 128u
#endif

/* one stored point, decoded */
static inline int32_t wt_pt(const int16_t *lut, int8_t c, uint32_t g)
{
    return ((int32_t)lut[(uint8_t)(c + 128)] * (int32_t)(g + 1u)) >> 8;
}

/* one RAM frame at POS pq (Q8, 0 .. 127 << 8) from a stored table of nf frames (codes nf x 128 int8 through XIP,
 * gains nf bytes from the directory): the two stored frames round pq, linearly, Q12. 2 x 128 LUT reads and
 * multiplies, 128 interpolations: lighter than the FVM run it replaces */
static void wt_user_frame(const int8_t *codes, const uint8_t *gain, const int16_t *lut, uint32_t nf, int32_t pq,
                          int16_t *out)
{
    uint32_t p = (uint32_t)(pq < 0 ? 0 : pq > (127 << 8) ? (127 << 8) : pq);
    uint32_t s = p * (nf - 1u) * 16u / 127u, i = s >> 12, j = i + 1u < nf ? i + 1u : i, k;
    int32_t fr = (int32_t)(s & 4095u);
    const int8_t *a = codes + i * WF_N, *b = codes + j * WF_N;
    for (k = 0; k < WF_N; k++) {
        int32_t x = wt_pt(lut, a[k], gain[i]), y = wt_pt(lut, b[k], gain[j]);
        out[k] = (int16_t)(x + (((y - x) * fr) >> 12));
    }
}
#endif
