/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.73) SAMPLER, engine 4 (ENGI_SAMPLE), Studio's extra (FELUCCA_SAMPLER): a slot of smp.c played from the keys,
 * and recorded into (smp_rec.c). JIANT EAR's SAMPLER (beta128 eng_sample.c), on JIANT FM's two pages:
 *
 * EDIT 1 SAMPLE  SLOT, START, LENGTH, MODE         EDIT 2 REC  TUNE, SRC, BARS, DO
 *
 * MODE: ONE plays the region (START, LENGTH of what is after it) to its end, GATE while held, LOOP and PING (back and
 * forth) while held, REV backwards, SLICE: the region cut in eight, each key its slice (C4 the first, the next keys the
 * next, round again), all at the slot's own pitch (TUNE still). The other modes: the key's pitch, C4 as recorded.
 *
 * EDIT 2 records: SRC (IN: the USB audio input; MAIN: what the FM-1 plays, resampling; IN+MAIN), BARS (a beat .. 4
 * bars of the tempo), DO: OCT+ on these pages does it (REC: into SLOT, at the next bar while playing; SAVE: every
 * recording into the flash, stopped; RESET: the slot emptied); OCT- calls a recording off (smp_bank.c smp_poll).
 *
 * A voice's state in its s[8]: s[0] the position (Q16 frames), s[1] the region (lo | hi << 16), s[2..4] the reader
 * (srd_t), s[5] the mode, the slot, the direction, done; s[6] the fade-in's count */
static const char *const N_SMP_SLOT[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
static const char *const N_SMP_MODE[] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE"};
enum { SM_ONE, SM_GATE, SM_LOOP, SM_PING, SM_REV, SM_SLICE, SM_N };
static const char *const N_SMP_SRC[] = {"IN", "MAIN", "IN+MAIN"};
static const char *const N_SMP_BARS[] = {"1 BEAT", "2 BEAT", "1 BAR", "2 BAR", "4 BAR"};
static const char *const N_SMP_DO[] = {"REC", "SAVE", "RESET"};
enum { SD_REC, SD_SAVE, SD_RESET };
#define SMP_NSLICE 8u
#define RS_N_ENG 3u                                     /* SRC's values (smp_rec.c RS_N) */
#define SMP_FADE 64u                                    /* frames: the region's end faded out (no click) */

static const preset_t SAMPLE_PRESETS[] = {
    {"SAMPLE", {0, 0, 127, SM_ONE, 0, 0, 2, SD_REC}, {0, 64, 127, 90}, 0, TAG(FX), FX(0, 0, 0, 10)},
    {"KEYS", {0, 0, 127, SM_GATE, 0, 0, 2, SD_REC}, {0, 64, 127, 30}, 0, TAG(KEYS), FX(0, 10, 16, 30)},
    {"LOOP", {0, 0, 127, SM_LOOP, 0, 1, 3, SD_REC}, {20, 64, 127, 60}, 0, TAG(PAD), FX(0, 30, 20, 50)},
    {"PING", {0, 0, 127, SM_PING, 0, 0, 2, SD_REC}, {30, 64, 127, 70}, 0, TAG(PAD), FX(0, 40, 20, 60)},
    {"REVERSE", {0, 0, 127, SM_REV, 0, 0, 2, SD_REC}, {0, 64, 127, 60}, 0, TAG(FX), FX(0, 0, 20, 40)},
    {"CHOP", {0, 0, 127, SM_SLICE, 0, 1, 2, SD_REC}, {0, 64, 127, 40}, 0, TAG(DRUM), FX(0, 0, 10, 20)},
    {"RESAMPLE", {1, 0, 127, SM_ONE, 0, 1, 3, SD_REC}, {0, 64, 127, 90}, 0, TAG(FX), FX(0, 0, 0, 20)},
    {"OCTDOWN", {0, 0, 127, SM_GATE, -12, 0, 2, SD_REC}, {0, 64, 127, 30}, 0, 1 | TAG(BASS), FX(0, 0, 0, 10), PAT(2)},
};

#define SV_POS(v) ((v)->s[0])
#define SV_RD(v) ((srd_t *)(void *)&(v)->s[2])
#define SV_LO(v) ((uint32_t)(v)->s[1] & 0xFFFFu)
#define SV_HI(v) ((uint32_t)(v)->s[1] >> 16)
#define SV_MODE(v) ((uint32_t)(v)->s[5] & 0xFFu)
#define SV_SLOT(v) ((uint32_t)(v)->s[5] >> 8 & 0xFFu)
#define SV_DIR (1 << 16)                                 /* s[5]: backwards (REV, PING's way back) */
#define SV_DONE (2 << 16)                                /* s[5]: the region played (ONE, REV, SLICE): silence */

/* the rate a frame at Q16 for a voice at inc (pitch_inc of its note), st semitones up: the slot's root its own */
static uint32_t smp_rate(uint32_t inc, const smp_t *s, int32_t st)
{
    int32_t p = ((int32_t)s->root - st) * 16;
    uint32_t r = pitch_inc((uint32_t)clamp(p, 0, 127 * 16)) >> 12, q;
    if (!r)
        r = 1;
    q = (inc / r) << 4;
    q >>= s->sh;                                        /* (FS >> sh: its frames go by slower) */
    return q > (16u << 16) ? 16u << 16 : q;
}

static void sample_note_on(struct track *t, voice_t *v)
{
    const int16_t *p = t->p;
    uint32_t mode = (uint32_t)clamp(p[P_E3], 0, SM_N - 1), slot = (uint32_t)clamp(p[P_E0], 0, SMP_N - 1), fr, lo, hi;
    const smp_t *s = smp_get(slot);
    memset(v->s, 0, sizeof v->s);
    v->s[5] = (int32_t)(mode | slot << 8);
    if (!s) {
        v->s[5] |= SV_DONE;
        return;
    }
    fr = s->fr;
    lo = (uint32_t)clamp(p[P_E1], 0, 127) * fr / 128u;
    hi = lo + ((uint32_t)clamp(p[P_E2], 0, 127) + 1u) * (fr - lo) / 128u;
    if (mode == SM_SLICE) {                             /* the key's slice of the region */
        uint32_t k = (v->note + 128u - 60u) % SMP_NSLICE, w = hi - lo;
        hi = lo + (k + 1u) * w / SMP_NSLICE;
        lo = lo + k * w / SMP_NSLICE;
    }
    if (hi <= lo + 2u)
        hi = lo + 2u < fr ? lo + 2u : fr;
    if (lo + 2u > hi)
        lo = hi > 2u ? hi - 2u : 0u;
    v->s[1] = (int32_t)(lo | hi << 16);
    if (mode == SM_REV) {
        v->s[5] |= SV_DIR;
        SV_POS(v) = (int32_t)((hi - 1u) << 16);
    } else
        SV_POS(v) = (int32_t)(lo << 16);
}

static void sample_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t i, mode = SV_MODE(v), lo = SV_LO(v), hi = SV_HI(v), inc, pos = (uint32_t)SV_POS(v), st = (uint32_t)v->s[5],
             fi = (uint32_t)v->s[6];
    const smp_t *s = smp_get(SV_SLOT(v));
    int32_t g = v->vel * 258, tune = clamp(t->p[P_E4], -24, 24);
    srd_t *r = SV_RD(v);
    if (!s || (st & SV_DONE) || hi > s->fr)            /* (the slot moved, emptied or cut under it: silence) */
        return;
    inc = mode == SM_SLICE ? smp_rate(pitch_inc(60u * 16u), s, tune) : smp_rate(m->inc, s, tune);
    for (i = 0; i < n; i++) {
        uint32_t f = pos >> 16, rem;
        int32_t x;
        if (st & SV_DIR ? f < lo || f >= hi : f >= hi - 1u) {   /* the region's edge (backwards: past lo, the wrap) */
            if (mode == SM_LOOP) pos = lo << 16;
            else if (mode == SM_PING) {
                st ^= SV_DIR;
                pos = st & SV_DIR ? (hi - 1u) << 16 : lo << 16;
            } else { st |= SV_DONE; break; }
            f = pos >> 16;
        }
        rem = st & SV_DIR ? f - lo : hi - 1u - f;
        x = srd_lerp(r, s, pos, 0);
        if (mode != SM_LOOP && mode != SM_PING && rem < SMP_FADE)
            x = x * (int32_t)rem / (int32_t)SMP_FADE;  /* (the end faded: no click) */
        if (fi < 32u)
            x = x * (int32_t)fi++ >> 5;                 /* (the start faded in: START anywhere, no click) */
        out[i] += voice_amp(mulq15(x, g), m, i);
        if (st & SV_DIR)
            pos = pos >= inc ? pos - inc : 0xFFFFFFFFu; /* (below 0: past lo, the next sample's edge) */
        else
            pos += inc;
    }
    SV_POS(v) = (int32_t)pos;
    v->s[5] = (int32_t)st;
    v->s[6] = (int32_t)fi;
}

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLER",
    .page_title = {"SAMPLE", "REC"},
    .edit = {
        {"SLOT", F_ENUM, 0, SMP_N - 1, 0, N_SMP_SLOT},
        {"START", F_PCT, 0, 127, 0, 0},
        {"LENGTH", F_PCT, 0, 127, 127, 0},
        {"MODE", F_ENUM, 0, SM_N - 1, SM_ONE, N_SMP_MODE},
        {"TUNE", F_SEMI, -24, 24, 0, 0},
        {"SRC", F_ENUM, 0, RS_N_ENG - 1, 0, N_SMP_SRC},
        {"BARS", F_ENUM, 0, 4, 2, N_SMP_BARS},
        {"DO", F_ENUM, 0, 2, SD_REC, N_SMP_DO},
    },
    .presets = SAMPLE_PRESETS,
    .npresets = NELEM(SAMPLE_PRESETS),
    .sampled = 1,
    .note_on = sample_note_on,
    .render = sample_render,
    .knob = {P_E0, P_E1, P_E2, P_E4},
};
