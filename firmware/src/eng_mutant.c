/* (V10.9.31, engine 13: ADD's number, ADD retired in V10.9.30) MUTANT: JIANT BYTE's MUTANT V6 made small for JIANT
 * FM's room; (V10.9.33, the owner: "tiene que sonar más yoy", "un generador de bajos de dubstep bien extremos",
 * "generalmente es el sonido yoy y variaciones") rebuilt as the yoy the way it is made: a dense source, driven, through
 * two resonant peaks moving against each other as a vocal tract's (F1 a resonant low pass, F2 a band pass: the vowel
 * says i -> o -> i on the wobble), the sample rate dropping with the wobble (the downsampler that makes it "talk"),
 * driven again after, a clean sine sub under it:
 *   SOUND  WAVE (WUB a sine bent by itself, SAW and its twin, GROWL a sine FM'd an octave up, SQUARE; neighbours
 *          mixed, the four in a ring), MORPH (inside the wave: the bend, the detune, the FM index, the width; the
 *          wobble takes it up), DRIVE (before the peaks and after them; past 64 the downsampler and the bitcrush on
 *          the gesture), COMB (V10.9.37, was SUB: a comb tuned to the note, swept by the gesture; the sub fixed)
 *   YOY    PATTERN (STEADY every step says it, E3 E5 OFFBEAT those steps alone), SPEED (the step: 1/2 1/4 1/8 1/8T
 *          1/16 1/32; each step one "yoy"), AMOUNT (how far it moves the vowel, MORPH and the downsampler), VOWEL (the two vowels it moves between: YOY i-o, YAH i-a,
 *          WOW u-a, OI o-i, YEA e-a, WAH u-o, YOU i-u, EOW e-o, AYE a-i, OUI u-i)
 * The wobble's phase from the note, on the song's beats (fx.c deq_beat). The matrix's SHAPE moves MORPH. State in the
 * voice's own: ph[0] the wave, ph[1] its twin, ph[2] the sub; s[0] s[1] F1, s[2] the wobble, s[3] the last beat, s[4]
 * s[5] F2, s[6] the downsampler smoothed, s[7] its held sample (high 16) and clock (low 16). No RAM of its own */
static uint32_t deq_beat;                               /* (fx.c) */
enum { MT_WUB, MT_SAW, MT_GRL, MT_SQR, MT_FM3, MT_DRP, MT_NW };   /* (V10.9.50, BYTE's MUTANT V10: FM 3:1, FM 1:2 after SQUARE) */
/* (V10.9.50, BYTE V10) PATTERN past OFFBEAT: every step a gesture of its own shape: WOW (open -> closed), YOYO (two yoys),
 * STUTTER (four, each cut), RISE (closed -> open) */
enum { MT_PSTEADY, MT_PE3, MT_PE5, MT_POFF, MT_PWOW, MT_PYOYO, MT_PSTUT, MT_PRISE, MT_NPAT };
static const uint16_t MT_PATM[4] = {0x0000u, 0x4949u, 0x1249u, 0x4444u};   /* the 1/16 hits: none, E3 x2, E5, offbeats */
static const uint8_t MT_SPD[6] = {1, 2, 4, 6, 8, 16};  /* half cycles a beat: 1/2 1/4 1/8 1/8T 1/16 1/32 */
/* (V10.9.45, the owner: "la sesión de JIANT BYTE llegó a un resultado bastante satisfactorio": BYTE's MUTANT V9 TALK,
 * YOI-BOI's technique, not its code; here the only mouth, its SIZE and RESO fixed at BYTE's middle, ATTACK on COMB's
 * knob) three formants, band passes in parallel, from a table of vowels (F1 F2 F3 as tsvf cutoffs, their gains x the
 * bands' weights .72 1.28 1.10 / 1.41, /256): EE EH AH OH OO, and the onsets' mouths W and Y */
static const struct { uint16_t c[3]; uint8_t g[3]; } MT_VW[11] = {
    {{11922, 22355, 23930}, {131, 193, 86}},             /* EE  300 2250 3050 Hz */
    {{14567, 21341, 23394}, {131, 186, 88}},             /* EH  500 1850 2750 */
    {{16527, 19633, 23003}, {131, 174, 96}},             /* AH  730 1330 2550 */
    {{14966, 18052, 22689}, {131, 195, 86}},             /* OH  540  980 2400 */
    {{12570, 17315, 22355}, {131, 172, 72}},             /* OO  340  850 2250 */
    {{11922, 15597, 22120}, {131, 163, 60}},             /* W   300  610 2150 */
    {{11377, 22446, 23862}, {131, 186, 90}},             /* Y   270 2290 3010 */
    {{13412, 21534, 23023}, {131, 191, 88}},             /* (V10.9.50, BYTE V10) IH  400 1920 2560 */
    {{15845, 19057, 22668}, {131, 177, 80}},             /* UH  640 1190 2390 */
    {{16005, 20964, 22711}, {131, 186, 92}},             /* AE  660 1720 2410 */
    {{14463, 19710, 20873}, {131, 198, 100}},            /* ER  490 1350 1690 */
};
/* each VOWEL's two vowels, (closed) -> (open): YOY i-o, YAH i-a, WOW u-a, OI o-i, YEA e-a, WAH u-o, YOU i-u, EOW e-o, AYE
 * a-i, OUI u-i */
static const uint8_t MT_VP[14][2] = {{0, 3}, {0, 2}, {4, 2}, {3, 0}, {1, 2}, {4, 3}, {0, 4}, {1, 3}, {2, 0}, {4, 0},
                                     {0, 10}, {4, 9}, {7, 2}, {8, 0}};   /* (V10.9.50, BYTE V10) YER i-er, WAE u-ae, IHA ih-a, UHI uh-i */

#ifndef MT_KQ
#define MT_KQ 400
#endif
                                       /* (RESO at BYTE's 80: k = 40960 / (28 + 80 x 72 / 127)) */
/* (V10.9.44, the owner: "these sounds have three OTTs, a compressor, a clipper, an EQ: inside the engine, one compact
 * formula that gives that chain's feel") the CHAIN: the voice split in three bands (two one-poles: ~150 Hz, ~2.5 kHz),
 * each band's level followed (its mean, a block's: up fast, down ~25 ms) and brought towards its own target (the
 * EQ: the body's mids the loudest), the gain 2^(p (log2 T - log2 e)), p up to 0.9 (three OTTs stacked: near a full
 * levelling), up to x8 / x1/8; then a clipper. Its state a track's (MUTANT is mono): .eu_keep, set at the note */
/* a track's (MUTANT is mono): the CHAIN's l1 l2 (the splits) e0 e1 e2 (the bands'), TALK's formants' states, the
 * consonant's filter, its envelope (Q15), the note's age (samples, to 70 ms), the noise */
static struct { int32_t ch[5], f[6], bd, lw, dc, sh; uint32_t dclk; } mt_mx[NTRK] __attribute__((section(".eu_keep.mt")));
/* (V10.9.76, the owner: "habría que rediseñar el código para optimizar lo más posible") the voices make only their
 * waves (A, B, DRIVE's curve); TALK, BODY, the hold, the crush, the CHAIN, SUB and the chop run once a part, on their
 * sum (mutant_bus, voice.c track_render): with one note as before, with a chord a fraction of it. The sum taken at
 * the loudest voice's level (each voice weighted by its own over it, the bus's out at it): one note's level and
 * timbre as before, the CHAIN driven as hard as by one note. mt_acc a core's (two parts render at once);
 * mt_ld the newest voice's gesture, chop and cycle for the bus */
static int32_t mt_acc[2][CTL] __attribute__((section(".pool")));   /* (the .bss full) */
/* the newest voice's (age .. dgt); fa0 fa1 fk the first voice's level ramp (one voice: its wave as it is, wt 0), m0 m1
 * the loudest's (the sum weighted, wt 1); in .eu_keep (the pool's headroom), cleared by mutant_note_on from silence */
static struct { uint32_t age, ph, inc; int32_t mo, dm, md, gt, dgt, m0, m1, cg[3]; uint8_t used; } mt_ld[2]
    __attribute__((section(".eu_keep.mtl")));
#define MT_RAMP(a0, a1, i) ((a0) + ((((a1) - (a0)) * (int32_t)(i) + (((((a1) - (a0)) * (int32_t)(i)) >> 31) & (CTL - 1))) >> CTL_LOG2))   /* (amp_at's) */
#ifndef MT_CT_
#define MT_CT_ 2500, 9000, 12000
#endif
#ifndef MT_PRES
#define MT_PRES 256
#endif
#ifndef MT_SUBC
#define MT_SUBC 300
#endif
#ifndef MT_SUBK
#define MT_SUBK 16
#endif
#ifndef MT_SPL
#define MT_SPL 11000
#endif
#ifndef MT_HIMAX
#define MT_HIMAX 8192
#endif
static const int32_t MT_CTL[3] = {46444, 53902, 55851};   /* (V10.9.76: mt_log2 of the targets 2500 9000 12000, its own values) */
#if 0
static const int32_t MT_CT[3] = {MT_CT_};   /* (V10.9.59: the highs' 6000, were 9000; V10.9.60: the mids' (the body) 9000, were 7000) */     /* (the bands' targets, their mean |x|: low, mid (the body), high) */
#endif
static __attribute__((noinline, minsize)) int32_t mt_log2(uint32_t u)   /* log2 u, Q12 (~0.01 octave) */
{
    int32_t n = 31 - __builtin_clz(u | 1u), f = (int32_t)(((u << (31 - n)) >> 19) & 0xFFFu);
    return (n << 12) + f + ((f * (4096 - f)) >> 13) * 11 / 8;   /* (log2 (1 + f) ~ f + .34 f (1 - f)) */
}
static __attribute__((minsize)) void mutant_note_on(track_t *t, voice_t *v)
{
    if (!v->env) {
        v->ph[0] = v->ph[1] = v->ph[2] = 0; v->s[5] = 0;
        memset(&mt_mx[(uint32_t)(t - trk) % NTRK], 0, sizeof mt_mx[0]);   /* (the CHAIN, the formants from rest) */
        memset(mt_ld, 0, sizeof mt_ld);                  /* (V10.9.76: the bus's; core 0, between blocks) */
    }
    v->s[2] = 0;                                         /* (the gesture from the note's start: its beats) */
    v->s[3] = (int32_t)deq_beat;
}
/* (V10.9.59, a user: "mutant suena horrible") the saw's and the square's edges band-limited (a polyBLEP: the two
 * samples round each jump rounded off, so its images above Nyquist no longer fold back as the metallic "birds");
 * mt_dt the note's phase step, Q16 of a cycle (mutant_render) */
static uint32_t mt_dt;
#ifndef MT_HOLD0
#define MT_HOLD0 64                                      /* (V10.9.60: the hold from DRIVE 64, its share up to 5/8 at 127; V10.9.59 96, before 8 at once) */
#endif
#ifndef MT_BODY
#define MT_BODY 120                                      /* (V10.9.60) BODY's level, Q8 */
#endif
static int32_t mt_blep(uint32_t t)                       /* t the phase Q16 past the jump: the residual, Q15 */
{
    uint32_t d = mt_dt;
    int32_t x;
    if (d < 2u) return 0;
    if (t < d) { x = (int32_t)((t << 15) / d); return 2 * x - (x * x >> 15) - 32768; }
    if (t > 65535u - d) { x = (int32_t)(((t - 65536u) << 15) / (int32_t)d); return (x * x >> 15) + 2 * x + 32768; }
    return 0;
}
static __attribute__((noinline)) int32_t mt_osc(uint32_t w, uint32_t ph, uint32_t ph2, uint32_t hp, int32_t mo)
{
    int32_t a, b;
    switch (w) {
    case MT_FM3: return SINE[(ph + (uint32_t)(SINE[(ph * 3u) >> 22] * mo) * 300u) >> 22];   /* (V10.9.50: FM'd at 3:1, a bell's growl) */
    case MT_DRP: return SINE[(ph + (uint32_t)(SINE[hp >> 22] * mo) * 420u) >> 22];   /* (FM'd an octave under: hp the half
                                                         * phase, its subharmonic growl) */
    case MT_WUB: return SINE[(ph + (uint32_t)(SINE[ph >> 22] * mo) * 400u) >> 22];   /* (a sine bent by itself: ~2.4 rad) */
    case MT_GRL: return SINE[(ph + (uint32_t)(SINE[(ph << 1) >> 22] * mo) * 420u) >> 22];   /* (FM'd an octave up) */
    case MT_SQR: {                                       /* (its edges at 0 and at the width, each band-limited) */
        uint32_t t = ph >> 16, pw = 32768u + (uint32_t)mo * 200u;
        pw = pw > 63000u ? 63000u : pw;
        a = t < pw ? 30000 : -30000;
        return a + ((mt_blep(t) - mt_blep((t - pw) & 0xFFFFu)) * 30000 >> 15);
    }
    default:                                             /* SAW: a saw and its twin */
        a = (int32_t)(ph >> 16) - 32768; b = (int32_t)(ph2 >> 16) - 32768;
        if ((ph >> 16) - mt_dt > 65535u - 2u * mt_dt) a -= mt_blep(ph >> 16);   /* (V10.9.62: called near an edge only) */
        if ((ph2 >> 16) - mt_dt > 65535u - 2u * mt_dt) b -= mt_blep(ph2 >> 16);
        return (a + b) >> 1;
    }
}
/* (V10.9.38, the reference's chops) the gate at the note's beat q (Q15): with a PATTERN, its steps sound and the rest
 * a third as loud (V10.9.39), each step cut its last eighth (the gap that makes the chop); STEADY never cut */
static __attribute__((noinline, minsize)) int32_t mt_gate(uint32_t q, uint32_t sp, uint32_t pat, int32_t am, uint32_t pi)
{
    uint32_t pos = (q >> 1) * sp, f = pos & 0xFFFFu;
    int32_t fa;
    if (pi == MT_PSTUT) f = (f << 2) & 0xFFFFu, pat = 0xFFFFu;   /* (V10.9.50) STUTTER: four in the step, each a step of
                                                         * its own, cut its last eighth */
    fa = f < 6144u ? (int32_t)(6144u - f) * 3 * am / 127 : 0;   /* (the front, AMOUNT's share: none held) */
    if (!pat) return 32767 + fa;                         /* (STEADY: never cut, its fronts too) */
    if (f > 57344u) return 0;                            /* (the gap) */
    if (fa && ((pat >> ((pos >> 16) & 15u)) & 1u)) return 32767 + fa;   /* (V10.9.40, the
                                                         * owner: "le faltaría más transiente": a step's front up to
                                                         * 1.55x, falling over its first ~9 %) */
    if (!((pat >> ((pos >> 16) & 15u)) & 1u)) return 11000;   /* (V10.9.39: the rest a third, not silent: the
                                                         * reference's chops are its gaps, it is rarely quiet) */
    return f < 1024u ? (int32_t)(f << 5) : 32767;        /* (a 1/64 step's attack: no click) */
}
/* the two neighbour waves mixed (fr: w1's share, /256) */
static __attribute__((noinline)) int32_t mt_mix(uint32_t w0, uint32_t w1, int32_t fr, uint32_t ph, uint32_t ph2, uint32_t hp,
                                                int32_t mo)
{
    int32_t x = mt_osc(w0, ph, ph2, hp, mo);
    return fr ? x + ((mt_osc(w1, ph, ph2, hp, mo) - x) * fr >> 8) : x;
}
/* the gesture at the note's beat q (Q16): its step's "yoy" if PATTERN says that step, times AMOUNT (0 .. 32767) */
static __attribute__((noinline, minsize)) int32_t mt_curve(uint32_t q, uint32_t sp, uint32_t pat, int32_t am, uint32_t pi)
{
    uint32_t pos = (q >> 1) * sp, f = pos & 0xFFFFu, c, k = 1u;   /* (the steps, Q16: q x sp / 2; f within the step) */
    if (pat && !((pat >> ((pos >> 16) & 15u)) & 1u)) return 0;
    if (pi == MT_PWOW || pi == MT_PRISE) {               /* (V10.9.50, BYTE V10) WOW open -> closed, RISE closed -> open:
                                                         * half a cosine, in / out over the step's first / last 1/32 */
        c = (uint32_t)(32768 - SINE[((f >> 7) + 256u) & 1023u]) >> 1;
        if (pi == MT_PWOW) { c = 32768u - c; if (f < 2048u) c = c * f >> 11; }
        else if (f > 63488u) c = c * (65536u - f) >> 11;
        return (int32_t)((uint32_t)am * c >> 7);
    }
    if (pi == MT_PYOYO) k = 2u; else if (pi == MT_PSTUT) k = 4u;   /* (YOYO two yoys a step, STUTTER four) */
    return (int32_t)((uint32_t)am * ((uint32_t)(32768 - SINE[(((f * k) >> 6) + 256u) & 1023u]) >> 1) >> 7);
}
/* a band pass on the trapezoidal SVF (dsp.c tsvf_lp's, its band output) */
static inline __attribute__((always_inline)) int32_t mt_bp(const tsvf_t *c, int32_t in, int32_t *st)
{
    int32_t v3 = in - st[1], v1 = (c->a1 * st[0] + c->a2 * v3) >> 13, v2 = st[1] + ((c->a2 * st[0] + c->a3 * v3) >> 13);
    st[0] = 2 * v1 - st[0]; st[1] = 2 * v2 - st[1];     /* (V10.9.62: unclamped, the CPU's; their peak ~37,000 over every
                                                         * preset, vowel and note at full DRIVE, the products' room 262,000) */
    return v1;
}
/* (V10.9.65, the owner: "formas de onda más complejas, podría pedir de otros engines tipo float", "doble forma de onda
 * con modos de interacción") the second wave B (EDIT > MORE: core.h P_MTBW P_MTBM P_MTBA): OFF, MUTANT's six, or ten of
 * FLOAT's formulas (eng_lofi.c lofi_float, their steps on the song's 16ths from the note), and how it meets A: MIX
 * (unison) 5TH OCT SUB (B a fifth / an octave up, an octave down, AMT its share), RING (A x B), FM (B into A's phase,
 * AMT the index) FM 2:1 (B an octave up), SYNC (B restarted by A, AMT its ratio 1 .. 8: the sync sweep; B alone), XOR
 * (the bits crossed). The gesture takes AMT up as it does MORPH; B's phase v->ph[2] */
enum { MB_MIX, MB_5TH, MB_OCT, MB_SUB, MB_RING, MB_FM, MB_FM2, MB_SYNC, MB_XOR, MB_N };
static const uint8_t MT_BF[10] = {1, 10, 12, 19, 22, 23, 28, 36, 43, 44};   /* (FLOAT's formulas: FM WALK .. XOR) */
#define MT_NB (1u + MT_NW + 10u)
static const param_desc_t MT_BDESC[3] = {{"B", F_ENUM, 0, MT_NB - 1, 0, N_MTB}, {"MODE", F_ENUM, 0, MB_N - 1, 0, N_MTBM},
                                         {"AMT", F_PCT, 0, 127, 0, 0}};
static __attribute__((noinline)) int32_t lofi_float(uint32_t f, uint32_t t, uint32_t x, int32_t *aux);   /* (eng_lofi.c) */
static __attribute__((minsize)) void mutant_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t mo = clamp(p[P_E1] + ((m->shape - (64 << 8)) >> 8), 0, 127), am = clamp(p[P_E6], 0, 127), md;
    int32_t md0, wb, mb, dm, gt, dgt, fr;
    uint32_t pat, pi, sp, w0, w1, i, b = deq_beat, d, inc = m->inc, inc2, bw, bm, binc;
    int32_t ba, aux = 0;
    int32_t dv = clamp(p[P_E2], 0, 127), drv = 4096 + dv * 240;
    (void)out;                                           /* (V10.9.76: the bus writes the part's out) */
    if (n > CTL) n = CTL;
    /* the gesture: SPEED cuts the note into steps (from the note's start, on the song's beats), each step one "yoy"
     * (the curve 0 -> 1 -> 0, (1 - cos) / 2 of the step), PATTERN which steps say it */
    d = b - (uint32_t)v->s[3];                           /* (the song's beats this block, Q16) */
    v->s[3] = (int32_t)b;
    pi = (uint32_t)clamp(p[P_E4], 0, MT_NPAT - 1);
    pat = pi < 4u ? MT_PATM[pi] : 0u;                    /* (V10.9.50: WOW YOYO STUTTER RISE every step) */
    sp = MT_SPD[clamp(p[P_E5], 0, 5)];                   /* (steps: half of it a beat) */
    md0 = mt_curve((uint32_t)v->s[2], sp, pat, am, pi);
    v->s[2] += (int32_t)d;                               /* (the note's beats, Q16) */
    md = mt_curve((uint32_t)v->s[2], sp, pat, am, pi);
    wb = clamp(p[P_E0], 0, 127) * (MT_NW - 1) * 256 / 127;   /* (the wave where WAVE puts it) */
    fr = wb & 255; w0 = (uint32_t)wb >> 8; w1 = w0 + 1u < MT_NW ? w0 + 1u : w0;   /* (V10.9.50: six in a row, no ring) */
    mb = mo; mo = md0 << 7; dm = ((md - md0) << 7) / (int32_t)(n ? n : 1u);   /* (the gesture, Q22: a ramp) */
    inc2 = inc + (inc >> 12) * (uint32_t)(2 + (mb + ((127 - mb) * md >> 15)) / 8);   /* (the twin: up to ~0.4 %) */
    mt_dt = inc >> 16;
    {   /* B: its wave, mode, amount (the gesture takes it up), its phase's step */
        uint32_t bw0 = (uint32_t)p[P_MTBW];
        bw = bw0 < MT_NB ? bw0 : 0u;
        bm = (uint32_t)clamp(p[P_MTBM], 0, MB_N - 1);
        ba = clamp(p[P_MTBA], 0, 127) * 2;
        ba += (256 - ba) * md >> 15;                     /* (Q8, 0 .. 256) */
        binc = bm == MB_5TH ? inc + (inc >> 1) : bm == MB_OCT || bm == MB_FM2 ? inc << 1 : bm == MB_SUB ? inc >> 1 :
               bm == MB_SYNC ? inc + (inc >> 8) * (uint32_t)(ba * 7) : inc;   /* (SYNC: 1 .. 8) */
    }
    gt = mt_gate((uint32_t)v->s[2] - d, sp, pat, am, pi) << 8;
    dgt = ((mt_gate((uint32_t)v->s[2], sp, pat, am, pi) << 8) - gt) / (int32_t)(n ? n : 1u);   /* (the chop's ramp, Q23) */
    {   /* (V10.9.76) the newest voice: its gesture, chop and cycle the bus's */
        uint32_t c = MC_CPU() & 1u, off = vo_off_c[c];
        int32_t *acc = mt_acc[c] + off;
        __typeof__(&mt_ld[0]) L = &mt_ld[c];
        if (!L->used) {                                  /* (the first voice: its level; the CHAIN's gains for the bus,
                                                         * from its bands' levels: p DRIVE's, three OTTs at the top; here,
                                                         * in the flash: the bus's RAM code reaches not every function) */
            __typeof__(&mt_mx[0]) X = &mt_mx[(uint32_t)(t - trk) % NTRK];
            uint32_t j;
            L->m0 = L->m1 = 0;
            for (j = 0; j < 3u; j++) {
                int32_t o = (dv * 115 >> 7) * (MT_CTL[j] - mt_log2((uint32_t)X->ch[2 + j] + 16u)) >> 7;
                L->cg[j] = (int32_t)(dx_pow2((uint32_t)(16384 + clamp(o, -3 * 4096, j == 2u ? MT_HIMAX : 3 * 4096))) >> 8);   /* (Q12;
                                                         * V10.9.59: the highs lifted +6 dB at most, were +18: the fizz) */
            }
        }
        if (m->amp0 > L->m0) L->m0 = m->amp0;
        if (m->amp1 > L->m1) L->m1 = m->amp1;
        if (!L->used || v->age >= L->age) {
            L->used = 1; L->age = v->age; L->ph = v->ph[0]; L->inc = inc;
            L->mo = mo; L->dm = dm; L->md = md; L->gt = gt; L->dgt = dgt;
        }
        for (i = 0; i < n; i++) {
            int32_t mi = mb + ((127 - mb) * (mo >> 7) >> 15), x, a;
            {   /* A (B first: FM bends A's phase), then the two met */
                int32_t bx = 0;
                uint32_t pa = v->ph[0];
                if (bw) {
                    uint32_t pb = v->ph[2];
                    bx = bw <= MT_NW ? mt_osc(bw - 1u, pb, pb, pb >> 1, mi)
                                     : lofi_float(MT_BF[bw - 1u - MT_NW], (uint32_t)v->s[2] >> 3, pb >> 19, &aux);
                    v->ph[2] = pb + binc;
                    if (bm == MB_FM || bm == MB_FM2) pa += (uint32_t)(bx * ba) << 10;   /* (the index: up to 2 turns) */
                }
                x = mt_mix(w0, w1, fr, pa, v->ph[1], (v->ph[0] >> 1) | (uint32_t)v->s[5] << 31, mi);   /* (s[5]: the half
                                                         * phase's top bit) */
                if (bw && bm != MB_FM && bm != MB_FM2) {
                    int32_t c2 = bm == MB_RING ? x * bx >> 15 : bm == MB_XOR ? (x ^ bx) & ~1023 : bx;
                    x += (c2 - x) * (bm == MB_SYNC ? 256 : ba) >> 8;
                }
            }
            mo += dm;
            x = softclip(x * drv >> 12) >> 1;
            a = amp_at(m, i);                            /* (its level, Q15) */
            acc[i] += x * a >> 2;                        /* (|x| < 2^14: eight voices within 2^30) */
            if (v->ph[0] + inc < v->ph[0]) {             /* (V10.9.50: the cycle's wrap, the half phase on) */
                v->s[5] ^= 1;
                if (bm == MB_SYNC) v->ph[2] = 0;         /* (V10.9.65: SYNC, B restarted) */
            }
            v->ph[0] += inc; v->ph[1] += inc2;
        }
    }
}

/* {WAVE, MORPH, DRIVE, SUB, PATTERN, SPEED, AMOUNT, VOWEL}, {A D S R}, fenv, mono */
/* (V10.9.76) the bus's soft clip and coefficients, dsp.c's, inlined there (built for size: called, they would be the
 * flash's, out of the RAM code's reach) */
static inline __attribute__((always_inline)) int32_t mt_sclip(int32_t x)
{
    int32_t a = x < 0 ? -x : x, i = a >> 8, y;
    y = i >= 256 ? TANH_Q15[256] : TANH_Q15[i] + (((TANH_Q15[i + 1] - TANH_Q15[i]) * (a & 255)) >> 8);
    return x < 0 ? -y : y;
}
static inline __attribute__((always_inline)) void mt_coef(tsvf_t *c, int32_t cut, int32_t k)
{
    int32_t i, g, den;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    den = 4096 + ((g * (g + k)) >> 12);
    c->a1 = (int32_t)((4096u << 13) / (uint32_t)den);
    c->a2 = (c->a1 * g) >> 12;
    c->a3 = (c->a2 * g) >> 12;
}
/* (V10.9.76) the part's stages on the voices' sum (voice.c track_render, after its voices): TALK, BODY, the hold, the
 * crush, the CHAIN, SUB, the chop, at the newest voice's gesture and cycle; the sum at the loudest voice's level */
static __attribute__((noinline, minsize)) void mutant_bus(track_t *t, int32_t *out, uint32_t n)
{
    const int16_t *p = t->p;
    uint32_t c = MC_CPU() & 1u, i, ea[3], ds, cq, dclk, inc;
    int32_t *acc = mt_acc[c];
    __typeof__(&mt_ld[0]) L = &mt_ld[c];
    __typeof__(&mt_mx[0]) X = &mt_mx[(uint32_t)(t - trk) % NTRK];
    int32_t *ch = X->ch, cgn[3], gn[3], hm, dg, mo, gt, sh = X->sh;
    int32_t dv = clamp(p[P_E2], 0, 127), sub = clamp(p[P_E3] + 64, 0, 127) * MT_SUBK;   /* (SUB: the low shelf, Q8) */
    uint32_t vi = (uint32_t)clamp(p[P_E7], 0, 15);
    tsvf_t fx[3];
    if (!L->used) return;
    L->used = 0;
    if (n > CTL) n = CTL;
    inc = L->inc; mo = L->mo; gt = L->gt; dclk = X->dclk;   /* (the newest voice's ramps from the block's start) */
    {
    int32_t dm = L->dm, dgt = L->dgt, bd = X->bd, lw = X->lw, dc = X->dc, c0 = ch[0], c1 = ch[1];
    uint32_t ph = L->ph;
    /* (V10.9.59-60) the hold past DRIVE MT_HOLD0 (64), its share 0 -> 5/8 from there to 127 (its images harmonic: the
     * grit), the crush past 110 (CRUSH and its kind there) */
    ds = dv > MT_HOLD0 ? 5080u * 97391u / (inc | 1u) : 0u;
    ds = ds > 1024u ? 1024u : ds < 4u && ds ? 4u : ds;
    cq = dv > 110 ? (uint32_t)((dv - 110) * L->md >> 15) * 6u / 17u : 0u;   /* (the bitcrush: up to 6 bits off) */
    hm = dv > MT_HOLD0 ? (dv - MT_HOLD0) * 5 * 256 / ((127 - MT_HOLD0) * 8) : 0;   /* (the hold's share, Q8: 5/8 at 127) */
    dg = 4096 + dv * 96;                                 /* (the CHAIN's clipper) */
    cgn[0] = L->cg[0]; cgn[1] = L->cg[1]; cgn[2] = L->cg[2]; ea[0] = ea[1] = ea[2] = 0;   /* (the CHAIN's gains: mutant_render's) */
    for (i = 0; i < n; i++) {
        int32_t A = MT_RAMP(L->m0, L->m1, i), x, y, xi, sm;   /* (the loudest's level) */
        x = A >= 4 ? acc[i] / (A >> 2) : 0;              /* (the sum at the loudest's level) */
        acc[i] = 0;
        mo += dm;                                        /* (the gesture's ramp, as the voice's) */
        /* TALK: the three formants, each its band x k (its peak 1) x its gain, over a little of the source (.4) */
        xi = x >> 2;
        if (!(i & 15u)) {                                /* (the pose every 16 samples, the
                                                         * gesture's ramp; one coefficient site for both kinds) */
            int32_t g = (mo >> 7) > 32767 ? 32767 : mo >> 7;
            uint32_t j, vv = vi < 14u ? vi : 0u, va = MT_VP[vv][0], vb = MT_VP[vv][1];
            for (j = 0; j < 3u; j++) {
                int32_t cut = MT_VW[va].c[j] + ((MT_VW[vb].c[j] - MT_VW[va].c[j]) * g >> 15), kq = MT_KQ;
                gn[j] = MT_VW[va].g[j] + ((MT_VW[vb].g[j] - MT_VW[va].g[j]) * g >> 15);
                if (vi >= 14u)                           /* (V10.9.61) LP: the classic wobble, a resonant low pass the
                                                         * gesture opens (~150 Hz .. 4.5 kHz); NOTCH: a band cut sweeping
                                                         * 300 Hz .. 3 kHz (hollow, neuro) */
                    cut = vi == 14u ? 8300 + (17700 * g >> 15) : 11900 + (12000 * g >> 15), kq = vi == 14u ? 1300 : 2600;
                mt_coef(&fx[j], cut, kq);
                if (vi >= 14u) break;
            }
        }
        if (vi >= 14u) {
            int32_t bp = mt_bp(&fx[0], xi, &X->f[0]);
            y = vi == 14u ? X->f[1] * 3 : x - ((bp * 2600 >> 12) << 2);
        } else {
            sm = ((mt_bp(&fx[0], xi, &X->f[0]) * MT_KQ >> 12) * gn[0] + (mt_bp(&fx[1], xi, &X->f[2]) * MT_KQ >> 12) * gn[1] +
                  (mt_bp(&fx[2], xi, &X->f[4]) * MT_KQ >> 12) * gn[2]) >> 8;
            y = (x * 102 >> 8) + (sm * 14304 >> 8);
        }
        {   /* (V10.9.60, the owner: "siento que me falta cuerpo") BODY: the low mids (a pole at ~500 Hz) driven warm and
             * laid back in under the voice */
            int32_t u, a, cc;
            bd += (y - bd) * 2263 >> 15;
            y += (y - bd) * MT_PRES >> 8;                /* PRESENCE: over BODY's pole, the talk lifted */
            {   /* (V10.9.62) its saturation a cubic (u - 4/27 u^3 to u 1.5, as softclip's curve there) */
                u = clamp(bd * 5 >> 1, -49152, 49152); a = u >> 3; cc = ((a * a) >> 12) * a >> 12;
                y += (u - cc - (cc * 3 >> 4)) * MT_BODY >> 8;
            }
        }
        if (!ds) sh = y;
        else { uint32_t sg = ((ph >> 20) * ds) >> 12;    /* (the newest voice's cycle's step) */
               if (sg != dclk) dclk = sg, sh = y; }
        ph += inc;
        y += (sh - y) * hm >> 8;                         /* (the hold, up to 5/8 in: its images ~-8 dB) */
        y = cq ? y >> cq << cq : y;
        y = clamp(y, -200000, 200000) >> 1;
        {   /* the CHAIN: three bands, each to its target, then the clipper */
            int32_t lo, mi2, hi;
            c0 += (y - c0) * 700 >> 15; c1 += (y - c1) * MT_SPL >> 15;
            lo = c0; mi2 = c1 - c0; hi = y - c1;
            if (!(i & 3u)) {                             /* (V10.9.62: the levels a sample in four, the CPU's) */
                ea[0] += (uint32_t)(lo < 0 ? -lo : lo); ea[1] += (uint32_t)(mi2 < 0 ? -mi2 : mi2); ea[2] += (uint32_t)(hi < 0 ? -hi : hi);
            }
            y = (lo * cgn[0] + mi2 * cgn[1] + hi * cgn[2]) >> 12;
            y = mt_sclip(clamp(y, -120000, 120000) * dg >> 12) >> 1;   /* (the clipper) */
        }
        {   /* (V10.9.65) SUB: a low shelf after the clipper (~150 Hz, clean); dc the part's DC (~10 Hz: kept out of it) */
            lw += (y - lw) * MT_SUBC >> 15; dc += (y - dc) * 47 >> 15;
            y += mt_sclip((lw - dc) * sub >> 8) * 5 >> 3;        /* (the lows saturated round, as an amp's) */
        }
        y = clamp(y, -40000, 40000) * (gt >> 8) >> 15;   /* (the chop, the sub with it; 32-bit) */
        gt += dgt;
        out[i] += ((((y >> 1) * A) >> 9) * (VOICE_FS >> 6) >> 15) << 1;   /* (voice_amp at the loudest's level) */
    }
    X->bd = bd; X->lw = lw; X->dc = dc; ch[0] = c0; ch[1] = c1;
    }
    {   /* the bands' levels: their block's mean, up at once, down ~25 ms */
        uint32_t j;
        for (j = 0; j < 3u; j++) {
            int32_t mn = (int32_t)(ea[j] * 4u / (n ? n : 1u)), *e = &ch[2 + j];
            *e += mn > *e ? (mn - *e) >> 1 : (mn - *e) >> 4;
        }
    }
    X->sh = sh; X->dclk = dclk;
}
static const preset_t MUTANT_PRESETS[] = {
    {"YOY", {25, 70, 88, 5, 0, 2, 127, 0}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (ATTACK Y) */
    {"WUB", {0, 90, 90, 4, 0, 1, 127, 2}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (W) */
    {"GROWL", {51, 90, 100, 2, 2, 4, 127, 5}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (K) */
    {"RIDDIM", {76, 40, 90, 1, 3, 3, 127, 1}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (T) */
    {"METAL", {25, 70, 80, 3, 0, 2, 127, 7}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (CH) */
    {"CRUSH", {51, 60, 124, 0, 1, 2, 127, 8}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    /* (V10.9.45) BYTE V9's TALK presets (their SIZE and RESO here BYTE's middle) */
    {"TALKER", {25, 70, 40, 5, 0, 2, 127, 0}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"YOI", {51, 80, 60, 1, 0, 1, 127, 0}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"WAH", {76, 50, 30, 4, 0, 2, 120, 5}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"SQUELCH", {25, 90, 80, 2, 3, 4, 127, 4}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"OI BOI", {36, 60, 50, 3, 2, 3, 127, 3}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    /* (V10.9.50, BYTE's MUTANT V10) the gestures' shapes, FM 3:1 and 1:2, the four new vowels (WAVE over six: the
     * presets' x 3 / 5, the same waves) */
    {"WOW", {0, 60, 50, 4, MT_PWOW, 2, 127, 5}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (W) */
    {"YOYO", {25, 70, 70, 0, MT_PYOYO, 1, 127, 0}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"STUTTER", {51, 80, 90, 0, MT_PSTUT, 1, 127, 1}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"DROP", {127, 80, 80, 0, MT_PSTEADY, 2, 127, 2}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"BELL", {102, 60, 60, 2, MT_PSTEADY, 3, 110, 12}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (K) */
    {"RISE", {25, 90, 80, 5, MT_PRISE, 0, 127, 10}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},   /* (Y) */
    /* (V10.9.61) the filter's wobbles: LP (the classic one, a WUB through a resonant low pass) and NOTCH (a band cut:
     * hollow, neuro) */
    {"LP WOB", {0, 70, 80, 0, MT_PSTEADY, 2, 127, 14}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
    {"NEURO", {40, 90, 100, 2, MT_PSTEADY, 4, 120, 15}, {0, 64, 127, 20}, 0, 1 | TAG(BASS), FX(0, 0, 0, 0), PAT(2)},
};
static const engine_t ENG_MUTANT = {
    .name = "MUTANT",
    .page_title = {"SOUND", "YOY"},
    .edit = {
        {"WAVE", F_PCT, 0, 127, 0, 0},
        {"MORPH", F_PCT, 0, 127, 60, 0},
        {"DRIVE", F_PCT, 0, 127, 70, 0},               /* (V10.9.44: the CHAIN's depth too: three OTTs, the clipper) */
        {"SUB", F_INT, -64, 63, 0, 0},                /* (V10.9.65: the low band's EQ, 0 the old sub's weight; ATTACK's
                                                         * 0 .. 5 of before near it; was ATTACK, COMB, SUB) */
        {"PATTERN", F_ENUM, 0, MT_NPAT - 1, 0, N_MTPAT},
        {"SPEED", F_ENUM, 0, 5, 2, N_MTSPD},
        {"AMOUNT", F_PCT, 0, 127, 110, 0},
        {"VOWEL", F_ENUM, 0, 15, 0, N_MTVW},
    },
    .presets = MUTANT_PRESETS,
    .npresets = NELEM(MUTANT_PRESETS),
    .note_on = mutant_note_on,
    .render = mutant_render,
    .knob = {P_E0, P_E2, P_E5, P_E6},
};
