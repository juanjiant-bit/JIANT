/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.6d) MATH (was LOFI): the formulas alone, BYTE (bytebeat) and FLOAT (floatbeat). The chip waves (PLS TRI SAW
 * NOIS WRAM, the STEP envelope) were redundant beside ANALOG (the user's call): a sound of theirs that arrives -- a
 * project, a user preset -- plays as ANALOG's nearest (core.h analog_from_chip). The engine's number (3) and its stored
 * values stay: WAVE 5 BYTE, 6 FLOAT; CHIP 0..3 the bits (STEP, 4, read as 4BIT: the same sound on BYTE and FLOAT) */
/* N_CHIP: core.h PNE (v1.1b7) */   /* (JIANT BYTE: FULL, USER's) */
/* N_RWAVE: core.h PNE (v1.1b7) */   /* (WAVE 5, 6: the stored numbers;
                                                         * JIANT BYTE: 7 the part's own formula, fvm_gen.c) */
enum { CHIP_4BIT, CHIP_4B2, CHIP_8BIT, CHIP_1BIT, CHIP_FULL };
enum { RW_BYTE = 5, RW_FLOAT = 6, RW_USER = 7, RW_FUNC = 8 };

/* (JIANT 0.4) WAVE = BYTE: bytebeat, an 8-bit formula of the time t played as the wave (after viznut's 2011
 * one-liners: the music is in the formula). DUTY picks one of 32 (ALGO, DUTY / 4), CRSH is the formulas' variable
 * a (VAR: 1 .. 16); t runs with the note played (C4: ~8 kHz, the classic rate; an octave up twice as fast), restarts
 * at each note-on; the hold (4B/2), the bits (CHIP), TONE and the rest as for the other waves. Our own picks and
 * variations; each a few operations a sample */
/* (fmgen45, room) BYTE's 48 names "B01" .. "B48" and FLOAT's "F01" .. "F48" written in the pool (zeroed at boot) the
 * first time a desc is asked for (lofi_desc: every way to LOFI_ALGO / LOFI_FALGO), not 776 B of flash */
static const char *lofi_nt[98] __attribute__((section(".pool")));
#define N_BYTE lofi_nt
#define N_FLOAT (lofi_nt + 49)
/* (JIANT 0.5) BYTE's own: RES the filter's resonance (VIB's slot), LOOP (MASK's slot) t held in a window of 2^17 ..
 * 2^5 steps: the formula's long evolution (0: free) folded into a short cycle repeating at the note: a pitched tone */
/* (JIANT 0.5) E4 (CUT) left: the filter is the FILTER page's (TYPE, CUT, RES: P_FTYPE P_FCUT P_FRES), on every engine */
/* (JIANT 0.5.1) each formula's start, in 512 steps of t: where it is already moving (some sit silent for up to
 * ~2 s from t = 0); a note starts there, LOOP's window too. The first 17 were rewritten in 0.5.1, away from the
 * well-worn one-liners (t * (42 & t >> 10), t & t >> 8 ..): rhythms and arpeggios after Tejeez, xpansive's
 * "lost in space", a melody of t >> 9 modulo 13, textures of t % 24 and t % 19 */
static const uint8_t BYTE_T0[32] = {0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 4, 2, 0, 0, 0, 16, 0, 7, 0, 0, 1, 8, 0, 8, 0, 0, 0, 8, 0};   /* (v1.2: the new ones from 0) */
static __attribute__((noinline)) uint32_t lofi_byte(uint32_t f, uint32_t t, uint32_t a)
{
    switch (f & 63u) {
    case 0: return (~t >> 2) * ((127u & t * (7u & t >> 10)) < (245u & t * (2u + (5u & t >> 14))));   /* (Tejeez) */
    case 1: return (t * ((3u + (1u ^ (t >> 10 & 5u))) * (5u + (3u & t >> 14)))) >> (t >> 8 & 3u);   /* (Tejeez) */
    case 2: return ((-t & 4095u) * (255u & t * (t & t >> 13)) >> 12) + (127u & t * (234u & t >> 8 & t >> 3) >> (3u & t >> 14));   /* (xpansive) */
    case 3: return t * (((t >> 9) ^ ((t >> 9) - 1u) ^ 1u) % 13u);
    case 4: return ((t >> 13 | t % 24u) & (t >> 7 | t % 19u)) << 3;
    case 5: return t * (t ^ (t + (t >> 15 | 1u)) ^ (((t - 1280u) ^ t) >> 10));
    case 6: return (t * (0xCA98u >> (t >> 9 & 14u) & 15u)) | t >> 8;
    case 7: return (t * (t >> 8 | t >> 9) & 46u & t >> 8) ^ ((t & t >> 13) | t >> 6);
    case 8: return (t >> 4) * (13u & 0x8898A989u >> (t >> 11 & 30u));
    case 9: return t * (t >> ((8u * ((t >> 15) | (t >> 8))) & 31u) & (20u | (((t >> 19) * 5u) >> (t & 31u)) | t >> 3));
    case 10: return (t & t % 255u) - (t * 3u & t >> 13 & t >> 6);
    case 11: return (t * (t >> 9 | t >> 13) & (t >> 6 | t >> 11) & 127u) + ((t >> 4) * (3u + (t >> 12 & 3u)) & 64u);
    case 12: return t + (t & (t ^ t >> 6)) - t * ((t >> 9) & (t % 16u ? 2u : 6u) & t >> 9);
    case 13: return t * (t >> 11 & t >> 8 & 123u & t >> 3);
    case 14: return (t * 9u & t >> 4) | (t * 5u & t >> 7) | (t * 3u & t >> 10);
    case 15: return (t * ((t & 4096u ? (t % 65536u < 59392u ? 7u : t & 7u) : 16u) + (1u & t >> 14)) >> (3u & -t >> (t & 2048u ? 2 : 10))) | t >> (t & 16384u ? (t & 4096u ? 10 : 3) : 2);   /* (Tejeez) */
    case 16: return (t * ((3u + (1u ^ (t >> 10 & 5u))) * (a + (3u & t >> 14)))) >> (t >> 8 & 3u);   /* (a: VAR) */
    case 17: return t * ((t >> (a & 15u) | t >> 8) & 63u & t >> 4);
    case 18: return (t * a & t >> 7) | (t * 3u & t >> 10);
    case 19: return (t >> a | t) * (t >> 9 & 7u);
    case 20: return t * (t >> 8 & a) ^ t >> 4;
    case 21: return (t * a & t >> 8) * (t >> 12 & 3u);
    case 22: return t * (0x9AD5u >> (t >> (8u + (a & 3u)) & 14u) & 15u);
    case 23: return (t ^ t >> a) * (t >> 10 & 5u);
    case 24: return t >> 2 & (t * a >> 6 | t >> 9);
    case 25: return (t | t >> a | t >> 7) * (t >> 13 & 7u);
    case 26: return t * ((t >> 11 & 3u) + a) & t >> 6;
    case 27: return (t * (a | 1u) % (257u - (t >> 10 & 127u))) & 255u;
    case 28: return t * (t >> 10 & 7u & a) | t >> 5;
    case 29: return (t >> 5 & t >> 7) * a + (t >> 9 & 32u);
    case 30: return t * (t >> 12 & a ? 3u : 2u) & t >> 6;
    /* (p6, the owner: more of them) ALGO 128 .. 191: sixteen more, the classics' families and our own */
    case 32: return (t * (t >> 5 | t >> 8)) >> (t >> 16 & 7u);
    case 33: return t * ((t >> 12 | t >> 8) & 63u & t >> 4);
    case 34: return (t >> 6 | t | t >> (t >> 16 & 7u)) * 10u + (t >> 11 & 7u);
    case 35: return (t | (t >> 9 | t >> 7)) * t & (t >> 11 | t >> 9);
    case 36: return (t * 5u & t >> 7) | (t * 3u & t * 4u >> 10);
    case 37: return (t >> 7 | t | t >> 6) * 10u + 4u * ((t & t >> 13) | t >> 6);
    case 38: return t & 4096u ? (t * (t ^ t % 255u) | t >> 4) >> 1 : (t >> 3) | (t & 8192u ? t << 2 : t);
    case 39: return (t * (t >> 9 | t >> 13) & 16u) * 8u + (t >> 6 & t >> 8 & 31u);
    case 40: return ((t >> 4) * (t >> 5 & 0x2Au)) | t >> 3;
    case 41: return t * ((t >> 3 | t >> 9) & 82u & t >> 9);
    case 42: return (t * a & t >> 4) | (t >> 5 & t * (a + 1u) >> 7);
    case 43: return t * (t >> ((t >> 11 & 3u) + 4u) & a * 3u);
    case 44: return (t >> 2) * ((t >> (8u + (a & 3u)) & 7u) | (t >> 12 & 3u));
    case 45: return (t * (0x5A3Cu >> (t >> 11 & 12u) & 15u)) >> (t >> 14 & 1u);
    case 46: return (t * (t >> 13 & 1u ? 3u : 4u) & t >> 5) | (t * (a + 2u) >> 9 & t >> 7);
    case 47: return (t ^ t >> a) * ((t >> 9) % 5u + 1u);
    default: return (t * a >> 4 | t >> 3) ^ (t >> 7 & t >> 11);
    }
}
/* (JIANT 0.5.1; 0.5.6 a floatbeat generator) WAVE = FLOAT: floatbeat, bytebeat's sibling in floats. Each ALGO is a
 * formula of t, as BYTE's, but made of sines: sin(t x (t >> 11 ^ t >> 13 & 7)), FM whose index walks with t's bits,
 * melodies read from nibble tables, kicks and noise hats inside the formula, folds and powers of sines .. rhythm,
 * melody and timbre at once. t runs 32 steps a cycle of the note (the formula in tune with the key, its rhythm faster
 * up the keyboard, as bytebeat's), with 8 bits of fraction for the sines (x = t in Q8; S(x) = sin(2 pi x / 32)).
 * The same t as BYTE's: MOTN runs its slow bits at their own speed, VAR mutates it (lofi_mut), BEND folds it, LOOP
 * holds it in a window; FBK (E5, 0.6.4) feeds the output back into t, from a shimmer to chaos; CHIP the bits, RES the
 * filter's */
static char lofi_nm[96][4] __attribute__((section(".lowbuf")));   /* (the low RAM, zeroed at boot too) */
static __attribute__((noinline)) void lofi_names(void)
{
    uint32_t i, n;
    for (i = 0; i < 96u; i++) {
        char *c = lofi_nm[i];
        n = i % 48u + 1u;
        c[0] = i < 48u ? 'B' : 'F'; c[1] = (char)('0' + n / 10u); c[2] = (char)('0' + n % 10u);
        lofi_nt[i + i / 48u] = c;
    }
}
static const param_desc_t LOFI_ALGO = {"ALGO", F_INT, 0, 191, 64, (const char *const *)N_BYTE};    /* (p6: 48; the knob's: edit[2] keeps
                                                         * 0..127, FUN7's byte) */
/* (JIANT BYTE) MOTION: the formula's slow time (its rhythm, its phrase) as a note value of the song's tempo: LIBRE the
 * slow time at its own pace (MATH's MOTN 0, as before), then 1/32 .. 4 bars, straight, dotted (.) and triplets (T).
 * MOT_24: the value in 1/24 of a beat */
/* N_MOTION: core.h PNE (v1.1b7) */
static const uint16_t MOT_24[17] RAM_RO(mot_24) = {24, 3, 4, 6, 9, 8, 12, 18, 16, 24, 36, 32, 48, 72, 96, 192, 384};
static const param_desc_t LOFI_MOTN = {"MOTION", F_ENUM, 0, 16, 0, N_MOTION};
static const param_desc_t LOFI_SEED = {"SEED A", F_INT, 0, 191, 64, 0};   /* (v1.1b12: USER's mixed seeds, usergen.c;
                                                         * a text of its own plays as written) */
static const param_desc_t LOFI_MUTA = {"MEZCLA", F_INT, 0, 127, 0, 0};
/* (JIANT BYTE) USER's CHIP: up to FULL (a bytebeat's 16 bits between its steps; a floatbeat as it is) */
static const param_desc_t LOFI_UCHIP = {"CHIP", F_ENUM, 0, 4, 4, N_CHIP};   /* (phase 9) USER: VAR 1..63 mutates, 64.. crosses */   /* (JIANT BYTE) USER: ALGO the generator's seed */   /* (p6: 128 .. 255 SYNC; V10.6d: 0) */
static const param_desc_t LOFI_FALGO = {"ALGO", F_INT, 0, 191, 64, (const char *const *)N_FLOAT};   /* = edit[2] (FLOAT) */
/* .. its CHIP the resolution: 4 bits, 4 bits held over two samples, FULL (smooth, the default), 1 bit, STEP (4 bits and
 * the stepped envelope) */
/* N_FCHIP: core.h PNE (v1.1b7) */
static const param_desc_t LOFI_FCHIP = {"CHIP", F_ENUM, 0, 3, 2, N_FCHIP};    /* = edit[0] (FLOAT; 0.5.5: no STEP) */
/* (0.5.4) BYTE's and FLOAT's own second page: MOTN (E4, where CUT was: the time's speed, 64 as written), GRIT (BYTE,
 * E5: the samples held longer, a rate crusher), FBK (FLOAT, E5: the output back into the formula's time) */
static const param_desc_t LOFI_FDCY RAM_RO(lofi_fdcy) = {"FEEDBK", F_PCT, 0, 127, 0, 0};            /* = edit[5] (FLOAT, 0.6.4: was DRV, a
                                                         * fold that silenced it and doubled the FILTER page's DIST) */
/* MOTN 0..127 -> the time's speed, Q8: x1/16 .. x1 (64) .. x15.5, exponential */
/* (p6, the owner: "the notes only transpose, not the speed") MOTION 128 .. 255: SYNC, the formula's slow bits (its
 * rhythm, its melody) at the song's position, a 1/16 every 2048 t (the speeds as 0 .. 127's), the note only its pitch
 * (the fast bits): every note the same sequence transposed, in time with the bar. The bar's clock is seq.c's (the same
 * variables, declared again here: engines.c comes first). Returns the slow t at the block's start, *rate its step a
 * sample (Q16) */
static volatile uint32_t beat_pos, beat_n;
static volatile uint32_t bar_n;
static __attribute__((noinline)) uint32_t lofi_sync(uint32_t *rate)
{
    uint32_t bl = (uint32_t)FS * 60u / (uint32_t)clamp(song.g[G_BPM], 20, 300);
    *rate = (8192u << 16) / bl;
    return (bar_n * 4u + beat_n) * 8192u + beat_pos * 8192u / bl;
}
static uint32_t lofi_motion(int32_t m)
{
    uint32_t e = (uint32_t)clamp(m >= 128 ? m - 128 : m, 0, 127) + 64u;
    return ((16u + (e & 15u)) << (e >> 4)) >> 4;
}
/* (JIANT BYTE) TIME (P_KEY) and MOTION (P_E4) -> how the slow time runs this block. The formula's t is two clocks: its
 * low 8 bits the note's (the wave, its pitch), the bits above the slow time (the rhythm, the phrase). TIME (core.h):
 * LOCK (-1; v1.1b11, as JIANT FM V10.8.77) the slow time at C4's pace whatever the key, the note only its pitch (at
 * C4 the same as KEY, bit for bit); KEY (0, was UNSYNC) the note's pace, the whole formula faster up the keys; SYNC
 * (1) the slow time the song's (the key only its pitch: the fast bits); FIJO (2) every bit the song's (the keys only
 * start it). (A stored 3 .. 15 is a SYNC, 16 a FIJO: JIANT BYTE's first KEY.) Each note starts the time again with
 * RTRG (voice.c), whatever TIME. MOTION: LIBRE the slow time at MATH's own pace (x1/16 of the note's, LOCK: of C4's), a
 * note value the slow time 8192 a value (the formula's t >> 13 steps once a value, from the note: KEY and LOCK alike).
 * fl: FLOAT's render (else BYTE's). Out: *mul (Q8 a note step, LIBRE), *sy (the song's clock for the slow bits) with
 * *sb / *sr (slow t at the block's start, its step a sample Q16), *inc (the slow time's step a sample, Q8: a note
 * value's; LOCK's LIBRE C4's; 0: the renders' own, the note's), *key (LK_FIJO: all of t the song's, qb / qr) */
enum { LK_LIBRE, LK_ALTURA, LK_FIJO };
/* (loopq) SYNC's LOOP 1 .. 8 (P_E7): 4 BAR 2 BAR 1 BAR 1/2 1/4 1/8 1/16 1/32, the song's window (2^17 .. 2^10 of
 * lofi_sync's 8192 a beat: a mask, no division), the slow t its place in it, the note's fast t from its start: *lw
 * on, *wn the window's number (the voice's v->ph[1], dead in SYNC: a new one, the note's t from 0 at the block's
 * start), *iw the sample the next one starts in this block (~0: none) and *s2 the slow t's base from there (the note's
 * t, its hold from 0 again). 9 .. 127 the tone zone as ever */
typedef struct { uint32_t mul, sy, sb, sr, inc, key, qb, qr, lw, wn, iw, s2, ti; } lofi_tm_t;
/* (v1.1b12 speed) SPEED v (-64 .. 64; a part's fp_kp[FK_SPEED], MATH's and FUNC's) as a factor, Q16: 1/256X .. 1X (0) ..
 * 16X, the knob's left half 8 steps an octave (8 octaves), its right half 16 (4 octaves); x a time's step times it */
static const uint16_t SPD16[16] = {32768, 34219, 35734, 37316, 38968, 40693, 42495, 44376, 46341, 48393, 50535, 52773,
                                   55109, 57549, 60097, 62757};   /* 2^(k/16), Q15 */
static __attribute__((noinline)) uint32_t spd_q16(int32_t v)
{
    int32_t e = v < 0 ? 2 * (v < -64 ? -64 : v) : (v > 64 ? 64 : v), o = e >> 4;   /* (1/16 octaves, -128 .. 64) */
    uint32_t s = (uint32_t)SPD16[e & 15] << 1;
    return o < 0 ? s >> -o : s << o;
}

#ifndef FM1_OPAQUE
#define FM1_OPAQUE(v) ((void)(v))                    /* (the host: no reach to mind) */
#endif
/* (v1.1b11) LOCK: the slow time's step a sample (Q8, MOTION's mul) at C4's pace, as the renders take the note's: their
 * t a sample (BYTE (inc >> 8) * 31, FLOAT (fl) inc >> 3) of C4's increment, pitch_inc(960 + 192 VH_SH()) (voice.c: at
 * half the rate an octave up, 192; tests/mathtime_test.c checks them). In the flash, once a block of a LOCK part
 * (lofi_time, in RAM, calls it) */
static const uint32_t LOFI_C4[4] = {25480118u, 50960237u, 101920475u, 101920475u};   /* (VH_SH 0 .. 2) */
static __attribute__((noinline)) uint32_t lofi_lock(uint32_t fl, uint32_t mul)
{
    uint32_t c4 = LOFI_C4[VH_SH() & 3u], ti = fl ? c4 >> 3 : (c4 >> 8) * 31u;
    return ((ti >> 8) * mul) >> 16;
}
static void lofi_time(const int16_t *p, lofi_tm_t *m, uint32_t fl)
{
    int32_t kv = p[P_KEY];
    uint32_t mo = (uint32_t)clamp(p[P_E4], 0, 16), tm = kv <= 0 ? 0u : kv == 2 || kv >= 16 ? 2u : 1u, r = 0, b;
    memset(m, 0, sizeof *m);
    m->mul = lofi_motion(0);
    m->iw = ~0u;                                        /* (loopq: no window's start) */
    if (!mo && !tm) {                                   /* (LIBRE, KEY: MATH as ever, the renders' own step) */
        if (kv < 0) {                                   /* (v1.1b11) LOCK: the slow time at C4's pace */
            uint32_t (*lk)(uint32_t, uint32_t) = lofi_lock;
            FM1_OPAQUE(lk);                             /* (clickfix: lofi_lock past the sound's pinned code, out of
                                                         * this RAM code's direct call's reach; once a block) */
            m->inc = lk(fl, m->mul);
        }
        return;
    }
    b = lofi_sync(&r);                                  /* (the song's: 8192 a beat) */
    if (tm == 1u && (uint32_t)p[P_E7] - 1u < 8u) {     /* (loopq) SYNC: LOOP a division of the song */
        uint32_t sh = 18u - (uint32_t)p[P_E7], d = (1u << sh) - (b & ((1u << sh) - 1u)), rb = r << VH_SH();
        m->lw = 1u;
        m->wn = b >> sh;
        b &= (1u << sh) - 1u;
        if (d <= (CTL * rb) >> 16)                      /* (the next window in this block: its first sample) */
            m->iw = ((d << 16) + rb - 1u) / rb;
    }
    {
        uint32_t v = MOT_24[mo ? mo : 9u];              /* (LIBRE in SYNC: a value a beat) */
        if (tm) {
            m->sy = tm == 1u;
            m->sb = b / v * 24u + b % v * 24u / v;   /* (32 bits: no 64-bit division on the chip) */
            m->sr = r * 24u / v;
            if (tm == 2u) {
                m->key = LK_FIJO;
                m->qb = m->sb;
                m->qr = m->sr;
                m->sy = 0;
            }
            m->mul = 256u;
        } else {
            m->inc = (r * 24u / v) >> 8;                /* (KEY, LOCK on a value: the tempo's pace from the note, Q8) */
            m->mul = 256u;
        }
        m->sr <<= VH_SH();                              /* (byte-cpu-light, as JIANT FM V10.7.56) at half the rate the
        m->qr <<= VH_SH();                               * tempo's steps a sample twice as long */
        m->inc <<= VH_SH();
        m->s2 = 0u - ((m->iw * m->sr) >> 16);
    }
}
/* (v1.1b12 speed) SPEED on lofi_time's times (after it, in the flash: lofi_time and FLOAT's render are in the RAM): the
 * note's t step ti (Q24, at most 8 t a sample) to m->ti, and every slow time: LOCK's, a note value's, LIBRE's, SYNC's
 * and FIJO's (the song's place too, wrapping as t does: on the bar at the octaves; LOOP's windows the song's divisions).
 * Slower than 1X the slow time's step (Q8 a sample: LIBRE's ~3 at C4) would round to 0 and the rhythm stop: its
 * fraction dithered a block at a time (spd_n: a count of the calls, both cores', x the golden ratio), 0 a block with mul
 * 0 too */
static uint32_t spd_n;
static int32_t spd_of(const track_t *t);
static __attribute__((noinline)) void lofi_spd(const track_t *t, lofi_tm_t *m, uint32_t ti)
{
    uint32_t sp = spd_q16(spd_of(t)), *f = &m->sb, k, d = ++spd_n * 0x9E3779B9u;
    uint64_t y = umul64(ti, sp) >> 16;                  /* (core.h's: no 64-bit multiply beside a load) */
    m->ti = y > 0x07FFFFFFu ? 0x07FFFFFFu : (uint32_t)y;
    for (k = 0; k < 6u; k++)                            /* sb sr, qb qr (not inc, not key); they wrap as t does */
        if (k - 2u > 1u)
            f[k] = (uint32_t)(umul64(f[k], sp) >> 16);
    m->s2 = 0u - ((m->iw * m->sr) >> 16);
    if (m->inc || (sp < 65536u && !m->sy)) {           /* (LOCK's, a value's; LIBRE's slower, not SYNC's) */
        y = umul64(m->inc ? m->inc : ((ti >> 8) * m->mul) >> 16, sp);   /* (LIBRE's: its 1X step, as the render's) */
        m->inc = (uint32_t)((y + (d >> 16)) >> 16);    /* (a Weyl sequence's fraction: the steps evenly spread) */
        if (!m->inc)
            m->mul = 0;
    }
}
/* (0.5.4) VAR as a mutation of the time (BYTE's t, FLOAT's step count): v >> 4 picks the way, v & 15 how much. 0..15
 * the time as written; then stairs that transpose as it goes, xor and or with itself shifted, a bit dropped (holes in
 * the rhythm), the low bits reversed (the phrase backwards), multiplied (faster, higher), scrambled */
static uint32_t lofi_mut(uint32_t t, uint32_t v)
{
    uint32_t k = v & 15u, m;
    switch ((v >> 4) & 7u) {
    case 0: return t;
    case 1: return t + (t >> (9u - k / 2u)) * (k + 1u);
    case 2: return t ^ (t >> (2u + k / 2u));
    case 3: return t | (t >> (1u + k / 2u));
    case 4: return t & ~(1u << (2u + k / 2u));
    case 5: m = (1u << (3u + k / 2u)) - 1u; return (t & ~m) | (~t & m);
    case 6: return t * (3u + k);
    default: return t ^ ((t >> 3) * ((k + 1u) * 0x9E3779B1u >> 24));
    }
}
#define S(x) sine_i((uint32_t)(x) << 19)                 /* sin of x (t in Q8): a turn every 32 t */
#define PM(y, k) ((uint32_t)(((int32_t)(y) * (int32_t)(k)) >> 6))   /* a sine (Q15) times k: k / 16 of a turn */
/* the floatbeat formula f at t (its integer) and x (t in Q8); aux: a formula's own state (a kick's phase) */
static __attribute__((noinline)) int32_t lofi_float(uint32_t f, uint32_t t, uint32_t x, int32_t *aux)
{
    static const uint8_t R[8] = {16, 18, 20, 21, 24, 27, 30, 32};   /* just ratios, Q4: 1 9/8 5/4 4/3 3/2 5/3 15/8 2 */
    uint32_t st = t >> 11, fr = t & 2047u, h;
    int32_t E = 32767 - (int32_t)(fr << 4), a, b;          /* (a step's envelope: 1 .. 0) */
    switch (f & 63u) {
    case 0: return S(x * (((t >> 11) ^ (t >> 13)) & 7u) + x) * E >> 15;                       /* sin(t (t>>11 ^ t>>13 & 7)) */
    case 1: return S(x + PM(S(x * 3u), (int32_t)((t >> 10) & 15u) * 3));                      /* FM, its index walking */
    case 2: return S((x >> 4) * R[(0x36364689u >> ((st & 7u) * 4u)) & 7u]) * E >> 15;         /* a melody, a nibble table */
    case 3: return S(x * (1u + ((t >> 12) & 3u))) * S(x * (((t >> 9) & 7u) + 1u)) >> 15;      /* a ring, rhythmic */
    case 4: {                                                                                  /* a kick, a bass */
        uint32_t k = fr < 1024u ? (1024u - fr) * (1024u - fr) >> 6 : 0u;
        *aux += (int32_t)k + 40;
        a = (st & 1u) ? 0 : sine_i((uint32_t)*aux << 13) * (int32_t)(1024u - (fr < 1024u ? fr : 1024u)) >> 10;
        return (a + (S(x >> 1) >> 1)) >> 1;
    }
    case 5: return S(x * ((((t >> 9) & (t >> 11)) & 7u) | 1u)) * E >> 15;                     /* Sierpinski partials */
    case 6: return softclip(S(x * (1u + (st & 1u))) * (1 + (int32_t)((t >> 11) & 7u) * 3) >> 1);   /* drive, rhythmic */
    case 7: return S((x >> 4) * R[(st * 3u + (st >> 2)) & 7u] * (1u + (st & 1u)));            /* fifths and octaves */
    case 8: {                                                                                  /* two arpeggios */
        static const uint8_t H[8] = {2, 3, 4, 5, 6, 8, 5, 3};
        return (S(x * H[(t >> 9) & 7u] >> 1) + S(x * H[(t >> 11) & 7u] >> 2)) >> 1;
    }
    case 9: h = (t * 2654435761u) >> 17;                                                       /* a snare, a tone */
        a = (st & 1u) ? (int32_t)h - 16384 : 0;
        return (mulq15(a, E) + S(x)) >> 1;
    case 10: return S(x + PM(S(x * (((t >> 12) & 7u) + 1u)), E >> 10));                       /* a pluck of FM */
    case 11: return S(x + PM(S(t << 2), 6));                                                  /* a vibrato, deep (4 Hz) */
    case 12: return S((uint32_t)(S(x) * (2 + (int32_t)((t >> 11) & 7u))) >> 2);               /* folded, rhythmic */
    case 13: a = S(x * (1u + (st & 1u))); b = S((x >> 4) * (24u + (st & 6u) * 4u));           /* rectified, leaping */
             return (a < 0 ? -a : a) - (b < 0 ? -b : b);
    case 14: return S(x & ~((1u << (4u + (st & 7u))) - 1u));                                  /* a staircase sine */
    case 15: return S(x * (((t >> 8) % 7u) + 1u)) * E >> 15;                                  /* partials mod 7 */
    case 16: {                                                                                 /* three against four */
        int32_t e3 = 32767 - (int32_t)((t % 3072u) * 10u), e4 = E;
        return (mulq15(S(x * (1u + (st & 1u))), e4) + mulq15(S((x >> 4) * (24u + (st & 2u) * 8u)), e3 > 0 ? e3 : 0)) >> 1;
    }
    case 17: return S((x >> 6) * (64u + ((t >> 6) & 255u))) * E >> 15;                        /* a riser each bar */
    case 18: return mulq15(S(x * (1u + st % 3u)) * ((t >> 10) & 1u ? 1 : 0) + S(x + (t << 2)), 16384);   /* beating, gated */
    case 19: {                                                                                 /* odd partials, built up */
        uint32_t k, n = 1u + ((t >> 11) & 3u);
        for (a = 0, k = 0; k < n; k++)
            a += S(x * (2u * k + 1u)) / (int32_t)(2u * k + 1u);
        return a * 3 >> 2;
    }
    case 20: return S(x * (2u + ((st * 5u) & 7u)) >> 1);                                      /* leaps */
    case 21: {                                                                                 /* a drum loop */
        uint32_t k = fr < 768u ? (768u - fr) * (768u - fr) >> 6 : 0u;
        *aux += (int32_t)k + 30;
        a = (st & 3u) == 0u ? sine_i((uint32_t)*aux << 13) * (int32_t)(768u - (fr < 768u ? fr : 768u)) / 768 : 0;
        b = (t >> (8u + (st & 3u))) & 1u ? (int32_t)(((t * 2654435761u) >> 17) - 16384u) * (int32_t)(1024u - (t & 1023u)) >> 12 : 0;
        return (a + b + (S(x >> 1) >> 2)) >> 1;
    }
    case 22: return S(x * (1u + (((t >> 9) & (t >> 7)) & 7u)) + (((t >> 9) & (t >> 7) & 255u) << 9));   /* bytebeat in it */
    case 23: return S(x * 2u + PM(S(x * 5u), (int32_t)((t >> 11) & 3u) * 8));                 /* FM 5:2, stepped */
    case 24: a = S(x * (1u + (st & 3u))); return mul64_sh15(a, a < 0 ? -a : a) * E >> 15;   /* squared */
    case 25: return S(x & ~(1u << (8u + (st & 7u)))) * E >> 15;                              /* a bit of t dropped: jumps */
    case 26: return S((x >> 4) * (34u - ((t >> 11) & 15u)) >> 1) * E >> 15;                   /* a descending line */
    case 27: return (S(x) + mulq15(S(x * (((t >> 13) & 3u) + 2u)), E)) >> 1;                   /* a partial, struck */
    case 28: return S(x + PM(S(x * 2u), S(t) >> 10));                                         /* FM, its index a 1 Hz sine */
    case 29: return S((x >> 4) * (16u + ((t >> 7) & 63u)));                                   /* a glide up partials */
    case 30: h = ((st + 1u) * 2654435761u) >> 29; return S((x >> 4) * R[h]) * E >> 15;        /* a random line */
    /* (p6) ALGO 128 .. 191: sixteen more */
    case 32: return S(x * (st % 5u + 1u)) * E >> 15;                                          /* partials mod 5, stepped */
    case 33: return S(x + PM(S(x * 7u), E >> 11));                                            /* FM 7:1, plucked */
    case 34: return (S(x) + S(x * 3u >> 1) + S((x >> 4) * R[st & 7u])) / 3;                    /* a fifth over a line */
    case 35: return (st & 3u) != 3u ? S((x >> 4) * R[(st * 5u) & 7u] * 2u) * E >> 15 : 0;     /* a melody with rests */
    case 36: return S(x + PM(S(x >> 1), (int32_t)((t >> 9) & 15u) * 2));                      /* a sub's FM, growling */
    case 37: a = S(x); return a > 0 ? a : a / 4;                                              /* half rectified */
    case 38: return S(x * (1u + ((t >> 10) & 1u) * 2u)) * S(t << 1) >> 15;                    /* tremolo, octave leaps */
    case 39: return S((x >> 3) * (8u + ((t >> 8) & 7u))) * E >> 15;                           /* a stair arpeggio */
    case 40: return (mulq15(S(x * 2u), E) + mulq15(S(x * 3u), 32767 - E)) >> 1;               /* the 2nd into the 3rd */
    case 41: return S(x + PM(S(x * 5u), (int32_t)(st & 7u) * 4));                             /* FM 5:1, its index stepped */
    case 42: return fr < 1024u ? S((x >> 4) * R[(t >> 13) & 7u]) * E >> 15 : 0;               /* a gated pad */
    case 43: return softclip((S(x) * 3 + S(x * 2u) * 2) >> 1);                                /* driven, two partials */
    case 44: return S(x * ((((t >> 9) ^ (t >> 12)) & 7u) | 1u));                              /* xor partials */
    case 45: return S((x >> 5) * (32u + ((t >> 5) & 31u))) * E >> 15;                         /* chirps */
    case 46: return (S(x) * S(x * (1u + (st & 3u))) >> 15) + (S(x >> 1) >> 2);               /* a ring over a sub */
    case 47: return S(x + PM(S(x * 3u), S(t << 1) >> 11));                                    /* FM 3:1, its index a slow sine */
    default: a = ((st * 5u) & 7u) < 5u ? E : 0;                                               /* euclid hats, a chord */
        b = (int32_t)(((t * 2654435761u) >> 17) - 16384u) * (int32_t)(512u - (t & 511u)) >> 11;
        h = (x >> 4) * R[(st >> 1) & 7u] >> 4;                                                 /* (the chord's root walks) */
        return (S(h * 16u) + S(h * 20u) + S(h * 24u)) / 4 + (mulq15(b, a) >> 1);
    }
}
#undef S
#undef PM

/* (JIANT BYTE, phase 2) MATH plays its formulas through the FVM (fvm.c): BYTE's 48 and FLOAT's 48 as text
 * (fvm_bank.c), each part's compiled when its WAVE or ALGO changes (lofi_prog asks, the main loop compiles: c1fault,
 * fvm_want) and run a block at a time. lofi_byte / lofi_float above stay as the reference (tests/fvm_test.c). The
 * machine's work space one area a core (lofi_work; the compiler's the main loop's own). A formula
 * keeps at most LOFI_NSTATE states (ph lp hp) in the voice (v->s[6], v->s[7]); one with more is refused (silent) */
#define LOFI_NSTATE 2u
typedef union { fvm_scratch_t s; } lofi_work_t;   /* (c1fault: no compiler here any more, fvm_serve's in the main loop:
                                                      * 2 x 0.5 KiB of the pool back) */
static lofi_work_t lofi_work[2] __attribute__((section(".pool")));                     /* one a core (MC_CPU) */
static fvm_prog_t lofi_prg[NTRK];
static fvm_ins_t lofi_ins[NTRK][FVM_MAXINS] __attribute__((section(".pool")));         /* (its instructions: a part's formula the longest, 64) */
static uint16_t lofi_prg_id[NTRK];                   /* 1 + 64 x FLOAT + ALGO / 4 (0: none yet) */
static fvm_prog_t *lofi_slot(uint32_t tr)            /* a part's program, its storage given once */
{
    if (!lofi_prg[tr].ins)
        fvm_prog_init(&lofi_prg[tr], lofi_ins[tr], FVM_MAXINS);
    return &lofi_prg[tr];
}
#include "fvm_bank.c"
/* (FORM 3) a part's second program: WAVE's B, FORM's FORMULA B (a part is one engine at a time) */
static fvm_prog_t wave_prg_b[NTRK];                  /* B's program a part (A's: lofi_prg) */
static fvm_ins_t wave_ins_b[NTRK][32] __attribute__((section(".pool")));               /* (its instructions: the bank's longest fits in 32) */
static uint16_t wave_id_b[NTRK];
/* (c1fault) The audio never compiles a formula: the parser's recursion (fvm_level: ~750 B of stack a level of
 * parentheses) on core 1's 6 KiB, under a part's render, overflowed it (FUNC BANK's B: ABOUT CORES 1 (FAULT), C1 PC at
 * fvm_level). Its render asks (fvm_want) for program want in slot k (pg, its id pg_id) from the text src (a bank's:
 * FVM_ABANK, its number); the main loop compiles it and publishes it whole (engines.c fvm_serve), as math_poll does
 * USER's. Meanwhile the slot's own program if of the same kind (ids within 64: the next ALGO, the next WAVE), else
 * silence. fl: the most states (bits 0..3), FVM_AFIX FIX only, FVM_AFADE the part's voices faded into it (math_fade).
 * Slots: A (lofi_slot) tr, B (wave_prg_b) NTRK + tr, DIST EQ 2 NTRK + tr, the macros 3 NTRK + k, ARP's EQ 3 NTRK + 4:
 * each written by the one core rendering it, read by the main loop with interrupts off */
typedef struct { fvm_prog_t *pg; uint16_t *id; const char *src; uint16_t want; uint8_t fl, tr; } fvm_ask_t;
#define FVM_NASK (3u * NTRK + 5u)
#define FVM_AFIX 16u
#define FVM_AFADE 32u
#define FVM_ABANK(i) ((const char *)(uintptr_t)((i) + 1u))
static fvm_ask_t fvm_asks[FVM_NASK] __attribute__((section(".pool")));
static fvm_prog_t fvm_mute __attribute__((section(".pool")));   /* (n 0: silence) */
static __attribute__((noinline)) const fvm_prog_t *fvm_want(uint32_t k, fvm_prog_t *pg, uint16_t *pg_id, uint32_t want, const char *src, uint32_t fl)
{
    fvm_ask_t *a = &fvm_asks[k];
    if (*pg_id == want) return pg;
    a->id = pg_id; a->src = src; a->want = (uint16_t)want; a->fl = (uint8_t)fl; a->tr = (uint8_t)(k % NTRK);
    a->pg = pg;
    return (*pg_id ^ want) >> 6 ? &fvm_mute : pg;
}
/* (JIANT BYTE, phase 6) cross-mod: each part's output (its dry sum, FIX: full scale 1.0) of the block before, what a
 * formula reads as O1 .. O6; written as the parts render (fx.c xm_put), turned over at each block's start (xm_turn) */
static int32_t xm_buf[2][NTRK][CTL] __attribute__((section(".pool")));
static uint8_t xm_cur;
static uint8_t xm_want, xm_live;                     /* (byte-cpu-light) bit k: a formula read Ok this block; the
                                                      * parts written (the reads of the block before): no copy, no
                                                      * clearing of a part no formula reads (a new read: 0 a block) */
/* (engopt) a formula compiled, a first table drawn, before its part's first note: one a block (fvm_warm), in a part
 * with no voice (its idle block, not the one that starts the song with every part's at once: CPU FULL) */
static volatile uint8_t fvm_warm_tok;
static int trk_quiet(const track_t *t)
{
    uint32_t k;
    for (k = 0; k < NVOICE; k++)
        if (t->v[k].active) return 0;
    return 1;
}
static void xm_turn(void)
{
    uint32_t k, c = (uint32_t)(xm_live | xm_want);
    fvm_warm_tok = 1;
    xm_cur ^= 1u;
    for (k = 0; k < NTRK; k++)                         /* (the one written now: a silent part stays 0) */
        if ((c >> k) & 1u)
            memset(xm_buf[xm_cur ^ 1u][k], 0, sizeof xm_buf[0][0]);
    xm_live = xm_want;
    xm_want = 0;
}
static void xm_put(uint32_t tr, const int32_t *b, uint32_t n)
{
    uint32_t i;
    int32_t *d = xm_buf[xm_cur ^ 1u][tr % NTRK];
    if (!((xm_live >> (tr % NTRK)) & 1u))
        return;
    for (i = 0; i < n && i < CTL; i++)
        d[i] = b[i] < -65536 ? -131072 : b[i] > 65536 ? 131072 : b[i] * 2;   /* (VOICE_FS-ish full scale -> FIX 1) */
}
static void xm_env(fvm_env_t *e, const fvm_prog_t *p)   /* O1 .. O6, when the formula reads them */
{
    uint32_t k;
    xm_want |= (uint8_t)((p->uses >> FA_O1) & ((1u << NTRK) - 1u));
    for (k = 0; k < NTRK; k++)
        e->arr[FA_O1 + k] = (p->uses >> (FA_O1 + k)) & 1u ? (const uint32_t *)xm_buf[xm_cur][k] : 0;
}
#define LOFI_N 64u                                   /* a render's samples at most (CTL); the FVM runs FVM_BLK at once */
_Static_assert(CTL <= LOFI_N, "MATH: a render longer than its arrays");
/* (devcpu2) formula_run from the RAM code (lofi_run, lofi_float_render) through a register: fl_run sits near the
 * image's end, past the reach build.py keeps from RAMTEXT (7.5 KiB lower) */
static inline __attribute__((always_inline)) void formula_run_r(const fvm_prog_t *p, const fvm_env_t *e, fvm_scratch_t *sc,
                                                                uint32_t n, uint32_t *out)
{
    void (*f)(const fvm_prog_t *, const fvm_env_t *, fvm_scratch_t *, uint32_t, uint32_t *) = formula_run;
    FM1_OPAQUE(f);
    f(p, e, sc, n, out);
}
/* the formula over m samples (the variables' arrays m long), FVM_BLK at a time */
static __attribute__((noinline)) void lofi_run(const fvm_prog_t *pg, fvm_env_t *en, lofi_work_t *wk, uint32_t m, uint32_t *out)
{
    uint32_t o, k;
    const uint32_t *a0[FA_N];
    for (k = 0; k < FA_N; k++)
        a0[k] = en->arr[k];
    for (o = 0; o < m; o += FVM_BLK) {
        for (k = 0; k < FA_N; k++)
            en->arr[k] = a0[k] ? a0[k] + o : 0;
        formula_run_r(pg, en, &wk->s, m - o < FVM_BLK ? m - o : FVM_BLK, out + o);
    }
    for (k = 0; k < FA_N; k++)
        en->arr[k] = a0[k];
}
/* (JIANT BYTE) KEY (P_KEY): what the keys do to the formula's time. LIBRE: MATH's (the note's speed, MOTION's slow
 * bits); ALTURA (ALT5 .. ALT19: SPLIT 5 .. 19): the bits above SPLIT from the song's position (lofi_sync: the rhythm and the phrase in time with the
 * bar, the same whatever the key), those below the note's (its timbre, its pitch); FIJO: every bit the song's (the
 * keys only start it). tq: the song's t at the sample */
static inline uint32_t lofi_key(uint32_t key, uint32_t te, uint32_t tq, uint32_t m)
{
    return key == LK_ALTURA ? (tq & ~m) | (te & m) : key == LK_FIJO ? tq : te;
}
/* (JIANT BYTE) CAOS (P_CAOS 0..127): 0 the formula's time as written (MATH's, bit for bit). Up from there the time is
 * cut in stretches of 2048 steps, each its own hash: a share of them (c / 128) folded (t ^ t >> k, deeper as it rises:
 * k 2 .. 11 at the start, 2 .. 4 at the top), from 48 jumps (a stretch moved by its hash, more of them and further), from
 * 96 the output back into the time (fb: the voice's last sample, the block's start). A gradual control: a little CAOS a
 * few stretches bent, all of it nothing as written */
static inline uint32_t lofi_caos(uint32_t t, uint32_t c, int32_t fb)
{
    uint32_t h;
    if (!c)
        return t;
    h = fvm_hash(t >> 11);
    if ((h & 127u) < c)
        t ^= t >> (2u + (h >> 8) % (10u - c / 16u));
    if (c >= 48u && ((h >> 16) & 127u) < (c - 48u) * 3u / 2u)
        t += h >> (24u - c / 16u);
    if (c >= 96u)
        t += (uint32_t)((fb >> 6) * (int32_t)(c - 95u));
    return t;
}
/* (JIANT BYTE) USER: a part's own formula (math_poll, in the main loop, writes it, its type, then its version) */
static char math_txt[NTRK][64] __attribute__((section(".pool")));
static uint8_t math_ty[NTRK];
static volatile uint8_t math_ver[NTRK];
/* Audio publishes effective USER controls; the main loop compiles them. */
static volatile uint32_t math_request_base[NTRK];
static volatile uint32_t math_request[NTRK]; /* bit31 active, seed bits0..7, mutation bits8..14 */
static int32_t math_last[NTRK*NVOICE];
static uint8_t math_seen[NTRK*NVOICE],math_fade[NTRK*NVOICE];
static int32_t math_transition[2][CTL] __attribute__((section(".pool")));
static const fvm_prog_t *lofi_prog(const track_t *t, lofi_work_t *w, uint32_t flt, uint32_t f)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, user = t->p[P_E1] >= RW_USER;
    uint32_t id = user ? 0x400u | math_ver[tr] : 1u + (flt ? 64u : 0u) + f;
    (void)w;
    if(user)return lofi_slot(tr); /* USER programs are validated/published by math_poll, never compiled here. */
    return fvm_want(tr, lofi_slot(tr), &lofi_prg_id[tr], id, FVM_ABANK(f % FVM_NBYTE + (flt ? FVM_NBYTE : 0u)), LOFI_NSTATE);   /*
                                                         * (c1fault: the main loop's, fvm_serve) */
}

/* (0.9.11) LOFI's level and its edges. Through the master's leveler (fx.c lev_block: peaks to ~-9 dBFS, 2:1) LOFI measured
 * as loud as the others in LUFS (-12.4 against the melodic engines' -12.3, the factory presets' medians, C4 at 100), but
 * it was heard far louder and piercing: its waves are full-scale and dense (square-ish bytebeat, naive pulses and saws:
 * a low crest factor, energy spread from 60 Hz to 16 kHz over every critical band), so a Zwicker loudness put it at
 * +6 phon over the melodic engines (BYTEBEAT over the loudest ANALOG preset), its sharpness twice theirs, ~35 dB more
 * of its energy above 6 kHz; after a quiet part the leveler, lifted, let its onset through +5 LU over the sound before.
 * LOFI_GAIN, the voice's level by WAVE (Q15, on the block's amplitude ramp): -4.5 dB PLS SAW NOIS, -1.5 TRI, -3 WRAM,
 * -6 BYTE FLOAT. LOFI_SOFT, a fixed one-pole (-3 dB at ~7.5 kHz, -6.8 at the top) on the chip waves and FLOAT, ahead
 * of the FILTER page's CUT (which keeps its scale): the aliasing pulses' and saws' top filed, the 4 .. 8 kHz bite of
 * FLOAT's FM a little; BYTE's own two poles lower (lofi_byte_render). Its state in v->ph[2] (kept on a retrigger).
 * Three or four operations a sample; user presets and old projects play quieter and softer too */
#define LOFI_GAIN 16384                                 /* (V10.6d: BYTE's and FLOAT's, -6 dB; the chips' gone) */
#define LOFI_SOFT(x, y) ((y) + ((((x) - (y)) * 5) >> 3))   /* y + 5/8 (x - y): -3 dB at ~7.5 kHz, -1.2 at 4 */

/* (v1.2 MORPH) MATH BYTE's and FLOAT's ALGO B (P_UGB, 0 .. 191 as ALGO's) and MORPH (P_UGM, 0 .. 127: USER's SEED B
 * and MUTA there, their slots free on BYTE and FLOAT; 0 A alone, as before). B's values at the block's times (A's, before
 * FEEDBK moves them: FEEDBK A's alone) into b: BYTE's each, FLOAT's one in 8, between them on the line; its program
 * wave_prg_b (a MATH part's: one engine a part), stateless. The mix's weight (0 .. 128); 0: none (B not compiled yet) */
#define MB_SZ __attribute__((noinline, minsize))
static MB_SZ uint32_t lofi_mb(const track_t *t, const fvm_env_t *en, uint32_t n, uint32_t flt, uint32_t *b)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, mo = (uint32_t)clamp(t->p[P_UGM], 0, 127), f = (uint32_t)clamp(t->p[P_UGB], 0, 191) >> 2;
    uint32_t id = 0x4000u | flt << 6 | f, i, k, nd = 0, T8[LOFI_N / 8u + 2u], W8[LOFI_N / 8u + 2u], b8[LOFI_N / 8u + 2u], at[LOFI_N / 8u + 2u];
    const fvm_prog_t *pb;
    fvm_env_t e = *en;
    if (!mo || t->p[P_E1] > RW_FLOAT || !n) return 0;
    if (!wave_prg_b[tr].ins) fvm_prog_init(&wave_prg_b[tr], wave_ins_b[tr], 32u);
    pb = fvm_want(NTRK + tr, &wave_prg_b[tr], &wave_id_b[tr], id, FVM_ABANK(f + (flt ? FVM_NBYTE : 0u)), 0u);
    if (wave_id_b[tr] != id || !pb->n) return 0;
    xm_env(&e, pb);
    e.state = 0;
    if (flt) {                                           /* (FLOAT: B one in 8, its last at the block's end) */
        for (k = 0;; k++) {
            i = k * 8u < n ? k * 8u : n - 1u;
            at[nd] = i; T8[nd] = en->arr[FA_T][i]; W8[nd++] = en->arr[FA_W][i];
            if (i == n - 1u) break;
        }
        e.arr[FA_T] = T8; e.arr[FA_W] = W8;
        lofi_run(pb, &e, &lofi_work[MC_CPU() & 1u], nd, b8);
        for (k = 0; k + 1u < nd; k++)
            for (i = at[k]; i < at[k + 1u]; i++)
                b[i] = b8[k] + (uint32_t)((int32_t)(b8[k + 1u] - b8[k]) * (int32_t)(i - at[k]) / (int32_t)(at[k + 1u] - at[k]));
        b[n - 1u] = b8[nd - 1u];
    } else lofi_run(pb, &e, &lofi_work[MC_CPU() & 1u], n, b);
    return mo + (mo >> 6);
}
/* .. a (A's values) to b by m (0 .. 128): BYTE's bytes, FLOAT's FIX */
static MB_SZ void lofi_mix(uint32_t *a, const uint32_t *b, uint32_t n, uint32_t m, uint32_t flt)
{
    for (uint32_t i = 0; i < n; i++) {
        int32_t x = flt ? (int32_t)a[i] : (int32_t)(a[i] & 255u), y = flt ? (int32_t)b[i] : (int32_t)(b[i] & 255u);
        a[i] = (uint32_t)(x + ((y - x) * (int32_t)m >> 7));
    }
}
/* BYTE's samples (lofi_render's set-up done: inc the note's, the hold, the bits, the filter): t in v->s[2], its
 * fraction (Q24) in v->ph[0] */
static __attribute__((noinline)) void lofi_byte_render(track_t *t, voice_t *v, int32_t *out, uint32_t n,
                                                      const vmod_t *m, uint32_t inc, int32_t hold, int32_t bits,
                                                      const tsvf_t *flt)
{
    const int16_t *p = t->p;
    uint32_t vr = (uint32_t)clamp(p[P_E3] + ((m->shape - (64 << 8)) >> 8), 0, 127);   /* (0.6.81) LFO / ENV ->
                                                         * SHAPE move VAR (SHAPE did nothing on BYTE) */
    uint32_t f = (uint32_t)p[P_E2] >> 2, a = 1u + (vr >> 3), tt = (uint32_t)v->s[2], tf = v->ph[0], i;
    uint32_t ti = (inc >> 8) * 31u;                     /* t a sample, Q24: C4 (inc ~2.55e7) ~0.18 = 8 kHz */
    uint32_t ft = ft_voice(p);            /* (JIANT 0.5) the FILTER's type (COMB: open, voice.c combs) */
    int32_t kd = 8192 - (p[P_FRES] > 50 ? p[P_FRES] : 50) * 7600 / 127;   /* (0.5.4: the FILTER page's RES alone) */
    uint32_t bs = p[P_E6] ? 13u - (uint32_t)p[P_E6] / 11u : 0u;   /* BEND: the fold's shift, 13 .. 2 (0: none) */
    int32_t held = v->s[0], cnt = v->s[1], ic1 = v->s[4], ic2 = v->s[5], l1 = v->s[3], l2 = (int32_t)v->ph[2];
    uint32_t lm = p[P_E7] ? (1u << (17u - (uint32_t)p[P_E7] * 12u / 127u)) - 1u : 0xFFFFFFFFu;   /* LOOP: t's window */
    uint32_t t0 = (uint32_t)(f < 32u ? BYTE_T0[f] : 0u) << 9;    /* (0.5.1: the formula's start) */
    lofi_tm_t tmc;
    uint32_t mul, ts = v->ph[1], var = p[P_E1] == RW_USER ? 0u : vr;   /* (0.5.4) MOTN: the slow time, Q8;
                                                         * (JIANT BYTE) USER: VAR is MEZCLA (usergen.c), not this */
    uint32_t sy, sr, sb, tinc;                          /* (JIANT BYTE) TIME and MOTION: lofi_time */
    lofi_work_t *wk = &lofi_work[MC_CPU() & 1u];
    const fvm_prog_t *pg = lofi_prog(t, wk, 0, f);
    uint32_t tws[LOFI_N * 2u], vals[LOFI_N * 2u], bv[LOFI_N * 2u], ne = 0, k = 0, full = bits >= 16, h, mw;
    uint8_t frq[LOFI_N];                                /* (JIANT BYTE) FULL: where between t and t + 1, Q8 */
    uint32_t caos = (uint32_t)clamp(p[P_CAOS], 0, 127), qr, qb, key, qm = 0;
    int32_t fb0 = held;
    lofi_time(p, &tmc, 0);
    lofi_spd(t, &tmc, ti);                              /* (v1.1b12 speed) */
    ti = tmc.ti;
    mul = tmc.mul; sy = tmc.sy; sb = tmc.sb; sr = tmc.sr; tinc = tmc.inc; key = tmc.key; qb = tmc.qb; qr = tmc.qr;
    if (tmc.lw) {                                       /* (loopq) SYNC's LOOP a division: no mask; a new window */
        lm = 0xFFFFFFFFu;
        if (v->ph[1] != tmc.wn)
            tt = tf = 0, cnt = 0;
    }
    hold *= 1 + (p[P_E5] >> 3);                         /* (0.5.4) GRIT: each sample held up to 16 x longer */
    int32_t vsh = (int32_t)VH_SH(), sk = vsh ? 3 : 2;   /* (as JIANT FM V10.7.56) at half the rate: the hold half as
                                                         * many samples, the two smoothing poles squared */
    hold = (hold + vsh) >> vsh;
    if (n > LOFI_N)
        n = LOFI_N;
    {   /* (JIANT BYTE) pass 1: MATH's time as ever, the times the formula is read at (a new held sample) gathered */
        uint32_t ctt = tt, ctf = tf, cts = ts, csb = sb;
        int32_t cc = cnt;
        for (i = 0; i < n; i++) {
            if (i == tmc.iw)                             /* (loopq: the song's next window, the note's t from 0) */
                csb = tmc.s2, ctt = ctf = 0, cc = 0;
            if (--cc <= 0) {
                if (sy)                                  /* (SYNC: the slow bits at the bar's position) */
                    cts = (csb + ((i * sr) >> 16)) * mul;
                for (h = 0; h <= full; h++) {            /* (FULL: at t + 1 too, its value the next one between) */
                    uint32_t te, tl, c1 = ctt + h;
                    te = (c1 & 255u) | ((cts >> 8) & ~255u);   /* (MOTN: the slow bits at
                                                         * their own speed; 64: t as written) */
                    te = pt_time(lofi_key(key, te, qb + ((i * qr) >> 16), qm), 0u);
                    tl = lofi_mut((te & lm) + t0, var);  /* (VAR: mutated) */
                    tws[ne + h * LOFI_N] = lofi_caos(bs ? tl ^ (tl >> bs) : tl, caos, fb0);
                }
                frq[ne++] = (uint8_t)(ctf >> 16);
                cc = hold;
            }
            ctf += ti;
            ctt += ctf >> 24;
            ctf &= 0xFFFFFFu;
            cts += tinc ? tinc : ((ti >> 8) * mul) >> 16;
        }
    }
    if (ne) {                                            /* the formula at those times, in one run */
        fvm_env_t en = {{tws, 0, 0, 0, 0}, {0}, &v->s[6]};
        xm_env(&en, pg);
        en.u[FU_A] = a;
        en.u[FU_NOTE] = v->note;
        en.u[FU_VEL] = v->vel;
        lofi_run(pg, &en, wk, ne, vals);
        if ((mw = lofi_mb(t, &en, ne, 0, bv)) != 0) lofi_mix(vals, bv, ne, mw, 0);   /* (v1.2 MORPH) */
        if (full) {                                      /* (FULL: the next t's values) */
            en.arr[FA_T] = tws + LOFI_N;
            lofi_run(pg, &en, wk, ne, vals + LOFI_N);
            if (mw && lofi_mb(t, &en, ne, 0, bv + LOFI_N)) lofi_mix(vals + LOFI_N, bv + LOFI_N, ne, mw, 0);
        }
    }
    for (i = 0; i < n; i++) {                            /* pass 2: the held samples, the bits, the filters */
        if (i == tmc.iw)
            sb = tmc.s2, tt = tf = 0, cnt = 0;
        if (--cnt <= 0) {
            int32_t s;
            if (full && k < ne) {                        /* (JIANT BYTE) FULL: between this t's byte and the next's,
                                                         * 16 bits: the bytebeat's wave without its steps */
                int32_t v0 = (int32_t)(vals[k] & 255u), v1 = (int32_t)(vals[k + LOFI_N] & 255u);
                s = v0 * 256 + (v1 - v0) * (int32_t)frq[k] - 32640;
                k++;
            } else
                s = (int32_t)((k < ne ? vals[k++] : 0u) & 255u) * 256 - 32640;
            if (sy)
                ts = (sb + ((i * sr) >> 16)) * mul;
            cnt = hold;
            if (bits < 8)
                s = ((s + (1 << (15 - bits))) >> (16 - bits)) << (16 - bits);   /* (FULL: none) */
            held = s;
        }
        tf += ti;
        tt += tf >> 24;
        tf &= 0xFFFFFFu;
        ts += tinc ? tinc : ((ti >> 8) * mul) >> 16;
        l1 += (((held >> 1) - l1) * sk) >> 2;                  /* (JIANT 0.5) the 8-bit steps rounded: two one-poles before
                                                         * the filter (BYTE was knife-sharp); 0.9.11: at ~4.9 kHz, were
                                                         * ~6.3 (x 0.6): their images softer, the steps' edges filed */
        l2 += ((l1 - l2) * sk) >> 2;
        out[i] += voice_amp(soft_knee(svf_mode(flt, l2, &ic1, &ic2, ft, kd), 16000) << 1, m, i);
    }
    v->s[3] = l1;
    v->ph[2] = (uint32_t)l2;
    v->s[0] = held;
    v->s[1] = cnt;
    v->ph[1] = tmc.lw ? tmc.wn + (tmc.iw < n) : ts;
    v->s[2] = (int32_t)tt;
    v->s[4] = ic1;
    v->s[5] = ic2;
    v->ph[0] = tf;
}

/* FLOAT's samples (lofi_render's set-up done: inc the note's, the filter): t in v->s[2], its fraction (Q24) in v->ph[0],
 * MOTN's slow t (Q8) in v->ph[1], a formula's own state in v->s[3], the last output in v->s[0] (0.5.6) */
static __attribute__((noinline)) void lofi_float_render(track_t *t, voice_t *v, int32_t *out, uint32_t n,
                                                       const vmod_t *m, uint32_t inc, const tsvf_t *flt)
{
    const int16_t *p = t->p;
    uint32_t f = (uint32_t)p[P_E2] >> 2, tt = (uint32_t)v->s[2], tf = v->ph[0], ts = v->ph[1], i;
    uint32_t ti;                                        /* (t a sample, Q24: 32 a cycle of the note; v1.1b12: times SPEED,
                                                         * lofi_time's) */
    lofi_tm_t tmc;
    uint32_t sy, sr, sb, tinc, mul, var = (uint32_t)clamp(p[P_E3] + ((m->shape - (64 << 8)) >> 8), 0, 127);   /*
                                                         * (0.6.81: SHAPE moves VAR, as BYTE's) */
    uint32_t bs = p[P_E6] ? 13u - (uint32_t)p[P_E6] / 11u : 0u;   /* BEND: t ^ t >> 13 .. 2 */
    if (p[P_E1] == RW_USER) var = 0;                    /* (JIANT BYTE: USER's VAR is MEZCLA, usergen.c) */
    uint32_t lm = p[P_E7] ? (1u << (17u - (uint32_t)p[P_E7] * 12u / 127u)) - 1u : 0xFFFFFFFFu;   /* LOOP: t's window */
    uint32_t ft = ft_voice(p);
    int32_t rs = p[P_FRES] > 50 ? p[P_FRES] : 50, kd = 8192 - rs * 7600 / 127, y1 = v->s[4], y2 = v->s[5];
    int32_t aux = v->s[3], fb = v->s[0], fbk = p[P_E5], sm = (int32_t)v->ph[2];   /* (sm: LOFI_SOFT's state; aux:
                                                         * MATH's, the FVM's states are v->s[6], v->s[7]) */
    uint32_t chip = (uint32_t)p[P_E0], qs = chip == CHIP_8BIT || chip == CHIP_FULL ? 0u : chip == CHIP_1BIT ? 15u : 12u;   /* (CHIP: the bits; FULL, USER's: none) */
    lofi_work_t *wk = &lofi_work[MC_CPU() & 1u];
    void (*ltm)(const int16_t *, lofi_tm_t *, uint32_t) = lofi_time;
    FM1_OPAQUE(ltm);                                    /* (devcpu: this render in the RAM code, lofi_time once a block
                                                         * in the flash, out of its direct call's reach) */
    const fvm_prog_t *pg = lofi_prog(t, wk, 1, f);
    uint32_t T[LOFI_N], W[LOFI_N], vals[LOFI_N], bv[LOFI_N], mw;
    uint32_t caos = (uint32_t)clamp(p[P_CAOS], 0, 127), qr, qb, key, qm = 0;
    int32_t fb0 = fb;
    fvm_env_t en = {{T, W, 0, 0, 0}, {0}, &v->s[6]};
    ltm(p, &tmc, 1);                                   /* (JIANT BYTE) TIME and MOTION */
    lofi_spd(t, &tmc, inc >> 3);                        /* (v1.1b12 speed: in the flash) */
    ti = tmc.ti;
    mul = tmc.mul; sy = tmc.sy; sb = tmc.sb; sr = tmc.sr; tinc = tmc.inc; key = tmc.key; qb = tmc.qb; qr = tmc.qr;
    if (tmc.lw) {                                       /* (loopq: as BYTE's) */
        lm = 0xFFFFFFFFu;
        if (v->ph[1] != tmc.wn)
            tt = tf = 0;
    }
    xm_env(&en, pg);
    en.u[FU_NOTE] = v->note;
    en.u[FU_VEL] = v->vel;
    if (n > LOFI_N)
        n = LOFI_N;
    {                                                    /* (JIANT BYTE) the block's times, then the formula at once */
        uint32_t ctt = tt, ctf = tf, cts = ts, csb = sb, pm[LOFI_N / 32u] = {0};
        for (i = 0; i < n; i++) {
            uint32_t te, tl, tw;
            if (i == tmc.iw)
                csb = tmc.s2, ctt = ctf = 0;
            if (sy)
                cts = (csb + ((i * sr) >> 16)) * mul;
            te = (ctt & 255u) | ((cts >> 8) & ~255u);
            te = pt_time(lofi_key(key, te, qb + ((i * qr) >> 16), qm), 0u);
            tl = lofi_mut(te & lm, var);
            tw = lofi_caos(bs ? tl ^ (tl >> bs) : tl, caos, fb0);
            T[i] = tw;
            W[i] = ((tw << 8 | ctf >> 16) << 3);   /* (the note's phase:
                                                         * MATH's x, in turns; TALK: the others' sound into it, FM) */
            pm[i >> 5] |= (ctt & 1u) << (i & 31u);       /* (4B/2's t, FEEDBK's chunks below) */
            ctf += ti;
            ctt += ctf >> 24;
            ctf &= 0xFFFFFFu;
            cts += tinc ? tinc : ((ti >> 8) * mul) >> 16;
        }
        mw = lofi_mb(t, &en, n, 1, bv);                  /* (v1.2 MORPH) B at A's times before FEEDBK moves them */
        if (!fbk)
            lofi_run(pg, &en, wk, n, vals);
        else {                                           /* (cpufix) FEEDBK: the last output moves t, up to +-16 t (half
                                                         * a turn of the sines, Q8): the formula modulates itself, FM-like.
                                                         * Was a run a sample (the whole interpreter's way in 32 times a
                                                         * block: the FM-1 at 2 ms a block); now a run each 8 samples,
                                                         * each sample moved by the output 8 before it (the block's first
                                                         * 8 by the last one before them): 4 runs a block */
            int32_t rg[8], pf = fb, s;
            uint32_t o, j, k;
            fvm_env_t e1 = {{0, 0, 0, 0, 0}, {0}, &v->s[6]};   /* (no cross-mod here, as before) */
            e1.u[FU_NOTE] = v->note;
            e1.u[FU_VEL] = v->vel;
            for (o = 0; o < n; o += 8u) {
                k = n - o < 8u ? n - o : 8u;
                for (j = 0; j < k; j++) {
                    int32_t d = ((o ? rg[j] : pf) * fbk) >> 10;
                    T[o + j] += (uint32_t)(d >> 8);
                    W[o + j] += (uint32_t)d << 3;
                }
                e1.arr[FA_T] = T + o;
                e1.arr[FA_W] = W + o;
                formula_run_r(pg, &e1, &wk->s, k, vals + o);
                for (j = 0; j < k; j++) {               /* (the samples as the loop below makes them) */
                    s = (int32_t)vals[o + j] >> 1;
                    if (qs)
                        s = ((s + (1 << (qs - 1u))) >> qs) << qs;
                    if (chip == CHIP_4B2 && (pm[(o + j) >> 5] >> ((o + j) & 31u) & 1u))
                        s = pf;
                    rg[j] = pf = s;
                }
            }
        }
        if (mw) lofi_mix(vals, bv, n, mw, 1);
    }
    for (i = 0; i < n; i++) {
        int32_t s;
        if (i == tmc.iw)
            sb = tmc.s2, tt = tf = 0;
        if (sy)                                          /* (p6 SYNC: the slow bits at the bar's position) */
            ts = (sb + ((i * sr) >> 16)) * mul;
        s = (int32_t)vals[i] >> 1;                       /* (FIX Q16 -> MATH's Q15) */
        if (qs)
            s = ((s + (1 << (qs - 1u))) >> qs) << qs;
        if (chip == CHIP_4B2 && (tt & 1u))                /* (4B/2: held over two t) */
            s = fb;
        fb = s;
        tf += ti;
        tt += tf >> 24;
        tf &= 0xFFFFFFu;
        ts += tinc ? tinc : ((ti >> 8) * mul) >> 16;
        sm = VH_SH() ? sm + ((((s >> 1) - sm) * 55) >> 6) : LOFI_SOFT(s >> 1, sm);   /* (as JIANT FM V10.7.56:
                                                         * at half the rate the pole squared, 1 - (3/8)^2) */
        out[i] += voice_amp(soft_knee(svf_mode(flt, sm, &y1, &y2, ft, kd), 16000) << 1, m, i);
    }
    v->ph[2] = (uint32_t)sm;
    v->s[0] = fb;
    v->s[2] = (int32_t)tt;
    v->s[3] = aux;
    v->s[4] = y1;
    v->s[5] = y2;
    v->ph[0] = tf;
    v->ph[1] = tmc.lw ? tmc.wn + (tmc.iw < n) : ts;
}

/* (v1.2) the twenty recipes, FORM 1 .. 20 by number (no names): each one layer of the owner's references, all on one
 * 4-bar root cycle on n (i VI III VII, sx("083a",P/4)) and the P clock, so any two fuse in key and tempo; D the SEED
 * (patterns, never the roots). sx() sq()'s strings in the program's pool (fvm.c fvm_pool), a recipe's read as the
 * part's own. Each FORM's level: FUNC_LV (tests/funcsmooth_test.c within 1.5 dB) */
#define MATH_FUNC_F01_TEXT "func{let u=P%1;let q=ag(0x0808,4);return at(sin(48*u+2840*A*pe(u,40,8))*ev(u,4.8,.5)+(rh(rnd(T),1500,.5)*1.3+sin(q*105)*B*3)*ev(q,3.5,2)+(sqr(nw(103.5))*sqr(nw(107.8))+rnd(T))*ev(ag(0x7777^d,4),3,6)*C*.6);}"
#define MATH_FUNC_F02_TEXT "func{let m=n-36+sx(\"083a\",P/4);let i=P*4%1;let g=nw(m)%1;let z=fix(int(g*256)^d^105)/128-1;return at((sin(g*.5)-.5)*C*6+z*.3+rf(z,300+A*9000/(1+i*12),.67)+pl(m,.5-i*.2)*B)/(1+i)*du(P%1,2.8,3);}"
#define MATH_FUNC_F03_TEXT "func{let f=ag(0x2D5A2D57^d,2);let m=n+sx(\"77ccac73883378ccaaffeca755aa7532\",P*2);let j=nw(m)+sin(T*1.43)*A*2;return (sqr(j)/(1+f*(30-B*28))+(sqr(j*2)+sqr(j*4)*.5+sqr(j*8)*.25)*C/(1+f*10))*.4*du(P%1,2.8,3);}"
#define MATH_FUNC_F04_TEXT "func{let u=P%1;let m=n-36+sx(\"083a\",P/4);let z=fix(int(nw(m)%1*256)^d^105)/128-1;return at(rf(z,200+A*9000/(1+P*4%1*12),.67)*du(u,2.8,C*4)*.6+sin(48*u+1420*pe(u,40,8))*ev(u,4.8,.5)*B*2);}"
#define MATH_FUNC_F05_TEXT "func{let q=ag(0x0808,4);let h=sqr(nw(67.1))+sqr(nw(60.2))+rnd(T)*.3;return rh(h,6500,.6)*ev(ag(0x7777^d,4),1+A*6,6)*C+rh(rnd(T),1500,.5)*ev(q,3.5,2)+sin(68*q+1250*pe(q,33,6))*ev(q,5,2)*B*4;}"
#define MATH_FUNC_F06_TEXT "func{let r=n-36+sx(\"083a\",P/4);let m=r+12*hx(0x3333^d,int(P*4));let i=P*4%1;return at(rf(pl(m-.35,.5-i*B*.4)+pl(m+.35,.5+i*B*.4),300+A*6000/(1+i*11),.6)/(1+i)*1.9+sin(nw(r-12))*C)*du(P%1,2.8,3);}"
#define MATH_FUNC_F07_TEXT "func{let i=P*2+d;let g=1-i%1*(.5+B*.5);let q=n-12+sx(\"083a\",P/4);let m=q+sx(\"0c7e0c7j\",i);let o=q+sx(\"0c7e0c7j\",i-1.5);let r=q+sx(\"0c7e0c7j\",i-3);return ((sw(m)+sw(m+.03+C*.3))*g+(sw(o)*(1-(i+.5)%1*.75)+sw(r)*g*.6)*A)*.3;}"
#define MATH_FUNC_F08_TEXT "func{let m=n-36+sx(\"008833a7\",P/2)+12*hx(d,int(P*4));return -(sw(m)+sw(m+12.07+C*.3))*min(P%1*(1+A*3),1)*(1-P*4%1*(.4+B*.5))*.4;}"
#define MATH_FUNC_F09_TEXT "func{let u=P%1;let k=int(T*11025);return sin(25*du(u,2,.333))*ev(u,1+C*2,1)*.8+rnd(T)*ev(P*4%1,1,4)*A*.4+(fix(k*sin(fix(k>>(d&3|2))*.159)&32)/16-1)*ev(u,1,2)*(int(P)&1)*B*.4;}"
#define MATH_FUNC_F10_TEXT "func{let u=P%1;let m=n-36+sx(\"008833a7\",P/2)+12*hx(d,int(P*4));return sin(25*du(u,2,.333))*ev(u,2,1)*C+(sw(m)+sw(m+12.07))*min(u*(1+A*3),1)*(1-P*4%1*.7)*.3+rnd(T)*ev(P*4%1,1,4)*B;}"
#define MATH_FUNC_F11_TEXT "func{let i=P*2;let m=n-12+sx(\"0c0f0j0f8f8k8o8k3f3j3m3qaeahamah\",i)+12*hx(d,int(i));let o=n-12+sx(\"0c0f0j0f8f8k8o8k3f3j3m3qaeahamah\",i-3);return th(rf((cr(sw(m),2+C*6)+cr(sw(o),3)*A)*ev(i%1,1,.5),3000+B*10000,.4)*1.5)*du(P%1,2,2)*.6;}"
#define MATH_FUNC_F12_TEXT "func{let k=int(P/4);let r=n-24+sx(\"083a\",k);let q=cd(k%4==0,1)+12*(d&1);return th(rf(ss(r,.08+B*.3)+sw(r+12+q)+sw(r+12.1+q)+sw(r+19)+sin(nw(r-12))*C,1500+A*9000,.4))*du(P%1,2,2)*.5;}"
#define MATH_FUNC_F13_TEXT "func{let m=n-36+sx(\"083a\",P/4)+12*hx(d,int(P*4));return th(rf(sw(m)+sw(m+12.02),3000*B*ev(P*(256+A*512)%1,1,2)+60,.6)*(1+C*5))*du(P%1,2,2)*.5;}"
#define MATH_FUNC_F14_TEXT "func{let u=P%1;let q=ag(0x0808,4);let z=sin(26*u+960*A*pe(u,28,6));return at(z/(1-z*z*.358)*ev(u,2.5,2)+(rb(rnd(T),1500,.4)+sin(q*75)*B)*ev(q,2,2)*2+rnd(T)*ev(ag(0x2222^d,4),3,4)*C*.5);}"
#define MATH_FUNC_F15_TEXT "func{let u=P%1;let m=n-36+sx(\"083a\",P/4);let z=sin(26*u+480*pe(u,28,6));return at(z/(1-z*z*.358)*ev(u,2.5,2)*C*3+rf(sw(m)+sw(m+12.02),ev(P*(512+d*4)%1,1,2)*1500,.6)*B*du(u,2,A*4));}"
#define MATH_FUNC_F16_TEXT "func{let r=n+sx(\"083a\",P/4);return ks(rnd(T)*(P*3%1<.012),r+sx(\"07c\",int(P*3)+d),.993+A*.0069)*1.5+hm(r-12,2+int(B*6))*ev(P%2,.5,3)*C*.6;}"
#define MATH_FUNC_F17_TEXT "func{let k=P%1;let r=n-12+sx(\"083a\",P/4);return -(pl(r,.04)+pl(r,.96)+pl(r+7,.04)+pl(r+7,.96))*hx(0xD6B5^d,int(P*6))*du(k,1,C)*A*.6+sin(32*du(k,1,.2))*ev(k,1,6)*B;}"
#define MATH_FUNC_F18_TEXT "func{let i=P*2+d;let m=n+24+sx(\"07a5c7a3\",i);let o=n+24+sx(\"07a5c7a3\",i-.74);let q=n-24+sx(\"083a\",P/4);return (sin(nw(m)+cos(nw(m)/96)*.16)+sin(nw(o))*A)*(1-i%1)*.4+fm(q,1,B*.14)*(1-P/4%1)*C*1.9;}"
#define MATH_FUNC_F19_TEXT "func{let k=int(P*4);let m=n-24+sx(\"083a\",P/4);let g=sx(\"64536465\",k+d)+A*2;return rf(sw(m),hz(m)*(2<<g),.75)*ev(P*4%1,1+B*3,2)+at(sin(28*(P%1)+300*pe(P%1,8,4))*2)*ev(P%1,1.5,2)*C;}"
#define MATH_FUNC_F20_TEXT "func{let r=n+sx(\"083a\",P/4);let g=nw(r)%1;let h=nw(r+7)%1;let j=nw(r-36)*16;return ((g<.51)-abs(g-.5)/2+(h<.51)-abs(h-.5)/2-.77)*A*ev(P/4%1,1,1+C*6)+(hx(0xAFD3^d,int(j))-.5)*(1-P%1)*B;}"
/* (v1.2b2) DRUM-F's factory recipes, its FORM 1 .. 16: one formula the kit, its four lanes kick() snare() hat() perc()
 * each on a hex mask of 16 steps (ag: the age since the mask's last step, r steps a beat), A B C D their levels. Written
 * for DRUM-F (its lanes' TUNE DECAY SWEEP do the sound); not compiled as they are: tools/gen_fvm_bank.py packs them
 * (each DRUMF_Dnn_TEXT, in this order) after WAVE's (fvm_bank.c FVM_DRUMF0) */
#define DRUMF_D01_TEXT "func{return kick(ag(0x8888,4))*A+snare(ag(0x0808,4))*B*.7+hat(ag(0x2222,4))*C*.6+perc(ag(0x0104,4))*D*.5;}"   /* HOUSE */
#define DRUMF_D02_TEXT "func{return kick(ag(0x8888,4))*A+snare(ag(0x0080,4))*B*.4+hat(ag(0xAAAA,4))*C*.4+hat(ag(0x2222,4))*C*.3+perc(ag(0x1249,4))*D*.4;}"   /* TECHNO */
#define DRUMF_D03_TEXT "func{return kick(ag(0x8212,4))*A+snare(ag(0x0808,4))*B*.8+hat(ag(0xAAAA,4))*C*.5+perc(ag(0x0441,4))*D*.5;}"   /* ELECTRO */
#define DRUMF_D04_TEXT "func{return kick(ag(0xA020,4))*A+snare(ag(0x0809,4))*B*.8+hat(ag(0xAAAA,4))*C*.5+perc(ag(0x0104,4))*D*.4;}"   /* BREAKS */
#define DRUMF_D05_TEXT "func{return kick(ag(0x8020,4))*A+snare(ag(0x0808,4))*B*.9+hat(ag(0xAAAA,4))*C*.45+perc(ag(0x2004,4))*D*.4;}"   /* DNB */
#define DRUMF_D06_TEXT "func{return kick(ag(0x8420,4))*A+snare(ag(0x0A0F,4))*B*.7+hat(ag(0xBBBB,4))*C*.35+perc(ag(0x0110,4))*D*.5;}"   /* JUNGLE */
#define DRUMF_D07_TEXT "func{return kick(ag(0x8020,4))*A+snare(ag(0x0080,4))*B*.9+hat(ag(0xAAAA,4))*C*.45+perc(ag(0x0808,4))*D*.35;}"   /* HALFTIME */
#define DRUMF_D08_TEXT "func{return kick(ag(0x9292,4))*A+snare(ag(0x0808,4))*B*.7+hat(ag(0x5555,4))*C*.35+perc(ag(0x0020,4))*D*.5;}"   /* FOOTWORK */
#define DRUMF_D09_TEXT "func{return kick(ag(0x8888,4))*A+snare(ag(0x0080,4))*B*.6+hat(ag(0x2222,4))*C*.5+perc(ag(0x1010,4))*D*.5;}"   /* STEPPERS */
#define DRUMF_D10_TEXT "func{return kick(ag(0x8402,4))*A+snare(ag(0x0080,4))*B*.9+hat(ag(0xFFFF,8))*C*.3+hat(ag(0x0C00,16))*C*.3+perc(ag(0x0101,4))*D*.4;}"   /* TRAP */
#define DRUMF_D11_TEXT "func{return kick(ag(0x8A21,4))*A+snare(ag(0x0864,4))*B*.7+hat(ag(0xD6B5,4))*C*.4+perc(ag(0x2492,6))*D*.5;}"   /* BROKEN */
#define DRUMF_D12_TEXT "func{return kick(ag(0x8800,4))*A+snare(ag(0x0A0A,8))*B*.6+hat(ag(0xF0F0,16))*C*.3+perc(ag(0x8421,8))*D*.5;}"   /* GLITCH */
#define DRUMF_D13_TEXT "func{return kick(ag(0x8888,4))*A+snare(ag(0x0808^hx(0x0F,int(P/4)%4)*0x0102,4))*B*.7+hat(ag(0x6DB6,4))*C*.4+perc(ag(0x0402,4))*D*.4;}"   /* SHIFT */
#define DRUMF_D14_TEXT "func{return kick(ag(0x8888,4))*A+snare(ag(0x0080,4))*B*.6+hat(ag(0x2222,4))*C*.4+perc(ag(0x9249,4))*D*.6;}"   /* POLY 3:4 */
#define DRUMF_D15_TEXT "func{return kick(ag(0x8080,4))*A+snare(ag(0x0808,4))*B*.6+hat(ag(0xAAAA,4))*C*.35+perc(ag(0x8421,4))*D*.6;}"   /* POLY 5:8 */
#define DRUMF_D16_TEXT "func{return kick(ag(0x8000,4))*A*.8+hat(ag(0x0808,4))*C*.3+perc(ag(0x8410,2))*D*.5+snare(ag(0x0001,4))*B*.3;}"   /* PULSE */
/* (v1.1b2, flash) the recipes above are not compiled as they are: tools/gen_fvm_bank.py packs their texts (each
 * MATH_FUNC_*_TEXT, in this order: FORM 1 ..) by pairs with the factory formulas (fvm_bank.c, FVM_NRECIPE of them after
 * BANK's); func_form_text unpacks one into the main loop's fvm_tx (as BANK's), 2.1 KB of the image back */
#define FUNC_NFORM (2u+FVM_NRECIPE)              /* CUSTOM, 1 .. 20 (v1.2: by number); BANK last */
/* (funcbank, the owner: "the formulas of the first FUNC, the ones that made chords with the harmony") BANK: FORM 3's
 * formula bank (fvm_bank.c FB_*, curated: in families, each in tune with the chord and at its level) as a recipe: its
 * knobs FORM A, FORM B (by name), MORPH (A to B, equal power), DEF (the formula's A); w w3 w5 the chord's root, third
 * and fifth from SCL > HARMONY (its LENGTH the chords' changes), else the key's (the part's SCALE): funcplay.c
 * func_bank_run. A in the part's program (math_poll), B in its second (wave_prg_b: a part is one engine at a time) */
#define FUNC_BANK (FUNC_NFORM-1u)
/* N_FUNC_FORM: core.h PNE (v1.1b7) */
/* N_FUNC_RUN: core.h PNE (v1.1b7) */
_Static_assert(FUNC_NFORM==22u,"FUNC: a name for every FORM (N_FUNC_FORM's 22)");
static const engine_t ENG_FUNC;                         /* (BYTE 0.17) below: FUNC, an engine of its own */
static const engine_t ENG_DRUMF;                        /* (v1.2b2) below: DRUM-F, FUNC's machine for drums */
/* (BYTE 0.17) a part plays FUNC: the FUNC engine (its WAVE always FUNC; a MATH WAVE FUNC, a store's or the editor's, is
 * moved to it by the next math_poll: engines.c math_poll_ws). One compare: the RAM code's callers (seq.c, voice.c) */
static inline __attribute__((always_inline)) int func_on(const track_t*t){return ENG_FN(t->eng_req);}   /* (v1.2b2: DRUM-F too) */
static uint32_t func_clock_begin,func_clock_end;
static uint8_t func_song_mask;
/* (BYTE 0.16, the owner: "that PLAY starts the formula: set it explicitly; by default a key sounds it") RUN: NOTE (the
 * key pressed sounds it, at its pitch; the default), PLAY (the transport's: its voice and clock, as SONG was), FREE (it
 * runs on its own: a voice always, its own clock, at the root) */
static inline int func_song(const track_t*t){return func_on(t)&&t->p[P_E0]==5;}
static inline int func_free(const track_t*t){return func_on(t)&&t->p[P_E0]==6;}
/* (BYTE 0.16, the owner: "the whole formula is never heard") the formula's clock: the transport's in PLAY and NOTE
 * while the song plays (the key its pitch and gate, the formula where the song is: a 1/16 step a sixteenth of it, in
 * place); stopped, NOTE from the key, FREE its own */
#define func_bar(t) (song.playing&&!func_free(t))
static int math_is_func(const char*s){while(*s&&(uint8_t)*s<=32u)s++;return s[0]=='f'&&s[1]=='u'&&s[2]=='n'&&s[3]=='c';}
/* FORM f's recipe (1 .. FUNC_BANK - 1), unpacked into fvm_tx (the main loop's buffer, one at a time: a caller takes it
 * before the next); 0 none (CUSTOM, BANK) */
static const char *func_form_text(int32_t f){if(f<1||f>=(int)FUNC_BANK)return 0;fvm_bank_to(FVM_RECIPE0+(uint32_t)f-1u,fvm_tx);return fvm_tx;}
#define MATH_FUNC_DEFAULT func_form_text(1)      /* (the host tests' names) */
#define MATH_FUNC_BEAT func_form_text(2)
/* (funcbank) BANK's formula k (0 A, 1 B) of part t, into o (256 B); its number */
/* (v1.2 FUSE) its FORM A, B: one palette, 1 .. 20 the recipes, 21 .. 65 the bank's formulas (FB_N) */
#define FU_NP (FVM_NRECIPE+FB_N)
_Static_assert(FU_NP==65u,"FUSE: 65 picks (params.c param_format F_STEPS: no STEP)");
static uint32_t func_bank_f(const track_t*t,uint32_t k){return (uint32_t)clamp(t->p[P_E2+k],1,FU_NP);}
static void func_bank_text(const track_t*t,uint32_t k,char*o){uint32_t f=func_bank_f(t,k);fvm_bank_to(f>FVM_NRECIPE?2u*FVM_NBYTE+f-FVM_NRECIPE-1u:FVM_RECIPE0+f-1u,o);}
/* (v1.2b2) DRUM-F's FORM f's recipe (1 .. 16), unpacked into fvm_tx as FUNC's; 0 none (CUSTOM: the part's own text) */
static const char *drumf_text(int32_t f){if(f<1||f>(int)FVM_NDRUMF)return 0;fvm_bank_to(FVM_DRUMF0+(uint32_t)f-1u,fvm_tx);return fvm_tx;}
static const char *math_func_text(const track_t*t,const char*custom){
    if(t->eng_req==ENGI_DRUMF){const char*d=drumf_text(t->p[P_E7]);return d?d:math_is_func(custom)?custom:drumf_text(1);}
    const char*s=func_form_text(t->p[P_E7]);
    if(t->p[P_E7]==(int)FUNC_BANK){func_bank_text(t,0,fvm_tx);return fvm_tx;}   /* (funcbank: A's; the main loop's buffer) */
    return s?s:math_is_func(custom)?custom:func_form_text(1);}
/* (funcplay, the owner: "FUNC to play, not to listen to") FUNC played live (funcplay.c): its SECTION (GROOVE as written,
 * INTRO BUILD DROP BREAK: at the next bar line), a FILL held (ROLL STUTTER REVERSE DOUBLE: from the next 1/16 to the 1/16
 * after the key is let go), the mutations (NOTES RHYTHM SWAP FREEZE), the parts muted (bit 0 the drums, 1 the notes,
 * 2 layer B), the root's degree; what the panel and the render read. The keys (seq.c key_on) and GEN (func_gen_set) write
 * it; the pool's (zeroed: GROOVE, nothing held) */
enum { FS_GROOVE, FS_INTRO, FS_BUILD, FS_DROP, FS_BREAK };
enum { FF_ROLL = 1, FF_STUT, FF_REV, FF_DBL };
enum { FM_NOTES = 1, FM_RHYTHM = 2, FM_SWAP = 4, FM_FREEZE = 8 };
typedef struct {
    uint8_t sec, sreq, dreq, fill, fkey, mut, mute;   /* (sreq dreq: + 1, 0 none; these and semi gden: live) */
    int8_t semi, gden, dsemi, cut;      /* the root's semitones, GEN's density, the semitones asked, the block's CUT move */
    uint8_t deg, mkey, mreq, mpf;       /* (momentary MUTATE) the mutations' keys held, pressed (not yet on), pending
                                         * (1 on at ms, 2 off at mr); mut: those playing */
    uint32_t qbar, sbar, fs, fe, frz, lastP;   /* bars, Q16 beats: the asked's line, the section's first, the fill's
                                         * start and end (0 open), the bar frozen; the last P */
    uint32_t ms, me, mr;                /* (momentary MUTATE) on at, held at least until, off at (Q16 beats) */
    uint32_t act;                       /* (func-rate) A's RATE + 3, B's << 3, B OCT + 2 << 6 as playing (fp_kp's: at
                                         * the bar playing, OCT at once), each xor its middle: 0 as written; (v1.1b12
                                         * speed) SPEED's 8 bits << 9, as the RATEs (was a uint16_t and its padding) */
    int32_t bty;                        /* (func-rate) B TONE's pole */
} fp_t;
static fp_t fp_st[NTRK] __attribute__((section(".pool")));
/* (funcmotion, the owner: "FUNC to move its stereo and its timbre by the formula") the matrix's FN HIT FN NOTE FN BAR
 * (mod.c MS_FNHIT ..): a FUNC part's formula as sources, from what it plays (lofi_func_render, fn_track: its latest
 * voice, a block late): HIT its onsets (1 at each, decaying ~0.1 s), NOTE how high it plays (its zero crossings, smoothed), BAR its
 * time's place in four bars (bipolar, a triangle); side: L or R at each onset, by its 1/16 (the same each time round). Any other part's: 0 */
typedef struct { int16_t v[3], slow, line; uint8_t side, rsv; } fn_sg_t;
#define FN_SRC0 29u                                     /* (mod.c MS_FNHIT: checked there) */
static int fn_read(const track_t *t)                    /* a MOD slot of t reads FN HIT NOTE BAR */
{
    uint32_t k, r = 0;
    for (k = 0; k < 12u; k += 3u) r |= (uint32_t)t->p[P_M1SRC + k] - FN_SRC0 < 3u;
    return (int)r;
}   /* (line: NOTE's own, slowly) */
static fn_sg_t fn_sg[NTRK] __attribute__((section(".pool")));
/* (funcplay) a FUNC part's LAYERS' BLEND (0 A .. 64 both .. 127 B) and KEYS (0 ON), the project's 'F' 'P'; (funcmotion)
 * its MOTION: STEREO MOVE TIMBRE COLOR (FUNC_PX; mod.c func_mod), the project's 'F' 'M' (none: 0, as before); (func-rate)
 * its RATE (-3 .. 3: 1/4X .. 1X .. 4X) and layer B's LEVEL (dB) TONE (a tilt) OCT RATE, the project's 'F' 'X' (none,
 * all 0: as before) */
enum { FK_RATE = 6, FK_BLEV, FK_BTONE, FK_BOCT, FK_BRATE, FK_SPEED, FK_N };   /* (v1.1b12 speed) SPEED: the time's free
                                                         * factor on RATE's (spd_q16), the project's 'F' 'S' */
static int16_t fp_kp[NTRK][FK_N] __attribute__((section(".pool")));
/* (v1.2b2) DRUM-F: the lanes a step's or a pad's note hit (voice.c trk_note_on, funcplay.c func_apply), for the next
 * block; there its P + 1 (funcplay.c func_run) */
static uint8_t df_req[NTRK] __attribute__((section(".pool")));   /* the lanes a step or a pad hit, for the next block */
static uint32_t df_hit[NTRK][4] __attribute__((section(".pool")));   /* .. its P + 1 there */

static int32_t spd_of(const track_t *t) { return fp_kp[(uint32_t)(t - trk) % NTRK][FK_SPEED]; }   /* (v1.1b12 speed: MATH's
                                                         * too, the part's whatever its engine; ui.c apply_preset_to 1X) */
typedef struct { fvm_prog_t p; uint8_t tr, form; } fpb_t;   /* layer B's program: two parts at once (the pool's room) */
static fpb_t fp_b[2] __attribute__((section(".pool")));
static fvm_ins_t fp_bins[2][FVM_MAXINS] __attribute__((section(".pool")));
static uint32_t func_run(track_t*t,voice_t*v,const fvm_prog_t*pa,fvm_env_t*en,uint32_t n,uint32_t*Y,uint32_t*W,uint32_t*P);
static void func_bank_run(track_t*t,voice_t*v,const fvm_prog_t*pa,const fvm_env_t*en,uint32_t n,uint32_t*Y);
static uint32_t func_form(const track_t*t);
/* (v1.1b12 funclib) a library program's voice (fvm_lib.c): its 16 state words and the part's line in the part's COMB
 * line (voice.c comb_buf, 4-aligned: 8 voices x 64 B, then FL_LINE samples) while its FILTER's COMB and METAL (and
 * HIVE) leave the line (voice.c wf_line_busy; else its stateful calls silent, the line taken back zeroed); the rate (the
 * voice's: 22 kHz, vh_always); sx() sq()'s text, the one it was compiled from (else a rest, until it is again) */
static int16_t comb_buf[NTRK][1024] __attribute__((section(".pool")));   /* (voice.c's, COMB_LEN) */
static char lyr_txt[NTRK][256] __attribute__((section(".pool")));      /* (math_text.c's, LYR_LEN) */
static uint8_t lyr_gen[NTRK];
static int wf_line_busy(uint32_t tr);
#define FL_LBYTES (FL_ST * 4u * NVOICE + FL_LINE * 2u)
static int32_t *func_lbase(uint32_t tr) { return (int32_t *)(((uintptr_t)comb_buf[tr % NTRK] + 3u) & ~(uintptr_t)3u); }
_Static_assert(FL_LBYTES + 2u <= sizeof comb_buf[0], "funclib: the voices' state and the line in the COMB line");
static __attribute__((noinline)) void func_lenv(const track_t*t,const voice_t*v,const fvm_prog_t*p,fvm_env_t*en)
{
    uint32_t tr=(uint32_t)(t-trk)%NTRK,vi=(uint32_t)(v-t->v)%NVOICE;
    int32_t*b=func_lbase(tr);
    en->sh=VH_SH();en->txt=p->func&2u?(const char*)p->pool:p->tgen==lyr_gen[tr]?lyr_txt[tr]:0;en->ls=0;en->line=0;   /* (v1.2:
                                                         * sx sq's strings in the pool, a recipe's too) */
    if(wf_line_busy(tr)){fn_sg[tr].rsv=0;return;}       /* (rsv: the line the library's, zeroed) */
    if(!v->s[2]){                                       /* (a voice's first block, a note's or a new program's: its words
                                                         * from zero; the part's first voice (none older playing): the line too) */
        uint32_t k,old=0;
        for(k=0;k<NVOICE;k++)old|=t->v[k].active&&t->v[k].s[2];
        if(!old)fn_sg[tr].rsv=0;
        else memset(b+vi*FL_ST,0,FL_ST*4u);
    }
    if(!fn_sg[tr].rsv){memset(b,0,FL_LBYTES);fn_sg[tr].rsv=1;}   /* (taken back: from zero) */
    en->ls=b+vi*FL_ST;en->line=(int16_t*)(void*)(b+FL_ST*NVOICE);
}
/* layer A's block: BANK's (its two formulas, the chord) or the recipe's */
static void func_arun(track_t*t,voice_t*v,const fvm_prog_t*pa,fvm_env_t*en,uint32_t n,uint32_t*Y)
{
    if(pa->lib&31u)func_lenv(t,v,pa,en);
    if(func_form(t)==FUNC_BANK)func_bank_run(t,v,pa,en,n,Y);
    else lofi_run(pa,en,&lofi_work[MC_CPU()&1u],n,Y);
}
static int func_live(const track_t*t);
static uint32_t math_music_cost(const track_t*t){
    if(t->p[P_E1]!=RW_FUNC)return 2u;
    const fvm_prog_t*p=lofi_slot((uint32_t)(t-trk)%NTRK);uint32_t cost=2;
    for(uint32_t k=0;k<p->n;k++)if(p->ins[k].op==FO_MUSIC)cost+=p->ins[k].k==1u?4u:1u;
    return cost;
}
/* (BYTE punchfx) FUNC's P through the white punch-ins (formula_perf.c pt_beat_x): the block's ends, the samples between
 * on the line joining them (a block is ~1.5 ms, the punch-ins' windows a 1/32 at least); a window's edge inside it
 * (the two ends further apart than twice the time's own run): each sample */
static __attribute__((noinline)) void pt_beat_blk(uint32_t *P, uint32_t n, uint32_t song_p)
{
    uint32_t a = pt_beat_x(P[0], song_p), z = pt_beat_x(P[n - 1u], song_p), i;
    int32_t d = (int32_t)(z - a), s = (int32_t)(P[n - 1u] - P[0]);
    if (n > 1u && d <= 2 * s + 2 && d >= -2 * s - 2) {
        int32_t k = d * 256 / (int32_t)(n - 1u);
        for (i = 0; i < n; i++)
            P[i] = (a + (uint32_t)((k * (int32_t)i) >> 8)) & 0x7fffffffu;
    } else
        for (i = 0; i < n; i++)
            P[i] = pt_beat_x(P[i], song_p) & 0x7fffffffu;
}
/* (funcmotion) the block's sources of FUNC part g (mod.c fn_sg) from its formula's n samples Y (every other: its peak
 * within a bit, its zero crossings) and its time p0. Once a block, the latest voice's: no cost a sample */
static __attribute__((noinline)) void fn_track(fn_sg_t*g,const uint32_t*Y,uint32_t n,uint32_t p0)
{
    uint32_t i,zc=0;
    int32_t pk=0,pr=0,z,s=g->slow;
    for(i=0;i<n;i+=2u){int32_t y=(int32_t)Y[i]>>1;pk|=y^y>>31;zc+=(uint32_t)(y^pr)>>31;pr=y;}
    pk=pk>32767?32767:pk;
    z=(int32_t)(zc*131068u/n);
    if(pk-s>(s>>1)+1500&&g->v[0]<12000){g->v[0]=32767;g->side=(uint8_t)(fvm_hash(p0>>14)&1u);}   /* an onset: well over its slow level */
    else g->v[0]=(int16_t)(g->v[0]-(g->v[0]>>7));
    g->slow=(int16_t)(s+((pk-s)>>4));
    g->v[1]=(int16_t)(g->v[1]+(((z>32767?32767:z)-g->v[1])>>3));
    g->line=(int16_t)(g->line+((g->v[1]-g->line)>>8));
    p0=p0>>4&0xFFFFu;                                   /* (four bars: 2^20) */
    g->v[2]=(int16_t)((int32_t)(p0<32768u?p0:65535u-p0)*2-32767);
}
/* (funcmotion) COLOR c (1 .. 127) on x: up to ~9 times into a triangle's fold; past 64 its low bits dropped too */
static inline int32_t fn_color(int32_t x,int32_t c)    /* (func-smooth: c Q8, 0 .. 127 << 8; 0 x as it is) */
{
    uint32_t u=(uint32_t)((x*(4096+c)>>12)+32768)&0x1FFFFu;
    int32_t y=u<65536u?(int32_t)u-32768:98304-(int32_t)u;
    return c>64*256?y&-(1<<((c-64*256)>>10)):y;
}
/* .. on the block's formula, in place; (func-smooth, the owner: "it clicks while I morph") from c0 (the block before's)
 * to c a sample at a time, never a step at the block's edge */
static __attribute__((noinline)) void fn_color_blk(uint32_t*Y,uint32_t n,int32_t c0,int32_t c)
{
    int32_t dc=(c-c0)/(int32_t)n;
    for(uint32_t i=0;i+1u<n;i++){c0+=dc;Y[i]=(uint32_t)(fn_color((int32_t)Y[i]>>1,c0)*2);}   /* (the fold wraps: no clamp first) */
    Y[n-1u]=(uint32_t)(fn_color((int32_t)Y[n-1u]>>1,c)*2);
}
/* (func-smooth) knob k's 0 .. 1 (Q16) as the formula reads it, voice v's: at the note's start (st) as it is, then each
 * block a sixteenth of the way (~23 ms): a knob turned (or moved by TIMBRE, the matrix) never steps the formula. Its
 * state in s[0] s[1] (two a word, halved: 0 .. 32768); still, exactly the knob's */
static __attribute__((noinline)) uint32_t fn_knob(voice_t*v,uint32_t k,uint32_t a,int st)
{
    uint32_t*w=(uint32_t*)&v->s[k>>1],h=(k&1u)*16u,x=*w>>h&0xFFFFu,y=a>>1;
    int32_t d=(int32_t)y-(int32_t)x;
    x=st||(d>>4)==0?y:x+(uint32_t)(d>>4);
    *w=(*w&~(0xFFFFu<<h))|x<<h;
    return x==y?a:x<<1;
}
/* (func-rate) P (Q16 beats) times RATE r (0 .. 6: 1/4 1/2 2/3 1 3/2 2 4), exactly: on the grid, never drifting */
static __attribute__((noinline)) void fn_rate(const uint32_t*P,uint32_t*D,uint32_t n,uint32_t r)
{
    for(uint32_t i=0;i<n;i++){
        uint32_t x=P[i];
        x=r==0?x>>2:r==1?x>>1:r==2?(x<<1)/3u:r==4?x+(x>>1):r==5?x<<1:r==6?x<<2:x;
        D[i]=x&0x7fffffffu;
    }
}
/* (v1.1b12 speed) FUNC's SPEED on its time P, act's (fp_t: 8 bits << 9; 0 none): the beat's, its sections, fills and
 * RATEs on it, off the grid; t, the seconds, the pitch as they are. In the flash (the render calls it, as fn_rate) */
static __attribute__((noinline)) void fn_speed(uint32_t*P,uint32_t n,uint32_t act)   /* (and act's RATE: a part not
                                                         * live; func_run's without it) */
{
    uint32_t sp=spd_q16((int8_t)(act>>9));
    if(act>>9&255u)for(uint32_t i=0;i<n;i++)P[i]=(uint32_t)(umul64(P[i],sp)>>16)&0x7fffffffu;
    if(act&7u)fn_rate(P,P,n,(act&7u)^3u);
}
static uint32_t scale_mask(const track_t *t);          /* (seq.c) */
static int32_t func_key(const track_t *t);            /* (funcplay.c) */
static uint32_t func_form(const track_t*t);
static uint32_t func_lv(uint32_t f);
/* (func-scale) the music calls onto part t's SCALE (fvm_music.c fu_scale): none for MAJ CHR (the recipes as written)
 * and CUSTOM; the scale's seven degrees (one of fewer notes spread over them) */
static __attribute__((noinline)) void func_scl(const track_t*t,fvm_env_t*en)
{
    uint32_t m=scale_mask(t)&0xFFFu,S[12],c=0,j,x=0;
    if(m==0xAB5u||m==0xFFFu||t->p[P_E7]<1||t->p[P_E7]>=(int)FUNC_NFORM){en->u[FU_SCL]=0;return;}
    for(j=0;j<12u;j++)if(m>>j&1u)S[c++]=j;
    for(j=0;j<7u;j++)x|=S[(j*c+3u)/7u]<<4u*j;
    en->u[FU_SCL]=1u<<16|m|(uint32_t)(t->p[P_ROOT]%12)<<12;en->u[FU_SCT]=x;
}
static __attribute__((noinline)) void lofi_func_render(track_t*t,voice_t*v,int32_t*out,uint32_t n,const vmod_t*m,uint32_t inc,const tsvf_t*flt)
{
    uint32_t T[LOFI_N],W[LOFI_N],S[LOFI_N],P[LOFI_N],Y[LOFI_N],q=(uint32_t)v->s[2],ph=v->ph[0],rate;
    const fvm_prog_t*p=lofi_slot((uint32_t)(t-trk));
    fvm_env_t en={{T,W,S,0,0},{0},&v->s[6]};xm_env(&en,p);
    for(uint32_t k=func_form(t)==FUNC_BANK?2u:0u;k<4;k++){uint32_t a=(uint32_t)clamp(t->p[P_E2+k],0,127);en.u[FU_A+k]=a*2u;en.u[FU_AF+k]=fn_knob(v,k,a*65536u/127u,!q);}   /*
                                                         * (funcbank: FORM A B picks, no glide) */
    en.u[FU_NOTE]=(uint32_t)clamp((int32_t)v->note+(t->pfx_pit+pt_vp[(uint32_t)(t-trk)%NTRK]-pt_wob)/16,0,127);   /* (BYTE
                                                         * punchfx) OCT- / OCT+ and CAOS MAX's throw on n too: its notes
                                                         * are n's, not the voice's pitch (WOBBLE: in w, and P swayed) */
    if(t->p[P_E7]>=1&&t->p[P_E7]<(int)FUNC_BANK)en.u[FU_NOTE]=(uint32_t)clamp((int32_t)en.u[FU_NOTE]+func_key(t),0,127);   /* (v1.2) a recipe
                                                         * on the SCALE key (FUSE: func_bank_chord) */
    en.u[FU_VEL]=v->vel;en.u[FU_HZ]=(uint32_t)(((uint64_t)inc*FS)>>16);
    en.u[FU_BEAT]=lofi_sync(&rate)*8u;en.u[FU_STEP]=t->seq_idx;
    en.u[FU_BPS]=(uint32_t)FS*60u/(uint32_t)clamp(song.g[G_BPM],20,300);en.arr[FA_BEAT]=P;func_scl(t,&en);
    if(n>LOFI_N)n=LOFI_N;
    if(!n)return;
    uint32_t pos,step,rem,carry=0,den,sh=VH_SH(),sd=(uint32_t)FS;
    if(func_bar(t)){pos=func_clock_begin;den=n;step=(func_clock_end-pos)/den;rem=(func_clock_end-pos)%den;}
    else {uint64_t ticks=(uint64_t)q<<16;den=en.u[FU_BPS];pos=(uint32_t)(ticks/den);carry=(uint32_t)(ticks%den);step=(65536u<<sh)/den;rem=(65536u<<sh)%den;}
    /* Exact integer interpolation: no 64-bit division in the sample loop. (BYTE 0.16) Nor S's (the seconds, Q16): once a
     * block, then stepped; at half the rate (VH_SH: MATH always at 22 kHz) each sample two of t, its time whole */
    uint64_t s0=(uint64_t)q*65536u;uint32_t sv=(uint32_t)(s0/sd),sr=(uint32_t)(s0%sd),ss=(65536u<<sh)/sd,srm=(65536u<<sh)%sd;
    for(uint32_t i=0;i<n;i++){T[i]=q+(i<<sh);W[i]=ph>>16;S[i]=sv;sv+=ss;sr+=srm;if(sr>=sd){sr-=sd;sv++;}ph+=inc;P[i]=pos&0x7fffffffu;pos+=step;carry+=rem;while(carry>=den){carry-=den;pos++;}}
    if(pt_ops&PT_BEAT_OPS)pt_beat_blk(P,n,func_bar(t)); /* (BYTE punchfx) the white punch-ins on FUNC's time: its P (a
                                                         * LOOP's only on the song's: FREE, stopped, its own clock) */
    int32_t lv=(int32_t)func_lv(func_form(t));          /* (func-level) the FORM's level, before the knee (with B: the
                                                         * louder one's, func_run) */
    if(func_live(t))lv=(int32_t)func_run(t,v,p,&en,n,Y,W,P);   /* (funcplay) its sections, fills, groove, layer B */
    else{fn_speed(P,n,fp_st[(uint32_t)(t-trk)%NTRK].act);func_arun(t,v,p,&en,n,Y);}   /* (func-rate) A's RATE as playing;
                                                         * (v1.1b12 speed) its SPEED */
    int32_t y1=v->s[4],y2=v->s[5],kd=8192-(t->p[P_FRES]>50?t->p[P_FRES]:50)*7600/127;
    uint32_t tr=(uint32_t)(t-trk)%NTRK;
    fn_sg_t*g=&fn_sg[tr];const int16_t*k=fp_kp[tr];
    int32_t c=k[5]|k[4]?clamp(k[5]+(k[4]*(g->v[2]+g->v[0]-16384)>>16),1,127)<<8:0,c0=q?(int32_t)v->ph[2]:c;   /* (funcmotion)
                                                         * COLOR, TIMBRE's sway (Q8; func-smooth: from the block before's) */
    if(v==&t->v[t->m_vi%NVOICE]&&(k[2]|k[4]||fn_read(t)))fn_track(g,Y,n,P[0]);   /* (funcmotion) the sources: its latest
                                                         * voice's, when MOTION or a slot reads them (else no work) */
    if(c|c0)fn_color_blk(Y,n,c0,c);
    v->ph[2]=(uint32_t)c;
    for(uint32_t i=0;i<n;i++){int32_t sample=fvm_sample(FT_FIX,Y[i])*lv>>7;out[i]+=voice_amp(soft_knee(svf_mode(flt,sample>>1,&y1,&y2,ft_voice(t->p),kd),16000)<<1,m,i);}
    v->s[2]=(int32_t)(q+(n<<sh));v->ph[0]=ph;v->s[4]=y1;v->s[5]=y2;
}

/* (func-tame) FUNC's A B C D by FORM: their names on the cards, the matrix, the editor (all through lofi_desc), and a
 * line each in the header while one turns (ui_input.c knob_hint, MENU > DISPLAY > HELP). CUSTOM (and a LOOP past the
 * recipes', as math_func_text) the program's own A B C D. Flash only; the stored values the same (0 .. 127). (funcmotion,
 * flash) their names alone in flash, each part's four cards made from them (fk_d: its form's, the same whoever asks,
 * the audio's matrix or the panel; 0 .. 127, at 64 32 16 0) */
/* (func-rate, flash) one string each, four a FORM ("" SEED / its tip): func_kn func_tip walk them */
static const char FUNC_KN_S[]="A\0""B\0""C\0""D\0"
    "KICK\0""BODY\0""HATS\0""\0"
    "ENV\0""PWM\0""SUB\0""\0"
    "VIB\0""DECAY\0""BITS\0""\0"
    "ENV\0""KICK\0""PUMP\0""\0"
    "DECAY\0""BODY\0""HATS\0""\0"
    "ENV\0""PWM\0""SUB\0""\0"
    "ECHO\0""DECAY\0""DETUNE\0""\0"
    "SWELL\0""DECAY\0""DETUNE\0""\0"
    "HATS\0""SNARE\0""KICK\0""\0"
    "SWELL\0""HATS\0""KICK\0""\0"
    "ECHO\0""CUTOFF\0""CRUSH\0""\0"
    "CUTOFF\0""DETUNE\0""SUB\0""\0"
    "RATE\0""BUZZ\0""DRIVE\0""\0"
    "KICK\0""SNARE\0""HATS\0""\0"
    "PUMP\0""BASS\0""KICK\0""\0"
    "DECAY\0""TONE\0""LOW\0""\0"
    "CHORD\0""KICK\0""SWELL\0""\0"
    "ECHO\0""FM\0""BASS\0""\0"
    "BRIGHT\0""DECAY\0""KICK\0""\0"
    "CHORD\0""BASS\0""DECAY\0""\0"
    "A\0""B\0""MORPH\0""DEF\0";
#define FUNC_TIPS_S_TEXT "CONTROL A, 0 TO 1\0""CONTROL B, 0 TO 1\0""CONTROL C, 0 TO 1\0""CONTROL D, 0 TO 1\0" \
    "THUD .. ZAP\0""SNARE NOISE .. TONE\0""HAT LEVEL\0""FLIPS HAT STEPS\0" \
    "FILTER ENV, DARK..OPEN\0""PULSE LAYER\0""HALF-SINE SUB\0""XOR WAVE FAMILY\0" \
    "VIBRATO DEPTH\0""STACCATO .. HELD\0""UPPER OCTAVE BITS\0""WHICH 8THS PLAY\0" \
    "BASS FILTER ENV\0""KICK LEVEL\0""SIDECHAIN DEPTH\0""XOR WAVE FAMILY\0" \
    "HAT TICK .. OPEN\0""SNARE TONE\0""HAT LEVEL\0""HAT PATTERN\0" \
    "FILTER ENVELOPE\0""PWM SWEEP DEPTH\0""SUB LEVEL\0""OCTAVE JUMPS\0" \
    "DOTTED 8TH TAPS\0""PLUCK .. SUSTAINED\0""UNISON .. WIDE\0""ROTATES THE ARP\0" \
    "PUMPING .. INSTANT\0""LEGATO .. CHOPPY\0""OCTAVE SAW SPREAD\0""OCTAVE JUMPS\0" \
    "HAT LEVEL\0""SNARE LEVEL\0""KICK LENGTH\0""GLITCH COLOUR\0" \
    "BASS SWELL SPEED\0""HAT LEVEL\0""KICK LEVEL\0""BASS OCTAVE JUMPS\0" \
    "ECHO TAP LEVEL\0""FILTER CUTOFF\0""2 TO 8 LEVELS\0""OCTAVE JUMPS\0" \
    "FILTER CUTOFF\0""TIGHT .. WIDE\0""SUB LEVEL\0""VOICING\0" \
    "FORMANT PITCH\0""BUZZ DEPTH\0""SATURATION\0""OCTAVE JUMPS\0" \
    "KICK PITCH DROP\0""SNARE TONE\0""HAT LEVEL\0""HAT PATTERN\0" \
    "NONE .. DEEP\0""BASS LEVEL\0""KICK LEVEL\0""BUZZ RATE\0" \
    "SHORT .. RINGING\0""LOW STRING HARMONICS\0""LOW STRING LEVEL\0""PLUCK ORDER\0" \
    "CHORD LEVEL\0""KICK LEVEL\0""FLAT .. SLOW SWELL\0""GATE PATTERN\0" \
    "ECHO TAP LEVEL\0""SINE .. GROWL\0""BASS LEVEL\0""ROTATES THE LEAD\0" \
    "HARMONIC COUNT\0""DECAY PER 16TH\0""KICK LEVEL\0""HARMONIC STEPS\0" \
    "CHORD LEVEL\0""BASS LEVEL\0""DECAY OVER THE BAR\0""BASS WAVE MASK\0" \
    "1-20 RECIPE, 21-65 TONE\0""1-20 RECIPE, 21-65 TONE\0""A .. B\0""THE TONES' A\0"
#include "text_z.h"
static const char *fk_walk(const char*s,uint32_t n){while(n--)while(*s++){}return s;}
static const char *func_kn(uint32_t f,uint32_t k){const char*s=fk_walk(FUNC_KN_S,(f%FUNC_NFORM)*4u+(k&3u));return *s?s:"SEED";}
static const char *func_tip(uint32_t f,uint32_t k){const char*s=fk_walk(FUNC_TIPS_S,(f%FUNC_NFORM)*4u+(k&3u));return *s?s:"PICKS NOTES + RHYTHM";}
static uint32_t func_form(const track_t*t){return t->eng_req!=ENGI_DRUMF&&t->p[P_E7]>=1&&t->p[P_E7]<(int)FUNC_NFORM?(uint32_t)t->p[P_E7]:0u;}   /* (DRUM-F:
                                                         * none of FUNC's: its level as written, its own recipes, knobs) */
/* (func-level) each FORM's level (128 as written), measured: the recipes' loudness (K-weighted, 8 bars at their
 * preset, MOTION on) within 1.5 dB of the twenty's median (v1.2); on the formula's samples (lofi_func_render), layer B's at its own (func_brel) */
static const uint8_t FUNC_LV[FUNC_NFORM]={128,201,93,182,65,255,76,89,221,174,116,100,91,64,255,82,105,153,62,172,140,128};   /*
                                                         * (funcbank: BANK's each formula's own, FB_LV) */
static uint32_t func_lv(uint32_t f){return FUNC_LV[f%FUNC_NFORM];}
static uint32_t fu_lv(uint32_t f){return f>FVM_NRECIPE?FB_LV[(f-FVM_NRECIPE-1u)%FB_N]:func_lv(f);}   /* (FUSE) a pick's level */
/* layer B's BLEND gain g (funcplay.c func_run): its FORM's level over L (the louder layer's, applied after), B GAIN's
 * dB on it; 0 .. 65535 */
static uint32_t func_brel(const track_t*t,uint32_t fb,uint32_t g,uint32_t L)
{
    static const uint16_t DB6[6]={2048,2299,2580,2896,3251,3649};   /* 2^(r/6), Q11 */
    uint32_t d=(uint32_t)(fp_kp[(uint32_t)(t-trk)%NTRK][FK_BLEV]+18);   /* (its dB + 18: 1 .. 3 octaves down, 1 up) */
    uint32_t x=g*func_lv(fb)/L*DB6[d%6u]>>(14u-d/6u);
    return x>65535u?65535u:x;
}

/* (funcplay) GROOVE (every recipe's: on its time and its calls, funcplay.c) and LAYERS: their knobs (core.h P_FDEN ..),
 * BLEND and KEYS views of fp_kp (params.c ID_FP0) */
/* N_FUNC_FB: core.h PNE (v1.1b7) */
_Static_assert(FUNC_BANK==21u,"FUNC: FORM B's names (BANK not a layer: its own A and B)");
/* N_FKEYS: core.h PNE (v1.1b7) */
/* N_FMOVE: core.h PNE (v1.1b7) */
/* (func-rate, the owner: "a RATE, on the tempo") the formula's time (P) times one of these: on the grid, never drifting */
static const char *const N_FRATE[]={"1/4X","1/2X","2/3X","1X","3/2X","2X","4X",0};
static const param_desc_t FUNC_PX[17]={{"DENSITY",F_BIPCT,-64,63,0,0},{"SWING",F_PCT,0,127,0,0},{"COMPLEX",F_PCTINV,0,127,127,0},
    {"RANGE",F_BIPCT,-64,63,0,0},{"LAYER",F_ENUM,0,FUNC_BANK-1u,0,N_FUNC_FB},{"L MIX",F_PCT,0,127,64,0},
    {"KEYS",F_ENUM,0,1,0,N_FKEYS},{"STEREO",F_PCT,0,127,0,0},{"MOVE",F_ENUM,0,3,0,N_FMOVE},{"TIMBRE",F_PCT,0,127,0,0},
    {"COLOR",F_PCT,0,127,0,0},{"RATE",F_ENUM,-3,3,0,N_FRATE+3},{"L GAIN",F_INT_DB,-12,6,0,0},{"L TONE",F_BIPCT,-64,63,0,0},
    {"L OCT",F_INT,-2,2,0,0},{"L RATE",F_ENUM,-3,3,0,N_FRATE+3},{"SPEED",F_INT,-64,64,0,0}};
#define FUNC_PXT_TEXT "THIN .. FILL HITS\0ODD 1/16S LATER\0STRAIGHT..BROKEN\0NOTES 8VA DOWN..UP\0A RECIPE ON TOP\0PART..BOTH..LAYER\0SECTIONS, FILLS\0PAN BY THE FORMULA\0PAN: NOTE HIT BAR\0HITS MOVE CUT + A\0FOLD .. CRUSH\0TIME ON THE TEMPO\0UNDER A .. OVER\0DARK .. BRIGHT\0OCTAVES DOWN, UP\0THE LAYER'S TIME\0OFF THE GRID"   /* (v1.2b2, flash) packed: text_z.h FUNC_PXT (str_nth: a text each) */
static const uint8_t FUNC_PID[5]={P_FDEN,P_FSWG,P_FCPX,P_FRNG,P_FFB};
static const param_desc_t *func_pdesc(uint32_t id)    /* (params.c track_desc: a FUNC part's) */
{
    uint32_t k;
    for(k=0;k<5u;k++)if(FUNC_PID[k]==id)return &FUNC_PX[k];
    return 0;
}
static const param_desc_t DRUMF_PX[16];
static const param_desc_t *func_view(uint32_t k,int16_t**valp)   /* (params.c page_desc: LAYERS' BLEND, KEYS; MOTION's) */
{
    *valp=&fp_kp[song.sel%NTRK][k%FK_N];
    if(k%FK_N==FK_BTONE&&trk[song.sel%NTRK].eng_req==ENGI_DRUMF)return &DRUMF_PX[15];   /* (v1.2b2 DRUM-F: ACCENT) */
    return &FUNC_PX[5u+k%FK_N];
}
/* (funcmotion) the FUNC presets' MOTION: STEREO MOVE TIMBRE COLOR a nibble each (x 8; MOVE as it is) */
static const uint16_t FUNC_MO[FUNC_NFORM-1u]={0x6340,0x4142,0x2240,0x2253,0x3230,0x4243,0x7151,0x8030,0x6041,0x7152,
    0x4320,0x3220,0x6141,0x6230,0x6252,0x5131,0x6351,0x9240,0x8162,0x3240,0x4100};   /* (func-level: GROWL ACID JUNGLE no
                                                         * COLOR, PSY DSTEP MELODY new) */
static void func_motion(track_t*t,uint32_t pi)        /* (ui.c apply_preset_to) */
{
    uint32_t k,m=FUNC_MO[pi%(FUNC_NFORM-1u)];
    for(k=0;k<4u;k++)fp_kp[(uint32_t)(t-trk)%NTRK][2u+k]=(int16_t)((m>>(12u-4u*k)&15u)<<(k==1u?0:3));
}
/* a FUNC part as written: GROOVE and LAYERS at their middles (apply_preset_to, project.c, math_poll) */
static void func_neutral(track_t*t)
{
    uint32_t k;
    for(k=0;k<5u;k++)t->p[FUNC_PID[k]]=FUNC_PX[k].def;
    int16_t*q=fp_kp[(uint32_t)(t-trk)%NTRK];
    memset(q+1,0,(FK_N-1u)*sizeof*q);q[0]=64;           /* (funcmotion: MOTION still; func-rate: 1X, B as A's) */
}
static param_desc_t fk_d[NTRK][4];
static uint8_t fk_f[NTRK][4];                           /* (its label's FORM + 1: walked once, not each block's ask) */
static const param_desc_t *func_knob(const track_t*t,uint32_t k)   /* part t's knob k (0 .. 3: A B C D) by its FORM */
{
    uint32_t tr=(uint32_t)(t-trk)%NTRK,f=func_form(t);
    param_desc_t*d=&fk_d[tr][k&3u];
    if(t->eng_req==ENGI_DRUMF)f=255u;                   /* (v1.2b2) DRUM-F: its lanes' levels */
    if(fk_f[tr][k&3u]!=f+1u){d->label=f==255u?str_nth("KICK\0SNARE\0HAT\0PERC",k&3u):func_kn(f,k);fk_f[tr][k&3u]=(uint8_t)(f+1u);}
    d->fmt=F_PCT;d->max=127;d->def=(int16_t)(f==255u?100:k<3u?64>>k:0);d->names=0;
    d->min=0;
    if(f==FUNC_BANK){                                   /* (v1.2 FUSE) A, B by number (1 .. 20 the recipes, 21 .. 65 the
                                                         * bank's formulas); MORPH 0; DEF 64 */
        if(k<2u){d->fmt=F_STEPS;d->min=1;d->max=FU_NP;}   /* (a pick's change dipped: voice.c) */
        d->def=(int16_t)(k==3u?64:k==1u?23:k?0:21);
    }
    return d;
}
/* its line of help: one of the knobs' by FORM (FUNC_PX's), else 0 (knob_hint's own table) */
static const char *func_knob_tip(const param_desc_t*d){
    uintptr_t o=(uintptr_t)d-(uintptr_t)fk_d,q=(uintptr_t)d-(uintptr_t)FUNC_PX;
    if(q<sizeof FUNC_PX)return str_nth(FUNC_PXT, q/sizeof(param_desc_t));
    o/=sizeof(param_desc_t);
    if(o<4u*NTRK&&trk[o/4u].eng_req==ENGI_DRUMF)return "THE LANE'S LEVEL";   /* (v1.2b2 DRUM-F) */
    return o<4u*NTRK?func_tip(func_form(&trk[o/4u]),o%4u):0;
}
/* (BYTE 0.17) FUNC's EDIT k: RUN ROOT FORM its own, A B C D by FORM (WAVE 0: edit[], FUNC alone) */
static const param_desc_t *func_desc(const track_t*t,uint32_t k){return k-2u<4u?func_knob(t,k-2u):k-1u?&(t->eng_req==ENGI_DRUMF?&ENG_DRUMF:&ENG_FUNC)->edit[k&7u]:0;}
/* (loopq) LOOP while TIME is SYNC: 1 .. 8 the song's divisions by name (params.c param_format), 9 .. 127 its % */
static const char N_LOOPQ[] = "OFF\0" "4 BAR\0" "2 BAR\0" "1 BAR\0" "1/2\0" "1/4\0" "1/8\0" "1/16\0" "1/32";   /* (str_nth: a text each, no pointer each) */
static const param_desc_t LOFI_LOOPQ = {"LOOP", F_PCT, 0, 127, 0, 0};
static const param_desc_t *lofi_desc(const track_t *t, uint32_t k)
{
    if(t->p[P_E1]==RW_FUNC)                             /* (a MATH part's, until it is FUNC's: as FUNC's) */
        return func_desc(t,k);
    if (!N_FLOAT[0])                                    /* (fmgen45) the names written once */
        lofi_names();
    if (k == 4u)                                        /* (the knobs' ranges past edit[]'s, as before) */
        return &LOFI_MOTN;
    if (k == 7u && t->p[P_KEY] > 0 && t->p[P_KEY] != 2 && t->p[P_KEY] < 16)   /* (loopq: SYNC, lofi_time's) */
        return &LOFI_LOOPQ;
    if (t->p[P_E1] == RW_USER)                          /* (JIANT BYTE) the part's own formula: ALGO its seed */
        return k == 0u ? &LOFI_UCHIP : k == 2u ? &LOFI_SEED : k == 3u ? &LOFI_MUTA : 0;
    if (t->p[P_E1] != RW_FLOAT)
        return k == 2u ? &LOFI_ALGO : 0;
    return k == 0u ? &LOFI_FCHIP : k == 2u ? &LOFI_FALGO : k == 5u ? &LOFI_FDCY : 0;
}

static void lofi_block(track_t *t)                   /* (engopt) BYTE's / FLOAT's formula compiled before the note */
{
    if (t->p[P_E1] == RW_BYTE || t->p[P_E1] == RW_FLOAT) {   /* (c1fault: asked, the main loop compiles it) */
        uint32_t flt = t->p[P_E1] == RW_FLOAT;
        if (trk_quiet(t))
            (void)lofi_prog(t, 0, flt, (uint32_t)t->p[P_E2] >> 2);
    }
}
/* (func-rate) part t's RATE, B RATE, B OCT as asked: OCT at once, the RATEs at the bar while the song plays (at once
 * else); a change faded (math_fade: the formula's time moved, its sound from where it was) */
static __attribute__((noinline)) void func_act(track_t *t)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK;
    const int16_t *q = fp_kp[tr];
    fp_t *f = &fp_st[tr];
    uint32_t w = (uint32_t)((q[FK_RATE] + 3) ^ 3) | (uint32_t)((q[FK_BRATE] + 3) ^ 3) << 3 | (uint32_t)((q[FK_BOCT] + 2) ^ 2) << 6;
    if (func_form(t) == FUNC_BANK && func_bank_f(t, 1) > FVM_NRECIPE) {   /* (funcbank) FUSE's B, a bank formula: (c1fault)
                                                         * the main loop compiles it (fvm_serve), the voices faded into it
                                                         * (v1.2: a recipe, a slot of fp_b: func_b_poll) */
        uint32_t fb = func_bank_f(t, 1) - FVM_NRECIPE - 1u;
        if (!wave_prg_b[tr].ins) fvm_prog_init(&wave_prg_b[tr], wave_ins_b[tr], 32u);
        (void)fvm_want(NTRK + tr, &wave_prg_b[tr], &wave_id_b[tr], 0x8000u | fb, FVM_ABANK(2u * FVM_NBYTE + fb), 1u | FVM_AFADE);
    }
    w |= ((uint32_t)q[FK_SPEED] & 255u) << 9;           /* (v1.1b12 speed) as the RATEs */
    if (func_bar(t) && func_clock_begin >> 18 == func_clock_end >> 18) w = (w & 0x1C0u) | (f->act & ~0x1C0u);   /* (not yet) */
    if (w == f->act) return;
    f->act = w;
    memset(&math_fade[tr * NVOICE], 128, NVOICE);
}
static void lofi_note_on(track_t *t, voice_t *v)
{
    uint32_t id=(uint32_t)(t-trk)*NVOICE+(uint32_t)(v-t->v);
    math_seen[id]=math_ver[(uint32_t)(t-trk)];math_fade[id]=0;math_last[id]=0;
    v->s[0] = 0;                 /* held sample */
    v->s[1] = 0;                 /* hold counter */
    v->s[2] = 0;                 /* the time t, from 0 */
    v->ph[1] = 0u;               /* (BYTE: its slow time; FLOAT: its phase, a step at once) */
    v->s[3] = 0;                 /* (BYTE: its smoothing's first pole) */
    v->ph[2] = 0;                /* (.. its second; FLOAT: its patch's own state) */
    v->s[4] = v->s[5] = 0;       /* (JIANT 0.4) the filter's two states */
    v->s[6] = v->s[7] = 0;       /* (JIANT BYTE) the formula's own states (fvm.c ph lp hp) */
    if (t->p[P_E1] == RW_FLOAT || t->p[P_E1] == RW_FUNC)                         /* (0.5.6: its t from 0, its fraction too) */
        v->ph[0] = 0;
}

/* the set-up both formulas share (the level, the pitch, the filter), then BYTE's or FLOAT's samples */
static void lofi_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t chip = (uint32_t)p[P_E0], inc;
    uint32_t tr=(uint32_t)(t-trk),vi=tr*NVOICE+(uint32_t)(v-t->v),user=p[P_E1]>=RW_USER;
    int32_t *destination=out,before_last=n?out[n-1]:0;
    if(user&&(!(lofi_prg_id[tr]&0x400u)||!lofi_prg[tr].n))return;
    if(user&&math_seen[vi]!=math_ver[tr]){math_seen[vi]=math_ver[tr];math_fade[vi]=128;v->s[6]=v->s[7]=0;if(p[P_E1]==RW_FUNC){v->ph[0]=0;v->s[2]=0;}}
    if(p[P_E1]==RW_FUNC)func_act(t);                    /* (func-rate) RATE, B's, B OCT: as asked, faded */
    if(user&&math_fade[vi]){destination=math_transition[MC_CPU()&1u];memset(destination,0,n*sizeof *destination);}
    int32_t rs = p[P_FRES] > 50 ? p[P_FRES] : 50;       /* (JIANT 0.5) its RES the FILTER page's, 50 at least */
    tsvf_t flt;
    vmod_t mg = *m;                                     /* (0.9.11) the engine's level: on the block's amplitude ramp */
    mg.amp0 = mulq15(m->amp0, LOFI_GAIN);
    mg.amp1 = mulq15(m->amp1, LOFI_GAIN);
    if (p[P_E1] == RW_FUNC) {                           /* (funcplay) the root's degree, the section's CUT */
        mg.pitch16 += fp_st[tr % NTRK].semi * 16;
        mg.cutoff += fp_st[tr % NTRK].cut * 256;
    }
    inc = pitch_inc(clamp(mg.pitch16, 0, 2047));       /* (the track's LFO in m->pitch16 already) */
    int32_t cw = (p[P_FCUT] << 8) + mg.cutoff + pt_cw;
    if (p[P_E1] == RW_FUNC) {                           /* (func-smooth) FUNC's cut (CUT, TIMBRE, a section's) glides: an
                                                         * eighth of the way a block, at the note's start as it is */
        int32_t d = cw - v->s[3];
        v->s[3] = cw = !v->s[2] || !(d >> 3) ? cw : v->s[3] + (d >> 3);
    }
    tsvf_coef(&flt, cw, rs);                            /* (JIANT 0.5: the FILTER page's CUT; punchfx: WOBBLE's) */
    if(p[P_E1]==RW_FUNC){                               /* (devcpu2: lofi_render in RAM, FUNC's and BYTE's renders in the
                                                         * flash past its direct reach: through a register) */
        void (*f)(track_t*,voice_t*,int32_t*,uint32_t,const vmod_t*,uint32_t,const tsvf_t*)=lofi_func_render;
        FM1_OPAQUE(f);f(t,v,destination,n,&mg,inc,&flt);
    }
    else if (p[P_E1] == RW_FLOAT || (p[P_E1] == RW_USER && math_ty[(uint32_t)(t - trk) % NTRK] == FT_FIX))   /* (JIANT 0.5.1)
                                                         * floatbeat (JIANT BYTE: a USER one in FIX too) */
        lofi_float_render(t, v, destination, n, &mg, inc, &flt);
    else {                                              /* (JIANT 0.4) bytebeat */
        void (*f)(track_t *, voice_t *, int32_t *, uint32_t, const vmod_t *, uint32_t, int32_t, int32_t, const tsvf_t *) =
            lofi_byte_render;
        FM1_OPAQUE(f);
        f(t, v, destination, n, &mg, inc, 1 + (chip == CHIP_4B2 ? 1 : 0),
          chip == CHIP_FULL ? 16 : chip == CHIP_8BIT ? 8 : chip == CHIP_1BIT ? 1 : 4, &flt);
    }
    if(destination!=out){
        uint32_t remaining=math_fade[vi];int32_t held=math_last[vi],last=held;
        for(uint32_t i=0;i<n;i++){
            last=remaining?(held*(int32_t)remaining+destination[i]*(int32_t)(128u-remaining))/128:destination[i];
            out[i]+=last;if(remaining)remaining--;
        }
        math_fade[vi]=(uint8_t)remaining;
        /* Keep the same held endpoint during the entire 128-sample crossfade. */
        if(!remaining)math_last[vi]=last;
    }else if(n)math_last[vi]=out[n-1]-before_last;

}

/* (V10.6d) every sound starts still (MOTION 0: the formula's slow bits at 1/16, no evolution to startle) and with RTRG on
 * (ui.c apply_preset_to: each note the formula from its start, a voice that plays in tune); BYTE first, then FLOAT
 * (their stored numbers kept: 0..2, 8 BYTE; 9..11 FLOAT), 3..7 (where the chip presets were) FLOAT voices at the note:
 * keys, a bass, a pad, a lead, a bell */
static const preset_t LOFI_PRESETS[] = {
    /* name, {CHIP, WAVE, ALGO, VAR, MOTION, GRIT / FEEDBK, BEND, LOOP}. (V10.6i, reworked in place: the stored numbers
     * kept, LOFI_PC and GEN's roles too: 4 6 11) MOTION 0 on all (the time still); the voices to play filtered, the
     * filter opened by velocity and its envelope; the BYTE ones and FLOAT ARP the experiments, moved by the matrix (the
     * track's SHP moves VAR, CUT the FILTER page's CUT); INIT FLOAT a bare sine (LOOP 127: one cycle of F01) */
    /* BYTE: 8 bits, ALGO B02 (4 / 4 = 1); B17 (64 / 4 = 16) with VAR 40 (a = 6); B05 folded (BEND), resonant */
    {"BYTEBEAT", {2, 5, 4, 0, 0, 0, 0, 0}, {0, 80, 110, 40}, 0, 1 | TAG(FX), FX(0, 0, 25, 20), PAT(4),
     MODS(MMOD(1, PS_MODW, PD_E(3), 40), MMOD(2, PS_AT, PD_E(6), 40))},      /* MODW mutates the time, AT folds it */
    {"BYTE VAR", {2, 5, 64, 40, 0, 0, 0, 0}, {0, 80, 110, 50}, 0, 1 | TAG(FX), FX(0, 20, 30, 25), PAT(3),
     MODS(P_LWAVE, LW_SH, P_LRATE, -8, MMOD(1, PS_LFO, PD_E(3), 24), MMOD(2, PS_RAND, PD_PAN, 30))},   /* a new VAR each 1/8 */
    {"BYTE BENT", {2, 5, 16, 0, 0, 24, 70, 0}, {0, 80, 110, 45}, 0, 1 | TAG(FX), FX(10, 10, 30, 25), PAT(4),   /* (0.5.4: GRIT 24) */
     MODS(MENV2(0, 50, 0, 30), MMOD(1, PS_ENV2, PD_E(6), -40), MMOD(2, PS_RAND, PD_REV, 30))},   /* unfolds as it sounds */
    /* FLOAT at the note: F28 a partial struck; F20 odd partials (a hollow square); F12 a deep vibrato (slow, MOTION 0);
     * F24 FM 5:2; F11 a pluck of FM */
    {"MATH KEYS", {2, 6, 108, 0, 0, 0, 0, 0}, {0, 75, 40, 45}, 20, TAG(KEYS), FX(0, 20, 30, 35), PAT(6),
     MODS(P_FCUT, 84, MMOD(1, PS_VEL, PD_CUT, 20))},
    {"MATH BASS", {2, 6, 76, 0, 0, 0, 0, 0}, {0, 60, 90, 22}, 24, 1 | TAG(BASS), FX(0, 0, 5, 0), PAT(2),
     MODS(P_FCUT, 70, P_GLIDE, 10)},
    {"MATH PAD", {2, 6, 44, 0, 0, 0, 0, 0}, {75, 90, 78, 95}, 0, TAG(PAD), FX(0, 50, 30, 60), PAT(5),
     MODS(P_FCUT, 96, P_LRATE, 20, P_LD_FLT, 10)},
    {"MATH LEAD", {2, 6, 92, 0, 0, 0, 0, 0}, {4, 70, 100, 42}, 0, 1 | TAG(LEAD), FX(0, 0, 35, 25), PAT(4),
     MODS(P_LRATE, 88, P_LFADE, 72, MMOD(1, PS_MODW, PD_VIB, 2), P_GLIDE, 10)},
    {"MATH BELL", {2, 6, 40, 0, 0, 0, 0, 0}, {0, 88, 0, 70}, 12, TAG(BELL), FX(0, 20, 35, 55), PAT(7),
     MODS(P_FCUT, 100, MMOD(1, PS_VEL, PD_CUT, 22))},
    /* (JIANT 0.5, appended) BYTE B11 looped (LOOP 80: a short cycle, a tone at the note), resonant; its LOOP leaps on
     * the 1/8 (V10.6i), MODW the VAR */
    {"BYTE TONE", {2, 5, 40, 0, 0, 0, 0, 80}, {0, 70, 100, 40}, 0, 1 | TAG(LEAD), FX(0, 0, 30, 20), PAT(4),
     MODS(P_LWAVE, LW_SQR, P_LRATE, -8, MMOD(1, PS_LFO, PD_E(7), 6), MMOD(2, PS_MODW, PD_E(3), 30))},
    /* (V10.6i) a bare sine (was FLOAT FM) */
    {"INIT FLOAT", {2, 6, 0, 0, 0, 0, 0, 127}, {0, 64, 80, 20}, 0, TAG(KEYS), FX(0, 0, 0, 0)},
    /* (JIANT 0.5.1, appended; 0.5.6 floatbeat) FLOAT: F03 a nibble-table melody (S&H 1/16 on its filter, each note its
     * place); F29 FM breathing at 1 Hz, slow (V10.6i: the filter drifting) */
    {"FLOAT ARP", {2, 6, 8, 0, 0, 0, 0, 0}, {0, 50, 80, 50}, 0, 1 | TAG(PLUCK), FX(0, 25, 40, 30), PAT(3),
     MODS(P_FCUT, 100, P_LWAVE, LW_SH, P_LRATE, -10, P_LD_FLT, 16, MMOD(1, PS_RAND, PD_PAN, 40))},
    {"FLOAT PAD", {2, 6, 112, 0, 0, 0, 0, 0}, {80, 90, 69, 100}, 0, 1 | TAG(PAD), FX(30, 10, 50, 40), PAT(3), BREATHE(14, 0, 0),
     MODS(P_FCUT, 90)},
};
/* (V10.6i) browsed: the voices to play, the experiments, INIT (ui.c: in LOFI_ORDER's place; LOFI_PC stays) */
static const uint8_t MATH_ORDER[] = {3, 4, 5, 6, 7, 11,   /* to play */
                                     0, 1, 2, 8, 10,      /* experiments */
                                     9};                  /* INIT (BYTE 0.17: FUNC SONG and BEAT, 12 13, FUNC's own) */
_Static_assert(sizeof MATH_ORDER == NELEM(LOFI_PRESETS), "MATH's browsing order: every preset once");

static const engine_t ENG_LOFI = {
    .name = "MATH",
    .page_title = {"FORMULA", "MOTION"},
    .edit = {
        {"CHIP", F_ENUM, 0, 3, 2, N_CHIP},           /* (FLOAT: 8BIT reads FULL, lofi_desc) */
        {"WAVE", F_ENUM, RW_BYTE, RW_USER, RW_BYTE, N_RWAVE},   /* (JIANT BYTE: USER, the part's own; BYTE 0.17: FUNC an
                                                         * engine of its own, ENG_FUNC) */
        {"ALGO", F_INT, 0, 127, 64, 0},              /* (the knob 0..191 and the names: lofi_desc) */
        {"VAR", F_PCT, 0, 127, 0, 0},
        {"MOTION", F_INT, 0, 127, 0, 0},             /* (V10.6d: 0 the default; the knob to 255 SYNC: lofi_desc) */
        {"GRIT", F_PCT, 0, 127, 0, 0},               /* (FLOAT: FEEDBK) */
        {"BEND", F_PCT, 0, 127, 0, 0},
        {"LOOP", F_PCT, 0, 127, 0, 0},
    },
    .presets = LOFI_PRESETS,
    .npresets = NELEM(LOFI_PRESETS),
    .note_on = lofi_note_on,
    .render = lofi_render,
    .block = lofi_block,
    .half = 1,
    .knob = {P_E1, P_E2, P_E3, P_REL},
    .keep = 0x31,                /* the held sample and the filter */
    .desc = lofi_desc,
};

/* (BYTE 0.17, the owner: "FUNC ended up very hidden; it would be good if it had its own space") FUNC: MATH's FUNC as an
 * engine. Underneath it is MATH's: the same renderer (lofi_render, lofi_func_render), program slot (lofi_slot, published
 * by math_poll), voice state and values, WAVE always FUNC (P_E1: what every FUNC path tests); only its pages, names and
 * presets are its own. Its pages (params.c PAGES, ui.c page_visible): PLAY FORM RUN ROOT CUT, KNOBS A B C D by FORM.
 * Stored as MATH WAVE FUNC (project.c), so a project of it loads on a firmware without it, and one of before as FUNC.
 * Its presets: a FORM each (preset k is FORM k + 1), RUN PLAY (the transport's clock; stopped, a key sounds it) */
#define FU(f, a, b, c, d) {5, RW_FUNC, a, b, c, d, 0, f}
static const preset_t FUNC_PRESETS[] = {   /* (v1.2) the recipes 1 .. 20: numbers, no names; their knobs, sends */
    {"1", FU(1, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 0)},
    {"2", FU(2, 80, 60, 85, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 0, 0)},
    {"3", FU(3, 57, 72, 127, 0), {0, 0, 127, 24}, 0, TAG(LEAD), FX(0, 0, 30, 45)},
    {"4", FU(4, 70, 64, 96, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 0, 10)},
    {"5", FU(5, 50, 64, 40, 0), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 15)},
    {"6", FU(6, 80, 60, 85, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 0, 0)},
    {"7", FU(7, 64, 64, 40, 0), {0, 0, 127, 24}, 0, TAG(LEAD), FX(0, 0, 0, 20)},
    {"8", FU(8, 0, 64, 30, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 0, 0)},
    {"9", FU(9, 64, 64, 40, 0), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 10)},
    {"10", FU(10, 0, 22, 64, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 0, 10)},
    {"11", FU(11, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(LEAD), FX(0, 0, 40, 30)},
    {"12", FU(12, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(KEYS), FX(0, 0, 30, 30)},
    {"13", FU(13, 0, 64, 64, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 20, 0)},
    {"14", FU(14, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 10)},
    {"15", FU(15, 64, 64, 64, 0), {0, 0, 127, 24}, 1, TAG(BASS), FX(0, 0, 0, 10)},
    {"16", FU(16, 64, 30, 64, 0), {0, 0, 127, 24}, 0, TAG(PLUCK), FX(0, 0, 30, 20)},
    {"17", FU(17, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(KEYS), FX(0, 0, 0, 20)},
    {"18", FU(18, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(LEAD), FX(0, 0, 20, 40)},
    {"19", FU(19, 40, 32, 26, 0), {0, 0, 127, 24}, 0, TAG(KEYS), FX(0, 0, 0, 10)},
    {"20", FU(20, 64, 64, 64, 0), {0, 0, 127, 24}, 0, TAG(KEYS), FX(0, 0, 0, 20)},
    {"FUSE", FU(21, 21, 23, 0, 64), {0, 0, 127, 24}, 0, TAG(PAD), FX(0, 0, 20, 30)},   /* (v1.2 FUSE, was BANK) PAD to SUPERSAW */
};
#undef FU
_Static_assert(NELEM(FUNC_PRESETS) == FUNC_NFORM - 1u, "FUNC: a preset for every FORM");
static const engine_t ENG_FUNC = {
    .name = "FUNC",
    .page_title = {"RECIPE", "KNOBS"},   /* (RECIPE: the SOUND group's; PLAY is the voices' tab) */
    .edit = {
        {"RUN", F_ENUM, 4, 6, 5, N_FUNC_RUN},
        {"WAVE", F_ENUM, RW_FUNC, RW_FUNC, RW_FUNC, N_RWAVE},   /* (fixed: MATH's FUNC paths read it) */
        {"A", F_PCT, 0, 127, 64, 0}, {"B", F_PCT, 0, 127, 32, 0}, {"C", F_PCT, 0, 127, 16, 0}, {"D", F_PCT, 0, 127, 0, 0},
        {"ROOT", F_INT, -24, 24, 0, 0},
        {"FORM", F_ENUM, 0, FUNC_NFORM - 1u, FUNC_BANK, N_FUNC_FORM},   /* (v1.2: FUSE the default) */
    },
    .presets = FUNC_PRESETS,
    .npresets = NELEM(FUNC_PRESETS),
    .note_on = lofi_note_on,
    .render = lofi_render,
    .half = 1,
    .knob = {P_E2, P_E3, P_E4, P_E5},
    .keep = 0x31,
    .desc = func_desc,
};
/* (v1.2b2) DRUM-F, the owner's: "a drum machine of the formulas we have ... a skin of FUNC, a drum generator of functions,
 * nothing melodic": FUNC's machine (its compiler, its runner, live play: sections, fills, mutations, GROOVE) on 16 drum
 * recipes (DRUMF_Dnn_TEXT), one formula the kit in four lanes, KICK SNARE HAT PERC (fvm_music.c fdrum: each its TUNE
 * DECAY SWEEP), A B C D their levels; GLITCH FILL HUMAN ACCENT (funcplay.c), COLOR MOTION's (FUNC's); a step's or a pad's note a lane's hit
 * (voice.c trk_note_on: C kick, D snare, E..G hat, the rest perc). Its own pages (params.c PAGES: KICK SNARE HAT PERC,
 * FEEL; GROOVE as FUNC's, RANGE its FILL). Stored as itself (engine 19) */
#define DF(f, a, b, c, d) {5, RW_FUNC, a, b, c, d, 0, f}
static const preset_t DRUMF_PRESETS[] = {   /* (its recipes 1 .. 16, named) */
    {"HOUSE", DF(1, 110, 90, 80, 70), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 10)},
    {"TECHNO", DF(2, 115, 70, 90, 70), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 10, 15), MODS(P_LN2, 84, P_LN3, 40)},
    {"ELECTRO", DF(3, 110, 100, 80, 80), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 10), MODS(P_LN2, 100, P_LN6, 50)},
    {"BREAKS", DF(4, 110, 110, 80, 60), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 20)},
    {"DNB", DF(5, 110, 110, 80, 60), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 15), MODS(P_LN4, 4, P_LN5, 70)},
    {"JUNGLE", DF(6, 105, 100, 80, 70), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 20), MODS(P_LN4, 6, P_KEY, 50)},
    {"HALFTIME", DF(7, 115, 110, 80, 60), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 30), MODS(P_LN2, 104)},
    {"FOOTWORK", DF(8, 110, 90, 80, 80), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 10), MODS(P_LN2, 70, P_LN3, 70)},
    {"STEPPERS", DF(9, 110, 80, 80, 80), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 30, 20), MODS(P_APROB, 104)},
    {"TRAP", DF(10, 120, 100, 70, 60), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 15), MODS(P_LN2, 118, P_LN1, -5, P_LN3, 30)},
    {"BROKEN", DF(11, 110, 90, 80, 80), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 15), MODS(P_AORDER, 30, P_KEY, 30)},
    {"GLITCH", DF(12, 110, 90, 80, 80), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 10, 10), MODS(P_AORDER, 60, P_AHOLD, 40)},
    {"SHIFT", DF(13, 110, 90, 80, 70), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 0, 15), MODS(P_FRNG, 50)},
    {"POLY 3:4", DF(14, 110, 80, 80, 90), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 20, 15)},
    {"POLY 5:8", DF(15, 110, 80, 80, 90), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 20, 15)},
    {"PULSE", DF(16, 100, 60, 70, 90), {0, 0, 127, 24}, 0, TAG(DRUM), FX(0, 0, 30, 40), MODS(P_LN2, 110, P_APROB, 110)},
};
#undef DF
static const engine_t ENG_DRUMF = {
    .name = "DRUM-F",
    .page_title = {"RECIPE", "KIT"},
    .edit = {
        {"RUN", F_ENUM, 4, 6, 5, N_FUNC_RUN},
        {"WAVE", F_ENUM, RW_FUNC, RW_FUNC, RW_FUNC, N_RWAVE},   /* (fixed: FUNC's paths read it) */
        {"KICK", F_PCT, 0, 127, 100, 0}, {"SNARE", F_PCT, 0, 127, 100, 0}, {"HAT", F_PCT, 0, 127, 100, 0},
        {"PERC", F_PCT, 0, 127, 100, 0},
        {"ROOT", F_INT, -24, 24, 0, 0},
        {"FORM", F_INT, 0, FVM_NDRUMF, 1, 0},               /* (0: CUSTOM, the part's own text) */
    },
    .presets = DRUMF_PRESETS,
    .npresets = NELEM(DRUMF_PRESETS),
    .note_on = lofi_note_on,
    .render = lofi_render,
    .half = 1,
    .knob = {P_E2, P_E3, P_E4, P_E5},
    .keep = 0x31,
    .desc = func_desc,
};
_Static_assert(NELEM(DRUMF_PRESETS) == FVM_NDRUMF, "DRUM-F: a preset a recipe");
/* (v1.2b2) DRUM-F's own parameters in its part's slots a FUNC part never sounds by (each checked: what else reads it):
 * P_LN1..P_LN6 (a kit's lane levels; a synth's FILTER 2 and KEY TRK: voice.c FN_OK and track_kt leave DRUM-F out, its
 * pages hidden), ARP's RATE OCT GATE SWING PROB ORDER (the arpeggiator runs only with MODE on: DRUM-F's is OFF, its
 * ARP pages hidden; GLITCH in its HOLD: arp_remove's early return and seq.c's HOLD release touch an empty arpeggio),
 * FUNC's LAYER (P_KEY: DRUM-F has no layer B, func_b_poll FUNC's alone; MATH's TIME, lofi_time, BYTE's) and RANGE (q.rng
 * 0 for DRUM-F); ACCENT in fp_kp's B TONE (layer B's, none here: saved with FUNC's 'F' 'X'). Its kit COLOR is MOTION's,
 * FUNC's (fn_color_blk). SWING DENSITY COMPLEX FUNC's GROOVE's, as FUNC's */
static const param_desc_t DRUMF_PX[16] = {
    {"TUNE", F_INT, -24, 24, 0, 0}, {"DECAY", F_PCT, 0, 127, 90, 0}, {"SWEEP", F_PCT, 0, 127, 48, 0},
    {"TUNE", F_INT, -24, 24, 0, 0}, {"DECAY", F_PCT, 0, 127, 81, 0}, {"SNAP", F_PCT, 0, 127, 77, 0},
    {"TUNE", F_INT, -24, 24, 0, 0}, {"DECAY", F_PCT, 0, 127, 54, 0}, {"METAL", F_PCT, 0, 127, 40, 0},
    {"TUNE", F_INT, -24, 24, 0, 0}, {"DECAY", F_PCT, 0, 127, 87, 0}, {"SWEEP", F_PCT, 0, 127, 40, 0},
    {"GLITCH", F_PCT, 0, 127, 0, 0}, {"HUMAN", F_PCT, 0, 127, 0, 0},
    {"FILL", F_PCT, 0, 127, 0, 0}, {"ACCENT", F_BIPCT, -64, 63, 0, 0}};   /* (ACCENT: fp_kp's B TONE, below) */
static const uint8_t DRUMF_ID[15] = {P_LN1, P_LN2, P_LN3, P_LN4, P_LN5, P_LN6, P_ARATE, P_AOCT, P_AGATE, P_ASWING, P_APROB,
                                     P_AORDER, P_AHOLD, P_KEY, P_FRNG};
static const param_desc_t *drumf_pdesc(uint32_t id)    /* (params.c track_desc: a DRUM-F part's) */
{
    for (uint32_t k = 0; k < 15u; k++) if (DRUMF_ID[k] == id) return &DRUMF_PX[k];
    return 0;
}
static void drumf_neutral(track_t *t)                  /* (ui.c set_engine_of, apply_preset_to: as its descriptors) */
{
    for (uint32_t k = 0; k < 15u; k++) t->p[DRUMF_ID[k]] = DRUMF_PX[k].def;
    t->p[P_AMODE] = 0;                                  /* (the arpeggiator off: its slots DRUM-F's) */
    fp_kp[(uint32_t)(t - trk) % NTRK][FK_BTONE] = 0;    /* (ACCENT: none) */
}
#define ENG_IS_MATH(e) ((e) == &ENG_LOFI || (e) == &ENG_FUNC || (e) == &ENG_DRUMF)   /* (BYTE 0.17) MATH's renderer: MATH, FUNC,
                                                         * (v1.2b2) DRUM-F */
