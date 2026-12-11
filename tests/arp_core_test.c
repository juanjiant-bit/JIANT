/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.8.98) the ARP's core (src/arp_core.c) and its place in the firmware:
 *   legacy   every mode of before (HITS 0, AMT 0: a project of before) against V10.8.97's arp_pick, reimplemented here
 *            from it (the held notes sorted or as played, over OCT octaves; UP+8's note; REPEAT's last played; CHORD's
 *            octave a step): every step the same note(s), 1..6 notes, OCT 1..4, ORDER both; RND and WALK in the list
 *   euclid   E(HITS, STEPS, ROT): the hits where Bresenham puts them, as many as HITS a cycle, rotated by ROT; a rest
 *            takes no note (the hits play the list in order); half the hits accented (+16)
 *   modes    HARM, INV, STACK2 over C E G: their notes, OCT 2 CTR's octaves; (V10.8.99) SPIRAL SKIP MIRROR BOUNCE STAIR
 *            CHAOS TRIAD SHUFFL over a minor 7th: their notes, and every one over 1..6 notes, OCT 1..4, UP DN CTR, E(5,8)
 *   AMT 0    every SRC and DEST at AMT 0: the events of DEST OFF, MOD 0; and the firmware's arp_walk 0 (LIFE's path idle)
 *   packing  every field set and read back through the packed settings (seq.c arp_f / arp_fset), the others untouched
 *   projects the new settings through a project saved and loaded ('A' 'R'); ORD with ORDER 0 (it played UP) loads as UP,
 *            ORD with ORDER 1 stays ORD */
#include <signal.h>
#include <unistd.h>
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static uint32_t ac_bad;
static void ac_check(const char *what, int ok)
{
    if (!ok) {
        printf("FAIL %s\n", what);
        ac_bad++;
    }
}

/* V10.8.97's ARP (seq.c arp_step_do + arp_pick) for step i: the note(s) it played into o[], how many */
static uint32_t old_arp(uint32_t mode, const uint8_t *held, uint32_t nheld, uint32_t oct, uint32_t order, uint32_t i,
                        uint8_t *o)
{
    uint32_t list[65], len = 0, cnt = nheld, k, cyc, j, x;
    for (k = 0; k < nheld; k++) list[k] = held[k];
    if (!order)
        for (k = 1; k < cnt; k++)
            for (j = k; j > 0 && list[j - 1] > list[j]; j--) { x = list[j]; list[j] = list[j - 1]; list[j - 1] = x; }
    for (x = 0; x < oct; x++)
        for (k = 0; k < cnt && len < 64u; k++) list[len++] = (uint32_t)clamp((int32_t)list[k] + 12 * (int32_t)x, 0, 127);
    if (mode == AM_REPEAT) { list[0] = held[nheld - 1u]; len = 1; }
    if (mode == AM_CHORD) {
        for (k = 0; k < cnt && k < 4u; k++) o[k] = (uint8_t)clamp((int32_t)list[k] + 12 * (int32_t)(i % oct), 0, 127);
        return k;
    }
    if (mode == AM_UP8 && len < 64u) list[len++] = (uint32_t)clamp((int32_t)list[0] + 12 * (int32_t)oct, 0, 127);
    cyc = len > 1u ? 2u * len - 2u : 1u;
    k = i % cyc;
    switch (mode) {
    case AM_DN: j = len - 1u - i % len; break;
    case AM_UPDN: j = k < len ? k : cyc - k; break;
    case AM_DNUP: j = k < len ? len - 1u - k : k - (len - 1u); break;
    case AM_CONV: case AM_DIVG: k = i % len; if (mode == AM_DIVG) k = len - 1u - k; j = (k & 1u) ? len - 1u - k / 2u : k / 2u; break;
    case AM_PINKY: j = len < 2u ? 0u : (k & 1u) ? len - 1u : k / 2u; break;
    case AM_THUMB: j = len < 2u ? 0u : (k & 1u) ? 1u + k / 2u : 0u; break;
    default: j = i % len; break;
    }
    o[0] = (uint8_t)list[j];
    return 1;
}

static void par_legacy(arpc_par_t *p, uint32_t mode, uint32_t oct, uint32_t order)
{
    memset(p, 0, sizeof *p);
    p->mode = (uint8_t)mode; p->oct = (uint8_t)oct; p->order = (uint8_t)order; p->steps = 8; p->gate = 64;
}

static void test_legacy(void)
{
    static const uint8_t H[6] = {67, 60, 72, 64, 55, 71};
    uint32_t m, oct, ord, n, i, k, bad = 0, runs = 0;
    for (m = AM_UP; m <= AM_CHORD; m++)
        for (oct = 1; oct <= 4u; oct++)
            for (ord = 0; ord < 2u; ord++)
                for (n = 1; n <= 6u; n++) {
                    arpc_par_t p;
                    arpc_st_t s;
                    par_legacy(&p, m, oct, ord);
                    arpc_start(&s, &p, 1);
                    for (i = 0; i < 100u; i++) {
                        arpc_ev_t ev;
                        uint8_t o[4];
                        uint32_t c = arpc_step(&s, &p, H, n, 100, &ev), on;
                        if (m == AM_RND || m == AM_WALK) {   /* (random: one of the list's notes) */
                            int in = 0;
                            for (k = 0; k < oct * n; k++) {
                                uint8_t a[6];
                                memcpy(a, H, n);
                                old_arp(AM_UP, a, n, oct, 0, k, o);
                                in |= o[0] == ev.note[0];
                            }
                            bad += c != 1u || !in;
                        } else {
                            on = old_arp(m, H, n, oct, m == AM_ORD ? 1u : ord, i, o);   /* (ORD, ORDER 0: UP, project.c) */
                            if (c != on || memcmp(o, ev.note, on) || ev.vel != 100u || ev.gate != 64u || ev.ratch != 1u || ev.mod) {
                                if (!bad) printf("  mode %u oct %u ord %u n %u step %u: %u %u (%u) vs %u %u\n", m, oct, ord, n, i, c, ev.note[0], ev.n, on, o[0]);
                                bad++;
                            }
                        }
                        runs++;
                    }
                }
    printf("legacy: %u steps of 14 modes x OCT 1..4 x ORDER x 1..6 notes against V10.8.97's arp_pick, %u differ\n", runs, bad);
    ac_check("legacy modes as V10.8.97 played them", !bad);
}

static void test_euclid(void)
{
    static const uint8_t T[3] = {60, 64, 67};
    uint32_t h, s, r, j, bad = 0;
    for (s = 1; s <= 32u; s++)
        for (h = 1; h < s; h++)
            for (r = 0; r < s; r++) {
                arpc_par_t p;
                arpc_st_t st;
                uint32_t hits = 0, acc = 0, played = 0, first = 99;
                par_legacy(&p, AM_UP, 1, 0);
                p.hits = (uint8_t)h; p.steps = (uint8_t)s; p.rot = (uint8_t)r;
                arpc_start(&st, &p, 1);
                for (j = 0; j < 2u * s; j++) {
                    arpc_ev_t ev;
                    uint32_t q = (j + s - r) % s, want = (q * h) % s < h;   /* (Bresenham, rotated by ROT) */
                    uint32_t c = arpc_step(&st, &p, T, 3, 100, &ev);
                    bad += c != want || arpc_hit(&p, j) != want;
                    if (c) {
                        if (first == 99u) first = j;
                        bad += ev.note[0] != T[played % 3u];   /* (the rests take no note) */
                        played++;
                        if (j < s) { hits++; acc += ev.acc; bad += ev.vel != (ev.acc ? 116u : 100u); }
                    }
                }
                bad += hits != h || acc != (h + 1u) / 2u;
            }
    {   /* E(3,8): x . . x . . x . */
        arpc_par_t p;
        uint32_t pat = 0;
        par_legacy(&p, AM_UP, 1, 0);
        p.hits = 3; p.steps = 8;
        for (j = 0; j < 8u; j++) pat |= arpc_hit(&p, j) << j;
        bad += pat != 0x49u;
    }
    printf("euclid: E(h,s,r) over every s 1..32, h < s, r < s: %u wrong\n", bad);
    ac_check("euclid hits, rests take no note, accents on half the hits", !bad);
}

static uint32_t run_mode(uint32_t mode, uint32_t oct, uint32_t dir, uint32_t steps, uint8_t (*out)[2], uint8_t *nout)
{
    static const uint8_t T[3] = {64, 60, 67};
    arpc_par_t p;
    arpc_st_t s;
    uint32_t i;
    par_legacy(&p, mode, oct, 0);
    p.odir = (uint8_t)dir;
    arpc_start(&s, &p, 1);
    for (i = 0; i < steps; i++) {
        arpc_ev_t ev;
        nout[i] = (uint8_t)arpc_step(&s, &p, T, 3, 100, &ev);
        out[i][0] = ev.note[0];
        out[i][1] = ev.n > 1u ? ev.note[1] : 0u;
    }
    return 1;
}

static void test_modes(void)
{
    static const uint8_t HARM[15] = {60, 64, 67, 64, 67, 72, 67, 72, 76, 72, 76, 79, 60, 64, 67};
    static const uint8_t INV[15] = {60, 64, 67, 64, 67, 72, 67, 72, 76, 64, 67, 72, 60, 64, 67};
    static const uint8_t ST2[7][2] = {{60, 67}, {64, 72}, {67, 76}, {72, 79}, {76, 0}, {79, 0}, {60, 67}};
    static const uint8_t CTR3[9] = {60, 64, 67, 72, 76, 79, 48, 52, 55};
    uint8_t o[16][2], n[16];
    uint32_t i, bad = 0;
    run_mode(ARPC_HARM, 2, ARPC_OUP, 15, o, n);
    for (i = 0; i < 15u; i++) bad += n[i] != 1u || o[i][0] != HARM[i];
    ac_check("HARM, OCT 2: C E G, E G C', G C' E', C' E' G', again", !bad);
    bad = 0;
    run_mode(ARPC_INV, 2, ARPC_OUP, 15, o, n);
    for (i = 0; i < 15u; i++) bad += n[i] != 1u || o[i][0] != INV[i];
    ac_check("INV, OCT 2: the inversions up then down", !bad);
    bad = 0;
    run_mode(ARPC_STACK2, 2, ARPC_OCTR, 7, o, n);
    for (i = 0; i < 7u; i++) bad += n[i] != (ST2[i][1] ? 2u : 1u) || o[i][0] != ST2[i][0] || o[i][1] != ST2[i][1];
    ac_check("STACK2, OCT 2 CTR: each note with the one two up", !bad);
    bad = 0;
    run_mode(ARPC_UP, 3, ARPC_OCTR, 9, o, n);
    for (i = 0; i < 9u; i++) bad += o[i][0] != CTR3[i];
    run_mode(ARPC_UP, 2, ARPC_ODN, 6, o, n);
    for (i = 0; i < 6u; i++) bad += o[i][0] != (uint8_t)(CTR3[i % 3u] + (i < 3u ? 12u : 0u));
    ac_check("OCT 3 CTR: 0 +1 -1; OCT 2 DN: +1 then 0", !bad);
    printf("modes: HARM INV STACK2, CTR and DN octaves checked\n");
}

/* (V10.8.99, the owner: "Lo ideal es que tenga más modos") the eight modes past STACK2 over a minor 7th held out of order
 * (G C Bb Eb: C Eb G Bb sorted), OCT 1 unless said: their notes step by step; then every one over 1..6 notes, OCT 1..4,
 * UP DN CTR, every step and euclid E(5,8): one note, in the octaves' list (TRIAD's and MIRROR's top an octave over it),
 * every held note played (BOUNCE with accents: the figure they turn it in, not always every note) */
static uint32_t run_m7(uint32_t mode, uint32_t oct, uint32_t steps, uint8_t *out, uint8_t *acc, const arpc_par_t *pe)
{
    static const uint8_t M7[4] = {67, 60, 70, 63};
    arpc_par_t p;
    arpc_st_t s;
    uint32_t i, k = 0;
    if (pe) p = *pe; else par_legacy(&p, mode, oct, 0);
    arpc_start(&s, &p, 1);
    for (i = 0; i < steps; i++) {
        arpc_ev_t ev;
        if (arpc_step(&s, &p, M7, 4, 100, &ev) == 1u) { out[k] = ev.note[0]; if (acc) acc[k] = ev.acc; k++; }
    }
    return k;
}
static int seq_is(const uint8_t *o, const uint8_t *want, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        if (o[i] != want[i]) { printf("  step %u: %u, not %u\n", i, o[i], want[i]); return 0; }
    return 1;
}
static void test_new_modes(void)
{
    static const uint8_t SPIRAL[8] = {63, 67, 60, 70, 63, 67, 60, 70};
    static const uint8_t SKIP2[9] = {60, 70, 79, 63, 72, 82, 67, 75, 60};     /* (OCT 2, 8 notes: stride 3) */
    static const uint8_t MIRROR[10] = {60, 63, 67, 70, 72, 70, 67, 63, 60, 63};
    static const uint8_t BOUNCE[10] = {60, 63, 67, 70, 67, 63, 60, 63, 67, 70};
    static const uint8_t STAIR[17] = {60, 63, 67, 70, 63, 67, 70, 60, 67, 70, 60, 63, 70, 60, 63, 67, 60};
    static const uint8_t TRIAD[13] = {60, 67, 72, 63, 70, 75, 67, 72, 79, 70, 75, 82, 60};
    uint8_t o[1024], o2[1024], ac[1024];
    uint32_t i, j, k, n, bad = 0;
    run_m7(ARPC_SPIRAL, 1, 8, o, 0, 0);
    ac_check("SPIRAL: from the middle out, up and down in turn (Eb G C Bb)", seq_is(o, SPIRAL, 8));
    run_m7(ARPC_SKIP, 2, 9, o, 0, 0);
    ac_check("SKIP, OCT 2: a stride of 3 over the 8 notes, each once a cycle", seq_is(o, SKIP2, 9));
    run_m7(ARPC_MIRROR, 1, 10, o, 0, 0);
    ac_check("MIRROR: up to C' over the top, down, no end twice", seq_is(o, MIRROR, 10));
    run_m7(ARPC_BOUNCE, 1, 10, o, 0, 0);
    ac_check("BOUNCE, every step (no accent): up and down, turning at the ends", seq_is(o, BOUNCE, 10));
    run_m7(ARPC_STAIR, 1, 17, o, 0, 0);
    ac_check("STAIR: UP, each cycle a note later", seq_is(o, STAIR, 17));
    run_m7(ARPC_TRIAD, 1, 13, o, 0, 0);
    ac_check("TRIAD: each note's broken triad in the list, past the top an octave up", seq_is(o, TRIAD, 13));
    {   /* BOUNCE with E(5,8): a step of one, the way turned at an end or after an accent */
        static const uint8_t L4[4] = {60, 63, 67, 70};
        arpc_par_t p;
        uint32_t c, d = 0, x[512];
        par_legacy(&p, ARPC_BOUNCE, 1, 0);
        p.hits = 5; p.steps = 8;
        c = run_m7(0, 1, 512, o, ac, &p);
        for (i = 0; i < c; i++) for (x[i] = 0; x[i] < 4u && L4[x[i]] != o[i]; x[i]++) {}
        for (i = 1; i < c; i++) {
            uint32_t w = d ^ ac[i - 1u];
            if (w ? !x[i - 1u] : x[i - 1u] == 3u) w ^= 1u;
            bad += x[i] != (w ? x[i - 1u] - 1u : x[i - 1u] + 1u);
            d = w;
        }
        ac_check("BOUNCE, E(5,8): one note a hit, turning on every accent and at the ends", !bad && c == 320u);
        bad = 0;
    }
    {   /* SHUFFL: each cycle every note once, the orders not all alike; CHAOS: as seeded, every note, no short loop */
        uint32_t seen, orders = 0, c;
        c = run_m7(ARPC_SHUFFL, 2, 400, o, 0, 0);
        for (i = 0; i + 8u <= c; i += 8u) {
            for (seen = 0, j = 0; j < 8u; j++)
                for (k = 0; k < 8u; k++) if (o[i + j] == (uint8_t)((const uint8_t[]){60, 63, 67, 70, 72, 75, 79, 82})[k]) seen |= 1u << k;
            bad += seen != 0xFFu;
            orders += i && memcmp(o + i, o + i - 8u, 8);
        }
        ac_check("SHUFFL, OCT 2: each cycle all 8 notes once, in new orders", !bad && orders > 20u);
        bad = 0;
        c = run_m7(ARPC_CHAOS, 1, 400, o, 0, 0);
        run_m7(ARPC_CHAOS, 1, 400, o2, 0, 0);
        for (seen = 0, i = 0; i < c; i++) seen |= (o[i] == 60) | (o[i] == 63) << 1 | (o[i] == 67) << 2 | (o[i] == 70) << 3;
        for (k = 1, j = 1; j <= 8u; j++) k &= !memcmp(o + 100, o + 100 + j, 200);   /* (no loop of 8 steps or less) */
        ac_check("CHAOS: the same for the same seed, every note, no short loop", c == 400u && !memcmp(o, o2, 400) && seen == 15u && !k);
    }
    for (k = ARPC_SPIRAL; k < ARPC_NMODE; k++)      /* every new mode: 1..6 notes, OCT 1..4 UP DN CTR, every step and E(5,8) */
        for (n = 1; n <= 6u; n++)
            for (j = 0; j < 24u; j++) {
                static const uint8_t H[6] = {67, 60, 72, 64, 55, 71};
                uint8_t lst[32];
                arpc_par_t p;
                arpc_st_t s;
                uint32_t oc = 1u + (j & 3u), dir = (j >> 2) % 3u, eu = j >= 12u, ln = 0, hit = 0, a, b, top;
                for (a = 0; a < n; a++) lst[a] = H[a];
                for (a = 1; a < n; a++) for (b = a; b && lst[b - 1u] > lst[b]; b--) { uint8_t x = lst[b]; lst[b] = lst[b - 1u]; lst[b - 1u] = x; }
                for (a = 1; a < oc; a++) for (b = 0; b < n; b++) lst[a * n + b] = lst[b];
                for (a = 0; a < oc; a++) {
                    int32_t sh = dir == ARPC_ODN ? (int32_t)(oc - 1u - a) : dir == ARPC_OCTR ? ((a & 1u) ? (int32_t)((a + 1u) >> 1) : -(int32_t)(a >> 1)) : (int32_t)a;
                    for (b = 0; b < n; b++) lst[a * n + b] = (uint8_t)(lst[a * n + b] + 12 * sh);
                }
                ln = n * oc;
                for (top = 0, a = 0; a < ln; a++) if (lst[a] > top) top = lst[a];
                par_legacy(&p, k, oc, 0);
                p.odir = (uint8_t)dir;
                if (eu) { p.hits = 5; p.steps = 8; }
                arpc_start(&s, &p, 7);
                for (i = 0; i < 600u; i++) {
                    arpc_ev_t ev;
                    uint32_t c = arpc_step(&s, &p, H, n, 100, &ev), in = 0;
                    if (!c) continue;
                    if (c != 1u && bad < 5u) printf("  mode %u n %u: %u notes\n", k, n, c);
                    bad += c != 1u || ev.note[0] > 127u;
                    for (a = 0; a < ln; a++) {
                        in |= ev.note[0] == lst[a] || ((k == ARPC_TRIAD || k == ARPC_MIRROR) && ev.note[0] == lst[a] + 12u * (k == ARPC_MIRROR ? oc : 1u));
                        if (ev.note[0] % 12u == lst[a] % 12u && a < n) hit |= 1u << a;
                    }
                    if (!in && bad < 3u) printf("  mode %u n %u oct %u dir %u: note %u not in the list\n", k, n, oc, dir, ev.note[0]);
                    bad += !in;
                }
                if (k == ARPC_BOUNCE && eu) hit = (1u << n) - 1u;   /* (BOUNCE with accents: their figure, a part of the list maybe) */
                if (hit != (1u << n) - 1u && bad < 5u) printf("  mode %u n %u oct %u dir %u eu %u: held played %x\n", k, n, oc, dir, eu, hit);
                bad += hit != (1u << n) - 1u;
            }
    printf("new modes: SPIRAL SKIP MIRROR BOUNCE STAIR CHAOS TRIAD SHUFFL over 1..6 notes, OCT 1..4, UP DN CTR, E(5,8): %u wrong\n", bad);
    ac_check("new modes: a note each hit, in the list (its octave over the top for TRIAD and MIRROR), every held note played", !bad);
}

static void test_amt0(void)
{
    static const uint8_t H[4] = {62, 57, 69, 65};
    uint32_t m, src, d, i, bad = 0;
    for (m = 1; m < ARPC_NMODE; m++) {
        if (m > ARPC_CHORD && m < ARPC_HARM) continue;
        for (src = 0; src < ARPC_NSRC; src++)
            for (d = 0; d < ARPC_NDEST; d++) {
                arpc_par_t p, q;
                arpc_st_t s, r;
                par_legacy(&p, m, 3, 0);
                p.hits = 5; p.steps = 8; p.e2 = 3; p.src = (uint8_t)src; p.dest = (uint8_t)d; p.amt = 0;
                q = p; q.dest = 0; q.src = 0;
                arpc_start(&s, &p, 7); arpc_start(&r, &q, 7);
                for (i = 0; i < 40u; i++) {
                    arpc_ev_t a, b;
                    memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
                    arpc_step(&s, &p, H, 4, 90, &a);
                    arpc_step(&r, &q, H, 4, 90, &b);
                    bad += memcmp(&a, &b, sizeof a) || a.mod || s.mv != 128u || s.w != r.w;
                }
            }
    }
    if (bad) printf("  core: %u\n", bad);
    {   /* the firmware: DEST TIMB AMT 0 leaves arp_walk 0 (mod_begin and LIFE's path as before) */
        track_t *t = &trk[0];
        uint32_t walk = 0;
        ui_power_on();
        song.g[G_CLOCK] = 0;
        t->p[P_AMODE] = AM_UP; t->p[P_ARATE] = 2; t->p[P_APROB] = 127;
        transport_req = 1;
        events_block(CTL);
        arp_fset(t, AF_DEST, ARPC_D_TIMB); arp_fset(t, AF_AMT, 0); arp_fset(t, AF_SRC, ARPC_S_RND);
        arp_add(t, 60); arp_add(t, 64);
        for (i = 0; i < 400u; i++) { events_block(seq_time(CTL)); walk |= t->arp_walk; }
        bad += walk != 0u || t->arp_idx == 0xFFFFFFFFu;
        arp_fset(t, AF_AMT, 60);
        for (i = 0; i < 400u; i++) { events_block(seq_time(CTL)); walk |= t->arp_walk; }
        bad += walk == 0u;                              /* (AMT 60: it moves) */
        if (bad) printf("  firmware: walk %u idx %x\n", walk, t->arp_idx);
    }
    printf("AMT 0: every mode x SRC x DEST the events of DEST OFF; the firmware's arp_walk 0\n");
    ac_check("AMT 0 identity", !bad);
}

static void test_pack(void)
{
    track_t t;
    uint32_t f, bad = 0;
    static const int32_t V[AF_N][2] = {{0, 32}, {0, 31}, {-100, 100}, {0, 12}, {0, 63}, {0, 2}, {1, 32}, {0, 5}};
    memset(&t, 0, sizeof t);
    t.p[P_AGATE] = 64; t.p[P_ASWING] = 33; t.p[P_APROB] = 127; t.p[P_AOCT] = 3; t.p[P_AORDER] = 1;
    bad += arp_f(&t, AF_STEPS) != 8 || arp_f(&t, AF_HITS) || arp_f(&t, AF_AMT);
    for (f = 0; f < AF_N; f++) {
        int32_t v;
        for (v = V[f][0]; v <= V[f][1]; v++) {
            arp_fset(&t, f, v);
            bad += arp_f(&t, f) != v;
        }
        arp_fset(&t, f, f == AF_STEPS ? 8 : 0);
    }
    for (f = 0; f < AF_N; f++) { arp_fset(&t, f, V[f][1]); }
    bad += (t.p[P_AGATE] & 127) != 64 || (t.p[P_ASWING] & 127) != 33 || (t.p[P_APROB] & 127) != 127 ||
           (t.p[P_AOCT] & 7) != 3 || (t.p[P_AORDER] & 1) != 1;
    for (f = P_AOCT; f <= P_AORDER; f++) bad += t.p[f] < 0 || t.p[f] >= 8192;   /* (the editor's v14) */
    printf("packing: every field's every value read back, the settings below them untouched\n");
    ac_check("packed settings", !bad);
}

static void test_project(void)
{
    static project_t q, q2;
    static project_store_t st;
    uint32_t k, bad = 0;
    ui_power_on();
    project_capture(&q);
    for (k = 0; k < NTRK; k++) {
        static track_t t;
        memcpy(t.p, q.t[k].p, sizeof q.t[k].p);
        t.p[P_AMODE] = (int16_t)(k == 0 ? AM_HARM : k == 1 ? AM_ORD : k == 2 ? AM_ORD : AM_STACK2);
        t.p[P_AORDER] = (int16_t)(k == 2);
        arp_fset(&t, AF_HITS, 5 + (int32_t)k); arp_fset(&t, AF_STEPS, 16); arp_fset(&t, AF_ROT, (int32_t)k);
        arp_fset(&t, AF_AMT, k & 1u ? -73 : 60); arp_fset(&t, AF_DEST, 1 + (int32_t)k); arp_fset(&t, AF_E2, 9);
        arp_fset(&t, AF_DIR, (int32_t)k % 3); arp_fset(&t, AF_SRC, (int32_t)k % 6);
        q.t[k].p[P_AMODE] = t.p[P_AMODE];
        for (uint32_t i = P_AOCT; i <= P_AORDER; i++) q.t[k].p[i] = t.p[i];
    }
    q.sum = proj_sum(&q);
    bad += !proj_pack(&st, &q) || !proj_import(&q2, &st, sizeof st);
    for (k = 0; k < NTRK; k++) {
        bad += memcmp(&q.t[k].p[P_AOCT], &q2.t[k].p[P_AOCT], (P_AORDER - P_AOCT + 1) * sizeof(int16_t)) != 0;
        bad += q2.t[k].p[P_AMODE] != (k == 1 ? AM_UP : q.t[k].p[P_AMODE]);   /* (ORD, ORDER 0: it played UP) */
    }
    printf("projects: the ARP's new settings saved and loaded on %u tracks; ORD + ORDER 0 -> UP, ORD + ORDER 1 kept\n", NTRK);
    ac_check("project round trip, ORD migration", !bad);
}

/* (BYTE's audio-path hang) HARM and INV with 6 notes held over OCT 4, then 1 or 2 of them released mid-phrase: the pass
 * left out of the shorter list's range looped arpc_step ~2^32/n times; now it starts over, the notes the held ones' */
static void ac_hang(int sig) { (void)sig; printf("FAIL INV / HARM: notes released mid-phrase, a step never ends\n"); exit(1); }
static void test_shrink(void)
{
    static const uint8_t H[6] = {60, 64, 67, 71, 74, 77};
    uint32_t m, keep, i, j, o, bad = 0;
    signal(SIGALRM, ac_hang);
    alarm(5);
    for (m = ARPC_HARM; m <= ARPC_INV; m++)
        for (keep = 1; keep <= 2u; keep++)
            for (i = 3; i < 40u; i += 3) {
                arpc_par_t p;
                arpc_st_t s;
                arpc_ev_t ev;
                par_legacy(&p, m, 4, 0);
                arpc_start(&s, &p, 1);
                for (j = 0; j < i; j++) arpc_step(&s, &p, H, 6, 100, &ev);
                for (j = 0; j < 20u; j++) {
                    arpc_step(&s, &p, H, keep, 100, &ev);
                    for (o = 0; o < 4u && !(ev.n == 1u && (ev.note[0] == H[0] + 12u * o || (keep > 1u && ev.note[0] == H[1] + 12u * o))); o++) {}
                    bad += o == 4u;
                }
            }
    alarm(0);
    ac_check("HARM, INV: 6 notes held, 1 or 2 left mid-phrase: each step ends, its note a held one's", !bad);
    printf("shrink: HARM and INV from 6 notes to 1 and 2 mid-phrase, every step in range\n");
}

int main(void)
{
    test_legacy();
    test_euclid();
    test_modes();
    test_new_modes();
    test_amt0();
    test_pack();
    test_project();
    test_shrink();
    printf(ac_bad ? "arp core: %u FAILED\n" : "arp core: all passed\n", ac_bad);
    return ac_bad != 0;
}
