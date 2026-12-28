/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.73) SAMPLER (FELUCCA_SAMPLER=1: smp.c, smp_rec.c, eng_sample.c) on the host: the codecs back near what went in;
 * a take recorded from MAIN (stopped: at once) into a slot, its rate and format the best that fits; the slot played at C4
 * as recorded, an octave up twice as fast; REV backwards, LOOP on while held, SLICE a key's eighth; NO ROOM once the
 * arena is full; RESET empties a slot; songs 5 and 6 no objects (the bank's flash); the delay half.
 *   sampler_test DIR: also DIR/sampler_take.raw (16-bit, 44.1 kHz) */
#ifndef FELUCCA_SAMPLER
#define FELUCCA_SAMPLER 1                                /* (2: songs 3 .. 6 the bank, 3: the user wavetables) */
#endif
#define main hostsim_main
#include "hostsim.c"
#undef main
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static int bad;
static void ok(int c, const char *w) { printf("sampler: %-86s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
#define NS (FS * 3u)
static int32_t buf[NS];
static int32_t tone(uint32_t i, double hz) { return (int32_t)(12000.0 * sin(2.0 * M_PI * hz * i / FS)); }
/* a take of a tone (hz) from MAIN, slot k, bars: blocks of the "main out" through smp_tap until done */
static uint32_t rec(uint32_t k, double hz, uint32_t bars)
{
    int32_t out[2 * CTL]; uint32_t b, i, r, t = 0;
    song.playing = 0;
    r = smp_rec_arm(k, RS_MST, bars);
    for (b = 0; b < 2000u && srec.st != RQ_DONE; b++) {
        for (i = 0; i < CTL; i++) out[2 * i] = out[2 * i + 1] = tone(t++, hz);
        smp_tap(out, CTL);
    }
    smp_rec_take();
    return r;
}
static int32_t play(uint32_t k, uint32_t mode, uint8_t note, uint32_t ms_held)
{
    uint32_t b, j; int32_t out[CTL], pk = 0;
    host_tracks_init(); memset(trk[0].v, 0, sizeof trk[0].v);
    host_preset(&trk[0], ENGI_SAMPLE, 0);
    trk[0].p[P_E0] = (int16_t)k; trk[0].p[P_E3] = (int16_t)mode; trk[0].p[P_ATK] = 0; trk[0].p[P_SUS] = 127;
    trk_note_on(&trk[0], note, 127);
    for (b = 0; b < NS / CTL; b++) {
        if (b == FS / 1000u * ms_held / CTL) trk_note_off(&trk[0], note);
        memset(out, 0, sizeof out); track_render(&trk[0], out, CTL);
        for (j = 0; j < CTL; j++) { buf[b * CTL + j] = out[j]; if (abs(out[j]) > pk) pk = abs(out[j]); }
    }
    return pk;
}
static uint32_t xings(uint32_t a, uint32_t b) { uint32_t c = 0; for (uint32_t i = a + 1; i < b; i++) c += (buf[i - 1] < 0) != (buf[i] < 0); return c; }
int main(int argc, char **argv)
{
    char w[200]; uint32_t i, r;
    { double e = 0, s = 0; for (i = 0; i < 4000u; i++) { int32_t x = tone(i, 440), y = ulaw_dec(ulaw_enc(x)); e += (double)(x - y) * (x - y); s += (double)x * x; }
      snprintf(w, sizeof w, "mu-law: a tone back near what went in (%.1f dB)", 10 * log10(s / e)); ok(s / e > 1000.0, w); }
    { static uint8_t blk[SMP_BB * 64]; senc_t en = {blk, 0, 0, 24, 0}; smp_t sl = {blk, 64 * SMP_BLK, 0, 60, 0, SMP_ADPCM, ""}; srd_t rd;
      double e = 0, s = 0; for (i = 0; i < 64u * SMP_BLK; i++) senc_put(&en, tone(i, 440));
      memset(&rd, 0, sizeof rd); for (i = 0; i < 64u * SMP_BLK; i++) { int32_t x = tone(i, 440), y = srd_lerp(&rd, &sl, i << 16, 0); e += (double)(x - y) * (x - y); s += (double)x * x; }
      snprintf(w, sizeof w, "ADPCM: a tone back near what went in, read forwards (%.1f dB)", 10 * log10(s / e)); ok(s / e > 100.0, w);
      e = 0; memset(&rd, 0, sizeof rd); for (i = 64u * SMP_BLK; i-- > 0;) { int32_t x = tone(i, 440), y = srd_lerp(&rd, &sl, i << 16, 0); e += (double)(x - y) * (x - y); }
      snprintf(w, sizeof w, "ADPCM: .. and backwards (%.1f dB)", 10 * log10(s / e)); ok(s / e > 100.0, w); }
    host_tracks_init(); song.g[G_BPM] = 120;
    r = rec(0, 441.0, 1);                              /* 2 beats at 120: 1 s; 22K 8B fits (22050 B) */
    snprintf(w, sizeof w, "a take of 2 beats at 120: 22 kHz 8-bit (rate %u), ~1 s (%u frames)", r, smp[0].fr);
    ok(r == 0 && smp[0].fmt == SMP_ULAW && smp[0].sh == 1 && smp[0].fr >= 22016 && smp[0].fr <= 22080, w);
    play(0, SM_ONE, 60, 2000);
    { uint32_t c = xings(FS / 10u, FS * 9u / 10u);
      snprintf(w, sizeof w, "C4 plays it as recorded (crossings in 0.8 s %u, 441 Hz: ~706)", c); ok(c > 690 && c < 720, w); }
    if (argc > 1) { char fn[256]; FILE *f; snprintf(fn, sizeof fn, "%s/sampler_take.raw", argv[1]); f = fopen(fn, "wb");
        for (uint32_t k = 0; k < NS; k++) { int16_t s = (int16_t)clamp(buf[k], -32768, 32767); fwrite(&s, 2, 1, f); } fclose(f); }
    { double tail = 0; for (i = FS * 3u / 2u; i < NS; i++) tail += fabs((double)buf[i]);
      snprintf(w, sizeof w, "ONE: silent past the take's end (mean %.2f)", tail / (NS - FS * 3u / 2u)); ok(tail / (NS - FS * 3u / 2u) < 1.0, w); }
    play(0, SM_ONE, 72, 2000);
    { uint32_t c = xings(FS / 20u, FS * 9u / 20u);
      snprintf(w, sizeof w, "C5 an octave up: twice as fast (crossings in 0.4 s %u: ~706), over in half (%s)", c, xings(FS * 11u / 20u, FS) < 5 ? "yes" : "no");
      ok(c > 690 && c < 720 && xings(FS * 11u / 20u, FS) < 5, w); }
    play(0, SM_LOOP, 60, 2500);
    { uint32_t c = xings(FS * 3u / 2u, FS * 2u); snprintf(w, sizeof w, "LOOP: on past the take's end while held (crossings 1.5..2 s %u)", c); ok(c > 400, w); }
    play(0, SM_REV, 60, 2000);
    { uint32_t c = xings(FS / 10u, FS * 9u / 10u); snprintf(w, sizeof w, "REV: plays it (crossings %u)", c); ok(c > 690 && c < 720, w); }
    play(0, SM_SLICE, 61, 2000);
    { uint32_t c = xings(0, FS); snprintf(w, sizeof w, "SLICE: a key its eighth (C#4: ~1/8 s of it, crossings %u: ~110)", c); ok(c > 95 && c < 125, w); }
    r = rec(1, 441.0, 2);                              /* 4 beats: 2 s; the room left: 11 kHz ADPCM, cut short */
    snprintf(w, sizeof w, "the next take of a bar: 11 kHz ADPCM, cut to the room left (rate %u, %u frames, arena %u of %u)", r, smp[1].fr, smp_top, SMP_ARENA);
    ok(r == 2 && srec.cut && smp[1].fmt == SMP_ADPCM && smp[1].sh == 2 && smp_top + SMP_BB > SMP_ARENA, w);
    play(1, SM_ONE, 60, 2500);
    { uint32_t c = xings(FS / 10u, FS * 9u / 10u); snprintf(w, sizeof w, ".. it plays as recorded (crossings %u)", c); ok(c > 690 && c < 720, w); }
    for (i = 2; i < 8u; i++) rec(i, 441.0, 4);
    r = smp_rec_arm(7, RS_MST, 0);
    snprintf(w, sizeof w, "the arena full: NO ROOM (rate %u, arena %u)", r, smp_top); ok(r == 0xFFu || srec.want < 1024u, w);
    srec.st = RQ_OFF;
    { uint32_t top = smp_top, b0 = smp_bytes(&smp[0]); smp_free(0);
      snprintf(w, sizeof w, "RESET: slot 1 empty, its room back, slot 2 moved down and still plays"); 
      ok(!smp[0].fr && smp_top == top - b0 && smp[1].d == smp_arena, w); play(1, SM_ONE, 60, 2500); ok(xings(FS / 10u, FS * 9u / 10u) > 690, ".. slot 2 after the move"); }
    for (i = 0; i < 8u; i++) smp_free(i);
    r = rec(0, 441.0, 2);
    snprintf(w, sizeof w, "a bar at 120 in the empty arena: 22 kHz ADPCM (rate %u, %u frames)", r, smp[0].fr);
    ok(r == 1 && !srec.cut && smp[0].sh == 1 && smp[0].fr >= 44064, w);
    play(0, SM_ONE, 60, 2500);
    { uint32_t c = xings(FS / 10u, FS * 19u / 10u); snprintf(w, sizeof w, ".. it plays as recorded (crossings in 1.8 s %u: ~1588)", c); ok(c > 1570 && c < 1605, w); }
    ok(NSONG_USE == (FELUCCA_SAMPLER == 1 ? 4u : FELUCCA_SAMPLER == 2 ? 2u : 6u) && DLY_LEN == 16384u,
       "the songs to pick (1: four, 2: two, 3: six), the delay's line half");
    printf("sampler: %s (%d failed)\n", bad ? "FAIL" : "all ok", bad);
    return bad != 0;
}
