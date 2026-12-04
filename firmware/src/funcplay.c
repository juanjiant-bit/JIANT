/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (funcplay, the owner: "FUNC to play, not a music box") a FUNC part played live, its state in eng_lofi.c fp_t. Every
 * change on the formula's own time, P (Q16 beats; a 1/16 2^14, a bar 2^18), so it stays in tempo; nothing kept in the
 * formula (the recipes have no state).
 *   GROOVE   (every recipe, from outside it) DENSITY: its music calls' hits and notes thinned or retriggered each 1/16
 *            and eu()'s steps taken or added, by a hash of the step (fvm_music.c fu_music, fvm_func_run.c fu_eu);
 *            SWING: the odd 1/16s later (P bent inside each 1/8); COMPLEX: a share of the steps read 3 or 13 steps on
 *            (broken, three against four; the same every 4 bars); RANGE: a share of the notes (the calls', and w's
 *            per step) an octave down or up
 *   LAYERS   a second recipe B (its preset's knobs) on the same P, BLEND between them (A .. both at 3/4 .. B), B
 *            muted by its key; two parts at once (fp_b)
 * (funcui, the owner: "the keys hits and modifiers, recorded as sequences, stacked on a step") the keys (seq.c key_on /
 * key_off: first, before DRONE CLAY's strike (clay.c clay_kb), the selected FUNC part's alone, KEYS ON and RUN PLAY playing or FREE; a layer button
 * held, SCENE, the DRUM grid first, as ever), FK_MAP:
 *   HITS     the whites F3 .. F4: 1 1+ 2 2+ 3 3+ 4 4+, the step plays what the formula plays at that eighth of the bar
 *            it is in (its time read there: the recipe's own drums, stabs, notes; any recipe, FUSE, CUSTOM)
 *   RATCHETS the whites G4 .. E5: x2 x3 x4 x5 x6 x8, the step in that many parts, each its start again
 *   MODS     the blacks: ACC MUTE SWAP (F#3 G#3 A#3), UP DOWN (C#4 D#4: an octave), STUT REV GLITCH (F#4 G#4 A#4: the
 *            step before again, backwards, its 1/64 grains shuffled)
 * Held: live, at once. OCT- held (ui_input.c kx_frame, fk_oct): LATCH, the key's event kept until pressed so again;
 * an OCT+ tap: the latches off. Stacked: k hits and a ratchet R make k x R parts of the step, part j hit j mod k from
 * its start (no voice struck again: nothing cut, the time alone moved). Recording (REC armed, the transport playing):
 * each event onto the step (FUNC's 1/16 grid, the part's LEN), OR'd with what is there; a key down at the next step
 * when it falls in the step's last REC Q x 1/2 (100 %: the nearest), held: into every step it passes; OCT+ held: the
 * steps it passes cleared. The step keeps them (step_t: hit the HITS, lane modes 4..7 the MODS and the ratchet,
 * fs_ev): saved, copied, undone with the pattern; played from the steps whatever plays the part (func_run) */

#define FE_ACC 0x100u                                   /* (the events: hits bits 0..7, the MODS 8..15, ratchet 16..18) */
#define FE_MUTE 0x200u
#define FE_SWAP 0x400u
#define FE_UP 0x800u
#define FE_DOWN 0x1000u
#define FE_STUT 0x2000u
#define FE_REV 0x4000u
#define FE_GLITCH 0x8000u
#define FE_TIME 0x7F8FFu                                /* (what moves the time: hits, UP DOWN STUT REV GLITCH, a ratchet) */
#define FR_N(c) ((uint32_t)(c) + 1u + ((uint32_t)(c) > 5u))   /* the ratchets' parts by code: 0 none (1), x2 x3 x4 x5 x6 x8 */
/* step s's FUNC events (its lane modes 4..7: bits 12..23 of the 24, no melodic part's) */
static uint32_t fs_ev(const step_t *s)
{
    return s->hit | (uint32_t)(s->lm[1] >> 4 | (s->lm[2] & 15u) << 4) << 8 | (uint32_t)(s->lm[2] >> 4 & 7u) << 16;
}
static void fs_put(step_t *s, uint32_t e)
{
    s->hit = (uint8_t)e;
    s->lm[1] = (uint8_t)((s->lm[1] & 15u) | (e >> 8 & 15u) << 4);
    s->lm[2] = (uint8_t)((e >> 12 & 15u) | (e >> 16 & 7u) << 4);
}
static uint32_t fs_len(const track_t *t) { return (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP); }
/* the keys (a bit each by FK_MAP's code - 1: the HITS 0 .. 7, the ratchets 8 .. 13, the MODS 14 .. 21) as events (the
 * highest ratchet's code) */
static uint32_t fk_ev(uint32_t k)
{
    uint32_t r = k >> 8 & 63u, c = 0;
    while (r) { c++; r >>= 1; }
    return (k & 0xFFu) | (k >> 6 & 0xFF00u) | c << 16;
}
/* (v1.3b1) DRUM-F's step: its hits and accents the sounds' (the DRUM grid's, seq.c plays them as DRUM-W's), the keys'
 * MODS and ratchet in cnm (a component's N:M, none on a DRUM-F step) */
static uint32_t ft_ev(const track_t *t, const step_t *s)
{
    return t->eng_req == ENGI_DRUMF ? (uint32_t)s->cnm[0] << 8 | (uint32_t)(s->cnm[1] & 7u) << 16 : fs_ev(s);
}
static void ft_put(const track_t *t, step_t *s, uint32_t e)
{
    if (t->eng_req != ENGI_DRUMF) { fs_put(s, e); return; }
    s->cnm[0] = (uint8_t)(e >> 8);
    s->cnm[1] = (uint8_t)(e >> 16);
}
/* the events at P on part t: its step's, the keys held and latched (a ratchet held over the step's) */
static uint32_t fp_ev(const track_t *t, const fp_t *f, uint32_t P)
{
    uint32_t e = ft_ev(t, &t->step[(P >> 14) % fs_len(t)]), k = fk_ev(f->held | f->lat);
    return k >> 16 ? (e & ~0x70000u) | k : e | k;
}
/* ---- the render's side (eng_lofi.c lofi_func_render) */
static int func_live(const track_t *t)                 /* anything to do: else the formula as before, bit for bit */
{
    const fp_t *f = &fp_st[(uint32_t)(t - trk) % NTRK];
    const int16_t *p = t->p;
    return (p[P_FDEN] | p[P_FRNG] | p[P_FSWG] | p[P_FFB] | (p[P_FCPX] ^ 127)) || f->held || f->lat || f->ev ||   /* (the
                                                         * steps' events: func_tick's) */
           t->eng_req == ENGI_DRUMF;                    /* (v1.2b2: DRUM-F's lanes always) */
}
/* (v1.2b2) DRUM-F: its lanes' TUNE DECAY SWEEP (KICK SNARE HAT PERC), and GLITCH HUMAN ACCENT, FILL: part
 * parameters a FUNC part never sounds by (eng_lofi.c drumf_pdesc: the slots and why each is free). The keys' HITS,
 * ratchets and MODS move its formula's time as FUNC's (fe_tp): its lanes follow */
static const uint8_t DF_ID[4][3] = {{P_LN1, P_LN2, P_LN3}, {P_LN4, P_LN5, P_LN6}, {P_ARATE, P_AOCT, P_AGATE},
                                    {P_ASWING, P_APROB, P_AORDER}};
/* the block's sounds (fvm_music.c fdrum): DECAY 0 .. 127 a length of 2^8 .. 2^16 samples (5.8 ms .. 1.5 s), its
 * reciprocal once here, not a division a sample; (v1.3b1) eight, as DRUM's lanes: the four others their parent's knobs
 * (DF_PAR) a little apart (CLAP all noise, shorter; HATOP four times as long; TOM a fifth down and longer; RIM an octave
 * up, an eighth as long); lim each one's length in beats (df_run) at bps samples a beat */
static const uint8_t DF_PAR[8] = {0, 1, 1, 2, 2, 3, 3, 3};
static __attribute__((noinline)) void df_lanes(const track_t *t, dfl_t *d, uint32_t bps)
{
    static const uint8_t NOTE[4] = {33, 54, 103, 45};
    static const int8_t DN[8] = {0, 0, 0, 0, 0, -7, 12, 0};
    static const uint8_t DS[8] = {3, 3, 2, 3, 5, 4, 0, 3};   /* (its length x 2^(DS - 3)) */
    uint32_t l, v, x, r;
    d->hum = (uint8_t)clamp(t->p[P_KEY], 0, 127);
    d->acc = (uint8_t)(clamp(fp_kp[(uint32_t)(t - trk) % NTRK][FK_BTONE], -64, 63) + 64);   /* (64: none) */
    for (l = 0; l < 8u; l++) {
        const uint8_t *id = DF_ID[DF_PAR[l]];
        v = (uint32_t)clamp(t->p[id[1]], 0, 127) * 128u / 127u;
        x = (16u + (v & 15u)) << (8u + v / 16u) >> 4;
        x = x << DS[l] >> 3;
        if (x < 256u) x = 256u;
        for (r = 0; x >> r >= 32768u; r++) {}
        d->dur[l] = x; d->sh[l] = (uint8_t)r; d->rcp[l] = (32767u << 15) / (x >> r);
        d->lim[l] = ((x + ((uint32_t)d->hum << 2) + 1u) << 8) / (bps ? bps : FS / 2u) + 1u << 8;
        d->inc[l] = pitch_inc((uint32_t)clamp(NOTE[DF_PAR[l]] + t->p[id[0]] + DN[l], 0, 127) * 16u);
        d->sw[l] = (uint8_t)(l == 2u ? 127 : clamp(t->p[id[2]], 0, 127));
    }
}
/* (v1.3b1, the owner's "a classic drum machine") DRUM-F's sounds struck (voice.c trk_note_on: the steps' hits as
 * DRUM-W's, seq.c, their chance, modes, ratchets; the keys; MIDI, GM's): each plays from its strike (its P as played,
 * fp_t lp) until its length is over, its age on P as the groove, the events and the fills bent it; a ratchet held or on
 * the step, struck again each part. HATOP choked by HATCL */
static const uint8_t DF_GAIN[8] = {128, 96, 84, 70, 60, 92, 72, 78};   /* (each sound in the kit, Q7) */
static __attribute__((noinline)) void df_run(const track_t *t, const fvm_env_t *e, uint32_t n, uint32_t *Y)
{
    fp_t *f = &fp_st[(uint32_t)(t - trk) % NTRK];
    const dfl_t *d = e->fx->dl;
    const uint32_t *P = e->arr[FA_BEAT];
    uint32_t i, l, g[8], r = e->u[FU_VEL] >> 16 & 7u, rm = r ? (0x4000u / FR_N(r)) : 0u;
    for (l = 0; l < 8u; l++) {
        if ((f->lpend & f->lon) >> l & 1u) f->lp[l] += P[0];      /* (struck since the block before: from this one's start) */
        else if ((int32_t)(P[0] - f->lp[l]) < -0x4000) f->lon &= (uint8_t)~(1u << l);   /* (a strike of a run before: gone) */
        g[l] = f->lon >> l & 1u ? DF_GAIN[l] * (uint32_t)clamp(t->p[P_E2 + DF_PAR[l]], 0, 127) * f->lvel[l] >> 7 : 0u;
    }
    f->lpend = 0;
    for (i = 0; i < n; i++) {
        uint32_t a3 = ~0u;
        int32_t y = 0;
        for (l = 0; l < 8u; l++) {
            uint32_t age = P[i] - f->lp[l], gl = g[l];
            if (!gl || (int32_t)age < 0) continue;
            if (rm && age < 0x4000u) age %= rm;         /* (a ratchet: each part from its start) */
            if (age >= d->lim[l] >> (f->lsh >> l & 1u)) continue;   /* (SHORT: half as long) */
            if (l == 3u) a3 = age;
            if (l == 4u && a3 < age) continue;          /* HATOP: a closed hat after it, gone */
            y += (int32_t)fdrum(l, age, e, i) * (int32_t)gl >> 14;
        }
        Y[i] = (uint32_t)y;
    }
}
/* voice.c trk_note_on: a note on DRUM-F part t (its formula's own voice aside): the sound it is (GM's, DRUM's lanes),
 * struck now at vel (the step's TOUCH: SHORT, GHOST, FLAM a 1/64 late); stopped, the part's voice first, the sounds
 * alone in it */
static __attribute__((noinline, minsize)) int df_note(track_t *t, uint32_t note, uint32_t vel)
{
    fp_t *f = &fp_st[trk_index(t) % NTRK];
    uint32_t l = drum_lane(note), tch = t->dtch, v = t->v[t->m_vi % NVOICE].active && t->v[t->m_vi % NVOICE].gate;
    if (!v && !song.playing) { func_seq = 2; seq_note_on(t, 60, 110); func_seq = 0; }
    f->lp[l] = tch == 3u ? 0x100u : 0u;                 /* (from the next block's P: df_run) */
    f->lpend |= (uint8_t)(1u << l);
    f->lvel[l] = (uint8_t)(tch == 2u ? vel * 2u / 5u : vel);
    f->lsh = (uint8_t)(tch == 1u ? f->lsh | 1u << l : f->lsh & ~(1u << l));
    f->lon |= (uint8_t)(1u << l);
    if (!func_seq) {                                    /* (a key's, MIDI's: the knobs its sound's, its card) */
        f->sel = (uint8_t)l;
        clay_kev(trk_index(t), 5u, 0x40u | l | (vel > 126u ? 8u : 0u), 0u, 0u);
    }
    return 1;
}
/* the block's: COMPLEX's and RANGE's step (its pick), SWING's two slopes; the run's events; (v1.2b2 DRUM-F) GLITCH, FILL */
typedef struct { uint32_t ck, co, rc, one, seed, S, r1, r2, cpx; int32_t ro, rng; uint32_t glt, afl; } fp_q_t;
/* (funcui) real P r through the step's events e: the HITS (that eighth of the bar), the ratchet's parts each from its
 * start, UP DOWN (the part at twice, half the speed), STUT (the step before), REV, GLITCH; SWAP with one layer (one:
 * beats 1 and 2, 3 and 4 swapped, two bars on: its other chord) */
static __attribute__((noinline)) uint32_t fe_tp(uint32_t x, uint32_t e, uint32_t one)
{
    if (e & FE_TIME) {
        uint32_t h = e & 255u, k = 0, i, pr, j = 0, o = x & 0x3FFFu, pl = 0x4000u, src = x & ~0x3FFFu;
        for (i = h; i; i &= i - 1u) k++;
        pr = (k ? k : 1u) * FR_N(e >> 16 & 7u);
        if (pr > 1u) {                                  /* the step in parts, each its start */
            j = o * pr >> 14; pl = 0x4000u / pr; o -= j * pl;
            if (o >= pl) o = pl - 1u;
        }
        if (k) {                                        /* part j: hit j mod k, that eighth of the bar */
            uint32_t m = j % k;
            for (i = 0; i < 8u && !((h >> i & 1u) && !m--); i++) {}
            src = (x & ~0x3FFFFu) + (i & 7u) * 0x8000u;
        }
        if (e & FE_UP) o = (o << 1) % pl;
        if (e & FE_DOWN) o >>= 1;
        if ((e & FE_STUT) && src >= 0x4000u) src -= 0x4000u;
        if (e & FE_REV) o = pl - 1u - o;
        if (e & FE_GLITCH) o = (o & 0x3FFu) | (fvm_hash((o >> 10) * 0x9E3779B1u ^ x >> 14) & (pl - 1u) & ~0x3FFu);
        x = src + o;
    }
    return (e & FE_SWAP) && one ? x ^ 0x90000u : x;
}
/* real P r -> the formula's: the groove (COMPLEX, SWING) */
static __attribute__((noinline)) uint32_t func_tp(const fp_t *f, fp_q_t *q, uint32_t r)
{
    uint32_t x = r, d;
    (void)f;
    if (q->afl) {                                       /* (v1.2b2 DRUM-F) FILL: the phrase's last beat (or two), a fill of
                                                         * the bar's hash: a roll, a stutter, reversed, doubled */
        uint32_t bar = x >> 18, per = q->afl > 84u ? 1u : q->afl > 42u ? 2u : 4u, fs = (bar << 18) | (q->afl > 110u ? 0x20000u : 0x30000u);
        if ((bar + 1u) % per == 0u && x >= fs) {
            uint32_t k = fvm_hash(bar * 0x9E3779B1u ^ q->seed) & 3u;
            d = x - fs;
            x = k == 0u ? (x & ~0x3FFFu) | (x & (d < 0x8000u ? 0x1FFFu : 0xFFFu)) : k == 1u ? fs + (d & 0x7FFFu) :
                k == 2u ? fs - d : fs + 2u * d;
        }
    }
    if (q->glt) {                                       /* (v1.2b2 DRUM-F) GLITCH: a 1/16's hashed chance (the same every
                                                         * 4 bars) of a repeat of its 1/32, a 1/64 ratchet, its reverse, the
                                                         * 1/16 before again */
        uint32_t h = fvm_hash((x >> 14 & 63u) * 0x2545F491u ^ q->seed ^ 0xD1Fu), o = x & 0x3FFFu, b0 = x & ~0x3FFFu;
        if ((h & 127u) < q->glt)
            x = (h >> 8 & 3u) == 0u ? b0 | (o & 0x1FFFu) : (h >> 8 & 3u) == 1u ? b0 | (o & 0xFFFu) :
                (h >> 8 & 3u) == 2u ? b0 | (0x3FFFu - o) : b0 - 0x4000u + o;
    }
    if (q->cpx) {
        if (x >> 14 != q->ck) {
            uint32_t h = fvm_hash((x >> 14 & 63u) * 0x9E3779B1u ^ q->seed);
            q->ck = x >> 14;
            q->co = (h & 127u) < q->cpx ? (h >> 8 & 1u ? 3u : 13u) : 0u;
        }
        x = (x & ~0x3C000u) | (((x >> 14) + q->co) & 15u) << 14;
    }
    if (q->S) {
        d = x & 0x7FFFu;
        d = d < 0x4000u + q->S ? d * q->r1 >> 16 : 0x4000u + ((d - 0x4000u - q->S) * q->r2 >> 16);
        x = (x & ~0x7FFFu) | d;
    }
    return x & 0x7FFFFFFFu;
}
/* the block of FUNC part t: each run a 1/16's (its events), the groove; A (and B) run on it */
static __attribute__((noinline)) uint32_t func_run(track_t *t, voice_t *v, const fvm_prog_t *pa, fvm_env_t *en, uint32_t n,
                                               uint32_t *Y, uint32_t *W, uint32_t *P)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, a, b, i, k, L, Yb[LOFI_N], fb = (uint32_t)clamp(t->p[P_FFB], 0, 20),
             x = (uint32_t)fp_kp[tr][0] & 127u, gp, PB[LOFI_N], WB[LOFI_N];
    fp_t *f = &fp_st[tr];
    uint32_t r0 = (f->act & 7u) ^ 3u, r1 = (f->act >> 3 & 7u) ^ 3u;   /* (func-rate) the RATEs, B OCT as playing */
    int32_t ob = (int32_t)((f->act >> 6 & 7u) ^ 2u) - 2, tb = fp_kp[tr][FK_BTONE];
    const fvm_prog_t *pb = 0;
    fp_q_t q;
    fu_cx_t cx[1];
    dfl_t dl;
    int df = t->eng_req == ENGI_DRUMF;                  /* (v1.2b2) DRUM-F: its lanes, no layer B */
    if (df) { fb = 0; df_lanes(t, &dl, en->u[FU_BPS]); }
    fn_speed(P, n, f->act & ~7u);                       /* (v1.1b12 speed) SPEED: the events and the groove on it too */
    f->lastP = P[n - 1u];
    for (k = 0; k < 2u && fb; k++)                      /* layer B: its slot (func_b_poll) */
        if (fp_b[k].tr == tr + 1u && fp_b[k].form == fb && fp_b[k].p.n) pb = &fp_b[k].p;   /* (v1.2: FUSE's B, a recipe,
                                                         * may share it) */
    uint32_t la = func_lv(func_form(t)), lb = pb ? func_lv(fb) : 0u, lm = la;   /* (func-level) each its FORM's level,
                                                         * under the louder's while B sounds (after: lofi_func_render) */
    for (a = 0; a < n; a = b) {
        uint32_t g[2], xx, ev = fp_ev(t, f, P[a]), ra = P[a], dq;
        int32_t up = (ev & FE_UP ? 12 : 0) - (ev & FE_DOWN ? 12 : 0);
        for (b = a + 1u; b < n && !((P[b] ^ P[a]) >> 14); b++) {}   /* (a run: one 1/16, its events) */
        dq = ((P[b - 1u] - ra) << 8) / (b - a > 1u ? b - a - 1u : 1u);   /* (the strikes' time: P as played) */
        xx = (ev & FE_SWAP) && pb ? 127u - x : x;
        memset(&q, 0, sizeof q);
        q.one = !pb;
        q.seed = en->u[FU_D] * 0x85EBCA77u + 0x1234u;
        q.cpx = 127u - (uint32_t)clamp(t->p[P_FCPX], 0, 127);
        q.S = (uint32_t)clamp(t->p[P_FSWG], 0, 127) * 47u;
        q.r1 = (0x4000u << 16) / (0x4000u + q.S);
        q.r2 = (0x4000u << 16) / (0x4000u - q.S);
        q.rng = df ? 0 : clamp(t->p[P_FRNG], -64, 64);
        q.ck = q.rc = ~0u;
        if (df) {
            q.glt = (f->held | f->lat) >> 24 & 1u ? 127u : (uint32_t)clamp(t->p[P_AHOLD], 0, 127);   /* (v1.3b1: CHAOS held,
                                                         * all of it) */
            q.afl = (uint32_t)clamp(t->p[P_FRNG], 0, 127);
        }
        cx[0].dens = (int8_t)clamp(t->p[P_FDEN], -64, 64);
        cx[0].range = (int8_t)q.rng;
        cx[0].notes = 0;
        cx[0].seed = q.seed;
        cx[0].mask = 0;
        cx[0].dl = df ? &dl : 0;
        for (i = a; i < b; i++) {
            P[i] = func_tp(f, &q, ev ? fe_tp(P[i], ev, q.one) : P[i]);
            if (q.rng) {                                /* RANGE on w: the step's octave */
                if (P[i] >> 14 != q.rc) {
                    int32_t h = (int32_t)(fvm_hash((P[i] >> 14) * 0x27D4EB2Fu ^ q.seed) & 127u);
                    q.rc = P[i] >> 14;
                    q.ro = h < 2 * q.rng ? 1 : h < -2 * q.rng ? -1 : 0;
                }
                W[i] = q.ro > 0 ? W[i] << 1 : q.ro < 0 ? W[i] >> 1 : W[i];
            }
        }
        if (pb && r1 != r0) fn_rate(P + a, PB + a, b - a, r1);   /* (func-rate) B on its own RATE, */
        if (pb && ob) for (i = a; i < b; i++) WB[i] = ob > 0 ? W[i] << ob : W[i] >> -ob;   /* its octaves */
        if (r0 != 3u) fn_rate(P + a, P + a, b - a, r0);   /* A on its own */
        gp = v->ph[1] ? v->ph[1] - 1u : xx << 8;        /* (func-smooth) BLEND (Q8) gliding, an eighth a block */
        {   int32_t dx = (int32_t)(xx << 8) - (int32_t)gp; gp = dx >> 3 ? gp + (uint32_t)(dx >> 3) : xx << 8; v->ph[1] = gp + 1u; }
        g[0] = gp < 43u * 256u || !pb ? 32768u : ((127u << 8) - gp) * 387u >> 8;   /* BLEND: A full to a third, both 3/4
                                                         * in the middle */
        lm = gp && lb > la ? lb : la;
        g[0] = g[0] * la / lm;
        g[1] = !pb ? 0u : func_brel(t, fb, gp > 84u * 256u ? 32768u : gp * 387u >> 8, lm);   /* (func-level) at its level, */
        g[1] -= (g[1] >> 2) * (g[0] >> 1) >> 14;        /* under A as much as A plays (-2.5 dB, the owner: "B too strong") */
        if (ev & FE_MUTE) g[0] = g[1] = 0u;             /* (funcui) MUTE, ACC (+3.5 dB) the step */
        else if (ev & FE_ACC) { g[0] += g[0] / 2u; g[1] += g[1] / 2u; }
        for (L = 0; L < 2u; L++) {                      /* A, then B (its preset's knobs) on the same time */
            fvm_env_t e = *en;
            uint32_t *o = L ? Yb : Y;
            if (!g[L]) { if (!L) memset(Y + a, 0, (b - a) * sizeof *Y); continue; }
            if (L) {
                for (k = 0; k < 4u; k++) {
                    uint32_t c = (uint32_t)FUNC_PRESETS[fb - 1u].e[2u + k] & 127u;
                    e.u[FU_A + k] = c * 2u; e.u[FU_AF + k] = c * 65536u / 127u;
                }
                xm_env(&e, pb);
                e.txt = pb->func & 2u ? (const char *)pb->pool : 0;   /* (v1.2) its own sx() sq() strings, not A's */
            }
            for (k = 0; k < FA_N; k++) e.arr[k] = e.arr[k] ? e.arr[k] + a : 0;
            if (df) e.u[FU_VEL] = ev;                   /* (v1.3b1) DRUM-F: the run's events (df_run: its ratchet) */
            if (L && r1 != r0) e.arr[FA_BEAT] = PB + a;
            if (L && ob) e.arr[FA_W] = WB + a;
            e.fx = cx;
            if (!L && (ev & FE_SWAP) && func_form(t) == FUNC_BANK) e.u[FU_CF] = 65536u - e.u[FU_CF];   /* (FUSE: MORPH turned) */
            e.u[FU_NOTE] = (uint32_t)clamp((int32_t)e.u[FU_NOTE] + up + (L && (t->p[P_E7] < 1 || t->p[P_E7] >= (int)FUNC_BANK) ?
                                           func_key(t) : 0) + (hm_n && func_song(t) && !hm_rootkey(tr) ?
                                           (!L && func_form(t) == FUNC_BANK ? 0 : hm_semi(t)) : 0), 0, 127);   /*
                                                         * (funcbank: BANK its own chord, func_bank_chord) */
            if (L && (pb->lib & 31u) > 1u && (pa->lib & 31u) <= 1u)   /* (Phase C) B with the library's state: the
                                                         * voice's words, while A keeps none of its own (else silent) */
                func_lenv(t, v, pb, &e);
            if (L) lofi_run(pb, &e, &lofi_work[MC_CPU() & 1u], b - a, o + a);
            else func_arun(t, v, pa, &e, b - a, o + a);
            if (L && tb)                                /* (func-rate) B TONE: a tilt about ~800 Hz, 0 as it is */
                for (i = a; i < b; i++) {
                    int32_t y = (int32_t)Yb[i] >> 1;
                    f->bty += (y - f->bty) * 6700 >> 15;
                    Yb[i] = (uint32_t)((f->bty + ((y - f->bty) * (64 + tb) >> 6)) * 2);
                }
        }
        if (pb || g[0] != 32768u)
            for (i = a; i < b; i++)
                Y[i] = (uint32_t)((((int32_t)Y[i] >> 1) * (int32_t)g[0] >> 14) + (g[1] ? ((int32_t)Yb[i] >> 1) * (int32_t)(g[1] >> 1) >> 13 : 0));
        if (ev & FE_TIME) {                             /* each part struck: from full down to a third (REV: up to full),
                                                         * GLITCH a quarter of its grains out; a held sound played too */
            uint32_t h = ev & 255u, pr = 1u, pl, o, gn;
            for (; h; h &= h - 1u) pr++;
            pr = (pr > 1u ? pr - 1u : 1u) * FR_N(ev >> 16 & 7u);
            pl = 0x4000u / pr;
            for (i = a; i < b; i++) {
                o = (ra + (dq * (i - a) >> 8)) & 0x3FFFu;
                gn = o % pl * 22000u / pl;
                gn = (ev & FE_GLITCH) && !(fvm_hash((o >> 10) ^ ra >> 14) & 3u) ? 0u : 32768u - (ev & FE_REV ? 22000u - gn : gn);
                Y[i] = (uint32_t)(((int32_t)Y[i] >> 1) * (int32_t)gn >> 14);
            }
        }
    }
    return lm;
}
/* ---- the keys' (audio, core 0) */
static volatile uint8_t fk_oct __attribute__((section(".eu_keep")));   /* (ui_input.c kx_frame) bit 0 OCT- held (LATCH), 1 OCT+
                                                         * (ERASE); (.eu_keep: RAM's own .bss where it was; fv_boot zeroes it) */
/* whites F3 .. F4 the HITS (1 .. 8), G4 .. E5 the ratchets (9 .. 14: x2 .. x8), the blacks the MODS (15 .. 22: ACC MUTE
 * SWAP UP DOWN STUT REV GLITCH); 0 none (C#5 D#5 F5 F#5 G5) */
static const uint8_t FK_MAP[27] = {1, 15, 2, 16, 3, 17, 4, 5, 18, 6, 19, 7, 8, 20, 9, 21, 10, 22, 11, 12, 0, 13, 0, 14, 0, 0, 0};
static uint8_t fk_last;                                 /* (the UI's, ui_layer.c fk_map; not fp_t, not .eu_keep) the last */
static uint32_t fk_ms;                                  /* key FUNC took (1 + k), when a key went down or up (fm1_ms) */
/* the selected FUNC part's keys play it: KEYS ON, running by itself (RUN PLAY playing, FREE) */
static int func_keys_live(const track_t *t)
{
    return func_on(t) && !fp_kp[(uint32_t)(t - trk) % NTRK][1] && ((func_song(t) && song.playing) || func_free(t));
}
/* event e onto part t's step: the one P is in, or the next past REC Q's share of it (100 %: the nearest); OR'd with
 * what is there (a ratchet in its place) */
static void fs_or(track_t *t, uint32_t s, uint32_t e)
{
    step_t *st = &t->step[s % fs_len(t)];
    uint32_t o = ft_ev(t, st);
    ft_put(t, st, e & 0x70000u ? (o & ~0x70000u) | e : o | e);
}
static void fs_rec(track_t *t, fp_t *f, uint32_t e)
{
    uint32_t q = (uint32_t)clamp(t->p[P_HRQ], 0, 127), lat = (uint32_t)REC_LAT * 1092u * (uint32_t)clamp(song.g[G_BPM], 20, 300) / (FS / 1000u),
             P = f->lastP - (lat >> 10), s = P >> 14;
    if (!rec_on(t))
        return;
    if ((P & 0x3FFFu) >= 0x4000u - q * 0x2000u / 127u) s++;
    fs_or(t, s, e);
}
/* seq.c key_on / key_off (clay.c clay_kb: FUNC's first; a FUNC or DRUM-F part's keys never DRONE CLAY's): op 1 down, 0 up; 1 if FUNC took the key; its up the one
 * it took down */
static void clay_kev(uint32_t tr, uint32_t kind, uint32_t a, uint32_t b, uint32_t held);   /* (clay.c: the key's card) */
static int func_kb(uint32_t k, track_t *t, int op)
{
    uint32_t tr = song.sel % NTRK, df = t->eng_req == ENGI_DRUMF, c = (df ? DF_KMAP : FK_MAP)[k % 27u], b;
    fp_t *f = &fp_st[tr];
    if (df && (song.grid || c >= 0x40u)) {              /* (v1.3b1) DRUM-F: a sound's key (the grid's black 1 .. 8)
                                                         * plays its note (kb_map: its engine's; voice.c df_note), the
                                                         * upper row accented */
        if (op && c >= 0x48u && !song.grid) kb_velx[k] = 127u ^ 100u;
        return 0;
    }
    b = c ? 1u << (c - 1u) : 0u;
    if (t != &trk[tr] || (op ? !func_keys_live(t) : !func_on(t) || kb_sn[k] != 0))
        return (int)df;                                 /* (v1.3b1: DRUM-F's blacks stopped: nothing, no note) */
    if (df) {                                           /* (v1.3b1) DRUM-F's blacks: FUNC KEYS' events; the card */
        if (op) clay_kev(tr, 5u, c, 0u, 1u);
        else if (clay_ke.kind == 5u) clay_ke.held = 0;
    }
    kb_on[k] = (uint8_t)op;
    kb_sn[k] = 0;
    kb_trk[k] = (uint8_t)tr;                            /* (the expression keys: this part's, never a stale one) */
    if (op) fk_last = (uint8_t)(k + 1u);
    fk_ms = fm1_ms;
    if (!c)
        return 1;
    if (op && (fk_oct & 1u)) f->lat ^= b;              /* LATCH: kept until pressed so again */
    else f->held = op ? f->held | b : f->held & ~b;
    if (op && c < 23u) fs_rec(t, f, fk_ev(b));
    f->rs = (uint8_t)(f->lastP >> 14);                  /* (held: from the next step on) */
    return 1;
}
/* each block of FUNC part tr (lofi_func_render, its latest voice): its steps looked at, whether they hold events (fp_t
 * ev: func_live's); recording, the selected part's keys held (and latched) into each step they reach; OCT+ held, those
 * steps cleared */
static __attribute__((noinline)) void func_tick(uint32_t tr)
{
    track_t *t = &trk[tr % NTRK];
    fp_t *f = &fp_st[tr % NTRK];
    uint32_t s, e = 0;
    for (s = 0; s < NSTEP; s++) e |= t->step[s].hit | (t->step[s].lm[1] >> 4) | t->step[s].lm[2];
    f->ev = (uint8_t)(e != 0);
    s = f->lastP >> 14;
    if (tr != song.sel % NTRK || !rec_on(t) || (uint8_t)s == f->rs)
        return;
    f->rs = (uint8_t)s;
    f->ev = 1u;
    if (fk_oct & 2u) { ft_put(t, &t->step[s % fs_len(t)], 0); return; }
    if (f->held | f->lat) fs_or(t, s, fk_ev(f->held | f->lat));
}
/* (ui_input.c) an OCT+ tap: the latches off */
static void func_unlatch(uint32_t tr) { fp_st[tr % NTRK].lat = 0; }
/* (funcui) the panel's meter (.eu_keep: RAMTEXT's room, zeroed by clay_boot): the selected part's level each 1/16 of
 * the bar (0 .. 255), the 1/16s with an onset; written by its latest voice (lofi_func_render) */
static struct { uint8_t lv[16], tr, st; } fv __attribute__((section(".eu_keep")));
static void fv_put(uint32_t tr, const uint32_t *Y, uint32_t n, uint32_t P);
static void fv_boot(void) { memset(&fv, 0, sizeof fv); fk_oct = 0; fv_put_fp = fv_put; }   /* (main.c clay_boot) */
static __attribute__((noinline)) void fv_put(uint32_t tr, const uint32_t *Y, uint32_t n, uint32_t P)
{
    uint32_t i, pk = 0, s = P >> 14 & 15u;
    func_tick(tr);
    if (tr != song.sel % NTRK)
        return;
    for (i = 0; i < n; i += 2u) { int32_t y = (int32_t)Y[i] >> 1; y ^= y >> 31; if ((uint32_t)y > pk) pk = (uint32_t)y; }
    pk = pk > 32767u ? 255u : pk >> 7;
    if (s != fv.st || fv.tr != tr + 1u) { fv.st = (uint8_t)s; fv.tr = (uint8_t)(tr + 1u); fv.lv[s] = 0; }
    if (pk > fv.lv[s]) fv.lv[s] = (uint8_t)pk;
}
/* ---- the main loop's (engines.c math_poll_ws): layer B compiled into a slot of fp_b, published whole */
static void func_b_poll(gq_work_t *w)
{
    uint32_t k = 0, tr, n, j, fb;
    for (tr = 0; tr < NTRK * 2u && k < 2u; tr++) {      /* (the first two asked, in order: each part's layer, then its
                                                         * FUSE's B when a recipe (v1.2); the same recipe one slot) */
        const track_t *t = &trk[tr >> 1];
        const char *s;
        if (t->eng_req != ENGI_FUNC) continue;
        fb = tr & 1u ? (func_form(t) == FUNC_BANK && func_bank_f(t, 1) <= FVM_NRECIPE ? func_bank_f(t, 1) : 0u)
                     : (uint32_t)clamp(t->p[P_FFB], 0, 20);
        if (!fb || (k && fp_b[0].tr == (tr >> 1) + 1u && fp_b[0].form == fb)) continue;
        if (fp_b[k].tr != (tr >> 1) + 1u || fp_b[k].form != fb) {
            for (s = func_form_text((int32_t)fb), n = 0; s[n]; n++) {}
            if (fvm_compile(&w->cc, FVM_FULL(&w->pg), s, n, 0) || w->pg.p.nstate) continue;
            MATH_PUBLISH_LOCK();
            fp_b[k].tr = 0;
            memcpy(fp_bins[k], w->pg.ins, w->pg.p.n * sizeof *fp_bins[k]);
            fp_b[k].p = w->pg.p;
            fp_b[k].p.ins = fp_bins[k];
            fp_b[k].form = (uint8_t)fb;
            fp_b[k].tr = (uint8_t)((tr >> 1) + 1u);
            MATH_PUBLISH_UNLOCK();
        }
        k++;
    }
    for (j = k; j < 2u; j++) fp_b[j].tr = 0;            /* (a slot let go) */
}
/* (v1.2) part tr's recipe fb in a slot of fp_b, else 0 */
static const fvm_prog_t *fp_slot(uint32_t tr, uint32_t fb)
{
    for (uint32_t k = 0; k < 2u; k++) if (fp_b[k].tr == tr + 1u && fp_b[k].form == fb && fp_b[k].p.n) return &fp_b[k].p;
    return 0;
}
/* (v1.2) a recipe on the SCALE key: its tonic over C while it runs by itself (no key played; FUSE: func_bank_chord's) */
static int32_t func_key(const track_t *t)
{
    return (func_song(t) || func_free(t)) && !func_pitch[(uint32_t)(t - trk) % NTRK] ? clamp(t->p[P_ROOT], 0, 11) : 0;
}

/* ---- (funcbank) BANK: FORM 3's formulas (fvm_bank.c FB_*) on the chord. Their variables, made here a block at a time
 * from FUNC's time P (its RATE, the GROOVE's swing and fills on it already) and the chord:
 *   w w3 w5   the chord's root, third and fifth (turns; their phases the voice's, never reset at a change: fb_ph),
 *             the root in the second octave (C2 .. B2 and up the progression), wd the root 1/128 sharp
 *   T         the 1/16's age (0 .. 1)    s c d  the 1/16s, the bar's 1/16 (0 .. 15), the bars (s c d constant in a run:
 *             the block cut at each 1/16)    P  the beats    t  P x 4096 (bytebeat's time, ~8 kHz at 120 BPM)
 *   D         the chord's age (0 .. 1 over LENGTH)    b  its degree    A  DEF    n  the root's note
 * The chord: SCL > HARMONY's (its LENGTH: 4 BAR a chord each four bars; EXTENS: the third suspended, an add9's, as
 * hm_pick reads it) on PLAY or FREE while the song plays, else the root's own in the part's SCALE (the key's tonic, a
 * key played its note's). MORPH (gliding as the knobs do: fn_knob) between A's and B's samples, equal power, each at
 * its level (FB_LV); B only while it is heard, A only while it is. A's state v->s[6], B's v->s[7] (one each). A is
 * the part's program (math_poll), B its second (wave_prg_b, asked for as it changes: eng_lofi.c func_act; compiled by
 * the main loop, engines.c fvm_serve) */
static const uint16_t FB_SEMI[13] = {4096, 4340, 4598, 4871, 5161, 5468, 5793, 6137, 6502, 6889, 7298, 7732, 8192};   /*
                                                         * 2^(k/12), Q12 */
static uint32_t fb_ph[NTRK * NVOICE][4] __attribute__((section(".bss.funcbank")));   /* each voice's root's, third's, fifth's,
                                                         * the sharp root's phase */
#define FB_SZ __attribute__((noinline, minsize))       /* (flash: once a block, not a sample) */
static FB_SZ int32_t fb_dia(const track_t *t, int32_t x, int32_t d) { return hm_dia(t, x, d) - x; }
/* part t's chord as BANK hears it, for note n (the voice's, 60 its root): its root's note (returned), the third and
 * the fifth over it (semitones) and its degree */
static FB_SZ int32_t func_bank_chord(const track_t *t, int32_t n, int32_t *th, int32_t *fi, int32_t *dg)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK;
    int32_t r, a[2], iv[5];
    *dg = 0;
    if (hm_on(t) && (func_song(t) || func_free(t)) && !hm_rootkey(tr)) {   /* SCL > HARMONY's chord now */
        uint32_t i = hm_now();
        int32_t t0 = 48 + clamp(t->p[P_ROOT], 0, 11), d0 = t0 + fb_dia(t, t0, hm_dg[i]);
        (void)hm_pick(t, i, a, th, iv, &r);
        *fi = (int32_t)hm_cls(i, (uint32_t)clamp(fb_dia(t, d0, 4), 0, 11));   /* (its fifth: the scale's, onto its quality) */
        *dg = hm_dg[i];
        r += n - 72;                                    /* (an octave under the key's: C2 .. ; ROOT, the keys' moves on it) */
    } else {                                            /* the root's own chord in the part's scale */
        r = n - 24 + func_key(t);                       /* (no
                                                         * key: the key's tonic, as HARMONY's: C2 .. B2) */
        *th = fb_dia(t, r, 2);
        *fi = fb_dia(t, r, 4);
    }
    *th = clamp(*th, 2, 5);
    *fi = clamp(*fi, 6, 8);
    return clamp(r, 12, 96);
}
/* the block's set-up: the chord into e (b n D A), the phases' steps d[4], the gains g[2] (0: that side not run) */
static FB_SZ void fb_setup(const track_t *t, const fvm_env_t *en, fvm_env_t *e, uint32_t *d, int32_t *g, uint32_t fa, uint32_t fb, int hb)
{
    int32_t th, fi, dg, r = func_bank_chord(t, (int32_t)en->u[FU_NOTE], &th, &fi, &dg);
    uint32_t inc = pitch_inc((uint32_t)r * 16u) << VH_SH(), mo = en->u[FU_CF] << 14, h = (uint32_t)clamp(song.g[G_HLEN], 0, 4);
    *e = *en;
    d[0] = inc; d[1] = (uint32_t)(umul64(inc, FB_SEMI[th]) >> 12); d[2] = (uint32_t)(umul64(inc, FB_SEMI[fi]) >> 12); d[3] = inc + (inc >> 7);
    g[0] = (fa == fb ? 32767 : sine_i(mo + (1u << 30))) * (int32_t)fu_lv(fa) >> 7;   /* (MORPH, equal power: cos, sin; each
                                                         * at its level: FB_LV, a recipe's FUNC_LV) */
    g[1] = fa == fb || !hb ? 0 : sine_i(mo) * (int32_t)fu_lv(fb) >> 7;
    e->u[FU_AF] = en->u[FU_DF];                         /* A: DEF */
    e->u[FU_A] = en->u[FU_D];
    e->u[FU_B] = (uint32_t)dg;
    e->u[FU_NOTE] = (uint32_t)r;
    e->u[FU_DF] = (en->arr[FA_BEAT][0] & ((1u << (16u + h)) - 1u)) >> h;   /* D: the chord's age */
}
#define FB_ROW (FVM_DEPTH - 6u)                         /* (c1fault) a BANK formula's stack at most (FB_*: up to 6, ARP's;
                                                         * tests/c1stack_test.c) */
/* (v1.2 FUSE) side k's recipe f into x for the run from sample a: its own time and arrays (en's), its preset's knobs, n
 * the chord's root r on the SCALE key (C4 its octave), its state v->s[6 + k]; B's text and the library's words (as the
 * layer's) */
static FB_SZ void fu_renv(track_t *t, voice_t *v, const fvm_env_t *en, fvm_env_t *x, uint32_t k, uint32_t f,
                          const fvm_prog_t *p, const fvm_prog_t *pa, uint32_t r, uint32_t a)
{
    uint32_t j;
    *x = *en;
    for (j = 0; j < FA_N; j++) x->arr[j] = x->arr[j] ? x->arr[j] + a : 0;
    for (j = 0; j < 4u; j++) {
        uint32_t c = (uint32_t)FUNC_PRESETS[f - 1u].e[2u + j] & 127u;
        x->u[FU_A + j] = c * 2u; x->u[FU_AF + j] = c * 65536u / 127u;
    }
    x->u[FU_NOTE] = (uint32_t)clamp((int32_t)r + 24, 0, 127);
    x->state = &v->s[6u + k];
    if (k) {
        x->txt = p->func & 2u ? (const char *)p->pool : 0;
        xm_env(x, p);
        if ((p->lib & 31u) > 1u && (pa->lib & 31u) <= 1u) func_lenv(t, v, p, x);
    }
}
static __attribute__((noinline)) void func_bank_run(track_t *t, voice_t *v, const fvm_prog_t *pa, const fvm_env_t *en, uint32_t n, uint32_t *Y)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, a, b, i, k, j, m, d[4], YB[FVM_BLK], fs[2] = {func_bank_f(t, 0), func_bank_f(t, 1)};
    uint32_t (*X)[FVM_BLK] = lofi_work[MC_CPU() & 1u].s.s + FB_ROW;   /* (c1fault) its variables in the machine's
                                                         * stack above the formulas' own (FB_ROW): 768 B less of core 1's */
    uint32_t *ph = fb_ph[tr * NVOICE + (uint32_t)(v - t->v) % NVOICE], rc = (fs[0] <= FVM_NRECIPE) | (fs[1] <= FVM_NRECIPE) << 1;
    int32_t g[2];
    const fvm_prog_t *pb = fs[1] <= FVM_NRECIPE ? fp_slot(tr, fs[1]) :   /* (v1.2 FUSE: B a recipe, a slot of fp_b) */
                           wave_id_b[tr] == (0x8000u | (fs[1] - FVM_NRECIPE - 1u)) && wave_prg_b[tr].n && wave_prg_b[tr].depth <= FB_ROW ? &wave_prg_b[tr] : 0,
                     *pr[2] = {pa->depth <= FB_ROW || (rc & 1u) ? pa : &fvm_mute, pb};
    const uint32_t *P = en->arr[FA_BEAT];
    fvm_env_t e, x;
    static const uint8_t ARR[6] = {FA_W, FA_XF, FA_IN, FA_X, FA_T, FA_TS};   /* w w3 w5 wd, t T */
    fb_setup(t, en, &e, d, g, fs[0], fs[1], pb != 0);
    for (k = 0; k < 6u; k++) e.arr[ARR[k]] = X[k];
    for (a = 0; a < n; a = b) {                         /* a run: one 1/16, FVM_BLK at most */
        uint32_t st = P[a] >> 14;
        for (b = a + 1u; b < n && b - a < FVM_BLK && P[b] >> 14 == st; b++) {}
        m = b - a;
        for (k = 0; k < 4u; k++) for (i = 0; i < m; i++) { X[k][i] = ph[k] >> 16; ph[k] += d[k]; }
        for (i = 0; i < m; i++) { X[4][i] = P[a + i] >> 4; X[5][i] = (P[a + i] << 2) & 0xFFFFu; }
        e.arr[FA_BEAT] = P + a;
        e.u[FU_STEP] = st; e.u[FU_C] = st & 15u; e.u[FU_D] = st >> 4;
        for (j = 0; j < 2u; j++) {                      /* A (its state v->s[6]), B (v->s[7]); a formula's before a
                                                         * recipe's (v1.2: which may run deeper than FB_ROW, over X) */
            k = rc == 1u ? 1u - j : j;
            uint32_t *o = k ? YB : Y + a;
            if (!g[k]) { memset(o, 0, m * sizeof *o); continue; }
            if (rc >> k & 1u) { fu_renv(t, v, en, &x, k, fs[k], pr[k], pa, e.u[FU_NOTE], a); lofi_run(pr[k], &x, &lofi_work[MC_CPU() & 1u], m, o); }
            else { e.state = &v->s[6u + k]; lofi_run(pr[k], &e, &lofi_work[MC_CPU() & 1u], m, o); }
        }
        for (i = 0; i < m; i++)
            Y[a + i] = (uint32_t)((((int32_t)Y[a + i] >> 2) * g[0] + ((int32_t)YB[i] >> 2) * g[1]) >> 13);
#ifdef FUNCBANK_PEAK
        for (i = 0; i < m; i++) { int32_t y = (int32_t)Y[a + i]; if (y < 0) y = -y; if (y > FUNCBANK_PEAK) FUNCBANK_PEAK = y; }
#endif
    }
}
