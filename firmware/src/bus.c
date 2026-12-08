/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) what every part's chain shares and JIANT FM kept inside its engines: the track FILTER's types and its
 * key tracking (eng_analog.c), the part's stereo sides and bus feeds and the IMAGE of a part (eng_drum.c), the master's
 * CLIP / PUNCH as played and the kick's DUCK (eng_drum.c), and the audio input's block (eng_input.c: usb.c fills it,
 * the recorder and the matrix's FOLLOW read it). */

static int16_t clip_eff, pnch_eff;   /* G_CLIP / G_PUNCH as the master plays them (mod.c macro_master) */
static volatile uint8_t duck_hit;    /* a kick struck (DUCK, fx.c mix_block); (EAR: DRUM-S's KICK lane, eng_drums.c drums_note_on) */
/* what an envelope with a time constant of `us` microseconds keeps over one block, Q16: e^-a with a = CTL / (FS tau)
 * (in Q16: 95108934 / us for a block of 64 at 44.1 kHz), from the series of e^-a up to its a^4 / 24 term, each
 * power truncated to Q16 and each term rounded down on its own; a held at 0.70 (46000), where the fourth order still
 * falls, so a tau under ~1.4 blocks loses half its level each block; 1.0 written as 65535 */
#define DX_BLOCK_A (CTL * 65536.0e6 / FS)
static uint32_t dx_fall(uint32_t us)
{
    uint32_t a = (uint32_t)DX_BLOCK_A / (us | 1u), pw, keep;
    if (a > 46000u)
        a = 46000u;
    pw = (a * a) >> 16;
    keep = 65536u - a + pw / 2u;
    pw = (a * pw) >> 16;
    keep -= pw / 6u;
    pw = (a * pw) >> 16;
    keep += pw / 24u;
    return keep < 65536u ? keep : 65535u;
}

static int32_t uin_l[CTL], uin_r[CTL];                  /* (0.7.5) the input's block (usb.c uac_in_fill) */
static volatile uint8_t uin_on;                         /* this block holds it */

/* (JIANT 0.5) FILTER TYPE (P_FTYPE): LP as before (analog_render's loop); HP BP from the same state-variable filter
 * (analog_ext's loop, every WAVE); COMB the filter open, the part's sum through a feedback comb tuned to the newest
 * note and CUT (+-32 semitones about it), RES its feedback (voice.c track_comb).
 * (0.9.9-snd1) COMB- the same comb with its feedback negative: odd harmonics, hollow (its line half as long: the note
 * where COMB's is). FT_POST(ft): a TYPE the part's (voice.c tf_run), every engine's own filter open under it */
enum { FT_LP, FT_HP, FT_BP, FT_COMB, FT_COMBN, FT_N };   /* (V10.8.35, the owner: MS20 (5) and LP24 (6) gone, not far
                                                         * enough from LP for their flash: a stored 5 or 6 plays LP) */
#define FT_IS_COMB(ft) ((ft) == FT_COMB || (ft) == FT_COMBN)
#define FT_POST(ft) ((ft) >= FT_COMB)
/* the TYPE stored, in range (was & 3: a value past the last read as another TYPE) */
static inline uint32_t ft_of(const int16_t *p)
{
    return (uint32_t)p[P_FTYPE] < FT_N ? (uint32_t)p[P_FTYPE] : FT_LP;   /* (V10.8.35: past the last, MS20's and LP24's: LP) */
}
/* (V10.8.37, the owner: "the keyboard tracking on FILTER, to sequence the comb or the resonance in tune") a track's KEY
 * TRK (EDIT > FILTER, OCT+ held and CUT turned; the project's 'D' 'N'): 0 OFF, 1 50 %, 2 100 % (the cutoff a semitone a
 * semitone about C4: an octave of SVF_G's 127 steps is 3589 of the Q8 cut), 3 NOTE: 100 % and the cutoff after all its
 * modulation on the nearest semitone (A4 is cut 13905), so a MOD SEQUENCE on CUT plays the resonance's notes. The cut
 * Q8 of mode m (not 0) at the note p16 (1/16 semitone): voice.c, the part's filter (tf_run) and a voice's own
 * (voice_block: ANALOG's, LOFI's) */
static uint8_t kt_v[NTRK];
static __attribute__((noinline)) int32_t kt_cut(uint32_t m, int32_t cut, int32_t p16)
{
    cut += (((p16 - 60 * 16) * 299) >> 4) >> (m == 1u);
    if (m == 3u)
        cut = 13905 + (((cut - 13905) * 219 + 32768) >> 16) * 3589 / 12;
    return cut;
}
/* (V10.8.38) KEY TRK NOTE on the part's LP and HP: the resonance's peak sits off the cutoff by the damping (LP below, HP
 * above: f0 sqrt(1 - k^2 / 2), a quarter of a semitone at RES 120, a semitone at 105), so the cut moves by what brings
 * the peak onto the note: 3589 / 2 x -log2(1 - x), x = k^2 / 2 (three terms of its series), Q8 cut. BP rings at f0.
 * The cut of LP HP BP after it */
static __attribute__((noinline)) int32_t kt_res(int32_t cut, int32_t res, uint32_t ft)
{
    int32_t k = 8192 - res * 7600 / 127, x = (k * k) >> 13, x2;
    if (x > 2458)
        x = 2458;                                       /* (little resonance: no peak to place) */
    x2 = (x * x) >> 12;
    x = ((x + (x2 >> 1) + ((x2 * x) >> 12) / 3) * 2589) >> 12;
    cut += ft == FT_LP ? x : ft == FT_HP ? -x : 0;
    return cut + 2589 / SVF_G[clamp(cut, 0, 127 << 8) >> 8];   /* (tsvf_coef's g, Q12, cut short between the table's
                                                         * points: half a unit of it back, a fifth of a semitone at 150 Hz) */
}
/* the TYPE a voice's own filter plays (ANALOG, LOFI): LP HP BP, or open (FT_COMB in svf_mode) under a part's TYPE */
static inline uint32_t ft_voice(const int16_t *p)
{
    uint32_t f = (uint16_t)p[P_FTYPE];                  /* (a stray negative one: open, as a part's) */
    return f < FT_COMB ? f : f < FT_N ? FT_COMB : FT_LP;   /* (V10.8.35: MS20's and LP24's numbers: its own LP) */
}
static inline int32_t svf_mode(const tsvf_t *c, int32_t in, int32_t *ic1, int32_t *ic2, uint32_t ft, int32_t k)
{
    int32_t v3 = in - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    return ft == FT_HP ? in - v2 - ((k * v1) >> 12) : ft == FT_BP ? (k * v1) >> 12 : ft == FT_COMB ? in : v2;
}


/* (JIANT 0.7.8) a core's own (mod.c's mod_c the same way): the two cores render two parts at once (fx.c mix_block), and
 * with one set the other core's part cleared dx_xon and the sides mid-render: the image on and off block by block (a
 * grit at the block rate, like a downsampling) and clicks on the side a sound leaned to. A core renders its parts one
 * after another, so one set a core is enough */
typedef struct {
    int32_t sl[CTL], sr[CTL];                            /* what each side gives up (JIANT EAR: the per-bus feed gone,
                                                         * DRUM-X's) */
    int8_t lpan[DV_NLANE];                               /* this block's pans, -64 (left) .. 64, at its end */
    int8_t lpan0[DV_NLANE];                              /* (0.6.81) .. and at its start: each ramped across the block */
    uint8_t xon;                                         /* this part's render: bit 0 the image */
} dx_core_t;
static dx_core_t dx_core[2];
#define DXC (dx_core[MC_CPU() & 1u])
#define dx_sl (DXC.sl)
#define dx_sr (DXC.sr)
#define dx_lpan (DXC.lpan)
#define dx_lpan0 (DXC.lpan0)
#define dx_xon (DXC.xon)

static uint8_t syn_img[NTRK], syn_cur[NTRK];
static uint8_t syn_spr[NTRK];   /* (V10.7.60, the owner) IMAGE off POLY: the part's spread (fx.c mix_spread), 0 none */
static __attribute__((noinline)) void part_side_begin(const track_t *t, uint32_t n)
{
    {                                                    /* (V10.49) a part's IMAGE */
        uint32_t ti = (uint32_t)(t - trk) % NTRK, j;
        int32_t want = 127 - clamp(t->p[P_SIMG], 0, 127), cur = syn_cur[ti], d = clamp(t->p[P_DIST], 0, 64);
        int poly = t->p[P_VOICE] == V_POLY;
        cur += clamp(want - cur, -4, 4);
        syn_cur[ti] = (uint8_t)cur;
        syn_img[ti] = (uint8_t)(n <= CTL && poly ? (d ? cur * (256 - d * 3) >> 8 : cur) : 0);
        syn_spr[ti] = (uint8_t)(n <= CTL && !poly ? cur : 0);   /* (V10.7.60) MONO / LEGATO / UNISON: a spread instead */
        if (syn_img[ti]) {
            dx_xon |= 1u;
            for (j = 0; j < n; j++)
                dx_sl[j] = dx_sr[j] = 0;
        }
        return;
    }
}
