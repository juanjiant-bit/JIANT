/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (BYTE 0.17; v1.1b9 the redesign) HIVE (eng_hive.c), the four strings, rendered as the device does:
 *   every preset    sounds, bounded (no sample past full scale, no runaway), HOLD's drone on after the key, no DC
 *   DECAY           a pluck's T60 the same at every pitch (C2 .. C6, within 40 %, near DECAY's law); SELF: on by itself
 *   the drone       alive over the keyboard (DRONE QUINTA C2 .. C6: its tone over -35 dBFS, held 2 .. 3 s), no rumble
 *                   (under 60 Hz at least 20 dB under it), in tune (TONE 30 .. 127, C2 .. C5, within 15 cents)
 *   the knobs       SWARM TONE STIFF BOW BITE PLACE each move the spectrum; TONE keeps the level; the matrix's LFO on
 *                   each smooth; TUNE / two keys: the second pair on the second key
 *   BLOOM           the dry pluck kept before its repeat, the repeat at TIME, no runaway
 *   the rows        the COMB line and the kit row given back clean (the engine changed, the voice ended); HOLD lets go
 *                   on STOP, MUTE, HOLD OFF, the note again
 *   before          a project and a user sound of v1.1b8 (no 'H' 'V', no UP_HV_MARK) converted as they load; today's
 *                   kept as they are
 *   the budget      its state and the echo in the kit row (no RAM of its own), its pages, the CPU of a block
 *   HIVE_WAV_DIR=dir writes each preset's render there (5 s: the note 3 s, then let go)
 *   (tests/run_byte_tests.sh) */
#include <stdarg.h>
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int fails;
static void ok(int c, const char *fmt, ...)
{
    va_list ap;
    char b[300];
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    printf("hive: %-104s %s\n", b, c ? "ok" : "FAIL");
    if (!c)
        fails++;
}

#define SECS 5u
#define NS (FS * SECS)
static double ya[NS], yb[NS];

static void setup(uint32_t engine, uint32_t preset)
{
    track_t *t = &trk[0];
    memset(trk, 0, sizeof trk);
    memset(drum_kit, 0, sizeof drum_kit);                /* (no state from the render before) */
    host_tracks_init();
    host_preset(t, engine, preset);
    t->p[P_DIST] = t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
}
/* notes held from 0 for `on` samples (k notes, the second 0.5 s after the first), then let go; n samples in all; the
 * matrix as the device runs it (mod_begin, mod_end when on) */
static void play(const uint8_t *notes, uint32_t k, uint32_t on, double *y, uint32_t n)
{
    static int32_t blk[CTL];
    uint32_t got = 0, j, played = 0;
    while (got < n) {
        uint32_t i;
        int mb;
        for (j = played; j < k && got >= j * (FS / 2u); j++, played++)
            trk_note_on(&trk[0], notes[j], 100);
        if (got >= on && got < on + CTL)
            for (j = 0; j < k; j++)
                trk_note_off(&trk[0], notes[j]);
        mb = mod_begin(&trk[0]);
        memset(blk, 0, sizeof blk);
        track_render(&trk[0], blk, CTL);
        if (mb) mod_end(&trk[0]);
        for (i = 0; i < CTL && got < n; i++)
            y[got++] = blk[i] / 32768.0;
    }
}
static double peak(const double *a, uint32_t n)
{
    double p = 0;
    for (uint32_t i = 0; i < n; i++) if (fabs(a[i]) > p) p = fabs(a[i]);
    return p;
}
static double rms(const double *a, uint32_t n)
{
    double s = 0;
    for (uint32_t i = 0; i < n; i++) s += a[i] * a[i];
    return n ? sqrt(s / n) : 0;
}
static double mean(const double *a, uint32_t n)
{
    double s = 0;
    for (uint32_t i = 0; i < n; i++) s += a[i];
    return n ? s / n : 0;
}
static int finite_all(const double *a, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) if (!isfinite(a[i])) return 0;
    return 1;
}
static double goertzel(const double *a, uint32_t n, double hz)   /* the power at hz */
{
    double w = 2 * M_PI * hz / FS, c = 2 * cos(w), s1 = 0, s2 = 0;
    for (uint32_t i = 0; i < n; i++) {
        double s0 = a[i] + c * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return (s1 * s1 + s2 * s2 - c * s1 * s2) / ((double)n * n);
}
/* the level (dB rms) of a's content under 60 Hz (four one-poles at 40 Hz) and of all of it */
static double low_db(const double *a, uint32_t n)
{
    double k = 1 - exp(-2 * M_PI * 40.0 / FS), z[4] = {0}, s = 0;
    for (uint32_t i = 0; i < n + FS / 4u; i++) {      /* (a quarter second of it first: the filters settled) */
        double x = a[i % n];
        for (uint32_t j = 0; j < 4u; j++) x = z[j] += k * (x - z[j]);
        if (i >= FS / 4u) s += x * x;
    }
    return 10 * log10(s / n + 1e-20);
}
/* a spectrum: the power in 96 bands (a sixth of an octave each from 40 Hz), normalised */
static void spectrum(const double *a, uint32_t n, double *S)
{
    double t = 0;
    for (uint32_t b = 0; b < 96u; b++) {
        double f0 = 40.0 * pow(2.0, b / 6.0), p = 0;
        for (uint32_t k = 0; k < 4u; k++) p += goertzel(a, n, f0 * pow(2.0, k / 24.0));
        S[b] = p;
        t += p * p;
    }
    t = sqrt(t);
    for (uint32_t b = 0; b < 96u; b++) S[b] = t > 0 ? S[b] / t : 0;
}
static double band_dev(const double *a, const double *b, uint32_t n)   /* the largest band's change, dB */
{
    double A[96], B[96], dev = 0;
    spectrum(a, n, A);
    spectrum(b, n, B);
    for (uint32_t k = 0; k < 96u; k++)
        if (fmax(A[k], B[k]) > 1e-4 && fabs(10 * log10((A[k] + 1e-12) / (B[k] + 1e-12))) > dev)
            dev = fabs(10 * log10((A[k] + 1e-12) / (B[k] + 1e-12)));
    return dev;
}
/* T60 (s) of a's decay from t0 for len s: the slope of its level in 1024-sample steps, its top 35 dB (over the floor of
 * the 16-bit line) */
static double t60_of(const double *a, double t0, double len)
{
    uint32_t i, n = 0, hop = 1024u, i0 = (uint32_t)(t0 * FS), i1 = (uint32_t)((t0 + len) * FS);
    double sx = 0, sy = 0, sxx = 0, sxy = 0, top = -999, db[400], tt[400];
    for (i = i0; i + hop < i1 && n < 400u; i += hop, n++) {
        db[n] = 20 * log10(rms(a + i, hop) + 1e-9);
        tt[n] = (double)i / FS;
        if (db[n] > top) top = db[n];
    }
    for (i = 0; i < n; i++)
        if (db[i] > top - 35) { sx += tt[i]; sy += db[i]; sxx += tt[i] * tt[i]; sxy += tt[i] * db[i]; }
    {
        double m = 0, k = 0;
        for (i = 0; i < n; i++) if (db[i] > top - 35) k++;
        m = (k * sxy - sx * sy) / (k * sxx - sx * sx);
        return m < 0 ? -60.0 / m : 1e9;
    }
}
static double f0_of(const double *a, uint32_t n, double f)   /* the strongest frequency within +-6 % of f, a cent a step */
{
    double best = 0, bp = -1, x;
    for (x = f * 0.94; x < f * 1.06; x *= 1.000578) {
        double p = goertzel(a, n, x);
        if (p > bp) { bp = p; best = x; }
    }
    return best;
}
static void wav_write(const char *dir, const char *name, const double *y, uint32_t n)
{
    char path[512], nm[64];
    uint32_t i, k = 0;
    FILE *f;
    for (i = 0; name[i] && k < sizeof nm - 1u; i++)
        nm[k++] = (char)(name[i] == ' ' ? '_' : name[i]);
    nm[k] = 0;
    snprintf(path, sizeof path, "%s/hive_%s.wav", dir, nm);
    f = fopen(path, "wb");
    if (!f) { printf("hive: cannot write %s\n", path); return; }
    {
        uint32_t data = n * 2u, v;
        uint16_t s;
        fwrite("RIFF", 1, 4, f); v = 36u + data; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
        v = 16; fwrite(&v, 4, 1, f); s = 1; fwrite(&s, 2, 1, f); fwrite(&s, 2, 1, f);
        v = FS; fwrite(&v, 4, 1, f); v = FS * 2u; fwrite(&v, 4, 1, f); s = 2; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
        fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
        for (i = 0; i < n; i++) {
            double x = y[i] * 2.0;
            int16_t q = (int16_t)(x > 1 ? 32767 : x < -1 ? -32767 : x * 32767);
            fwrite(&q, 2, 1, f);
        }
    }
    fclose(f);
}
static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
static double cpu_us(uint32_t engine, uint32_t preset, uint8_t note)   /* host microseconds a block, one part, one key */
{
    static int32_t blk[CTL];
    uint32_t b, nb = 20000u;
    double t0;
    setup(engine, preset);
    trk_note_on(&trk[0], note, 100);
    for (b = 0; b < 200u; b++)
        track_render(&trk[0], blk, CTL);
    t0 = now_s();
    for (b = 0; b < nb; b++)
        track_render(&trk[0], blk, CTL);
    return (now_s() - t0) * 1e6 / nb;
}
/* HIVE's preset by its name (the presets' order is no one's index here) */
static uint32_t pr_of(const char *nm)
{
    uint32_t k;
    for (k = 0; k < ENG_HIVE.npresets; k++)
        if (!strcmp(ENG_HIVE.presets[k].name, nm)) return k;
    printf("hive: no preset %s\n", nm);
    fails++;
    return 0;
}

int main(void)
{
    const char *dir = getenv("HIVE_WAV_DIR");
    uint32_t pr, n = ENG_HIVE.npresets, dq = pr_of("DRONE QUINTA"), koto = pr_of("KOTO");
    static const uint8_t C3[1] = {48}, DYAD[2] = {48, 55};
    ok(ENGINES[ENGI_HIVE] == &ENG_HIVE && eng_ok(ENGI_HIVE) && eng_idx(ENGI_HIVE) == ENGI_HIVE && n == 12u,
       "HIVE is engine %u, selectable, %u presets", ENGI_HIVE, n);
    {   /* its labels, its pages (ui.c page_visible), HOME's four */
        static const char *const L[8] = {"DECAY", "SWARM", "BLOOM", "STIFF", "BOW", "TONE", "PLACE", "BITE"};
        uint32_t k, good = 1, pages = 0;
        for (k = 0; k < 8u; k++) good &= !strcmp(ENG_HIVE.edit[k].label, L[k]);
        good &= ENG_HIVE.knob[0] == P_E0 && ENG_HIVE.knob[1] == P_E5 && ENG_HIVE.knob[2] == P_E1 && ENG_HIVE.knob[3] == P_E2;
        good &= !strcmp(track_desc(&trk[0], P_HVTCH)->label, "STRIKE") || trk[0].eng_req != ENGI_HIVE;
        setup(ENGI_HIVE, 0);
        trk[0].engine = trk[0].eng_req;
        good &= !strcmp(track_desc(&trk[0], P_HVTCH)->label, "STRIKE") && !strcmp(track_desc(&trk[0], P_HVPAIR)->label, "TUNE");
        good &= !strcmp(PN_AT(N_HVTOUCH, 7), "NONE") && !strcmp(PN_AT(N_HVPAIR, 1), "UNI");
        song.sel = 0;
        for (k = 0; k < NPAGES; k++)
            if (PAGES[k].fam == FAM_EDIT && page_visible(k) && (PAGES[k].scope == SC_ENGINE || PAGES[k].id[0] == P_HVPAIR ||
                                                                 PAGES[k].id[0] == P_LRATE))
                pages |= PAGES[k].id[0] == P_E0 ? 1u : PAGES[k].id[0] == P_HVTCH ? 2u : PAGES[k].id[0] == P_HVPAIR ? 4u :
                         PAGES[k].id[0] == P_LRATE ? 8u : 16u;
        ok(good && pages == 15u, "its knobs DECAY SWARM BLOOM STIFF BOW TONE PLACE BITE, HOME's DECAY TONE SWARM BLOOM; its pages STRING "
           "TOUCH COLONY MOTION alone (%x)", pages);
    }
    for (pr = 0; pr < n; pr++) {
        const preset_t *p = &ENG_HIVE.presets[pr];
        double r0, r1, pk, dc;
        setup(ENGI_HIVE, pr);
        play(C3, 1, 3u * FS, ya, NS);
        pk = peak(ya, NS);
        r0 = rms(ya + FS / 4u, FS);                      /* held: 0.25 .. 1.25 s */
        r1 = rms(ya + 4u * FS, FS);                      /* let go 1 s before */
        dc = mean(ya + FS / 2u, 2u * FS);
        ok(finite_all(ya, NS) && pk < 0.99 && r0 > 0.002 && fabs(dc) < 0.004,
           "%-13s sounds: rms %.3f (%5.1f dB), peak %.3f, DC %+.4f", p->name, r0, 20 * log10(r0), pk, dc);
        if (trk[0].p[P_HVHOLD])
            ok(r1 > 0.3 * r0, "%-13s HOLD: the drone on after the key (rms %.3f of %.3f held)", p->name, r1, r0);
        else
            ok(r1 < 0.5 * r0, "%-13s no HOLD: let go, it fades (rms %.4f of %.3f held)", p->name, r1, r0);
        if (dir)
            wav_write(dir, p->name, ya, NS);
    }
    {   /* DECAY: a pluck's T60 at every pitch; low: it dies, the key held; SELF: on by itself */
        static const uint8_t NN[5] = {36, 48, 60, 72, 84};
        static const int DV[2] = {50, 80};
        uint32_t k, d;
        for (d = 0; d < 2u; d++) {
            double t[5], lo = 1e9, hi = 0, nom = 0.08 * pow(2.0, DV[d] / 12.5);
            for (k = 0; k < 5u; k++) {
                uint8_t N1[1] = {NN[k]};
                setup(ENGI_HIVE, koto);
                trk[0].p[P_E0] = (int16_t)DV[d]; trk[0].p[P_E2] = 0; trk[0].p[P_M1SRC] = 0;
                play(N1, 1, NS, ya, 4u * FS);
                t[k] = t60_of(ya, 0.2, d ? 3.5 : 1.5);
                lo = fmin(lo, t[k]); hi = fmax(hi, t[k]);
            }
            ok(hi < 1.4 * lo && lo > 0.6 * nom && hi < 1.3 * nom, "DECAY %d (T60 %.2f s): C2 %.2f C3 %.2f C4 %.2f C5 %.2f C6 %.2f s, the same at every "
               "pitch", DV[d], nom, t[0], t[1], t[2], t[3], t[4]);
        }
        setup(ENGI_HIVE, koto);
        trk[0].p[P_E0] = 20; trk[0].p[P_HVHOLD] = 0;
        play(C3, 1, NS, ya, 3u * FS);
        ok(rms(ya + 2u * FS, FS / 2u) < 0.01 * rms(ya + FS / 20u, FS / 10u), "DECAY 20: a pluck that dies, the key held (rms %.4f -> %.6f)",
           rms(ya + FS / 20u, FS / 10u), rms(ya + 2u * FS, FS / 2u));
        setup(ENGI_HIVE, koto);
        trk[0].p[P_E0] = 115; trk[0].p[P_HVHOLD] = 0;
        play(C3, 1, NS, ya, 3u * FS);
        ok(rms(ya + 2u * FS, FS / 2u) > 0.3 * rms(ya + FS / 20u, FS / 10u) && peak(ya, 3u * FS) < 0.99,
           "DECAY 115 (SELF): on by itself after the touch (rms %.3f -> %.3f)", rms(ya + FS / 20u, FS / 10u), rms(ya + 2u * FS, FS / 2u));
    }
    {   /* the drone over the keyboard: alive, no rumble; in tune */
        static const uint8_t NN[6] = {36, 48, 55, 60, 72, 84};
        uint32_t k, bad = 0;
        double wr = -999;
        char b[200] = "", *e = b;
        for (k = 0; k < 6u; k++) {
            uint8_t N1[1] = {NN[k]};
            double tone, rumble;
            setup(ENGI_HIVE, dq);
            play(N1, 1, NS, ya, 3u * FS);
            tone = 20 * log10(rms(ya + 2u * FS, FS) + 1e-10);
            rumble = low_db(ya + 2u * FS, FS);
            bad |= tone < -35 || rumble > tone - 20 || fabs(mean(ya + 2u * FS, FS)) > 0.004;
            e += snprintf(e, sizeof b - (size_t)(e - b), " %u:%.0f/%.0f", NN[k], tone, rumble);
            if (rumble - tone > wr) wr = rumble - tone;
        }
        ok(!bad, "the drone (DRONE QUINTA) alive C2 .. C6, tone / rumble dBFS:%s (rumble %.0f dB under at least)", b, -wr);
        bad = 0; e = b; b[0] = 0;
        for (k = 0; k < 4u; k++) {
            static const int TN[2] = {30, 127};
            uint32_t q;
            for (q = 0; q < 2u; q++) {
                uint8_t N1[1] = {(uint8_t)(36 + 12 * k)};
                double f = 440.0 * pow(2.0, (N1[0] - 69) / 12.0), c;
                setup(ENGI_HIVE, dq);
                trk[0].p[P_HVPAIR] = 1; trk[0].p[P_E1] = 0; trk[0].p[P_E2] = 0; trk[0].p[P_E3] = 0; trk[0].p[P_E5] = (int16_t)TN[q];
                trk[0].p[P_LD_SHP] = 0;
                play(N1, 1, NS, ya, 3u * FS);
                c = 1200 * log2(f0_of(ya + FS, 2u * FS, f) / f);
                bad |= fabs(c) > 15;
                e += snprintf(e, sizeof b - (size_t)(e - b), " %u/%d:%+.0f", N1[0], TN[q], c);
            }
        }
        ok(!bad, "in tune at any TONE (note / TONE: cents):%s", b);
    }
    {   /* the knobs: each moves the spectrum (a band 6 dB at least); TONE the level kept */
        static const uint8_t EK[6] = {1, 5, 3, 4, 7, 6};
        static const int E0[6] = {0, 30, 0, 0, 0, 0}, E1[6] = {127, 127, 120, 90, 120, 127};
        uint32_t k;
        for (k = 0; k < 6u; k++) {
            uint32_t base = k == 5u ? koto : k == 2u ? pr_of("CAMPANA") : k == 1u ? pr_of("CAMPANA") : dq;
            double dev, lv;
            setup(ENGI_HIVE, base); trk[0].p[P_E2] = 0; trk[0].p[P_E0 + EK[k]] = (int16_t)E0[k];
            play(C3, 1, 3u * FS, ya, 3u * FS);
            setup(ENGI_HIVE, base); trk[0].p[P_E2] = 0; trk[0].p[P_E0 + EK[k]] = (int16_t)E1[k];
            play(C3, 1, 3u * FS, yb, 3u * FS);
            dev = band_dev(ya + FS / 10u, yb + FS / 10u, FS);
            lv = 20 * log10(rms(yb + FS / 10u, FS) / rms(ya + FS / 10u, FS));
            ok(dev > 6.0 && peak(yb, 3u * FS) < 0.99 && (EK[k] != 5u || fabs(lv) < 9.0), "%-6s %3d -> %3d on %-12s: the spectrum moved (a band %.0f dB), "
               "the level %+.1f dB", ENG_HIVE.edit[EK[k]].label, E0[k], E1[k], ENG_HIVE.presets[base].name, dev, lv);
        }
        {   /* TUNE / two keys: the second pair on the second key */
            double g1, g2;
            setup(ENGI_HIVE, dq); trk[0].p[P_HVPAIR] = 1; trk[0].p[P_E1] = 0;
            play(C3, 1, NS, ya, 3u * FS);
            setup(ENGI_HIVE, dq); trk[0].p[P_HVPAIR] = 1; trk[0].p[P_E1] = 0;
            play(DYAD, 2, NS, yb, 3u * FS);
            g1 = goertzel(ya + 2u * FS, FS, 196.0) / goertzel(ya + 2u * FS, FS, 130.8);
            g2 = goertzel(yb + 2u * FS, FS, 196.0) / goertzel(yb + 2u * FS, FS, 130.8);
            ok(g2 > 10.0 * g1, "TUNE UNI, two keys: the second pair on the second (G3 over C3 %.4f -> %.2f)", g1, g2);
        }
        for (k = 0; k < 6u; k++) {                       /* the matrix's LFO (fast, deep) on each: its roughest step */
            static const uint8_t MK[6] = {1, 3, 4, 5, 6, 7};
            static int32_t blk[CTL];
            double d2[2];
            uint32_t r, got, i;
            for (r = 0; r < 4u; r++) {                   /* (still at 0, 64, 127; then the LFO from 64) */
                track_t *t = &trk[0];
                double dm = 0;
                setup(ENGI_HIVE, dq); t->p[P_E2] = 0; t->p[P_E0 + MK[k]] = (int16_t)(r == 3u ? 64 : r * 64 - (r == 2u)); t->p[P_LD_SHP] = 0;
                if (r == 3u) { t->p[P_M1SRC] = PS_LFO; t->p[P_M1DST] = PD_E(MK[k]); t->p[P_M1AMT] = 60; t->p[P_LRATE] = 60; }
                trk_note_on(t, 48, 100);
                for (got = 0; got < 2u * FS; got += CTL) {
                    int mb = mod_begin(t);
                    track_render(t, blk, CTL);
                    if (mb) mod_end(t);
                    for (i = 0; i < CTL; i++) ya[got + i] = blk[i] / 32768.0;
                }
                for (i = FS / 2u; i < 2u * FS; i++) {
                    double d = fabs(ya[i] - 2 * ya[i - 1] + ya[i - 2]);
                    if (d > dm) dm = d;
                }
                if (r < 3u) d2[0] = fmax(r ? d2[0] : 0, dm); else d2[1] = dm;
            }
            ok(d2[1] < 1.5 * d2[0] + 2e-3, "the matrix's LFO on %-5s: smooth (its roughest step %.4f, still at 0 .. 127 %.4f)",
               ENG_HIVE.edit[MK[k]].label, d2[1], d2[0]);
        }
    }
    {   /* BLOOM: the dry pluck kept before its repeat, the repeat at TIME; no runaway */
        static const uint8_t TM[4] = {1, 4, 6, 8};
        static const double TD[4] = {0.06, 0.28, 0.65, 0.25};
        uint32_t k, bad = 0;
        double wl = 99;
        for (k = 0; k < 4u; k++) {
            double d0, d1, r0, r1, tap;
            setup(ENGI_HIVE, koto); trk[0].p[P_E0] = 30; trk[0].p[P_E2] = 0; trk[0].p[P_HVTIME] = TM[k]; trk[0].p[P_M1SRC] = 0;
            play(C3, 1, NS, ya, 2u * FS);
            setup(ENGI_HIVE, koto); trk[0].p[P_E0] = 30; trk[0].p[P_E2] = 127; trk[0].p[P_HVTIME] = TM[k]; trk[0].p[P_M1SRC] = 0;
            play(C3, 1, NS, yb, 2u * FS);
            d0 = rms(ya, (uint32_t)(TD[k] * 0.9 * FS)); d1 = rms(yb, (uint32_t)(TD[k] * 0.9 * FS));
            r0 = rms(ya + (uint32_t)(TD[k] * FS), FS * 3u / 100u); r1 = rms(yb + (uint32_t)(TD[k] * FS), FS * 3u / 100u);
            tap = 20 * log10(sqrt(fmax(r1 * r1 - r0 * r0, 1e-12)) / rms(ya, FS * 3u / 100u));
            bad |= fabs(20 * log10(d1 / d0)) > 1.0 || tap < -15.0;
            if (tap < wl) wl = tap;
        }
        ok(!bad, "BLOOM 127: the dry pluck within 1 dB before its repeat, the repeat at TIME (60MS .. 1/8) %.1f dB at worst", wl);
        setup(ENGI_HIVE, koto); trk[0].p[P_E0] = 60; trk[0].p[P_E2] = 127;
        play(C3, 1, NS, ya, 3u * FS);
        ok(rms(ya + 2u * FS, FS) < 0.1, "DECAY 60 BLOOM 127: the repeats die away, no loop through the strings (rms %.3f)",
           rms(ya + 2u * FS, FS));
    }
    {   /* low notes: 11 kHz, octaves up where nothing fits; high: bounded */
        static const uint8_t LO[1] = {24}, HI[1] = {96};
        hv_st_t *s;
        setup(ENGI_HIVE, pr_of("ABISMO"));
        play(LO, 1, NS, ya, 2u * FS);
        s = hv_of(0);
        ok(s->sh == 2u && finite_all(ya, 2u * FS) && peak(ya, 2u * FS) < 0.99, "C1 on SUB: the strings at 11 kHz (sh %u), bounded", s->sh);
        setup(ENGI_HIVE, pr_of("AULLIDO"));
        play(HI, 1, NS, ya, 2u * FS);
        ok(hv_of(0)->sh == 1u && peak(ya, 2u * FS) < 0.99 && rms(ya + FS, FS) > 0.005, "C7: at 22 kHz, bounded (rms %.3f)", rms(ya + FS, FS));
    }
    {   /* the rows back to their owners: the voice ended, the engine changed */
        static int32_t blk[CTL];
        uint32_t k, dirty = 0, b;
        const uint8_t *kd = (const uint8_t *)drum_kit[0];
        setup(ENGI_HIVE, koto);
        trk[0].p[P_REL] = 0;
        play(C3, 1, FS / 4u, ya, FS);
        for (b = 0; b < 4u * FS / CTL; b++) track_render(&trk[0], blk, CTL);
        for (k = 0; k < sizeof drum_kit[0]; k++) dirty |= kd[k];
        for (k = 0; k < COMB_LEN; k++) dirty |= (uint16_t)comb_buf[0][k];
        ok(!dirty && !trk[0].v[0].active, "the voice ended: the kit row and the COMB line cleared");
        setup(ENGI_HIVE, dq);
        trk_note_on(&trk[0], 48, 100);
        for (b = 0; b < 100u; b++) { events_block(CTL); track_render(&trk[0], blk, CTL); }
        trk[0].eng_req = ENGI_DRUM;
        for (b = 0; b < 40u; b++) { events_block(CTL); track_render(&trk[0], blk, CTL); }
        dirty = 0;
        for (k = 0; k < sizeof drum_kit[0]; k++) dirty |= kd[k] && k >= 4u;
        for (k = 0; k < COMB_LEN; k++) dirty |= (uint16_t)comb_buf[0][k];
        ok(trk[0].engine == ENGI_DRUM && !dirty, "HIVE -> DRUM with the drone on: the rows clear when it switched");
    }
    {   /* HOLD: STOP, MUTE, HOLD OFF, the note again let the drone go */
        static int32_t blk[CTL];
        uint32_t b, k;
        for (k = 0; k < 4u; k++) {
            setup(ENGI_HIVE, dq);
            song.playing = k == 1u;
            trk_note_on(&trk[0], 48, 100);
            for (b = 0; b < 50u; b++) track_render(&trk[0], blk, CTL);
            trk_note_off(&trk[0], 48);
            for (b = 0; b < 50u; b++) track_render(&trk[0], blk, CTL);
            if (!k) ok(trk[0].v[0].active && trk[0].v[0].gate, "HOLD: the key let go, the drone held (gate on)");
            if (!k) trk[0].p[P_HVHOLD] = 0;
            if (k == 1u) song.playing = 0;
            if (k == 2u) trk[0].p[P_MUTE] = 1;
            if (k == 3u) { trk_note_on(&trk[0], 48, 100); trk_note_off(&trk[0], 48); }
            for (b = 0; b < 3000u; b++) track_render(&trk[0], blk, CTL);
            ok(!trk[0].v[0].active, "HOLD: %s lets the drone go", k == 0u ? "HOLD OFF with no key down" : k == 1u ? "STOP" :
               k == 2u ? "MUTE" : "the droning note struck alone again");
        }
    }
    {   /* before: a project of v1.1b8 (no 'H' 'V') and a user sound (no UP_HV_MARK) converted as they load */
        static project_store_t st;
        uint32_t i, sum, z;
        int16_t *p;
        ui_power_on();
        set_engine_of(&trk[1], ENGI_HIVE);
        trk[1].engine = trk[1].eng_req;
        p = trk[1].p;
        p[P_E0] = 104; p[P_E1] = 60; p[P_E2] = 70; p[P_E3] = 30; p[P_E4] = 40; p[P_E5] = 64; p[P_E6] = 50; p[P_E7] = 100;
        p[P_HVTCH] = 4; p[P_HVPAIR] = 1; p[P_HVTIME] = 9; p[P_HVHOLD] = 1;
        p[P_M1SRC] = PS_LFO; p[P_M1DST] = PD_E(4); p[P_M1AMT] = 40;
        project_capture(&proj_scratch);
        z = proj_pack(&st, &proj_scratch);
        for (i = PROJC_PFX_OFF - 1u; i > 68u && !st.raw[i]; i--) {}   /* (today's last block: 'H' 'V') */
        z = z && st.raw[i - 1u] == 'H' && st.raw[i] == 'V';
        ui_power_on();
        z = z && proj_import(&proj_scratch, &st, sizeof st) && project_restore_runtime(&proj_scratch) == 0;
        ok(z && p[P_E0] == 104 && p[P_E1] == 60 && p[P_E4] == 40 && p[P_E7] == 100 && p[P_HVTCH] == 4 && p[P_M1DST] == PD_E(4),
           "a project of today ('H' 'V' its last block): HIVE's knobs as they were");
        st.raw[i - 1u] = st.raw[i] = 0;                  /* (v1.1b8's: no 'H' 'V') */
        sum = proj_hash(st.raw, PROJ_STORE_SIZE - 4u); memcpy(st.raw + PROJ_STORE_SIZE - 4u, &sum, 4);
        ui_power_on();
        z = proj_import(&proj_scratch, &st, sizeof st) && project_restore_runtime(&proj_scratch) == 0;
        ok(z && p[P_E0] == 104 && p[P_E1] == 30 && p[P_E2] == 70 && p[P_E3] == 30 && p[P_E4] == 64 && p[P_E5] == 59 &&
           p[P_E6] == 50 && p[P_E7] == 69 && p[P_HVTCH] == 7 && p[P_HVPAIR] == 1 && p[P_HVTIME] == 9 && p[P_M1DST] == PD_E(5),
           "a project of v1.1b8: FEEDBK 104 DECAY, CROSS 60 SWARM 30, BODY 40 gone (TONE 64 -> %d), DRIVE 100 BITE %d, TOUCH BOW -> "
           "NONE + BOW %d, the LFO on BODY on TONE", p[P_E5], p[P_E7], p[P_E4]);
        {
            int16_t q[P_COUNT];
            memset(q, 0, sizeof q);
            q[P_E1] = 20; q[P_HVPAIR] = 1; q[P_HVTCH] = 7; q[P_E4] = 0;
            hv_migrate(ENGI_HIVE, q);
            z = q[P_E1] == 30 && q[P_HVTCH] == 7 && q[P_E4] == 48;
            q[P_E1] = 20;
            hv_migrate(ENGI_WAVE, q);
            ok(z && q[P_E1] == 20, "BEAT -> UNI with SWARM 30 at least, SWELL -> NONE + BOW 48; another engine's untouched");
        }
        {   /* a user sound of v1.1b8 */
            up_rec_t r;
            memset(&r, 0, sizeof r);
            r.used = UP_USED; r.ver = UP_VER; r.engine = ENGI_HIVE; r.np = P_COUNT;
            memcpy(r.name, "OLD HIVE", 8);
            for (i = 0; i < P_COUNT; i++) up_set_value(&r, i, param_store_def(ENGI_HIVE, i));
            r.packed[UP_FM_AT] = UP_V04_MARK; r.packed[UP_VEL_AT] = UP_VEL_MARK; r.packed[UP_DT_AT] = UP_DT_MARK;
            r.packed[UP_WEST_AT] = UP_WEST_MARK; r.packed[UP_FB_AT] = UP_FB_MARK;
            up_set_value(&r, P_E1, 80); up_set_value(&r, P_E7, 50); up_set_value(&r, P_HVTCH, 4);
            *up_rec(5) = r;
            song.sel = 2;
            z = up_load(5) == 0 && trk[2].p[P_E1] == 40 && trk[2].p[P_E7] == 34 && trk[2].p[P_HVTCH] == 7 && trk[2].p[P_E4] == 64;
            r.packed[UP_HV_AT] = UP_HV_MARK;
            *up_rec(6) = r;
            z = z && up_load(6) == 0 && trk[2].p[P_E1] == 80 && trk[2].p[P_E7] == 50 && trk[2].p[P_HVTCH] == 4;
            song.sel = 2;
            i = (uint32_t)up_store(7, "NEW HIVE");                /* (0, or 3: kept, its write to come) */
            z = z && (i == 0u || i == 3u) && up_rec(7)->packed[UP_HV_AT] == UP_HV_MARK;
            ok(z, "a user sound of v1.1b8 converted (CROSS 80 SWARM 40, DRIVE 50 BITE 34, BOW -> NONE + BOW 64); today's kept, "
               "stored with UP_HV_MARK");
        }
    }
    {   /* the budget: its state and its echo in the kit row, no RAM of its own; GEN's HIVE in pads and textures */
        ok(sizeof(hv_st_t) <= 268u && HV_ES >= 640u && sizeof(hv_st_t) + HV_ES == sizeof drum_kit[0],
           "its state %u B (268 at most), the echo %u stages, the kit row %u B: no RAM of its own", (unsigned)sizeof(hv_st_t),
           (unsigned)HV_ES, (unsigned)sizeof drum_kit[0]);
    }
    {
        double h1 = cpu_us(ENGI_HIVE, dq, 48), h2 = cpu_us(ENGI_HIVE, pr_of("CHELO"), 48), h3 = cpu_us(ENGI_HIVE, pr_of("AULLIDO"), 96);
        double w2 = cpu_us(ENGI_WAVE, 2, 48);
        printf("hive: host CPU a block of %u, one key: DRONE QUINTA C3 %.2f us, CHELO C3 %.2f us, AULLIDO C7 (22 kHz) %.2f us; "
               "WAVE SAW PAD %.2f us\n", CTL, h1, h2, h3, w2);
        ok(fmax(h1, h2) < 2.0 * w2, "HIVE's block no dearer than WAVE SAW PAD's on the host, within the timing's noise (%.2f / %.2f us)",
           fmax(h1, h2), w2);
    }
    printf(fails ? "hive: %d FAILED\n" : "hive: all ok\n", fails);
    return fails != 0;
}
