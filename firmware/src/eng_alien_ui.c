/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4a1) ALIEN's panel (eng_alien.c), with the UI's drawing (ui_engvis.c includes it before vx_draw) */
/* ---- the panel (EDIT, the whole panel: ui_engvis.c vx_draw, in the second code segment): the dial's strip (the
 * stations around it by kind, the needle), the station's style, key, tempo; the song's section and chord; the voice's
 * language and its syllable; SCALE: FOLLOW; the 16 captures (the one sounding lit) */
#ifndef AL_HDR_B
#define AL_HDR_B 0                                      /* (v14h, the owner's header) 0: A, "RADIO ALIEN 104.7" one line;
                                                         * 1: B, the frequency under the name */
#endif
C2_FN static void al_draw(const track_t *t, const int32_t *A)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, k, d = (uint32_t)(t->p[P_E0] + 128) & 255u, c = (uint32_t)clamp(t->p[P_E1], 0, 127), v = (uint32_t)clamp(t->p[P_E3], 0, 127);
    const al_rt_t *r = &al_rt[tr];
    const al_gen_t *g = &r->g;
    const al_rx_t *x = r->rx ? &al_rx(r->rx - 1u) : 0;
    int32_t xx = A[0], y = A[1], w = A[2], h = A[3], cx = xx + w / 2, yy;
    char s[48];
    if (w < 120 || h < 90) return;
    for (k = 0; k < 41u; k++) {                         /* the strip: 41 stations, the needle in the middle */
        uint32_t dd = (d + k - 20u) & 255u, kk = al_kind_at(dd, c, v), hh = 6u + al_h(dd * 7919u) % 18u;
        int32_t bx = cx - 100 + (int32_t)k * 5;
        cv_rect(bx, y + 30 - (int32_t)hh, 3, (int32_t)hh, AL_KIND_C[kk]);
    }
    cv_rect(cx, y + 4, 1, 28, 0xF800u);
    str_cpy(s, "RADIO ALIEN ", sizeof s);
    if (AL_HDR_B) { cv_text(xx + 2, y + 34 - AF_X_CAP_Y, &AF_X, s, T_THEME); s[0] = 0; }
    fmt_fix(s + str_len(s), 875 + (int32_t)d, 1);
    if (r->cap) {                                       /* (playing: the pad, its semitones) */
        int32_t tp = r->lv[AC_TP] + r->kt;
        str_cat(s, "  W", sizeof s - str_len(s)); fmt_cat(s, (int32_t)r->sel + 1);
        if (tp) { str_cat(s, tp > 0 ? " +" : " ", sizeof s - str_len(s)); fmt_cat(s, tp); }
    }
    cv_text(xx + 2, y + 34 + AL_HDR_B * 12 - AF_X_CAP_Y, &AF_X, s, T_THEME);
    str_cpy(s, "SCALE: ", sizeof s);
    if ((scale_mask(t) & 0xFFFu) == 0xFFFu || !(scale_mask(t) & 0xFFFu)) str_cat(s, "SONG'S KEY", sizeof s - str_len(s));
    else {
        str_cat(s, "FOLLOW ", sizeof s - str_len(s)); str_cat(s, N_NOTE[clamp(t->p[P_ROOT], 0, 11)], sizeof s - str_len(s));
        str_cat(s, " ", sizeof s - str_len(s)); str_cat(s, desc_nm(&TP[P_SCALE], clamp(t->p[P_SCALE], 0, N_SCALE_N - 1)), sizeof s - str_len(s));
    }
    if (!r->cap || AL_HDR_B) cv_text_r(xx + w - 2, y + 34 - AF_X_CAP_Y, &AF_X, s, T_TEXT, T_BG);   /* (a pad playing: the
                                                         * header's, W1 +7) */
    if (!r->init) return;
    yy = y + 48 + AL_HDR_B * 12;
    str_cpy(s, al_sty_name(g->sty), sizeof s);
    str_cat(s, " \xB7 ", sizeof s - str_len(s)); str_cat(s, AL_KIND_N[g->kind % AK_N], sizeof s - str_len(s));
    cv_text(xx + 2, yy - AF_X_CAP_Y, &AF_X, s, AL_KIND_C[g->kind % AK_N]);
    if (x && x->on) {                                   /* the song: its key, tempo, section, the chord */
        str_cpy(s, NN12[x->lroot % 12u], sizeof s);
        str_cat(s, x->follow ? " SCALE " : " ", sizeof s - str_len(s));
        if (!x->follow) str_cat(s, AL_MD_N[g->mode % 9u], sizeof s - str_len(s));
        str_cat(s, " \xB7 ", sizeof s - str_len(s)); fmt_cat(s, (int32_t)al_bpm(g)); str_cat(s, " BPM \xB7 ", sizeof s - str_len(s));
        str_cat(s, AL_SEC_N[SE_T(g->form[x->sec % 12u]) % SE_N], sizeof s - str_len(s));
        str_cat(s, " ", sizeof s - str_len(s)); fmt_cat(s, (int32_t)x->bar + 1);
        str_cat(s, " \xB7 ", sizeof s - str_len(s)); str_cat(s, NN12[x->croot % 12u], sizeof s - str_len(s));
        cv_text(xx + 2, yy + 12 - AF_X_CAP_Y, &AF_X, s, T_TEXT);
        if (x->sg.ns || x->sg.av) {                     /* the syllable sung or spoken, its language */
            uint32_t i;
            str_cpy(s, AL_LANG[g->lang[0] & 7u].nm, sizeof s);
            str_cat(s, g->lang[1] < 48u ? "-LIKE: " : " INVENTED: ", sizeof s - str_len(s));
            for (i = 0; i < x->sg.ns && i < 4u; i++) str_cat(s, AL_PHL[x->sg.seq[i] % P_N_], sizeof s - str_len(s));
            cv_text(xx + 2, yy + 26 - AF_X_CAP_Y, &AF_X, s, HUD_YE);
        }
    }
    str_cpy(s, "REV ", sizeof s); fmt_cat(s, g->snd[0]); str_cat(s, " DLY ", sizeof s - str_len(s)); fmt_cat(s, g->snd[1]);
    str_cat(s, " \xB7 WILD ", sizeof s - str_len(s)); fmt_cat(s, g->wild * 100 / 127);
    str_cat(s, " \xB7 SONG ", sizeof s - str_len(s)); fmt_cat(s, (int32_t)g->songn + 1);
    cv_text(xx + 2, yy + 40 - AF_X_CAP_Y, &AF_X, s, T_MID);
    for (k = 0; k < 16u; k++) {                         /* the captures */
        int32_t bx = xx + 2 + (int32_t)k * ((w - 4) / 16), bw = (w - 4) / 16 - 2, by = y + h - 14;
        const al_gen_t *c = (const al_gen_t *)(const void *)comb_buf[tr] + k;
        uint16_t col = al_valid(c) ? AL_KIND_C[c->kind % AK_N] : T_LINE;
        if (r->hold == k + 1u) cv_rect(bx, by, bw, 12, 0xF800u);
        else if (r->sel == k && r->cap) cv_rect(bx, by, bw, 12, col);
        else cv_frame(bx, by, bw, 12, col);
        fmt_int(s, (int32_t)k + 1);
        cv_text(bx + 1, by + 2 - AF_X_CAP_Y, &AF_X, s, (r->sel == k && r->cap) || r->hold == k + 1u ? 0x0000u : T_TEXT);
    }
}
