/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR, the shaping's beta 1) A slot's spectrum for the pages (ui_lzedit.c graph_shape_lz): SP_F moments across
 * the sample, SP_B bands (60 Hz .. 17 kHz, about two thirds of an octave apart), each a Goertzel over SP_N frames
 * (Hann-windowed) from the moment on (12 bits in: no sum overflows 32 bits, the powers 64). The main loop (smp_poll) works one moment a call, so a new slot comes into view
 * in SP_F frames of the loop, nothing in the audio's time. Levels: 4 x log2 of the power (0.75 dB a step).
 *
 * What the picture reads from it (spec_kind): a TRANSIENT moment (the hit's first 10 ms, or its level 6 dB over the one
 * before it), a TONAL band (4.5 dB over both of its neighbours), else NOISE. */
#define SP_F 32u                      /* the moments */
#define SP_B 16u                      /* the bands */
#define SP_N 512u                     /* a moment's window, frames */
static const uint16_t SP_HZ[SP_B] = {60, 90, 135, 200, 300, 450, 680, 1000, 1500, 2200, 3300, 4800, 7000, 10000,
                                     13500, 17000};
static struct {
    const uint8_t *d;                 /* the slot as analysed (its blocks, its length): another, redone */
    uint16_t fr;
    uint8_t slot, f, sh;              /* the slot; the moments done (SP_F: all); its rate */
    uint8_t want;                     /* the pages: 1 + the slot to show (0 none) */
    uint8_t top;                      /* the loudest level so far */
    uint8_t lv[SP_F][SP_B];
    uint8_t all[SP_F];                /* each moment's level, all bands */
} spec;

static uint32_t sp_log(uint64_t p)    /* 4 x log2(p): its bit length and the two bits after it */
{
    uint32_t n = 0;
    if (!p)
        return 0;
    while (p >> n >> 1)
        n++;
    return n * 4u + (uint32_t)((n >= 2u ? p >> (n - 2u) : p << (2u - n)) & 3u);
}
/* one moment of the slot: the bands' levels */
static void spec_frame(const smp_t *s, uint32_t f)
{
    srd_t r = {0};
    uint32_t fs = 44100u >> s->sh, i0 = (uint32_t)s->fr * f / SP_F, b, n;
    int32_t s1[SP_B], s2[SP_B], c[SP_B];
    uint64_t sum = 0;
    for (b = 0; b < SP_B; b++) {
        uint32_t ph = SP_HZ[b] * 2u < fs ? SP_HZ[b] * (0xFFFFFFFFu / fs) : 0u;   /* (under Nyquist: < 2^31) */
        c[b] = ph ? sine_i(ph + 0x40000000u) : 0;       /* 2 cos, Q14 (0: past Nyquist, left out) */
        s1[b] = s2[b] = 0;
    }
    for (n = 0; n < SP_N; n++) {
        int32_t x = i0 + n < s->fr ? srd_at(&r, s, i0 + n) : 0;
        x = (x * (32768 - sine_i(n * (0xFFFFFFFFu / SP_N) + 0x40000000u))) >> 19;   /* Hann; 12 bits */
        for (b = 0; b < SP_B; b++) {
            int32_t y;
            if (!c[b])
                continue;
            y = x + (int32_t)(mul64(c[b], s1[b]) >> 14) - s2[b];
            s2[b] = s1[b];
            s1[b] = y;
        }
    }
    for (b = 0; b < SP_B; b++) {
        uint64_t p = 0;
        if (c[b]) {
            int64_t q = mul64(s1[b], s1[b]) + mul64(s2[b], s2[b]) - mul64((int32_t)(mul64(c[b], s1[b]) >> 14), s2[b]);
            p = q > 0 ? (uint64_t)q : 0u;
        }
        spec.lv[f][b] = (uint8_t)sp_log(p);
        if (spec.lv[f][b] > spec.top)
            spec.top = spec.lv[f][b];
        sum += p;
    }
    spec.all[f] = (uint8_t)sp_log(sum);
}
/* the main loop: the slot asked for, a moment at a time */
static void spec_poll(void)
{
    const smp_t *s;
    if (!spec.want)
        return;
    s = smp_get((uint32_t)spec.want - 1u);
    if (!s || !s->fr)
        return;
    if ((uint32_t)spec.want - 1u != spec.slot || s->d != spec.d || s->fr != spec.fr) {
        spec.slot = (uint8_t)(spec.want - 1u);
        spec.d = s->d;
        spec.fr = s->fr;
        spec.sh = s->sh;
        spec.f = 0;
        spec.top = 0;
    }
    if (spec.f < SP_F) {
        spec_frame(s, spec.f);
        spec.f++;
    }
}
enum { SPK_NOISE, SPK_TONE, SPK_TRANS };
/* the kind of cell (f, b): what the picture colours it */
static uint32_t spec_kind(uint32_t f, uint32_t b)
{
    uint32_t v = spec.lv[f][b], att = (EAR_ATT >> spec.sh) * SP_F / (spec.fr ? spec.fr : 1u);
    if (f <= att || (f && spec.all[f] >= spec.all[f - 1u] + 8u))
        return SPK_TRANS;
    if ((!b || v >= spec.lv[f][b - 1u] + 6u) && (b + 1u >= SP_B || v >= spec.lv[f][b + 1u] + 6u))
        return SPK_TONE;
    return SPK_NOISE;
}
