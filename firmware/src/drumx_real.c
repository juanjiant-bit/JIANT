/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* DRUM-R (V10.9.68, the owner: "un drum machine que emule textura y comportamiento de drums reales"): DRUM-X's REAL
 * voices, a sound's WAVE past the REF ones (dx_fml DXR_RLB ..: R KICK, R SNARE, R CLAP, R HATCL, R HATOP, R TOM, R RIM,
 * R OBJECT). Not samples: each hit rebuilt from what an analysis of a recorded one found (tools/drumr, drumx_real_kit.h):
 *   its modes      up to 8 decaying sines (complex rotations, Q27 state, Q30 coefficients) at half the rate, linearly
 *                  back up; the low ones' glide (a skin's pitch falling as it settles) on their coefficients every 16
 *   its attack     the first 7 ms of what the modes leave, as recorded (mu-law), read at the pitch's rate
 *   its texture    12 bands' levels over time (the wires, the cymbal's wash, the room): random-phase frames of 256
 *                  points, hop 64, a sine window, overlap-added (a real inverse FFT: 128 complex points), each bin's level
 *                  log-interpolated between the bands
 *   its force      the velocity's tilt as the recordings' own soft hits had it against the hard one (a soft kick darker,
 *                  a snare's ghost a touch brighter: its wires); the level as every DRUM-X sound's
 * The knobs (64: as recorded): PITCH +-1 octave (R TOM: which of three toms, then +-4 semitones), PMOD the glide (0
 * none, 64 the recording's, 127 x2), DECAY the rings' length (x0.4 .. x2.4; R HATCL: tight, closed, loose; R HATOP: half,
 * open), NOISE the texture's level (+-9 dB), COLOR the brightness (+-0.4 octave a decade; R SNARE: the centre, the edge;
 * R OBJECT: wood, plate, glass, a drop). A voice's state its own (dxr_v, a lane's), ~0.8 KB. FELUCCA_DRUMR (core.h): 0 it
 * is not built (the default image), 1 it is (a Studio build that leaves engines out for its ~16 KB). */
#if FELUCCA_DRUMR
#include "drumx_real_kit.h"
/* (V10.9.75, Balto: "drum R is buggy, animations lag and the sounds clash"): cos(2 pi k / 128), Q15: the texture's
 * twiddles, its random phases and its window from a table (were ~640 interpolated sines a frame), its products in pairs */
static const int16_t DXR_COS[128] = {32767, 32729, 32610, 32413, 32138, 31786, 31357, 30853, 30274, 29622, 28899, 28106, 27246, 26320, 25330, 24279, 23170, 22006, 20788, 19520, 18205, 16846, 15447, 14010, 12540, 11039, 9512, 7962, 6393, 4808, 3212, 1608, 0, -1608, -3212, -4808, -6393, -7962, -9512, -11039, -12540, -14010, -15447, -16846, -18205, -19520, -20788, -22006, -23170, -24279, -25330, -26320, -27246, -28106, -28899, -29622, -30274, -30853, -31357, -31786, -32138, -32413, -32610, -32729, -32768, -32729, -32610, -32413, -32138, -31786, -31357, -30853, -30274, -29622, -28899, -28106, -27246, -26320, -25330, -24279, -23170, -22006, -20788, -19520, -18205, -16846, -15447, -14010, -12540, -11039, -9512, -7962, -6393, -4808, -3212, -1608, 0, 1608, 3212, 4808, 6393, 7962, 9512, 11039, 12540, 14010, 15447, 16846, 18205, 19520, 20788, 22006, 23170, 24279, 25330, 26320, 27246, 28106, 28899, 29622, 30274, 30853, 31357, 31786, 32138, 32413, 32610, 32729};
#ifndef DXR_TEXN
#define DXR_TEXN 3u                                      /* (the textures at once) */
#endif
#ifndef DXR_TEXMIN
#define DXR_TEXMIN 4                                     /* (a frame whose peak, at the hit's level, is under ~-78 dB: the texture's last) */
#endif
#define DXR_RLN 8u
#define DXR_RLB (DR_BASE + DR_N)                         /* (dx_fml: 54 .. 61) */
#define DXR_NF 128u                                      /* (the texture's frames: 128 points; the pool's room) */
#define DXR_HOP 64u                                      /* (V10.9.75: hop 64, was 32 with a hann: half the FFTs) */
/* a sine window, sin(pi (n + 1/2) / 128): its squares sum to 1 at hop 64, the frames' noise at a steady power */
static const int16_t DXR_SINW[128] = {402, 1206, 2009, 2811, 3612, 4410, 5205, 5998, 6786, 7571, 8351, 9126, 9896, 10659, 11417, 12167, 12910, 13645, 14372, 15090, 15800, 16499, 17189, 17869, 18537, 19195, 19841, 20475, 21096, 21705, 22301, 22884, 23452, 24007, 24547, 25072, 25582, 26077, 26556, 27019, 27466, 27896, 28310, 28706, 29085, 29447, 29791, 30117, 30424, 30714, 30985, 31237, 31470, 31685, 31880, 32057, 32213, 32351, 32469, 32567, 32646, 32705, 32745, 32765, 32765, 32745, 32705, 32646, 32567, 32469, 32351, 32213, 32057, 31880, 31685, 31470, 31237, 30985, 30714, 30424, 30117, 29791, 29447, 29085, 28706, 28310, 27896, 27466, 27019, 26556, 26077, 25582, 25072, 24547, 24007, 23452, 22884, 22301, 21705, 21096, 20475, 19841, 19195, 18537, 17869, 17189, 16499, 15800, 15090, 14372, 13645, 12910, 12167, 11417, 10659, 9896, 9126, 8351, 7571, 6786, 5998, 5205, 4410, 3612, 2811, 2009, 1206, 402};
typedef struct {
    int32_t zr[8], zi[8], c[8], s[8], r30[8];
    uint32_t w[8], t, rng;
    int32_t ratio16, dsc16, tilt16, ngl16, glq16, y0, y1;
    uint16_t m, fi, np; uint8_t nlow, hit, tex;
    uint8_t e0[12], e1[12];                              /* the texture's stored frames fi and fi + 1 */
    int16_t ola[DXR_NF]; uint8_t op;                     /* (op: the ring's place, 0 .. 127) */
} dxr_t;
static dxr_t dxr_v[8] __attribute__((section(".pool")));   /* (the RAM is full: the pool's) */
static int32_t dxr_re[DXR_NF / 2u] __attribute__((section(".pool"))), dxr_im[DXR_NF / 2u] __attribute__((section(".pool")));   /* (the FFT's: one at a time) */
/* 2^(x / 65536), Q16 (dx_pow2 for the fraction, shifts for the octaves; x in -30 .. 15 octaves) */
static int32_t dxr_exp2(int32_t x)
{
    int32_t e = x >> 16; uint32_t m = dx_pow2(((uint32_t)x & 0xFFFFu) >> 4);   /* (Q16 in [1, 2)) */
    return e >= 15 ? 0x7FFFFFFF : e >= 0 ? (int32_t)(m << e) : e > -31 ? (int32_t)(m >> -e) : 0;
}
/* log2(x), Q16 (x > 0): the octave, the mantissa's on a quadratic (~0.005 octaves at worst) */
static int32_t dxr_log2(uint32_t x)
{
    int32_t e = 31 - __builtin_clz(x | 1u); uint32_t f = e >= 16 ? x >> (e - 16) : x << (16 - e);   /* Q16 in [1, 2) */
    int32_t t = (int32_t)(f - 65536u);                   /* log2(1 + t) ~ t (1.3758 - 0.3758 t), Q16 */
    return (e << 16) + (int32_t)(mul64(t, 90163 - (int32_t)(mul64(t, 24628) >> 16)) >> 16);
}
static int32_t dxr_frame(uint32_t i)                     /* a stored frame's place (256-sample frames): dense for 70 ms,
                                                          * then every 4th, 12th, 24th, 48th (export_lite3.py FT) */
{
    static const uint16_t ST[4] = {4, 12, 24, 48}, UP[4] = {44, 140, 284, 65535};
    int32_t x = 12; uint32_t k;
    if (i < 12u) return (int32_t)i;
    i -= 12u;
    for (k = 0; k < 4u; k++) {
        uint32_t c = (UP[k] - (uint32_t)x + ST[k] - 1u) / ST[k];
        if (i < c || k == 3u) return x + (int32_t)(i * ST[k]);
        i -= c; x += (int32_t)(c * ST[k]);
    }
    return x;
}
static void dxr_row(dxr_t *r, const dxr_hit_t *h, uint32_t i, uint8_t *row, const uint8_t *prev)   /* stored frame i */
{
    uint32_t b;
    if (i < 12u) { for (b = 0; b < 12u; b++) row[b] = h->e[i * 12u + b]; return; }
    for (b = 0; b < 12u; b++, r->np++) {                 /* (4-bit steps of 1 dB from the frame before) */
        int32_t q = (h->e[144u + (r->np >> 1)] >> (r->np & 1u ? 4 : 0)) & 15, v = prev[b] + 2 * (q >= 8 ? q - 16 : q);
        row[b] = (uint8_t)clamp(v, 0, 255);
    }
}
static void dxr_trig(dxr_t *r, const dxr_hit_t *h, uint32_t hit, int32_t semis16, int32_t dsc16, int32_t tilt16, int32_t ngl16, int32_t glq16)
{
    uint32_t k, rng = r->rng ? r->rng : 0x9E3779B9u;
    memset(r, 0, sizeof *r);
    r->rng = rng; r->hit = (uint8_t)hit; r->tex = 1;
    {   /* (V10.9.76, PSn: "changed the drums to DRUM-R by accident, and it froze the FM-1") at most DXR_TEXN textures
         * sound at once: past them the oldest ends (its frames windowed: its last fades within 64 samples, no click),
         * its modes ring on. The textures are DRUM-R's CPU (its FFTs): eight hits on top of each other no longer
         * take the FM-1 past its time */
        uint32_t j, n = 0, old = 8u, t = 0;
        for (j = 0; j < 8u; j++)
            if (&dxr_v[j] != r && dxr_v[j].tex) { n++; if (dxr_v[j].t >= t) t = dxr_v[j].t, old = j; }
        if (n >= DXR_TEXN && old < 8u) dxr_v[old].tex = 0;
    }
    semis16 += (int32_t)(noise32((int32_t *)&r->rng) >> 23) - 256;   /* (+-4 cents: no two alike) */
    r->ratio16 = dxr_exp2(semis16 / 12); r->dsc16 = dsc16; r->tilt16 = tilt16; r->ngl16 = ngl16; r->glq16 = glq16;
    for (k = 0; k < h->nm; k++) {
        const dxr_mode_t *M = &h->m[k];
        int32_t lg = M->adb * 42519 / 1000;              /* (dB x256 -> log2 Q16: x 256 / 6.0206) */
        lg += (int32_t)(mul64(dxr_log2(M->f4 / 4u + 1u) - dxr_log2(1000u), tilt16) >> 16);
        int32_t a = (int32_t)(mul64(h->peak13, dxr_exp2(lg)) >> 2);   /* (Q13 x Q16 >> 2: Q27) */
        uint32_t ph = (uint32_t)((int32_t)M->ph << 16);  /* (Q15 of pi: a turn 2^32) */
        r->zr[k] = (int32_t)(mul64(a, sine_i(ph + 0x40000000u)) >> 15); r->zi[k] = (int32_t)(mul64(a, sine_i(ph)) >> 15);
        /* the decay a sample at half the rate: 2^-(d log2(e) / 22050 / dsc) */
        uint32_t dl = (uint32_t)M->d8 * 8192u / (FS / 2u) * 1443u / 1000u;   /* (Q16: d log2(e) / 22050; no 64-bit division) */
        dl = dl * 256u / ((uint32_t)dsc16 >> 8);
        r->r30[k] = dxr_exp2(-(int32_t)dl) << 14;
        r->w[k] = (uint32_t)(umul64(umul64(M->f4, (uint32_t)r->ratio16) >> 2, (uint32_t)(4294967296ull / (FS / 2u))) >> 16);
        if (M->f4 < h->m[0].f4 * 16u / 5u) r->nlow = (uint8_t)(k + 1u);   /* (the skin's: below 3.2 x the lowest) */
    }
    dxr_row(r, h, 0, r->e0, r->e0); dxr_row(r, h, h->nfr > 1u ? 1u : 0u, r->e1, r->e0);
}
/* one texture frame, added at the ring */
static void dxr_tex(dxr_t *r, const dxr_hit_t *h)
{
    int32_t L[12], fp, att, u, span, lpk, lr, k;
    uint32_t b, i;
    fp = (int32_t)((int64_t)r->m * DXR_HOP * r->ratio16 >> 8);   /* (Q16 frames of 256) */
    att = (int32_t)(((uint32_t)(h->nraw > 384u ? 384u : h->nraw) << 16) >> 8);
    if (fp > att) fp = att + (fp - att) / (r->dsc16 >> 8) * 256;   /* (the tail stretched by DECAY; 32-bit division) */
    r->m++;
    if (fp > (dxr_frame(h->nfr - 1u) + 4) << 16) { r->tex = 0; return; }
    while (r->fi + 1u < h->nfr && (dxr_frame(r->fi + 1u) << 16) <= fp) {   /* (on to the frames it is between) */
        for (b = 0; b < 12u; b++) r->e0[b] = r->e1[b];
        r->fi++;
        if (r->fi + 1u < h->nfr) dxr_row(r, h, r->fi + 1u, r->e1, r->e0);
    }
    span = (dxr_frame(r->fi + 1u) - dxr_frame(r->fi)) << 16;
    u = r->fi + 1u < h->nfr && span ? (int32_t)((uint32_t)clamp((fp - (dxr_frame(r->fi) << 16)) >> 8, 0, 1 << 20) * 65536u / (uint32_t)(span >> 8)) : 0;
    u = clamp(u, 0, 65536);
    lpk = dxr_log2(h->peak13) + (11 << 16);              /* (the peak Q13 -> Q24) */
    for (b = 0; b < 12u; b++) {                          /* each band's level, log2 Q16 of Q24 */
        int32_t q = r->e0[b] * 65536 + (int32_t)(((int64_t)(r->e1[b] - r->e0[b]) * u));
        L[b] = lpk - (q / 12041 * 1000 + q % 12041 * 1000 / 12041) + r->ngl16 + (int32_t)(mul64(DXR_BLOG[b] - DXR_L1K, r->tilt16) >> 16);   /* (q / 12.041: 0.5 dB steps -> log2) */
    }
    /* each bin's level (k = 0 .. 128): its frequency back through the pitch, between the bands' centres; then the
     * real inverse FFT's split: Z_k = (X_k + X*_{128-k}) + i e^{i 2 pi k / 256} (X_k - X*_{128-k}) */
    lr = dxr_log2((uint32_t)r->ratio16) - (16 << 16);
    {
        static int32_t xr[DXR_NF / 2u + 1u] __attribute__((section(".pool"))), xi[DXR_NF / 2u + 1u] __attribute__((section(".pool")));
        for (i = 0, b = 0; i <= DXR_NF / 2u; i++) {
            int32_t lf = DXR_BIN[i * 2u] - lr, lg, mg = 0;   /* (bin i of 128: 2i of the 256-point table) */
            uint32_t ph = noise32((int32_t *)&r->rng) >> 25;   /* (V10.9.75: a random phase of 128, the table's) */
            if (i && lf > DXR_BLOG[0] - 65536) {
                while (b + 2u < 12u && DXR_BLOG[b + 1u] < lf) b++;
                if (lf <= DXR_BLOG[0]) lg = L[0];
                else if (lf >= DXR_BLOG[11]) lg = L[11];
                else lg = L[b] + (int32_t)(mul64(L[b + 1u] - L[b], (int32_t)((uint32_t)(lf - DXR_BLOG[b]) * 24912u >> 16)) >> 14);   /* (the bands 43100 apart: x 2^14 / 43100) */
                mg = dxr_exp2(lg - (16 << 16));          /* (Q24) */
            }
            if (mg) { xr[i] = (int32_t)(mul64(mg, DXR_COS[ph]) >> 15); xi[i] = (int32_t)(mul64(mg, DXR_COS[(ph - 32u) & 127u]) >> 15); }
            else xr[i] = xi[i] = 0;
        }
        xi[0] = xi[DXR_NF / 2u] = 0;
        for (k = 0; k < (int32_t)(DXR_NF / 2u); k++) {
            int32_t ar = xr[k], ai = xi[k], br = xr[DXR_NF / 2u - (uint32_t)k], bi = -xi[DXR_NF / 2u - (uint32_t)k];   /* (b: X*_{128-k}) */
            int32_t er = (ar + br) >> 1, ei = (ai + bi) >> 1, dr = (ar - br) >> 1, di = (ai - bi) >> 1;
            int32_t c = DXR_COS[k], s = DXR_COS[(k - 32) & 127];   /* (e^{i 2 pi k / 128}) */
            int32_t orr = (int32_t)(mac2_64(dr, c, di, -s) >> 15), oi = (int32_t)(mac2_64(dr, s, di, c) >> 15);
            dxr_re[k] = er - oi; dxr_im[k] = ei + orr;   /* (E + i O, halved: no overflow) */
        }
    }
    {                                                    /* the 128-point inverse FFT, >> 1 a stage */
        uint32_t n = DXR_NF / 2u, j, len;
        for (i = 1, j = 0; i < n; i++) { uint32_t bb = n >> 1; for (; j & bb; bb >>= 1) j ^= bb; j |= bb;
            if (i < j) { int32_t t = dxr_re[i]; dxr_re[i] = dxr_re[j]; dxr_re[j] = t; t = dxr_im[i]; dxr_im[i] = dxr_im[j]; dxr_im[j] = t; } }
        for (i = 0; i < n; i += 4u) {                    /* (V10.9.75) the first two stages, their twiddles 1 and i: no products */
            int32_t a0r = dxr_re[i], a0i = dxr_im[i], a1r = dxr_re[i + 1u], a1i = dxr_im[i + 1u];
            int32_t a2r = dxr_re[i + 2u], a2i = dxr_im[i + 2u], a3r = dxr_re[i + 3u], a3i = dxr_im[i + 3u];
            int32_t b0r = (a0r + a1r) >> 1, b0i = (a0i + a1i) >> 1, b1r = (a0r - a1r) >> 1, b1i = (a0i - a1i) >> 1;
            int32_t b2r = (a2r + a3r) >> 1, b2i = (a2i + a3i) >> 1, b3r = (a2r - a3r) >> 1, b3i = (a2i - a3i) >> 1;
            dxr_re[i] = (b0r + b2r) >> 1; dxr_im[i] = (b0i + b2i) >> 1; dxr_re[i + 2u] = (b0r - b2r) >> 1; dxr_im[i + 2u] = (b0i - b2i) >> 1;
            /* (b3 x e^{i pi / 2} = i b3: (-b3i, b3r)) */
            dxr_re[i + 1u] = (b1r - b3i) >> 1; dxr_im[i + 1u] = (b1i + b3r) >> 1; dxr_re[i + 3u] = (b1r + b3i) >> 1; dxr_im[i + 3u] = (b1i - b3r) >> 1;
        }
        for (len = 8; len <= n; len <<= 1) {
            uint32_t st = 128u / len;                    /* (e^{i 2 pi k / len}: the table's k 128 / len) */
            for (i = 0; i < n; i += len)
                for (k = 0; k < (int32_t)(len >> 1); k++) {
                    uint32_t p = i + (uint32_t)k, q = p + (len >> 1), ix = (uint32_t)k * st;
                    int32_t wr = DXR_COS[ix], wi = DXR_COS[(ix - 32u) & 127u];
                    int32_t tr = (int32_t)(mac2_64(dxr_re[q], wr, dxr_im[q], -wi) >> 15), ti = (int32_t)(mac2_64(dxr_re[q], wi, dxr_im[q], wr) >> 15);
                    dxr_re[q] = (dxr_re[p] - tr) >> 1; dxr_im[q] = (dxr_im[p] - ti) >> 1; dxr_re[p] = (dxr_re[p] + tr) >> 1; dxr_im[p] = (dxr_im[p] + ti) >> 1;
                }
        }
    }
    /* x[2n] = re, x[2n+1] = im; the level as the analysis' (scipy's istft x 1.68: on 256 points x 287 of an FFT / 256;
     * on 128, the 1024-point levels x sqrt(8) and / 1.5 the overlap: x 203 of an FFT / 128, here / 64 and halved at
     * the split), windowed, onto the ring */
    {
        int32_t pk = 0;
        for (i = 0; i < DXR_NF; i++) {
            int32_t x = i & 1u ? dxr_im[i >> 1] : dxr_re[i >> 1], idx = (int32_t)((r->op + i) & (DXR_NF - 1u));
            int32_t y = (int32_t)(mul64(x, 249 * (int32_t)DXR_SINW[i]) >> 24);   /* (Q24 x Q15 -> Q15; the hann's 203 x sqrt(1.5): the same power) */
            r->ola[idx] = (int16_t)clamp(r->ola[idx] + y, -32768, 32767);
            pk |= y < 0 ? -y : y;
        }
        /* (V10.9.75) past the attack's frames, a frame under hearing the texture's last: its CPU free, the voice ends */
        if (r->fi >= 12u && (pk * h->lvl8 >> 8) < DXR_TEXMIN) r->tex = 0;
    }
}
static __attribute__((noinline)) void dx_real(const dx_lane_t *L, dx_voice_t *v, uint32_t m, int32_t morph, int32_t tune16,
                                              int32_t dofs, int32_t *y, uint32_t n)
{
    dxr_t *r = &dxr_v[(L - dx_kit) & 7];
    const dxr_lane_t *D = &DXR_L[m & 7u];
    const dxr_hit_t *h;
    int32_t q[DXP_N], z = 0;
    uint32_t i, k;
    if (!v->live && !v->trig) { for (i = 0; i < n; i++) y[i] = 0; return; }
    morph = clamp(morph, 0, 127);
    for (k = 0; k < DXP_N; k++) q[k] = L->a[k] + ((L->b[k] - L->a[k]) * morph) / 127;
    q[DXP_DECAY] = clamp(q[DXP_DECAY] + dofs, 0, 127);
    if (v->trig) {                                       /* a hit: which articulation, the knobs, the force */
        uint32_t ai = 0; int32_t semis16, x, u, tilt16;
        if (D->sel == 1u) { x = q[DXP_PITCH] * D->na * 65536 / 129; ai = (uint32_t)x >> 16; semis16 = ((x & 0xFFFF) - 32768) * 8; }
        else semis16 = (q[DXP_PITCH] - 64) * 12288;      /* (+-1 octave) */
        semis16 += tune16 * 4096;                        /* (tune16: 16 a semitone) */
        if (D->sel == 2u) ai = (uint32_t)q[DXP_DECAY] * D->na / 129u;
        if (D->sel == 3u) ai = (uint32_t)q[DXP_COLOR] * D->na / 129u;
        h = &DXR_H[D->art[ai < D->na ? ai : 0u]];
        u = 127 - clamp(v->sv ? v->sv : 127, 0, 127);    /* (sv 0: a full hit) */
        tilt16 = D->sel == 3u ? 0 : (q[DXP_COLOR] - 64) * 819;   /* (+-0.4 log2 an octave) */
        tilt16 += (int32_t)(h->vt4 * (65536 / 4) * 1000 / 6021) * u / 127;   /* (dB / octave x4 -> log2 an octave) */
        dxr_trig(r, h, (uint32_t)(h - DXR_H), semis16, D->sel == 2u ? 65536 : (int32_t)dxr_exp2((q[DXP_DECAY] - 64) * 1280),
                 tilt16, (q[DXP_NOISE] - 64) * 1536, q[DXP_PMOD] * 1024);
        v->trig = 0; v->live = 1;
    }
    h = &DXR_H[r->hit];
    {
        int32_t lvl = h->lvl8, raw_n = h->nraw;
        /* (output samples) where the texture's frames start, where the attack ends, where the texture fades in */
        uint32_t st_out = (uint32_t)(h->nraw > 384u ? h->nraw - 384u : 0u) * 65536u / (uint32_t)r->ratio16;
        uint32_t nr_out = (uint32_t)h->nraw * 65536u / (uint32_t)r->ratio16, fl = 256u * 65536u / (uint32_t)r->ratio16, w0 = nr_out > fl ? nr_out - fl : 0u;
        for (i = 0; i < n; i++, r->t++) {
            int32_t s;
            if (!(r->t & 1u)) {                          /* the modes, at half the rate */
                int64_t acc = 0;
                if (!(r->t & 31u)) {                     /* their rotations (the glide) every 16 of their samples */
                    int32_t gl = 0;
                    if (h->g12 && r->glq16) {            /* g PMOD e^(-t ratio / tau) */
                        uint32_t tus = r->t * 2268u / 100u, q8 = (tus << 8) / h->tau_us;   /* (t in us, t / tau Q8: 32-bit) */
                        int64_t x = mul64((int32_t)(q8 * ((uint32_t)r->ratio16 >> 8)), 94548) >> 16;   /* (log2: t ratio / tau / ln 2, Q16) */
                        gl = x > (30 << 16) ? 0 : (int32_t)(mul64((int32_t)(mul64(h->g12 << 4, r->glq16) >> 16), dxr_exp2(-x)) >> 16);
                    }
                    for (k = 0; k < h->nm; k++) {
                        uint32_t w = k < r->nlow ? (uint32_t)(umul64(r->w[k], (uint32_t)(65536 + gl)) >> 16) : r->w[k];
                        r->c[k] = (int32_t)(mul64(sine_i(w + 0x40000000u), r->r30[k]) >> 15); r->s[k] = (int32_t)(mul64(sine_i(w), r->r30[k]) >> 15);
                    }
                }
                for (k = 0; k < h->nm; k++) {
                    int32_t zr = (int32_t)(mac2_64(r->zr[k], r->c[k], r->zi[k], -r->s[k]) >> 30);
                    r->zi[k] = (int32_t)(mac2_64(r->zr[k], r->s[k], r->zi[k], r->c[k]) >> 30); r->zr[k] = zr; acc += zr;
                }
                r->y0 = r->y1; r->y1 = (int32_t)(acc >> 12);   /* (Q27 -> Q15) */
                s = r->y0;
            } else s = (r->y0 + r->y1) >> 1;
            {                                            /* the attack, read at the pitch's rate */
                uint32_t ti = (uint32_t)umul64(r->t, (uint32_t)r->ratio16), j = ti >> 16;
                if ((int32_t)j < raw_n - 1) {
                    int32_t a0 = h->a[j], a1 = h->a[j + 1u], ra, rb, f = (int32_t)(ti & 0xFFFFu);
                    /* mu-law back: (256^|q / 127| - 1) / 255 */
                    ra = a0 ? (a0 < 0 ? -1 : 1) * ((dxr_exp2((a0 < 0 ? -a0 : a0) * 8 * 65536 / 127) - 65536) / 255) : 0;
                    rb = a1 ? (a1 < 0 ? -1 : 1) * ((dxr_exp2((a1 < 0 ? -a1 : a1) * 8 * 65536 / 127) - 65536) / 255) : 0;
                    ra += (int32_t)(mul64(rb - ra, f) >> 16);   /* (Q16) */
                    ra = (int32_t)(mul64(ra, h->rs13) >> 14);   /* (Q16 x Q13 >> 14: Q15) */
                    if ((int32_t)j > raw_n - 256) ra = ra * (raw_n - (int32_t)j) / 256;
                    s += ra;
                }
            }
            if (r->t >= st_out) {                /* the texture */
                int32_t tx;
                if (!(r->t & (DXR_HOP - 1u)) || r->m == 0u) { if (r->tex) dxr_tex(r, h); }
                tx = r->ola[r->op]; r->ola[r->op] = 0; r->op = (uint8_t)((r->op + 1u) & (DXR_NF - 1u));
                if (r->t < w0) tx = 0;
                else if (r->t < nr_out) tx = tx * (int32_t)(r->t - w0) / (int32_t)(nr_out - w0);
                s += tx;
            }
            s = s * lvl >> 8;
            y[i] = s; z |= s;
        }
    }
    {
        uint32_t a = 0;                                  /* (the modes' size, Q27: rung out under ~-84 dB) */
        for (k = 0; k < h->nm; k++) a += (uint32_t)(r->zr[k] < 0 ? -r->zr[k] : r->zr[k]) + (uint32_t)(r->zi[k] < 0 ? -r->zi[k] : r->zi[k]);
        if (v->choke) {                                  /* (choked: out over the block) */
            int32_t g = 32768, dg = 32768 / (int32_t)(n ? n : 1u);
            for (i = 0; i < n; i++, g -= dg) y[i] = (int32_t)(mul64(y[i], g) >> 15);
            v->live = 0; v->choke = 0;
        } else if (!r->tex && a < (1u << 13) && r->t > h->nraw + 2048u) v->live = 0;
    }
    v->ea = v->live ? (z ? 1 << 30 : 1 << 28) : 0;
    v->hl = n ? y[n - 1u] : 0;
}
#endif
