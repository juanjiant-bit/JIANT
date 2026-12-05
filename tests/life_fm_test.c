/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.3b6) LIFE as JIANT FM's (life.c; FM's tests/life_test.c, V10.7.62 .. V10.8.64, ported): HOME > LIFE's FILTER TIMBRE
 * STEREO FX.
 *   off      at power-on all 0: no route, no follower asked, the render bit for bit; one track sounding: the same
 *   each     a duet (MATH and WAVE, a held note each): each knob at 100 audibly changes it (FILTER the slope, TIMBRE the
 *            shape at equal level, STEREO the side, FX the sends)
 *   ring     who moves whom: each unmuted track's one before it round the ring; a kit's hits close (negative), a voice's
 *            open (positive); a track's own LIFE 0: not moved at all
 *   page     HOME > LIFE: FILTER TIMBRE STEREO FX on the knobs, LIFE ON / OFF
 *   project  'L' 'F' kept and back; off, no block; an old project's 'X' 'L' (BYTE's LIFE NUM FRAG LINK) read as TIMBRE,
 *            the tracks' LIFE as they were, the blocks after it still read; NUM FRAG LINK all 0 (it did nothing): off */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static int bad;
#define OK(c, s) do { bad += check(s, c); } while (0)
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
static int32_t o[2 * CTL];
#define NB 800u
/* a trial: from the same state (fork: every one from the very same memory, the voices' free phases and the buses' lines
 * alike), LIFE as asked, NB blocks (kick: T1's kit struck each 1/4 s); its numbers and its render against the off one */
static struct res { double slope, side, energy, diff; uint32_t hash; int32_t lo; int16_t x[NTRK], p[NTRK]; uint8_t rt, on, fol, prv[NTRK]; } *R;
static int32_t *REF;
static void trial(const int16_t *lv, int keep, int kick)
{
    pid_t pid = fork();
    int st;
    if (!pid) {
        double e = 0, d = 0, sd = 0, pl = 0, dd = 0, er = 0;
        uint32_t b, i, h = 2166136261u;
        int32_t lo = 0;
        if (lv) memcpy(life_v, lv, sizeof life_v);
        for (b = 0; b < NB; b++) {
            if (kick && b % 172u == 0u) trk_note_on(&trk[0], 36, 127);
            if (kick && b % 172u == 20u) trk_note_off(&trk[0], 36);
            mix_block(o, CTL);
            if (life.x[2] < lo) lo = life.x[2];
            for (i = 0; i < 2u * CTL; i++) {
                double x = o[i], rf;
                uint32_t at = b * 2u * CTL + i;
                if (keep) REF[at] = o[i];
                rf = REF[at];
                e += x * x;
                if (!(i & 1u)) { d += (x - pl) * (x - pl); sd += (x - o[i + 1u]) * (x - o[i + 1u]); pl = x; }
                dd += (x - rf) * (x - rf); er += rf * rf;
                h = (h ^ (uint32_t)o[i]) * 16777619u;
            }
        }
        R->energy = e; R->slope = e > 0 ? 2.0 * d / e : 0; R->side = e > 0 ? sd / e : 0; R->diff = er > 0 ? sqrt(dd / er) : 0;
        R->hash = h; R->lo = lo; R->rt = life.rt; R->on = life.on; R->fol = life.fol;
        memcpy(R->x, life.x, sizeof R->x); memcpy(R->p, life.p, sizeof R->p); memcpy(R->prv, life.prv, sizeof R->prv);
        _exit(0);
    }
    waitpid(pid, &st, 0);
}
static void part(uint32_t k, uint32_t e, uint32_t preset)
{
    song.sel = (uint8_t)k; select_engine(e); frame();
    apply_preset_to(TSEL, preset); math_poll(); frame();
    TSEL->p[P_MUTE] = 0; TSEL->p[P_DIST] = TSEL->p[P_CHOR] = 0; TSEL->p[P_DLY] = 30; TSEL->p[P_REV] = 30;
    TSEL->p[P_LEVEL] = 110; TSEL->p[P_SUS] = 127;
}
/* T2 MATH and T3 WAVE a held note each, the others muted (kit: T1 a kit in place of T2); solo: T3 alone */
static void duet(int kit, int solo)
{
    uint32_t k;
    ui_power_on();
    for (k = 0; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    if (kit) part(0, ENGI_DRUM, 0); else part(1, ENGI_LOFI, 2);
    part(2, ENGI_WAVE, 3);
    if (solo) trk[kit ? 0 : 1].p[P_MUTE] = 1;
    song.master_q12 = 2048;
    for (k = 0; k < 600u; k++) mix_block(o, CTL);       /* (the buses' tails out) */
    if (!kit) trk_note_on(&trk[1], 48, 110);
    trk_note_on(&trk[2], 55, 100);
}
static int16_t L[LIFE_N + NTRK];
static const int16_t *knobs(int f, int t, int s, int x)   /* (the knobs; the tracks' own LIFE 100) */
{
    uint32_t k;
    L[LIFE_FILTER] = (int16_t)f; L[LIFE_TIMBRE] = (int16_t)t; L[LIFE_STEREO] = (int16_t)s; L[LIFE_FX] = (int16_t)x;
    for (k = 0; k < NTRK; k++) L[LIFE_N + k] = 100;
    return L;
}
int main(void)
{
    static const char *const NM[4] = {"FILTER", "TIMBRE", "STEREO", "FX"};
    uint32_t q, h0;
    double s0, sd0, e0;
    R = mmap(0, sizeof *R, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    REF = mmap(0, NB * 2u * CTL * sizeof *REF, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    ui_power_on();
    OK(!life_v[LIFE_FILTER] && !life_v[LIFE_TIMBRE] && !life_v[LIFE_STEREO] && !life_v[LIFE_FX] && life_v[LIFE_N] == 100 &&
       !life.on, "LIFE: off at power-on (FILTER TIMBRE STEREO FX 0, each track's LIFE 100)");
    duet(0, 0);
    trial(0, 1, 0); h0 = R->hash; s0 = R->slope; sd0 = R->side; e0 = R->energy;
    OK(!R->on && !R->rt && !R->fol && !fl.on, "LIFE: off, no route and no follower asked for it");
    trial(knobs(0, 0, 0, 0), 0, 0);
    OK(R->hash == h0 && R->diff == 0.0, "LIFE: off, a render bit for bit the same (the yardstick)");
    printf("  off: slope %.5f side %.6f\n", s0, sd0);
    for (q = 0; q < 4u; q++) {
        char what[160];
        double r;
        trial(knobs(q == 0u ? 100 : 0, q == 1u ? 100 : 0, q == 2u ? 100 : 0, q == 3u ? 100 : 0), 0, 0);
        r = q == 0u ? R->slope / s0 : q == 2u ? R->side / (sd0 > 1e-9 ? sd0 : 1e-9) : 0;
        snprintf(what, sizeof what, "LIFE %s 100: the tracks move each other (difference %.3f, %s %.3f, energy x%.2f)", NM[q],
                 R->diff, q == 0u ? "slope x" : q == 2u ? "side x" : "-", r, R->energy / e0);
        OK(R->on && R->diff > 0.05 && (q == 1u || q == 3u || fabs(r - 1.0) > 0.01) && R->energy < e0 * 4.0 && R->energy > e0 / 8.0, what);
    }
    {   /* FILTER deeper as it turns: the two open filters closed further (their brightness, the slope's energy, down) */
        static const int16_t V[5] = {10, 25, 50, 75, 100};
        double br[5], prev = s0;
        int mono = 1;
        for (q = 0; q < 5u; q++) {
            trial(knobs(V[q], 0, 0, 0), 0, 0);
            br[q] = R->slope / s0;
            mono &= R->slope < prev;
            prev = R->slope;
        }
        printf("  FILTER 10 x%.3f 25 x%.3f 50 x%.3f 75 x%.3f 100 x%.3f (brightness)\n", br[0], br[1], br[2], br[3], br[4]);
        OK(mono && br[0] > 0.6 && br[4] < 0.5, "LIFE FILTER: deeper as it turns (10 a touch .. 100 far)");
    }
    trial(knobs(0, 0, 0, 0), 0, 0);
    trial(knobs(100, 0, 0, 0), 0, 0);
    OK(R->prv[1] == 2u && R->prv[2] == 1u && R->x[1] > 0 && R->x[2] > 0 && R->rt == 6u,
       "LIFE ring: two tracks each the other's; a voice opens (positive)");
    {   /* a track's own LIFE 0: its routes do nothing */
        knobs(100, 0, 100, 100); L[LIFE_N + 1] = L[LIFE_N + 2] = 0;
        trial(L, 0, 0);
        OK(R->diff == 0.0 && R->rt == 6u, "LIFE: the tracks' own LIFE 0, FILTER STEREO FX move nothing (bit for bit)");
    }
    {   /* one track alone: nothing to be moved by */
        duet(0, 1);
        trial(0, 1, 0);
        trial(knobs(100, 0, 100, 100), 0, 0);
        OK(R->diff == 0.0 && !R->rt, "LIFE: one track sounding, FILTER STEREO FX at 100 change nothing (bit for bit)");
    }
    {   /* a kit's hits close the others (negative) */
        duet(1, 0);
        trial(0, 1, 1);
        trial(knobs(100, 0, 0, 0), 0, 1);
        OK(R->lo < -2000 && R->prv[2] == 0u && R->diff > 0.02, "LIFE ring: a kit's hits close the track after it (FILTER's source negative)");
        trial(knobs(0, 0, 100, 0), 0, 1);
        OK(R->rt == 5u && R->diff > 0.02, "LIFE STEREO: the kit's neighbour pushed across the field");
    }
    {   /* HOME > LIFE: the knobs' names, its state */
        ui_power_on(); frame();
        nav_put(SEC_HOME, "LIFE"); frame();
        OK(home_life() && !strncmp(ui.col[0], "FILTER|", 7) && !strncmp(ui.col[1], "TIMBRE|", 7) &&
           !strncmp(ui.col[2], "STEREO|", 7) && !strncmp(ui.col[3], "FX|", 3), "HOME > LIFE: FILTER TIMBRE STEREO FX on its knobs");
        turn(EN_K1 + 2u, 5); frame();
        OK(life_v[LIFE_STEREO] == 5 && life_v[LIFE_FILTER] == 0, "HOME > LIFE: KNOB 3 turns STEREO");
        life_v[LIFE_STEREO] = 0;
    }
    {   /* a project: off writes no block; on, 'L' 'F' kept and back */
        project_t p;
        uint32_t n0, n1;
        ui_power_on();
        project_capture(&p); n0 = proj_packed_size(&p);
        life_v[LIFE_FILTER] = 40; life_v[LIFE_STEREO] = 77; life_v[LIFE_N + 3] = 20;
        project_capture(&p); n1 = proj_packed_size(&p);
        OK(n1 == n0 + 2u + sizeof p.life && !project_save(1), "LIFE: its block's size; off writes none");
        life_defaults();
        project_load(1); frames(64);
        OK(life_v[LIFE_FILTER] == 40 && life_v[LIFE_TIMBRE] == 0 && life_v[LIFE_STEREO] == 77 && life_v[LIFE_FX] == 0 &&
           life_v[LIFE_N + 3] == 20 && life_v[LIFE_N] == 100, "LIFE: saved with the project ('L' 'F') and loaded back");
    }
    {   /* an old project (BYTE v1.3b3 and before): its 'X' 'L' (LIFE NUM FRAG LINK, the tracks') where proj_xm reads it,
         * before 'D' 'Q', as the old writer put it; a block after it (DRONE CLAY's lines, OTT ..) read still */
        static const uint8_t XL[2][12] = {{'X', 'L', 70, 65, 60, 40, 100, 50, 100, 100, 100, 100},
                                          {'X', 'L', 90, 0, 0, 0, 100, 100, 100, 100, 100, 0}};
        static project_store_t st;
        static project_t p, r;
        uint32_t v, j, at, sum;
        for (v = 0; v < 2u; v++) {
            ui_power_on();
            ott_v[2][OT_DEPTH] = 60;                    /* (a block after it: OTT) */
            project_capture(&p);
            OK(proj_pack(&st, &p) != 0, "an old project: packed");
            for (j = 68u, at = 0; j + 26u < PROJC_PFX_OFF; j++)
                if (st.raw[j] == 'D' && st.raw[j + 1u] == 'Q' && !proj_any(st.raw + j + 2u, 24u, 1u)) { at = j; break; }
            OK(at && !proj_any(st.raw + PROJC_PFX_OFF - 12u, 12u, 1u), "an old project: room for its 'X' 'L'");
            memmove(st.raw + at + 12u, st.raw + at, PROJC_PFX_OFF - 12u - at);
            memcpy(st.raw + at, XL[v], 12u);
            sum = proj_hash(st.raw, PROJ_STORE_SIZE - 4u); memcpy(st.raw + PROJ_STORE_SIZE - 4u, &sum, 4);
            OK(proj_import(&r, st.raw, sizeof st.raw) != 0, "an old project with LIFE loads");
            proj_slot[1] = st;
            life_v[LIFE_TIMBRE] = 33; ott_v[2][OT_DEPTH] = 0;
            project_load(1); frames(64);
            if (!v)
                OK(life_v[LIFE_TIMBRE] == 70 && !life_v[LIFE_FILTER] && !life_v[LIFE_STEREO] && !life_v[LIFE_FX] &&
                   life_v[LIFE_N + 1] == 50 && life_v[LIFE_N] == 100 && ott_v[2][OT_DEPTH] == 60,
                   "an old project: its LIFE 70 TIMBRE (the formulas' exchange), FILTER STEREO FX 0, T2's LIFE 50; OTT after it");
            else
                OK(!life_v[LIFE_TIMBRE] && life_v[LIFE_N + 5] == 0 && ott_v[2][OT_DEPTH] == 60,
                   "an old project: LIFE 90 with NUM FRAG LINK 0 (silent) loads off; T6's LIFE 0 kept");
            {   /* and it plays: a few blocks, no crash */
                uint32_t b;
                for (b = 0; b < 64u; b++) mix_block(o, CTL);
            }
            project_capture(&p);
            OK(proj_pack(&st, &p) &&
               proj_import(&r, st.raw, sizeof st.raw) && r.life[LIFE_TIMBRE] == p.life[LIFE_TIMBRE],
               "an old project saved again: 'L' 'F' (no 'X' 'L'), read back the same");
        }
    }
    printf(bad ? "life_fm: %d FAILED\n" : "life_fm: all ok\n", bad);
    return bad != 0;
}
