/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.73) The sample store of SAMPLER (FELUCCA_SAMPLER, Studio's extra), JIANT EAR's (beta128 smp.c), cut down to
 * what JIANT FM has room for (docs/SAMPLER_PLAN.md).
 *
 * EIGHT SLOTS, each a mono sample, empty until something is recorded into it: then the recording (the RAM ARENA,
 * smp_arena), until RESET empties it. SAVE writes the recordings to the flash bank (smp_bank.c: songs 5 and 6's flash,
 * 0xB8000..0xC7FFF), played from there in place (the plain XIP window) from then on, and at power-on.
 *
 * TWO FORMATS, a slot each (fmt): SMP_ULAW 8-bit mu-law (G.711: a byte a frame) or SMP_ADPCM, IMA-ADPCM in blocks of 32
 * frames, 20 bytes a block (4 a header: the block's first frame exactly, the step index; 31 nibbles): twice the time in
 * the same bytes. A block decodes on its own: a reader goes anywhere in at most 31 steps from the block's head (srd_at),
 * forwards in one step a frame. Both lengths are whole blocks of 32 frames. A slot plays at FS >> sh (sh 0 44.1 kHz, 1
 * 22.05, 2 11.025); its root is the note it plays as recorded at (C4). Positions are Q16 frames: a slot < 65536 frames.
 *
 * THE ARENA: 32760 bytes, what the delay's line gave back in a SAMPLER firmware (params.c DLY_LEN 16384): 1.49 s of
 * mu-law at 22.05 kHz, 2.4 s of ADPCM, before a SAVE. The recorder (smp_rec.c) writes into it; the audio reads it. */
#define SMP_N 8u                     /* the slots */
#define SMP_BLK 32u                  /* frames a block */
#define SMP_BB 20u                   /* bytes a block */
#define SMP_MAXFR 65504u             /* a slot's frames at most (whole blocks, < 65536) */
enum { SMP_ADPCM, SMP_ULAW };        /* smp_t fmt */
#ifndef SMP_ARENA
#if FELUCCA_DRUMR
#define SMP_ARENA 31700u             /* (V10.9.74) with DRUM-R: 1585 blocks, ~1 KB less (DRUM-R's state in the pool too: the
                                      * pool's 1 KB headroom kept, tools/build.py) */
#else
#define SMP_ARENA 32760u             /* 1638 blocks (the delay's 32 KB, params.c) */
#endif
#endif
_Static_assert(SMP_ARENA % SMP_BB == 0u && SMP_ARENA % 4u == 0u, "the arena: whole blocks, words");

typedef struct {
    const uint8_t *d;                /* the bytes (the arena's, or the flash bank's through XIP) */
    uint16_t fr;                     /* frames (a multiple of 32; 0 = empty: silence) */
    uint8_t sh, root;                /* the rate FS >> sh; the note it plays as recorded at */
    uint8_t saved;                   /* 1 = the flash bank's (d in it, through XIP) */
    uint8_t fmt;                     /* SMP_ADPCM, SMP_ULAW */
    char nm[6];                      /* its name ("REC 1" ..) */
} smp_t;
static smp_t smp[SMP_N] __attribute__((section(".pool")));      /* (the RAM is full: the pool's, zeroed at boot) */
static uint8_t smp_arena[SMP_ARENA] __attribute__((section(".pool"), aligned(4)));
static uint32_t smp_top __attribute__((section(".pool")));     /* the arena's bytes in use: the slots', end to end */
static volatile uint8_t smp_busy;    /* (the main loop moving the arena or writing the bank: the slots silent) */
static volatile uint8_t smp_go;      /* (ui_input.c: OCT+ / OCT- on SAMPLER's pages; smp_bank.c smp_poll does it) */
enum { SG_NONE, SG_DO, SG_STOP };

/* ------------------------------------------------------------------------------------------ the codec --- */
static const int16_t ADP_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
    118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
    1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
    6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767};
static const int8_t ADP_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
static inline __attribute__((always_inline)) void adp_dec(int32_t *pred, int32_t *idx, uint32_t n)
{
    int32_t st = ADP_STEP[*idx], d = st >> 3, p;
    if (n & 1u) d += st >> 2;
    if (n & 2u) d += st >> 1;
    if (n & 4u) d += st;
    p = n & 8u ? *pred - d : *pred + d;
    *pred = p < -32768 ? -32768 : p > 32767 ? 32767 : p;
    p = *idx + ADP_IDX[n & 7u];
    *idx = p < 0 ? 0 : p > 88 ? 88 : p;
}
/* mu-law (G.711): a frame's byte, and back (computed: no table in RAM) */
static inline __attribute__((always_inline)) uint8_t ulaw_enc(int32_t x)
{
    uint32_t sign = 0, m, e = 0;
    if (x < 0) { sign = 0x80u; x = -x; }
    m = (uint32_t)(x > 32635 ? 32635 : x) + 0x84u;
    while (e < 7u && m >> (e + 8u))
        e++;
    return (uint8_t)~(sign | e << 4 | (m >> (e + 3u) & 15u));
}
static inline __attribute__((always_inline)) int32_t ulaw_dec(uint32_t u)
{
    int32_t t;
    u = ~u & 0xFFu;
    t = (int32_t)(((u & 15u) << 3) + 0x84u) << ((u >> 4) & 7u);
    return u & 0x80u ? 0x84 - t : t - 0x84;
}

/* a reader: where it decoded up to (at: its frame, pred / idx there), and the last pair it read (ci, ca, cb). 12 bytes:
 * a voice keeps it in its state (eng_sample.c) */
typedef struct {
    uint16_t at, ci;
    int16_t pred, ca, cb;
    uint8_t idx, ok;                 /* ok: bit 0 the cursor, bit 1 the pair */
} srd_t;
_Static_assert(sizeof(srd_t) == 12u, "a reader: three words of a voice's state");
/* frame i (< s->fr) of slot s */
static int32_t srd_at(srd_t *r, const smp_t *s, uint32_t i)
{
    const uint8_t *b = s->d + (i >> 5) * SMP_BB;
    uint32_t a = r->at;
    int32_t p, x;
    if (s->fmt == SMP_ULAW)
        return ulaw_dec(s->d[i]);
    if (!(r->ok & 1u) || i < a || (i ^ a) >= SMP_BLK) {   /* behind it, or another block: from the block's head */
        r->pred = (int16_t)(b[0] | b[1] << 8);
        r->idx = b[2] > 88u ? 88u : b[2];
        r->ok |= 1u;
        a = i & ~(SMP_BLK - 1u);
    }
    p = r->pred;
    x = r->idx;
    for (b += 4; a < i; a++) {
        uint32_t k = a & (SMP_BLK - 1u);
        adp_dec(&p, &x, (uint32_t)b[k >> 1] >> ((k & 1u) << 2) & 15u);   /* (frame a + 1's nibble: the a-th) */
    }
    r->pred = (int16_t)p;
    r->idx = (uint8_t)x;
    r->at = (uint16_t)i;
    return p;
}
/* the sample at Q16 position pos (frame pos >> 16 and the next, linear); ring: the frame after the last is the first */
static int32_t srd_lerp(srd_t *r, const smp_t *s, uint32_t pos, int ring)
{
    uint32_t i = pos >> 16, j;
    int32_t a, b;
    if (i >= s->fr)
        return 0;
    j = i + 1u < s->fr ? i + 1u : ring ? 0u : i;
    if (s->fmt == SMP_ULAW) {                           /* (a byte a frame: no state) */
        a = ulaw_dec(s->d[i]);
        b = ulaw_dec(s->d[j]);
    } else if ((r->ok & 2u) && i == r->ci) {
        a = r->ca;
        b = r->cb;
    } else {
        if ((r->ok & 2u) && i == (uint32_t)r->ci + 1u) {   /* forwards a frame: the pair's second is its first */
            a = r->cb;
            b = srd_at(r, s, j);
        } else if ((r->ok & 2u) && i + 1u == r->ci) {      /* backwards a frame */
            b = r->ca;
            a = srd_at(r, s, i);
        } else {
            a = srd_at(r, s, i);
            b = srd_at(r, s, j);
        }
        r->ci = (uint16_t)i;
        r->ca = (int16_t)a;
        r->cb = (int16_t)b;
        r->ok |= 2u;
    }
    return a + (((b - a) * (int32_t)((pos & 0xFFFFu) >> 1)) >> 15);
}

/* an encoder: frames written (n) into blocks at d; u: mu-law */
typedef struct {
    uint8_t *d;
    uint32_t n;
    int32_t pred, idx;
    uint8_t u;
} senc_t;
static void senc_put(senc_t *e, int32_t x)
{
    uint32_t k = e->n & (SMP_BLK - 1u);
    uint8_t *b;
    if (e->u) {
        e->d[e->n++] = ulaw_enc(x);
        return;
    }
    b = e->d + (e->n >> 5) * SMP_BB;
    x = x < -32767 ? -32767 : x > 32767 ? 32767 : x;
    if (!k) {                                           /* the block's head: the frame itself */
        b[0] = (uint8_t)x;
        b[1] = (uint8_t)(x >> 8);
        b[2] = (uint8_t)e->idx;
        b[3] = 0;
        e->pred = x;
    } else {
        int32_t st = ADP_STEP[e->idx], d = x - e->pred;
        uint32_t n = 0;
        uint8_t *q = b + 4 + ((k - 1u) >> 1);
        if (d < 0) { n = 8; d = -d; }
        if (d >= st) { n |= 4u; d -= st; }
        if (d >= st >> 1) { n |= 2u; d -= st >> 1; }
        if (d >= st >> 2) n |= 1u;
        adp_dec(&e->pred, &e->idx, n);
        *q = (uint8_t)((k - 1u) & 1u ? *q | n << 4 : n);
    }
    e->n++;
}

/* ------------------------------------------------------------------------------------------ the slots --- */
static const smp_t *smp_get(uint32_t k)                 /* (the engines: none while the main loop moves them) */
{
    const smp_t *s = &smp[k % SMP_N];
    return smp_busy || !s->fr ? 0 : s;
}
static uint32_t smp_fbytes(uint32_t fr, uint32_t fmt) { return fmt == SMP_ULAW ? fr : fr / SMP_BLK * SMP_BB; }
static uint32_t smp_bytes(const smp_t *s) { return smp_fbytes(s->fr, s->fmt); }
static int smp_in_arena(const smp_t *s) { return s->fr && s->d >= smp_arena && s->d < smp_arena + SMP_ARENA; }
static void smp_empty(smp_t *s) { memset(s, 0, sizeof *s); }
/* slot k emptied: an arena's recording out of it (the ones after it moved down over it). Main loop, with the audio's
 * interrupt off around the move. A saved one: emptied at once, the flash's copy dropped at the next SAVE (until then
 * power-on brings it back) */
static void smp_free(uint32_t k)
{
    smp_t *s = &smp[k % SMP_N];
    uint32_t a, n, j;
    if (!s->fr)
        return;
    fm1_irq_off();
    smp_busy = 1;
    if (smp_in_arena(s)) {
        a = (uint32_t)(s->d - smp_arena);
        n = smp_bytes(s);
        for (j = a; j + n < smp_top; j += 4u)           /* (down: a forward copy; whole blocks of 20 B, words) */
            *(uint32_t *)(void *)(smp_arena + j) = *(const uint32_t *)(const void *)(smp_arena + j + n);
        for (j = 0; j < SMP_N; j++)
            if (smp_in_arena(&smp[j]) && smp[j].d > s->d)
                smp[j].d -= n;
        smp_top -= n;
    }
    smp_empty(s);
    smp_busy = 0;
    fm1_irq_on();
}
