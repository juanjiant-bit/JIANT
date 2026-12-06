/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The sample engines on the host: the same sources as the firmware (smp.c, ear.c, eng_*.c, voice.c, fx.c).
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src -o build/host/ear_test tests/ear_test.c -lm && build/host/ear_test [DIR]
 * Checks the codec (a block decoded anywhere, the encoder's frames back within its step), the recorder (bars of the
 * tempo into the arena, a slot playing it, RESET), and renders every preset of DRUM-S, SAMPLER, GRAIN and EXT through
 * the real mix: each sounds, stays in range, and its voices end. With DIR, the renders as WAV files there. */
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define __attribute__(x)
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
static uint32_t host_tick_dflt;
#define fm1_ticks() (host_tick_dflt)
#include "felucca_tables.h"
#include "../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { volatile uint32_t notes, buttons; } fm1_in;
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
#include "../firmware/src/core.h"
#include "../firmware/src/engines.c"
#include "../firmware/src/params.c"
#include "../firmware/src/mod.c"
#include "../firmware/src/voice.c"
#include "../firmware/src/slicer.c"
#include "../firmware/src/fx.c"
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "../firmware/src/usb.c"
#include "../firmware/src/midi_uart.c"
#include "../firmware/src/song_chain.c"
#include "../firmware/src/seq.c"
#include "../firmware/src/smp_rec.c"

static int bad;
static void check(const char *what, int ok)
{
    printf("ear: %-78s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void tracks_init(void)
{
    uint32_t i, k;
    memset(trk, 0, sizeof trk);
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    for (k = 0; k < NTRK; k++) {
        for (i = 0; i < P_E0; i++)
            trk[k].p[i] = TP[i].def;
        for (i = 0; i < NSTEP; i++)
            trk[k].step[i].time = ST_REST;
    }
    song.master_q12 = 4096;
    trk_live = NTRK;
}
/* preset pi of engine e on t, as ui.c apply_preset_to sets it (the extras' defaults, then the preset's MODS) */
static void preset(track_t *t, uint32_t e, uint32_t pi)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    const engine_t *en = ENGINES[e];
    const preset_t *p = &en->presets[pi % en->npresets];
    uint32_t i;
    t->eng_req = t->engine = (uint8_t)e;
    t->preset = (uint8_t)pi;
    for (i = 0; i < P_E0; i++)
        t->p[i] = TP[i].def;
    if (en->xd)
        for (i = 0; i < 8u; i++)
            t->p[EAR_X[i]] = en->xd[i].def;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = p->e[i];
    t->p[P_ATK] = p->env[0];
    t->p[P_DEC] = p->env[1];
    t->p[P_SUS] = p->env[2];
    t->p[P_REL] = p->env[3];
    t->p[P_VOICE] = PR_MONO(p) ? V_LEGATO : V_POLY;
    if (e == ENGI_DRUM)
        t->p[P_DKEYMODE] = 1;
    for (i = 0; i < 4u; i++)
        t->p[P_DIST + i] = (int16_t)(p->fx[i] ? p->fx[i] - 1 : FX_DEF[i]);
    preset_mods(t, p);
}

static FILE *wav_open(const char *dir, const char *name)
{
    char path[512];
    FILE *f;
    uint32_t z = 0;
    if (!dir)
        return 0;
    snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    for (char *c = path + strlen(dir) + 1; *c; c++)
        if (*c == ' ' || *c == '/') *c = '_';
    if (!(f = fopen(path, "wb")))
        return 0;
    for (int i = 0; i < 11; i++)
        fwrite(&z, 4, 1, f);
    return f;
}
static void wav_close(FILE *f, uint32_t frames)
{
    uint32_t v;
    uint16_t a = 1, ch = 2, ba = 4, bits = 16;
    uint32_t sr = FS, br = FS * 4;
    if (!f)
        return;
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f); v = 36 + frames * 4; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    fwrite(&a, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
    fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); v = frames * 4; fwrite(&v, 4, 1, f);
    fclose(f);
}

/* a test signal into the USB input (EXT, the recorder's IN): a 220 Hz saw, a little louder on the left */
static uint32_t in_ph;
static void input_block(int on)
{
    uint32_t i;
    uin_on = (uint8_t)on;
    for (i = 0; i < CTL; i++) {
        int32_t s = (int32_t)(in_ph >> 17) - 16384;
        in_ph += (uint32_t)(220.0 / FS * 4294967296.0);
        uin_l[i] = on ? s * 3 / 4 : 0;
        uin_r[i] = on ? s / 2 : 0;
    }
}

typedef struct { double rms, peak, side; uint32_t clips, voices_end; } stats_t;
/* blocks of the mix with notes on t: on at block 0, off at off_blk; the stats of the whole */
static stats_t render(track_t *t, const uint8_t *notes, uint32_t nn, uint32_t blocks, uint32_t off_blk, int input,
                      FILE *w)
{
    static int32_t o[2 * CTL];
    stats_t st = {0};
    double s2 = 0, d2 = 0;
    uint32_t b, i, k;
    for (b = 0; b < blocks; b++) {
        if (b == 0)
            for (k = 0; k < nn; k++)
                trk_note_on(t, notes[k], 110);
        if (b == off_blk)
            for (k = 0; k < nn; k++)
                trk_note_off(t, notes[k]);
        input_block(input);
        mix_block(o, CTL);
        smp_tap(o, CTL);
        for (i = 0; i < CTL; i++) {
            double l = o[2 * i] / 32768.0, r = o[2 * i + 1] / 32768.0;
            s2 += l * l + r * r;
            d2 += (l - r) * (l - r);
            if (fabs(l) > st.peak) st.peak = fabs(l);
            if (fabs(r) > st.peak) st.peak = fabs(r);
            st.clips += fabs(l) >= 0.999 || fabs(r) >= 0.999;
            if (w) {
                int16_t s[2] = {(int16_t)(l > 1 ? 32767 : l < -1 ? -32767 : l * 32767),
                                (int16_t)(r > 1 ? 32767 : r < -1 ? -32767 : r * 32767)};
                fwrite(s, 2, 2, w);
            }
        }
    }
    st.rms = sqrt(s2 / (2.0 * blocks * CTL));
    st.side = sqrt(d2 / (blocks * CTL));
    for (k = 0; k < NVOICE; k++)
        st.voices_end += !t->v[k].active;
    return st;
}

static void silence(void)
{
    static int32_t o[2 * CTL];
    uint32_t b, p, k;
    for (p = 0; p < NPART; p++)
        for (k = 0; k < NVOICE; k++)
            trk[p].v[k].active = 0;
    for (b = 0; b < 200u; b++) {
        input_block(0);
        mix_block(o, CTL);
    }
}

static void test_codec(void)
{
    static uint8_t buf[64 * SMP_BB];
    senc_t e = {buf, 0, 0, 0, 0};
    smp_t s = {buf, 64 * SMP_BLK, 0, 60, 0, 0, "T"};
    srd_t r = {0};
    int32_t x[64 * SMP_BLK], worst = 0, worst_rand = 0;
    uint32_t i;
    for (i = 0; i < 64u * SMP_BLK; i++) {
        x[i] = (int32_t)(12000.0 * sin(i * 0.05) + 4000.0 * sin(i * 0.31));
        senc_put(&e, x[i]);
    }
    for (i = 0; i < 64u * SMP_BLK; i++) {             /* forwards (past the first block: its step index from 0, the
                                                        * steep start overloads a few frames until it has grown) */
        int32_t d = srd_at(&r, &s, i) - x[i];
        if (i >= SMP_BLK && abs(d) > worst) worst = abs(d);
    }
    for (i = 0; i < 4000u; i++) {                      /* anywhere: the same frames */
        uint32_t k = SMP_BLK + (i * 7919u) % (63u * SMP_BLK);
        srd_t a = {0}, b = {0};
        int32_t va = srd_at(&a, &s, k), vb;
        uint32_t j;
        for (j = k & ~31u; j <= k; j++)
            vb = srd_at(&b, &s, j);
        if (va != vb) worst_rand = 99999;
        if (abs(va - x[k]) > worst_rand) worst_rand = abs(va - x[k]);
    }
    printf("ear: codec worst %d, random %d\n", worst, worst_rand);
    check("codec: a 2-sine signal back within 1.5 % of full scale, frame by frame", worst < 500);
    check("codec: any frame read at once decodes as read in order (random access)", worst_rand < 500);
    {   /* the interpolation: halfway between two frames */
        srd_t q = {0};
        int32_t a = srd_at(&q, &s, 100), b = srd_at(&q, &s, 101), m = srd_lerp(&q, &s, (100u << 16) | 0x8000u, 0);
        check("codec: srd_lerp halfway is the two frames' mean", abs(m - (a + b) / 2) <= 1);
    }
    {   /* the factory slots: in range, whole blocks, their heads sane */
        uint32_t k, ok = 1;
        smp_init();
        for (k = 0; k < SMP_N; k++)
            ok &= smp[k].fr > 0 && smp[k].fr % SMP_BLK == 0 && smp[k].fr <= SMP_MAXFR && smp[k].sh < 3 && smp[k].d[2] <= 88;
        check("slots: sixteen factory samples, whole blocks, < 65536 frames", ok);
        check("slots: the arena empty at power-on, LIVE the 17th", smp_top == 0 && smp[SMP_LIVE].fr == SMP_LIVE_BLK * 32u);
    }
}

static void test_engine(const char *dir, uint32_t e, const uint8_t *notes, uint32_t nn, uint32_t hold, int input)
{
    const engine_t *en = ENGINES[e];
    uint32_t pi;
    for (pi = 0; pi < en->npresets; pi++) {
        char nm[64], what[128];
        FILE *w;
        stats_t st;
        tracks_init();
        smp_init();
        preset(&trk[0], e, pi);
        snprintf(nm, sizeof nm, "%s_%s", en->name, en->presets[pi].name);
        w = wav_open(dir, nm);
        st = render(&trk[0], notes, nn, 4u * FS / CTL, hold, input, w);
        wav_close(w, 4u * FS / CTL * CTL);
        snprintf(what, sizeof what, "%s %-9s sounds (rms %.3f, peak %.2f, side %.3f)", en->name, en->presets[pi].name,
                 st.rms, st.peak, st.side);
        check(what, st.rms > 0.004);
        snprintf(what, sizeof what, "%s %-9s in range (%u clipped samples) and its voices end", en->name,
                 en->presets[pi].name, st.clips);
        check(what, st.clips < 200u && st.voices_end == NVOICE);
        silence();
    }
}

static void test_rec(void)
{
    static int32_t o[2 * CTL];
    uint32_t b, fr0, top0;
    stats_t st;
    tracks_init();
    smp_init();
    song.g[G_BPM] = 120;
    preset(&trk[0], ENGI_INPUT, 0);                    /* EXT THRU: the input on the main out */
    trk[0].p[EAR_X[EX_SRC]] = RS_IN;
    trk[0].p[EAR_X[EX_BARS]] = 2;                      /* 1 BAR */
    trk[0].p[EAR_X[EX_RATE]] = 1;                      /* 22K */
    trk[0].p[EAR_X[3]] = 4;                            /* TARGET: slot 5 */
    fr0 = smp[4].fr;
    top0 = smp_top;
    smp_rec_arm(4, RS_IN, 2, 1, 0);
    check("rec: armed, stopped: recording at once", srec.st == RQ_WAIT);
    for (b = 0; b < 3u * FS / CTL && srec.st != RQ_DONE; b++) {
        input_block(1);
        mix_block(o, CTL);
        smp_tap(o, CTL);
    }
    check("rec: 1 bar at 120 BPM, 22 kHz: done in 2 s", srec.st == RQ_DONE);
    check("rec: the slot takes it", smp_rec_take() == 1u && smp[4].user && smp[4].sh == 1u);
    check("rec: its length one bar (44100 frames at 22.05 kHz, whole blocks)",
          smp[4].fr >= 44096u && smp[4].fr <= 44128u && smp[4].fr != fr0);
    check("rec: the arena holds it", smp_top == top0 + smp[4].fr / SMP_BLK * SMP_BB);
    {   /* the recording plays: the saw back from the SAMPLER */
        uint8_t n = 60;
        preset(&trk[1], ENGI_SAMPLE, 0);
        trk[1].p[P_E0] = 4;
        trk[0].p[P_E0] = 0;                            /* (THRU off) */
        st = render(&trk[1], &n, 1, FS / CTL, 20, 0, 0);
        check("rec: SAMPLER plays the recorded slot", st.rms > 0.01);
    }
    smp_free(4);
    check("rec: RESET: the factory sample back, the arena empty", !smp[4].user && smp[4].fr == fr0 && smp_top == top0);
    {   /* two recordings, the first freed: the second moved down and still plays the same */
        uint32_t k;
        int32_t a0;
        srd_t r = {0};
        for (k = 0; k < 2u; k++) {
            smp_rec_arm(6u + k, RS_IN, 0, 2, 0);
            for (b = 0; b < FS / CTL && srec.st != RQ_DONE; b++) {
                input_block(1);
                mix_block(o, CTL);
                smp_tap(o, CTL);
            }
            smp_rec_take();
        }
        a0 = srd_at(&r, &smp[7], 300);
        smp_free(6);
        memset(&r, 0, sizeof r);
        check("rec: a recording freed, the next one moved down over it, intact",
              smp[7].user && smp[7].d == smp_arena && srd_at(&r, &smp[7], 300) == a0);
        smp_free(7);
    }
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : 0;
    static const uint8_t KIT[4] = {36, 38, 42, 46}, CHORD[3] = {48, 55, 60}, ONE[1] = {60}, TWO[2] = {57, 64};
    test_codec();
    test_engine(dir, ENGI_DRUM, KIT, 4, 10, 0);
    test_engine(dir, ENGI_SAMPLE, CHORD, 3, 2u * FS / CTL, 0);
    test_engine(dir, ENGI_GRAIN, TWO, 2, 2u * FS / CTL, 1);   /* (the input: LIVE's) */
    test_engine(dir, ENGI_INPUT, ONE, 1, 2u * FS / CTL, 1);
    test_rec();
    printf("ear: %s\n", bad ? "FAILED" : "all ok");
    return bad != 0;
}
