/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) SAMPLER, engine 4 (ENGI_SAMPLE): a slot of smp.c played from the keys (docs/JIANT-EAR.es.md).
 *
 * EDIT 1 SAMPLE  SLOT, START, LENGTH, MODE      EDIT 2 WARP  TUNE, FEEDBK, TONE, DESTROY
 * EDIT 3 KEYS    KEYS, SLICES, SPREAD, CHOKE    EDIT 4 REC   SRC, BARS, RATE, DO
 * EDIT 5 SHAPE   XFADE, STRETCH, SHIFT, CONTRAST
 *
 * (beta17) SHAPE, as DRUM-S's (docs/JIANT-EAR.es.md 0.26): the note's first 10 ms as recorded, then the sample in two
 * grains half a grain apart (46 ms): STRETCH its time (x 0.25 .. x 4) and SHIFT its pitch (+-24 semitones) apart, the
 * key's pitch both as before; both 0: the sample read as before. Not on REV and PING (read as before). CONTRAST: up,
 * the quiet parts of the note down (a tighter, gated sound); down, they come up (the tail held up to x 8, never over
 * its loudest). Old projects held 127 in these slots (no knob there): read back as 0 (ear.c ear_fit_x)
 *
 * XFADE (LOOP, docs/JIANT-EAR.es.md 0.7): the loop's end crossfades into its start (up to half the region, equal
 * gain), so any piece loops without a click: the first time round from START; after it, from START + the fade (what
 * the fade already played), the end fading into the start's first frames each time round.
 *
 * MODE: ONE plays the region to its end (the key let go or not), GATE while held, LOOP and PING (back and forth) while
 * held, REV backwards to its start, SLICE: the region cut in SLICES, each key its slice (C4 the first). KEYS: PITCH the
 * key's pitch (C4 the slot's root), FIXED every key at the root (TUNE still), SLOTS each key its own slot (C4 slot 1 ..
 * D#5 slot 16, the region and the mode the same). CHOKE: a new note cuts the ones sounding (an open hat, a vocal chop).
 * SPREAD: each voice its own place, left and right. FEEDBK: feedback FM on the part, its index from the last note's pitch (ear.c). REC
 * records into SLOT (the page's DO = REC; SAVE keeps every recording in the flash, RESET gives the slot back its own) */
static const char *const N_SMP_MODE[] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE", 0};
enum { SM_ONE, SM_GATE, SM_LOOP, SM_PING, SM_REV, SM_SLICE };
static const char *const N_SMP_KEYS[] = {"PITCH", "FIXED", "SLOTS", 0};
enum { SK_PITCH, SK_FIXED, SK_SLOTS };
static const param_desc_t SAMPLE_X[12] = {
    {"KEYS", F_ENUM, 0, 2, 0, N_SMP_KEYS},
    {"SLICES", F_INT, 2, 16, 8, 0},
    {"SPREAD", F_PCT, 0, 127, 0, 0},
    {"CHOKE", F_ENUM, 0, 1, 0, N_EAR_ONOFF},
    EAR_REC_PAGE,
    {"XFADE", F_PCT, 0, 127, 20, 0},
    {"STRETCH", F_BIPCT, -64, 63, 0, 0},                /* (beta17: P_DXIMG, P_LN7, P_DRIFT) */
    {"SHIFT", F_SEMI, -24, 24, 0, 0},
    {"CONTRAST", F_BIPCT, -64, 63, 0, 0},
};
#define SX_XFADE 8u
#define SX_STRETCH 9u
#define SX_SHIFT 10u
#define SX_CONTR 11u
#define SMP_GL 2048u                                     /* SHAPE's grains: 46 ms (a tone's pitch moved: long ones) */

static const preset_t SAMPLE_PRESETS[] = {
    {.name = "KEYS", TRIM(-1), .e = {8, 0, 127, SM_GATE, 0, 0, 0, 0}, .env = {0, 64, 127, 40}, FX(0, 10, 16, 30), .mono = TAG(KEYS)},
    {.name = "PAD", TRIM(-2), .e = {9, 0, 127, SM_LOOP, 0, 0, -8, 0}, .env = {60, 64, 127, 80}, FX(0, 40, 20, 60), .mono = TAG(PAD),
     MODS(P_LN3, 70)},
    {.name = "VOX", TRIM(-4), .e = {10, 0, 127, SM_LOOP, 0, 0, 0, 0}, .env = {20, 64, 127, 60}, FX(0, 30, 20, 50), .mono = TAG(VOX)},
    {.name = "BASS", TRIM(-6), .e = {11, 0, 127, SM_GATE, 0, 0, -12, 0}, .env = {0, 64, 127, 18}, .mono = 1 | TAG(BASS),
     FX(0, 0, 0, 10), PAT(2)},
    {.name = "BELL", TRIM(11), .e = {12, 0, 127, SM_ONE, 0, 0, 6, 0}, .env = {0, 64, 127, 127}, FX(0, 20, 30, 50), .mono = TAG(BELL),
     PAT(7)},
    {.name = "CHOP", TRIM(4), .e = {14, 0, 127, SM_SLICE, 0, 0, 0, 0}, .env = {0, 64, 127, 127}, FX(0, 0, 10, 20), .mono = TAG(DRUM),
     PAT(9), MODS(P_LN4, 1)},
    {.name = "LOFI", TRIM(1), .e = {8, 0, 127, SM_GATE, -12, 0, -28, 70}, .env = {0, 64, 127, 40}, FX(10, 20, 30, 40), .mono = TAG(KEYS)},
    {.name = "RESO", TRIM(-7), .e = {13, 0, 127, SM_LOOP, 0, 96, 0, 0}, .env = {30, 64, 127, 60}, FX(0, 20, 20, 50), .mono = TAG(FX)},
    {.name = "RESAMPLE", TRIM(6), .e = {15, 0, 127, SM_ONE, 0, 0, 0, 0}, .env = {0, 64, 127, 127}, FX(0, 0, 0, 20), .mono = TAG(FX),
     MODS(P_LN5, 1, P_LN6, 3, P_WRDEP, 1)},
    /* (beta17) SHAPE: the PAD four times as long, its pitch the key's; the KEYS an octave up, the time kept, tight */
    {.name = "SLOWPAD", TRIM(-9), .e = {9, 0, 127, SM_ONE, 0, 0, -6, 0}, .env = {40, 64, 127, 127}, FX(0, 30, 20, 60), .mono = TAG(PAD),
     MODS(P_DXIMG, 63)},
    {.name = "OCTKEYS", TRIM(14), .e = {8, 0, 127, SM_GATE, 0, 0, 0, 0}, .env = {0, 64, 127, 40}, FX(0, 10, 16, 30), .mono = TAG(KEYS),
     MODS(P_LN7, 12, P_DRIFT, 40)},
};

static uint32_t sample_slot(const track_t *t, uint32_t note)
{
    return ear_x(t, SAMPLE_X, 0) == SK_SLOTS ? (note + 128u - 60u) % SMP_N : (uint32_t)clamp(t->p[P_E0], 0, 15);
}
static void sample_note_on(struct track *t, voice_t *v)
{
    ear_v_t *ev = EV(t, v);
    const int16_t *p = t->p;
    uint32_t mode = (uint32_t)clamp(p[P_E3], 0, 5), slot = sample_slot(t, v->note), fr, lo, hi, ti = (uint32_t)(t - trk);
    const smp_t *s = smp_get(slot);
    memset(ev, 0, sizeof *ev);
    ev->slot[0] = (uint8_t)slot;
    ev->mode = (uint8_t)mode;
    ear_last_note[ti % NTRK] = v->note;
    ear_mo_n[ti % NTRK]++;                              /* (beta44: MORPH's TO from its start) */
    if (!s || !s->fr) {
        ev->done = 1;
        return;
    }
    fr = s->fr;
    lo = (uint32_t)clamp(p[P_E1], 0, 127) * fr / 128u;
    hi = lo + ((uint32_t)clamp(p[P_E2], 0, 127) + 1u) * (fr - lo) / 128u;
    if (mode == SM_SLICE) {                             /* the key's slice of the region */
        uint32_t ns = (uint32_t)ear_x(t, SAMPLE_X, 1), k = (v->note + 128u - 60u) % ns, w = hi - lo;
        hi = lo + (k + 1u) * w / ns;
        lo = lo + k * w / ns;
    }
    else if (ear_alt[ti % NTRK][0] > 0) {               /* (beta45) CYCLE (SLICES' knob out of SLICE): the region cut
                                                         * in 2 .. 16, each note the next one, in its MODE */
        uint32_t ns = (uint32_t)ear_alt[ti % NTRK][0] + 1u, k = ear_cyc[ti % NTRK]++ % ns, w = hi - lo;
        hi = lo + (k + 1u) * w / ns;
        lo = lo + k * w / ns;
    }
    if (hi <= lo + 2u)
        hi = lo + 2u < fr ? lo + 2u : fr;
    ev->lo = (uint16_t)lo;
    ev->hi = (uint16_t)hi;
    ev->dir = mode == SM_REV;
    ev->pos[0] = (ev->dir ? hi - 1u : lo) << 16;
    {   /* SPREAD: each voice its place (alternating, further out each pair) */
        uint32_t vi = (uint32_t)(v - t->v), sp = (uint32_t)ear_x(t, SAMPLE_X, 2);
        int32_t pl = (int32_t)(16u + 16u * (vi >> 1 & 3u)) * (int32_t)sp / 127;
        ev->pan = (int16_t)(vi & 1u ? pl : -pl);
    }
    ev->cg = 4096;                                      /* (CONTRAST's gain from 1) */
    if (ear_x(t, SAMPLE_X, 3)) {                        /* CHOKE: the others let go, and the one-shots with them */
        uint32_t k;
        for (k = 0; k < NVOICE; k++) {
            voice_t *o = &t->v[k];
            if (o != v && o->active && o->stage < 3u) {
                o->gate = 0;
                o->stage = 3;
                EV(t, o)->lane = 1;                     /* (sample_amp: its release, not its end) */
            } else if (o != v && o->active)
                EV(t, o)->lane = 1;
        }
    }
}

static void sample_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    ear_v_t *ev = EV(t, v);
    const smp_t *s = smp_get(ev->slot[0]);
    const int16_t *p = t->p;
    uint32_t i, inc, tinc, rinc = 0, keys, lo, hi, mode = ev->mode, off = ear_off(), xz, xr, xl, fl, fr2;
    int32_t k, d, g = v->vel * 258, tune = clamp(p[P_E4], -24, 24), ct = ear_x(t, SAMPLE_X, SX_CONTR), cg = ev->cg,
            cgd = 0;
    int shape;
    if (!s || ev->done || ev->hi > s->fr) {
        ev->done = 1;
        return;
    }
    keys = (uint32_t)ear_x(t, SAMPLE_X, 0);
    inc = keys == SK_PITCH && mode != SM_SLICE ? ear_rate(m->inc, s, tune) : ear_rate_st(s, tune * 16 + m->pitch16 - v->note * 16);
    ev->inc = inc;
    tinc = inc;
    {   /* SHAPE: the time's rate (the key's / STRETCH) and the grains' (the key's x SHIFT), once a block */
        int32_t sx = ear_x(t, SAMPLE_X, SX_STRETCH), sh = ear_x(t, SAMPLE_X, SX_SHIFT);
        shape = sx || sh;                               /* (beta45: REV and PING too, the grains read the way it goes) */
        if (shape) {
            tinc = (uint32_t)(umul64(inc, ear_ratio(sx * -6)) >> 16);   /* (x 4 longer at 63 .. x 4 shorter at -64) */
            rinc = (uint32_t)(umul64(inc, ear_ratio(sh * 16)) >> 16);
            if (rinc > (16u << 16)) rinc = 16u << 16;
        } else
            ev->gon = 0;
    }
    if (ct)                                             /* CONTRAST: the gain, ramped across the block (ear.c) */
        cgd = ear_ct_step(ev, ct, cg, n);
    else
        cg = 4096;
    k = ear_tone_k(clamp(p[P_E6], -64, 63) + 64);
    d = clamp(p[P_E7], 0, 127);
    lo = (uint32_t)ev->lo << 16;
    hi = (uint32_t)ev->hi << 16;
    {   /* XFADE (LOOP): xf frames at the end fade into the start's first xf; the loop from lo + xf after the first time */
        uint32_t xf = mode == SM_LOOP ? (uint32_t)ear_x(t, SAMPLE_X, SX_XFADE) * ((uint32_t)ev->hi - ev->lo) / 254u : 0u;
        xz = xf >= 16u ? hi - (xf << 16) : hi;
        xr = xf >= 16u ? 0x7FFFFFFFu / xf : 0u;          /* (2^31 / xf: a frame's step of the fade, Q31) */
        xl = xf >= 16u ? xf << 16 : 0u;
        fl = mode != SM_LOOP ? (uint32_t)ear_x(t, SAMPLE_X, SX_XFADE) * ((uint32_t)ev->hi - ev->lo) / 254u : 0u;
        fr2 = fl ? 0x7FFFFFFFu / fl : 0u;
    }
    for (i = 0; i < n; i++) {
        uint32_t pos = ev->pos[0], rem;
        int32_t x;
        if (shape && !ev->gon && ev->age >= EAR_ATT) {  /* the attack over: the grains from here, the first at its peak
                                                         * (no seam), the second from nothing */
            ev->gp[0][0] = ev->gp[0][1] = pos;
            memset(ev->g, 0, sizeof ev->g);
            ev->gph = (uint16_t)(SMP_GL / 2u);
            ev->gon = 1;
        }
        if (ev->age < 0xFFFFu)
            ev->age++;
        if (ev->gon) {                                  /* two grains, their triangles 1 together; one at its end begins
                                                         * again where the time is */
            uint32_t ph = ev->gph, j, q;
            int32_t w0 = (int32_t)((ph < SMP_GL / 2u ? ph : SMP_GL - ph) * (65536u / SMP_GL)), x0, x1;
            x0 = ev->gp[0][0] < hi ? srd_lerp(&ev->g[0], s, ev->gp[0][0], 0) : 0;
            x1 = ev->gp[0][1] < hi ? srd_lerp(&ev->g[1], s, ev->gp[0][1], 0) : 0;
            x = (int32_t)(((int64_t)x0 * w0 + (int64_t)x1 * (32768 - w0)) >> 15);
            for (j = 0; j < 2u; j++) {
                q = ev->gp[0][j];
                if (q < hi && ev->dir)                  /* (backwards: the grain read backwards, silent at the start) */
                    q = q >= lo + rinc ? q - rinc : hi;
                else if (q < hi) {
                    q += rinc;
                    if (q >= hi && mode == SM_LOOP)     /* (round the loop: the grain goes on from its start) */
                        q = lo + xl + (q - hi) % (hi - lo - xl);
                }
                ev->gp[0][j] = q;
            }
            ph++;
            j = ph >= SMP_GL ? 0u : ph == SMP_GL / 2u ? 1u : 2u;
            ev->gph = (uint16_t)(ph >= SMP_GL ? 0u : ph);
            if (j < 2u)
                ev->gp[0][j] = pos;
        } else
            x = srd_lerp(&ev->r[0], s, pos, 0);
        if (pos >= xz && !ev->dir && !ev->gon) {        /* XFADE: the start under the end, equal gain */
            uint32_t f = pos - xz, a = (uint32_t)(umul64(f, xr) >> 39);    /* (f / xl, 0 .. 256: a quarter of SINE) */
            int32_t y = srd_lerp(&ev->r[1], s, lo + f, 0);
            if (a > 256u) a = 256u;
            x = mulq15(y, SINE[a]) + mulq15(x, SINE[256u - a]);   /* (sin, cos: equal power) */
        }
        if (!ev->dir) {
            pos += tinc;
            if (pos >= hi) {
                if (mode == SM_LOOP)
                    pos = lo + xl + (pos - hi) % (hi - lo - xl);
                else if (mode == SM_PING) {
                    pos = hi - 65536u - (pos - hi) % (hi - lo);
                    ev->dir = 1;
                } else {
                    ev->done = 1;
                    pos = hi - 1u;
                }
            }
            rem = (hi - pos) >> 16;
        } else {
            if (pos < lo + tinc) {
                if (mode == SM_PING) {
                    pos = lo + (tinc - (pos - lo));
                    ev->dir = 0;
                } else {
                    ev->done = 1;
                    pos = lo;
                }
            } else
                pos -= tinc;
            rem = (pos - lo) >> 16;
        }
        ev->pos[0] = pos;
        if (rem < 128u && mode != SM_LOOP && mode != SM_PING)   /* (the end: 128 frames to 0, no click) */
            x = x * (int32_t)rem >> 7;
        if (rem < fl)                                   /* (beta45) FADE (XFADE's knob out of LOOP): the last part
                                                         * of the region to 0 (PING: a dip at each turn) */
            x = (int32_t)(((int64_t)x * (int64_t)umul64(rem, fr2)) >> 31);
        if (ct)                                         /* CONTRAST: the level followed */
            x = ear_ct(ev, x, &cg, cgd);
        x = ear_destroy(&ev->td, ear_tone(&ev->td, x, k), d);
        x = voice_amp(mulq15(x, g), m, i);
        if (ev->pan)
            ear_pan(out, i, x, ev->pan, off);
        else
            out[i] += x;
        if (ev->done)
            break;
    }
    ev->cg = (int16_t)cg;
}
/* (beta27, the owner: "the ADSR does nothing on some engines") every mode the envelope's ATK DEC SUS: ONE, REV and
 * SLICE play to their end, the key let go keeps them where the envelope is (no REL: done() ends them); LOOP, PING and
 * GATE the whole ADSR. CHOKE (lane) lets a one-shot go too */
static int32_t sample_amp(struct track *t, voice_t *v, int32_t adsr)
{
    ear_v_t *ev = EV(t, v);
    (void)t;
    /* (beta31, the owner: "envelope deberia funcionar sobre los motores en todos los modos") ONE, REV and SLICE let go
     * of the key: ENV's release as in every other MODE; REL at its top (127) the one-shot as it was, to the sample's end */
    if ((ev->mode == SM_ONE || ev->mode == SM_REV || ev->mode == SM_SLICE) && !ev->lane && v->stage == 3u && t->p[P_REL] >= 127)
        v->stage = 2;
    return adsr;
}
static int sample_done(struct track *t, voice_t *v) { return EV(t, v)->done; }
static void sample_block(struct track *t)
{
    if (ear_x(t, SAMPLE_X, 2))
        ear_sides();
}
static uint32_t sample_post(struct track *t, int32_t *out, uint32_t n)
{
    uint32_t k, live = 0;
    for (k = 0; k < NVOICE; k++)
        live |= t->v[k].active;
    k = ear_morph(t, out, n, live);                     /* (beta44) MORPH */
    return ear_comb(t, out, n, clamp(t->p[P_E5], 0, 127), live | k) | k;
}

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLER",
    .page_title = {"SAMPLE", "WARP", "KEYS", "REC", "SHAPE"},
    .edit = {
        {"SLOT", F_ENUM, 0, 15, 8, N_EAR_SLOT},
        {"START", F_PCT, 0, 127, 0, 0},
        {"LENGTH", F_PCT, 0, 127, 127, 0},
        {"MODE", F_ENUM, 0, 5, SM_GATE, N_SMP_MODE},
        {"TUNE", F_SEMI, -24, 24, 0, 0},
        {"FEEDBK", F_PCT, 0, 127, 0, 0},
        {"TONE", F_BIPCT, -64, 63, 0, 0},
        {"DESTROY", F_PCT, 0, 127, 0, 0},
    },
    .xd = SAMPLE_X,
    .nx = 12,
    .presets = SAMPLE_PRESETS,
    .npresets = sizeof SAMPLE_PRESETS / sizeof SAMPLE_PRESETS[0],
    .knob = {P_E0, P_E1, P_E2, P_E6},
    .sampled = 1,
    .ownenv = 1,
    .note_on = sample_note_on,
    .render = sample_render,
    .amp = sample_amp,
    .done = sample_done,
    .block = sample_block,
    .post = sample_post,
};
