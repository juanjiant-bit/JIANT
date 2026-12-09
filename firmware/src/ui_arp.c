/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.8.98) the ARP's two pages' knobs past its parameters. Included by ui_graph.c after ui_euclid.c (eu_v). Its
 * tables out of .rodata with the generator's (tools/build.py late_tables): the sound's constants stay where they were */
/* (V10.8.98) the ARP's views (params.c page_desc: ids ID_AR0 + AV_*): MODE (its ORD the order played), HITS STEPS OCT
 * (OCT 1..4 with UP DN CTR: "2 UP", "3 CTR"), GATE DEST AMT; OCT+ held ROT SRC E2 SWING. The packed settings (seq.c AF_*), their
 * values in eu_v by the knob's slot (one page at a time; ui_input.c edit_param: ar_put) */
static const char *const AV_MN[] = {"OFF", "UP", "DN", "UPDN", "RND", "ORD", "REPEAT", "DNUP", "UP+8", "CONV", "DIVG",
                                    "PINKY", "THUMB", "WALK", "CHORD", "TRNS", "HARM", "INV", "STACK2", "SPIRAL", "SKIP",
                                    "MIRROR", "BOUNCE", "STAIR", "CHAOS", "TRIAD", "SHUFFL", 0};   /* (V10.8.99: SPIRAL ..) */
static const char *const AV_ON[] = {"1", "2 UP", "3 UP", "4 UP", "2 DN", "3 DN", "4 DN", "2 CTR", "3 CTR", "4 CTR", 0};
static const char *const AV_DN[] = {"OFF", "TIMB", "DEC", "PAN", "CUT", "VEL", "GATE", "RATCH", "OCT", "TD", "TP", "DP", "TDP", 0};
static const char *const AV_SN[] = {"STEP", "NOTE", "OCT", "ACC", "E2", "RND", 0};
static const param_desc_t AV_D[AV_N] = {{"MODE", F_ENUM, 0, 26, 0, AV_MN}, {"HITS", F_INT, 0, 32, 0, 0},
                                        {"STEPS", F_INT, 1, 32, 8, 0}, {"OCT", F_ENUM, 0, 9, 0, AV_ON},
                                        {"GATE", F_PCT, 1, 127, 64, 0}, {"DEST", F_ENUM, 0, 12, 0, AV_DN},
                                        {"AMT", F_INT, -100, 100, 0, 0}, {"ROT", F_INT, 0, 31, 0, 0},
                                        {"SRC", F_ENUM, 0, 5, 0, AV_SN}, {"E2", F_INT, 0, 63, 0, 0}, {"SWING", F_PCT, 0, 100, 0, 0}};
static const uint8_t AV_F[AV_N] = {0, AF_HITS, AF_STEPS, 0, 0, AF_DEST, AF_AMT, AF_ROT, AF_SRC, AF_E2, 0};
static const param_desc_t *ar_desc(uint32_t k, uint32_t slot, int16_t **valp)
{
    const track_t *t = TSEL;
    uint32_t o = (uint32_t)(uint16_t)t->p[P_AOCT], oc = o & 7u, dr = (o >> 3) & 3u;
    int16_t *v = &eu_v[slot & 3u];
    k %= AV_N;
    *v = (int16_t)(k == AV_MODE ? t->p[P_AMODE] : k == AV_OCT ? (oc < 2u ? 0u : oc - 1u + 3u * (dr % 3u)) :
                   k == AV_GATE ? t->p[P_AGATE] & 127 : k == AV_SWG ? t->p[P_ASWING] & 127 : arp_f(t, AV_F[k]));
    *valp = v;
    return &AV_D[k];
}
static void ar_put(uint32_t k, int32_t v)
{
    track_t *t = TSEL;
    int32_t n;
    if (k == AV_MODE) {
        t->p[P_AMODE] = (int16_t)v;
        t->p[P_AORDER] = (int16_t)((t->p[P_AORDER] & ~1) | (v == AM_ORD));   /* (ORD: the order played, the one mode) */
        return;
    }
    if (k == AV_OCT) {                                  /* (1, then 2..4 UP, DN, CTR) */
        n = v < 1 ? 1 : (v - 1) % 3 + 2;
        t->p[P_AOCT] = (int16_t)((t->p[P_AOCT] & ~31) | n | (v < 1 ? 0 : (v - 1) / 3) << 3);
        return;
    }
    if (k == AV_GATE || k == AV_SWG) {                  /* (the low bits: HITS, ROT above them) */
        int16_t *p = &t->p[k == AV_GATE ? P_AGATE : P_ASWING];
        *p = (int16_t)((*p & ~127) | v);
        return;
    }
    n = arp_f(t, AF_STEPS);
    if (k == AV_HITS && v > n) v = n;                   /* (HITS as many as STEPS: every step) */
    if (k == AV_ROT && v >= n) v = n - 1;
    arp_fset(t, AV_F[k], v);
    if (k == AV_STEPS) {
        if (arp_f(t, AF_HITS) > v) arp_fset(t, AF_HITS, v);
        if (arp_f(t, AF_ROT) >= v) arp_fset(t, AF_ROT, 0);
    }
}

/* (V10.9.04, ui_draw.c chord_say) the chords the keys name: each shape its intervals over the root (bit i: i semitones;
 * a 5th left out still names it, a voicing's usual cut), its name after the root */
static const uint16_t CHORD_M[] = {
    0x091, 0x089, 0x049, 0x111, 0x085, 0x0A1, 0x491, 0x891,
    0x489, 0x889, 0x449, 0x249, 0x4A1, 0x511, 0x451, 0x911,
    0x291, 0x289, 0x095, 0x08D, 0x495, 0x895, 0x48D, 0x295,
    0x28D, 0x493, 0x499, 0x4A5, 0x4AD, 0x4B5, 0x8D1, 0x4D1,
    0x4D5, 0x8D5, 0x695, 0xA95, 0x6AD, 0x593, 0x591, 0x88D,
    0x0B1, 0x0D1, 0x49B, 0x599
};
static const char CHORD_S[] =   /* (packed: str_nth) */
    "\0" "MIN\0" "DIM\0" "AUG\0" "SUS2\0" "SUS4\0" "7\0" "MAJ7\0" "MIN7\0" "MIN MAJ7\0" "MIN7-5\0" "DIM7\0" "7SUS4\0" "7+5\0" "7-5\0" "MAJ7+5\0" "6\0" "MIN6\0" "ADD9\0" "MIN ADD9\0" "9\0" "MAJ9\0" "MIN9\0" "6/9\0" "MIN6/9\0" "7-9\0" "7+9\0" "9SUS4\0" "MIN11\0" "11\0" "MAJ7+11\0" "7+11\0" "9+11\0" "MAJ9+11\0" "13\0" "MAJ13\0" "MIN13\0" "7-9-13\0" "7-13\0" "MIN MAJ9\0" "ADD11\0" "ADD+11\0" "7-9+9\0" "7+9-13";
static const char CHORD_NN[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
