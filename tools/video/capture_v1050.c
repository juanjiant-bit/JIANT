/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (V10.9.50) the product film's footage: three pieces from the generator played by the real engines (DUBSTEP with
 * MUTANT on the bass, DRUM & BASS on the new DRUM-X, MINIMAL TECHNO with ANALOG ACID), the screens as the script goes
 * (MUTANT's pages, the song in three gestures, ARRANGE, the kit, ACID's sweep). The scenes' lengths come from
 * timeline.txt (one "key seconds" a line, the voices' lengths); writes audio.wav (music only), screen.rgb, frames.txt.
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src -Itests -o build/v1050/capture tools/video/capture_v1050.c -lm
 *   build/v1050/capture build/v1050 timeline.txt */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

#define FPS 30u
static FILE *wav, *rgb, *frm;
static uint32_t nsamp, T_DRUM, T_BASS, T_LEAD;
static char key[16][16];
static double start[17];
static uint32_t nsc;

static uint32_t genre_of(const char *name)
{
    uint32_t i;
    for (i = 0; i < NGENRE; i++) if (str_eq(GENRE[i].name, name)) return i + 1u;   /* (gp.genre: 0 RANDOM, a genre + 1) */
    return 0;
}
static uint32_t preset_of(uint32_t e, const char *name)
{
    const engine_t *E = ENGINES[e];
    uint32_t i;
    for (i = 0; i < E->npresets; i++) if (str_eq(E->presets[i].name, name)) return i;
    return 0;
}
static void sound(uint32_t k, uint32_t e, const char *preset)
{
    track_t *t = &trk[k];
    if (t->eng_req != e) { set_engine_of(t, e); t->engine = t->eng_req; }
    apply_preset_to(t, preset_of(e, preset));
    t->engine = t->eng_req;
}
static void piece(const char *genre, unsigned seed)
{
    uint32_t k;
    transport_req = 2;
    gp.genre = (uint8_t)genre_of(genre); gp.seed = seed; gp.energy = 80; gp.form = 0;
    for (k = 0; k < GP_N; k++) gp.amt[k] = GA_AUTO;
    gp.complex = 55; gp.swing = GA_AUTO; gp.human = 20;
    gen_go();
    T_DRUM = T_BASS = T_LEAD = 0;
    for (k = 0; k < NTRK; k++) {
        if (trk[k].eng_req == ENGI_DRUM) T_DRUM = k;
        if (gs.role[k] == RL_BASS) T_BASS = k;
        if (gs.role[k] == RL_LEAD) T_LEAD = k;
    }
    song.master_q12 = 4096;
    live.mode = 0;
    ui.msg_t = 0; ui.msg[0] = ui.msg2[0] = 0;
    transport_req = 1;
}
static void acid_line(uint32_t k)                       /* a 303 line: 16 steps, its accents and slides */
{
    static const int8_t N[16] = {36, 36, 48, 36, 39, 36, 51, 46, 36, 48, 43, 36, 41, 39, 46, 48};
    static const uint8_t F[16] = {1, 0, 3, 0, 0, 2, 1, 0, 1, 2, 0, 1, 2, 1, 0, 1};   /* (bit 0 accent, bit 1 slide) */
    static const uint8_t R[16] = {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0};   /* (rests) */
    track_t *t = &trk[k];
    uint32_t i;
    memset(t->step, 0, sizeof t->step);
    for (i = 0; i < 16u; i++) {
        step_t *st = &t->step[i];
        if (R[i]) { st->time = ST_REST; continue; }
        st->note[0] = (uint8_t)N[i]; st->n = 1; st->time = ST_NOTE; st->vel = 90;
        st->flags = (uint8_t)((F[i] & 1u ? SF_ACCENT : 0u) | (F[i] & 2u ? SF_SLIDE : 0u));
    }
    t->p[P_SLEN] = 16; t->p[P_GLIDE] = 18; t->p[P_TRANS] = 0;
}
static void page(uint32_t sel, const char *title) { song.sel = (uint8_t)sel; go_title(title); ui.force = 1; }

/* the events: scene s, u seconds into it */
static int at(uint32_t s, double u, double t, double t0) { return t0 < start[s] + u && t >= start[s] + u; }
static void events(double t0, double t)
{
    uint32_t s;
    for (s = 0; s < nsc; s++) {
        const char *k = key[s];
        if (str_eq(k, "intro") && at(s, 0.0, t, t0)) { piece("DUBSTEP", 3141); sound(T_BASS, ENGI_MUTANT, "GROWL"); go_home(); }
        if (str_eq(k, "mutant")) {
            if (at(s, 0.0, t, t0)) page(T_BASS, "PRESETS");
            if (at(s, 0.2, t, t0)) { page(T_BASS, "EDIT 1"); }
            if (at(s, 3.0, t, t0)) sound(T_BASS, ENGI_MUTANT, "YOY");
            if (at(s, 6.0, t, t0)) sound(T_BASS, ENGI_MUTANT, "DROP");
            if (at(s, 9.0, t, t0)) sound(T_BASS, ENGI_MUTANT, "TALKER");
        }
        if (str_eq(k, "gestures")) {
            if (at(s, 0.0, t, t0)) { sound(T_BASS, ENGI_MUTANT, "WOW"); page(T_BASS, "EDIT 2"); }
            if (at(s, 2.2, t, t0)) { sound(T_BASS, ENGI_MUTANT, "STUTTER"); ui.force = 1; }
            if (at(s, 4.4, t, t0)) { sound(T_BASS, ENGI_MUTANT, "YOYO"); ui.force = 1; }
            if (at(s, 6.4, t, t0)) { sound(T_BASS, ENGI_MUTANT, "RISE"); ui.force = 1; }
        }
        if (str_eq(k, "song")) {                         /* SAVE held + F3, G3; REC held + F3 F3 G3 F3 */
            static const double KT[] = {0.8, 1.6, 2.4, 3.2};
            uint32_t j;
            if (at(s, 0.0, t, t0)) { go_home(); btn_down(B_SAVE); }
            for (j = 0; j < 4u; j++) {
                if (at(s, KT[j], t, t0)) key_down(white(j));
                if (at(s, KT[j] + 0.15, t, t0)) key_up(white(j));
            }
            if (at(s, 4.0, t, t0)) btn_up(B_SAVE);
            if (at(s, 4.6, t, t0)) btn_down(B_REC);
            {
                static const uint8_t SQ[] = {0, 0, 1, 0, 2, 2, 3, 0};
                for (j = 0; j < 8u; j++) {
                    if (at(s, 5.2 + j * 0.62, t, t0)) key_down(white(SQ[j]));
                    if (at(s, 5.2 + j * 0.62 + 0.15, t, t0)) key_up(white(SQ[j]));
                }
            }
            if (at(s, 10.6, t, t0)) btn_up(B_REC);
        }
        if (str_eq(k, "arrange") && at(s, 0.0, t, t0)) page(T_BASS, "ARRANGE");
        if (str_eq(k, "drumx")) {
            if (at(s, 0.0, t, t0)) { piece("DRUM & BASS", 1717); page(T_DRUM, "SOUND"); }
            if (at(s, 4.5, t, t0)) { uint32_t q; for (q = 0; q < NTRK; q++) trk[q].p[P_MUTE] = q != T_DRUM && q != T_BASS; }
        }
        if (str_eq(k, "snare")) {
            if (at(s, 0.0, t, t0)) { uint32_t q; for (q = 0; q < NTRK; q++) trk[q].p[P_MUTE] = q != T_DRUM; page(T_DRUM, "SOUND"); }
        }
        if (str_eq(k, "acid")) {
            if (at(s, 0.0, t, t0)) { uint32_t q; piece("MINIMAL TECHNO", 303); sound(T_BASS, ENGI_ANALOG, "ACID"); acid_line(T_BASS); for (q = 0; q < NTRK; q++) trk[q].p[P_MUTE] = q != T_DRUM && q != T_BASS; page(T_BASS, "EDIT 1"); }
        }
        if (str_eq(k, "family") && at(s, 0.0, t, t0)) go_home();
        if (str_eq(k, "studio") && at(s, 0.0, t, t0)) page(T_LEAD, "EDIT 1");
        if (str_eq(k, "soon") && at(s, 0.0, t, t0)) page(T_BASS, "EDIT 1");
        if (str_eq(k, "outro")) {
            if (at(s, 0.0, t, t0)) go_home();
            if (at(s, 4.0, t, t0)) { uint32_t q; for (q = 0; q < NTRK; q++) trk[q].p[P_MUTE] = q != T_BASS; }
        }
    }
    /* ACID: the cutoff and the resonance breathing over its scene */
    for (s = 0; s < nsc; s++)
        if ((str_eq(key[s], "acid") || str_eq(key[s], "family")) && t >= start[s] && t < start[s + 1] && trk[T_BASS].eng_req == ENGI_ANALOG) {
            double u = t - start[s];
            trk[T_BASS].p[P_E4] = (int16_t)(22 + 30 * (0.5 - 0.5 * cos(u * 0.7)));
            trk[T_BASS].p[P_E5] = (int16_t)(100 + 20 * (0.5 - 0.5 * cos(u * 0.5))); trk[T_BASS].p[P_E1] = (int16_t)(30 + 40 * (0.5 - 0.5 * cos(u * 0.4)));
        }
}

static void put_screen(void)
{
    static uint8_t buf[240u * 240u * 3u];
    uint32_t i;
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = swap16(host_screen[i]);
        buf[3u * i] = (uint8_t)((c >> 11) * 255u / 31u);
        buf[3u * i + 1u] = (uint8_t)(((c >> 5) & 63u) * 255u / 63u);
        buf[3u * i + 2u] = (uint8_t)((c & 31u) * 255u / 31u);
    }
    fwrite(buf, 1, sizeof buf, rgb);
}
int main(int argc, char **argv)
{
    char p[512], kk[16];
    double sec, end, tprev = -1.0;
    const char *dir = argc > 1 ? argv[1] : "build/v1050";
    FILE *tl = fopen(argc > 2 ? argv[2] : "timeline.txt", "r");
    uint32_t f, total, nwav, k;
    if (!tl) { fprintf(stderr, "no timeline\n"); return 1; }
    start[0] = 0;
    while (nsc < 16u && fscanf(tl, "%15s %lf", kk, &sec) == 2) { str_cpy(key[nsc], kk, 16); start[nsc + 1] = start[nsc] + sec; nsc++; }
    fclose(tl);
    end = start[nsc];
    snprintf(p, sizeof p, "%s/audio.wav", dir); wav = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/screen.rgb", dir); rgb = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/frames.txt", dir); frm = fopen(p, "w");
    if (!wav || !rgb || !frm) { fprintf(stderr, "cannot write in %s\n", dir); return 1; }
    ui_power_on();
    settings.palette = UI_JIANT_INDEX; palette_set(UI_JIANT_INDEX);
    ui_rec_prefs |= PREF_SIX >> 8; rp_apply();
    go_home(); frames(60);
    total = (uint32_t)(FPS * end); nwav = (uint32_t)(FS * end);
    wav_hdr(wav, nwav);
    for (f = 0; f < total; f++) {
        double t = (double)f / FPS;
        uint32_t want = (uint32_t)((uint64_t)(f + 1u) * FS / FPS);
        events(tprev, t); tprev = t;
        while (nsamp < want && nsamp < nwav) {
            int32_t o[2 * CTL];
            int16_t s[2 * CTL];
            uint32_t i, n = CTL;
            mix_block(o, CTL);
            for (i = 1; i < CTL; i += 2u)
                scope_buf[scope_w++ & (SCOPE_N - 1u)] = (int16_t)clamp(o[2u * i], -32768, 32767);
            if (nsamp + n > nwav) n = nwav - nsamp;
            for (i = 0; i < 2u * n; i++) s[i] = (int16_t)clamp(o[i], -32768, 32767);
            fwrite(s, 2, 2u * n, wav);
            nsamp += n;
        }
        fprintf(frm, "%s\n", ui.home ? "home" : "page");
        host_ticks += 1000000u / FPS; fm1_ms += 1000u / FPS;
        if (t < 2.5) {
            if (f == 0) { spl_anim = 1; draw_splash(); }
            splash_write((uint32_t)(t * 1000.0));
        } else {
            static int first = 1;
            if (first) { ui.force = 1; first = 0; }
            ui_input();
            ui_draw();
        }
        for (k = 0; k < NTRK; k++) trk[k].peak = 0;
        put_screen();
    }
    fclose(wav); fclose(rgb); fclose(frm);
    printf("%u frames, %u samples, %.2f s, bass T%u drums T%u\n", total, nsamp, end, T_BASS + 1u, T_DRUM + 1u);
    return 0;
}
