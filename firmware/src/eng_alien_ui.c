/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4a1) ALIEN's panel (eng_alien.c), with the UI's drawing (ui_engvis.c includes it before vx_draw) */
/* ---- the panel (EDIT, the whole panel: ui_engvis.c vx_draw, in the second code segment): the dial's strip (the
 * stations around it by kind, the needle), the kind and the language, the phrase (the syllable now lit), SCALE:
 * FOLLOW, what the station carries, the 16 captures */
C2_FN static void al_draw(const track_t *t, const int32_t *A)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, k, d = (uint32_t)(t->p[P_E0] + 128) & 255u, b = (uint32_t)clamp(t->p[P_E1], 0, 4);
    const al_rt_t *r = &al_rt[tr];
    const al_gen_t *g = &r->g;
    int32_t x = A[0], y = A[1], w = A[2], h = A[3], cx = x + w / 2, yy;
    char s[40], nm[10];
    if (w < 120 || h < 90) return;
    for (k = 0; k < 41u; k++) {                         /* the strip: 41 stations, the needle in the middle */
        uint32_t dd = (d + k - 20u) & 255u, kk = al_kind_at(dd, b), hh = 6u + al_h(dd * 7919u) % 18u;
        int32_t bx = cx - 100 + (int32_t)k * 5;
        cv_rect(bx, y + 30 - (int32_t)hh, 3, (int32_t)hh, AL_KIND_C[kk]);
    }
    cv_rect(cx, y + 4, 1, 28, 0xF800u);
    fmt_fix(s, 875 + (int32_t)d, 1); str_cat(s, " MHZ", sizeof s - str_len(s));
    cv_text(x + 2, y + 34 - AF_X_CAP_Y, &AF_X, s, T_THEME);
    str_cpy(s, "SCALE: ", sizeof s);
    if ((scale_mask(t) & 0xFFFu) == 0xFFFu) str_cat(s, "CHROMATIC", sizeof s - str_len(s));
    else {
        str_cat(s, "FOLLOW ", sizeof s - str_len(s)); str_cat(s, N_NOTE[clamp(t->p[P_ROOT], 0, 11)], sizeof s - str_len(s));
        str_cat(s, " ", sizeof s - str_len(s)); str_cat(s, desc_nm(&TP[P_SCALE], clamp(t->p[P_SCALE], 0, N_SCALE_N - 1)), sizeof s - str_len(s));
    }
    cv_text_r(x + w - 2, y + 34 - AF_X_CAP_Y, &AF_X, s, T_TEXT, T_BG);
    if (!r->init) return;
    yy = y + 48;
    str_cpy(s, r->sel < 16u ? "CAPTURE " : "", sizeof s);
    if (r->sel < 16u) { fmt_cat(s, (int32_t)r->sel + 1); str_cat(s, " \xB7 ", sizeof s - str_len(s)); }
    str_cat(s, AL_KIND_N[g->kind % AK_N], sizeof s - str_len(s));
    cv_text(x + 2, yy - AF_X_CAP_Y, &AF_X, s, AL_KIND_C[g->kind % AK_N]);
    if (AK_VOX(g->kind)) {                              /* the language: its name, its earthly-like root, the phrase */
        uint32_t L = g->lang[0] & 7u, i, px = (uint32_t)x + 2u, cur = r->cur;
        al_lang_name(g, nm);
        str_cpy(s, nm, sizeof s); str_cat(s, " \xB7 ", sizeof s - str_len(s));
        if (g->lang[1] < 48u) { str_cat(s, AL_LANG[L].nm, sizeof s - str_len(s)); str_cat(s, "-LIKE", sizeof s - str_len(s)); }
        else str_cat(s, "INVENTED", sizeof s - str_len(s));
        cv_text(x + 2, yy + 12 - AF_X_CAP_Y, &AF_X, s, T_TEXT);
        for (i = 0; i < r->np && px < (uint32_t)(x + w - 8); i++) {
            uint32_t p = r->ph[i] & 63u;
            char c[2] = {p == AL_PAUSE ? ' ' : (char)(AL_PHN[p % 34u] & ~32), 0};
            if (c[0] >= '0' && c[0] <= '9') c[0] = 'E';
            cv_text((int32_t)px, yy + 26 - AF_X_CAP_Y - (int32_t)r->pp[i], &AF_X, c, i == cur && !r->gap ? HUD_YE : T_MID);
            px += 6u;
        }
    }
    str_cpy(s, "REV ", sizeof s); fmt_cat(s, g->snd[0]); str_cat(s, " DLY ", sizeof s - str_len(s)); fmt_cat(s, g->snd[1]);
    str_cat(s, " \xB7 ", sizeof s - str_len(s)); fmt_cat(s, g->nmod); str_cat(s, " MOD \xB7 WILD ", sizeof s - str_len(s)); fmt_cat(s, g->wild * 100 / 127);
    cv_text(x + 2, yy + 40 - AF_X_CAP_Y, &AF_X, s, T_MID);
    for (k = 0; k < 16u; k++) {                         /* the captures */
        int32_t bx = x + 2 + (int32_t)k * ((w - 4) / 16), bw = (w - 4) / 16 - 2, by = y + h - 14;
        const al_gen_t *c = (const al_gen_t *)(const void *)comb_buf[tr] + k;
        uint16_t col = al_valid(c) ? AL_KIND_C[c->kind % AK_N] : T_LINE;
        if (r->hold == k + 1u) cv_rect(bx, by, bw, 12, 0xF800u);
        else if (r->sel == k) cv_rect(bx, by, bw, 12, col);
        else cv_frame(bx, by, bw, 12, col);
        fmt_int(s, (int32_t)k + 1);
        cv_text(bx + 1, by + 2 - AF_X_CAP_Y, &AF_X, s, r->sel == k || r->hold == k + 1u ? 0x0000u : T_TEXT);
    }
}
