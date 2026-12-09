/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The playful UI engine (docs/JIANT-EAR.es.md 0.11): every page drawn as the approved mock-up
 * (build/ui_mock2): three bands, each a canvas of its own, drawn again only when what it shows changed.
 *
 *   0..48    the header (the track's dot and number, the room in heavy letters, its sound, the tempo) and the pill tabs
 *   48..176  the room's object: the sample as ovals, the grain as a halftone, the envelope as a hill, the LFO as a pipe
 *            with a ball, the sends as shapes, the steps as dots, the mix as pills with balls, the tracks as balls; a
 *            room without one keeps its page's graph (ui_graph.c draw_graph) in the same place
 *   176..240 the four knobs: balls over the physical knobs, the value inside, a satellite round them, the name under
 *
 * The cards' values come from the pages as ever (draw_columns): draw_column records them here (pl_rec) instead of
 * drawing. Shapes: antialiased discs, rings, ellipses and round pens (Q4: 1/16 px). */

#define PL_TOP_H 22u                                    /* (beta49, B4: one row of blocks; was 48) */
#define PL_MID_Y 22u
#define PL_MID_H 174u
#define PL_MID_PAD 27u                                  /* (the pictures drawn for 120 rows: centred in the 174, their
                                                         * ground to the edges: pl_ground) */
#define PL_BOT_Y 196u
#define PL_BOT_H 44u
#define PL_HOME_Y 22u                                   /* HOME's balls: from here */

/* ---------------------------------------------------------------- shapes --- */
static uint32_t pl_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return r;
}
static uint16_t pl_px(int32_t x, int32_t y)                /* the canvas's pixel (its colour) */
{
    y += cv_oy;
    if ((uint32_t)x >= cv_w || (uint32_t)y >= cv_h) return 0;
    return swap16(cv_px[(uint32_t)y * cv_w + (uint32_t)x]);
}
static uint16_t pl_mul(uint16_t a, uint16_t b)            /* multiply, as the mock-up's overlapping balls */
{
    uint32_t r = ((a >> 11) * (b >> 11)) / 31u, g = (((a >> 5) & 63u) * ((b >> 5) & 63u)) / 63u, l = ((a & 31u) * (b & 31u)) / 31u;
    return (uint16_t)(r << 11 | g << 5 | l);
}
/* (the posters' overprint) c laid at (x, y): on the room's ground (or on itself) as it is; on another shape the two mix,
 * as inks on a light room (multiplied: yellow on sky, green) and as lights on a dark one (screened: they brighten);
 * and the grain, fixed as paper's: a pixel in eight a little darker or lighter */
static __attribute__((noinline)) uint16_t pl_op(int32_t x, int32_t y, uint16_t c)
{
    uint16_t u = pl_px(x, y);
    uint32_t g;
    u = u == T_BG || !((u ^ c) & 0xC618u) ? c : room_light() ? pl_mul(u, c) : (uint16_t)~pl_mul((uint16_t)~u, (uint16_t)~c);
    g = ((uint32_t)x * 73856093u ^ (uint32_t)(y + cv_oy) * 19349663u) * 2654435761u >> 27;
    if (g < 2u) u = ux_mix(u, RM_BLACK, 7 + (int32_t)g * 4);
    else if (g > 29u) u = ux_mix(u, RM_CREAM, 12);
    return u;
}
/* a disc (Q4 centre and radius), a = 0..256 its opacity; mul 1: multiplied with what lies under it, 2: screened,
 * 3: overprinted (pl_op) */
static __attribute__((noinline)) void pl_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c, int32_t a, int mul)
{
    int32_t x0 = (cx - r) >> 4, x1 = (cx + r) >> 4, y0 = (cy - r) >> 4, y1 = (cy + r) >> 4, x, y;
    if (r <= 0) return;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    if (x0 < 0) x0 = 0;
    if (x1 >= (int32_t)cv_w) x1 = (int32_t)cv_w - 1;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, d2 = dx * dx + dy * dy, k;
            if (d2 >= (r + 8) * (r + 8)) continue;
            k = d2 <= (r - 8) * (r - 8) ? 256 : (r + 8 - (int32_t)pl_isqrt((uint32_t)d2)) * 16;
            if (k > 256) k = 256;
            og_plot(x, y, mul == 3 ? pl_op(x, y, c) : mul == 2 ? (uint16_t)~pl_mul((uint16_t)~pl_px(x, y), (uint16_t)~c) : mul ? pl_mul(pl_px(x, y), c) : c, k * a >> 8);
        }
}
/* a ring: radius r, w wide (Q4) */
static __attribute__((noinline)) void pl_ring(int32_t cx, int32_t cy, int32_t r, int32_t w, uint16_t c, int32_t a)
{
    int32_t ro = r + w / 2 + 8, x0 = (cx - ro) >> 4, x1 = (cx + ro) >> 4, y0 = (cy - ro) >> 4, y1 = (cy + ro) >> 4, x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, d = (int32_t)pl_isqrt((uint32_t)(dx * dx + dy * dy)) - r, k;
            if (d < 0) d = -d;
            k = (w / 2 + 8 - d) * 16;
            if (k <= 0) continue;
            og_plot(x, y, c, (k > 256 ? 256 : k) * a >> 8);
        }
}
/* an ellipse, its half axes rx, ry (Q4) */
static __attribute__((noinline)) void pl_oval(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c, int32_t a)
{
    int32_t x0 = (cx - rx) >> 4, x1 = (cx + rx) >> 4, y0 = (cy - ry) >> 4, y1 = (cy + ry) >> 4, x, y, rm = rx < ry ? rx : ry;
    if (rx <= 0 || ry <= 0) return;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, k;
            int32_t u = dx * 4096 / rx, v = dy * 4096 / ry, q = (u * u >> 12) + (v * v >> 12);   /* (d^2, Q12) */
            /* (1 - d) * the smaller half axis: the edge's distance, near enough at the edge (d^2 ~ 1 - 2 (1 - d)) */
            k = (4096 - q) * rm / 8192 * 16 + 128;
            if (k <= 0) continue;
            og_plot(x, y, c, (k > 256 ? 256 : k) * a >> 8);
        }
}
/* a round pen from (x0, y0) to (x1, y1), r its half width (Q4) */
static uint8_t pl_sm;                                   /* pl_seg's pen: 0 plain, 3 overprinted */
static void pl_seg(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = r > 32 ? r / 2 : 16,
            n = (ax > ay ? ax : ay) / st + 1, s;
    for (s = 0; s <= n; s++)
        pl_disc(x0 + dx * s / n, y0 + dy * s / n, r, c, 256, pl_sm);
}
static void pl_pill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint16_t under)
{
    cv_rrect(x, y, w, h, (w < h ? w : h) / 2, c, under);
}
/* a convex polygon, n corners (Q4, either winding), antialiased, overprinted (pl_op); a = 0..256 its opacity */
static __attribute__((noinline)) void pl_poly(const int16_t *p, uint32_t n, uint16_t c, int32_t a)
{
    int32_t nx[32], ny[32], x0 = 9999, x1 = -9999, y0 = 9999, y1 = -9999, x, y, ar = 0;
    uint32_t i;
    if (n < 3u || n > 32u) return;
    for (i = 0; i < n; i++) {
        const int16_t *q = p + 2u * i, *r = p + 2u * ((i + 1u) % n);
        ar += q[0] * r[1] - r[0] * q[1];
        if (q[0] < x0) x0 = q[0]; if (q[0] > x1) x1 = q[0];
        if (q[1] < y0) y0 = q[1]; if (q[1] > y1) y1 = q[1];
    }
    for (i = 0; i < n; i++) {                           /* each edge's inward normal, Q12 */
        const int16_t *q = p + 2u * i, *r = p + 2u * ((i + 1u) % n);
        int32_t ex = r[0] - q[0], ey = r[1] - q[1], l = (int32_t)pl_isqrt((uint32_t)(ex * ex + ey * ey));
        if (!l) l = 1;
        if (ar < 0) { ex = -ex; ey = -ey; }
        nx[i] = -ey * 4096 / l;
        ny[i] = ex * 4096 / l;
    }
    x0 >>= 4; x1 = (x1 >> 4) + 1; y0 >>= 4; y1 = (y1 >> 4) + 1;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    if (x0 < 0) x0 = 0;
    if (x1 >= (int32_t)cv_w) x1 = (int32_t)cv_w - 1;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t px = x * 16 + 8, py = y * 16 + 8, dm = 9999, d;
            uint16_t u;
            for (i = 0; i < n && dm > -8; i++) {
                d = ((px - p[2u * i]) * nx[i] + (py - p[2u * i + 1u]) * ny[i]) >> 12;   /* (Q4: inside > 0) */
                if (d < dm) dm = d;
            }
            if (dm <= -8) continue;
            u = pl_op(x, y, c);
            og_plot(x, y, u, (dm >= 8 ? 256 : (dm + 8) * 16) * a >> 8);
        }
}
/* a band from (xa, ya) to (xb, yb) (px), w wide: a bar of the posters */
static void pl_band(int32_t xa, int32_t ya, int32_t xb, int32_t yb, int32_t w, uint16_t c)
{
    int32_t dx = xb - xa, dy = yb - ya, l = (int32_t)pl_isqrt((uint32_t)(dx * dx + dy * dy)), ox, oy;
    int16_t q[8];
    if (!l) return;
    ox = -dy * w * 8 / l;                               /* (half the width, Q4) */
    oy = dx * w * 8 / l;
    q[0] = (int16_t)(xa * 16 + ox); q[1] = (int16_t)(ya * 16 + oy);
    q[2] = (int16_t)(xb * 16 + ox); q[3] = (int16_t)(yb * 16 + oy);
    q[4] = (int16_t)(xb * 16 - ox); q[5] = (int16_t)(yb * 16 - oy);
    q[6] = (int16_t)(xa * 16 - ox); q[7] = (int16_t)(ya * 16 - oy);
    pl_poly(q, 4, c, 256);
}
/* black text on a light colour, cream on a dark one */
static uint16_t pl_ink(uint16_t bg)
{
    uint32_t l = (bg >> 11) * 2u * 77u + ((bg >> 5) & 63u) * 150u + (bg & 31u) * 2u * 29u;   /* (0 .. ~16000) */
    return l > 7600u ? RM_BLACK : RM_CREAM;
}
#define PL_Q(v) ((int32_t)(v) * 16)
#define PL_CAPY(F, cy) ((cy) - AF_##F##_CAP_H / 2 - AF_##F##_CAP_Y)   /* the line top that centres F's capitals on cy */
/* (beta36, the owner: "agrandar bastante mas las palabras, los nombres, los knobs") the largest face s fits in w px:
 * L (its capitals 15 px: a sparse face, every glyph of s in it), else M, else S */
static __attribute__((noinline)) const aafont_t *pl_face(const char *s, int32_t w)
{
    const char *p;
    for (p = s; *p && glyph_at(&AF_L, (uint8_t)*p) >= 0; p++) {}
    if (!*p && text_w(&AF_L, s) <= w) return &AF_L;
    return text_w(&AF_M, s) <= w ? &AF_M : &AF_S;
}
/* s in face f (L, M or S), its capitals centred on (cx, cy) */
static __attribute__((noinline)) void pl_text_f(int32_t cx, int32_t cy, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t y = f == &AF_L ? PL_CAPY(L, cy) : f == &AF_M ? PL_CAPY(M, cy) : PL_CAPY(S, cy);
    cv_text_on(cx + ink_in(f, s, 0), y, f, s, fg, bg);
}
static void pl_text_c(int32_t cx, int32_t cy, const aafont_t *f, int big, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t y = big ? PL_CAPY(M, cy) : PL_CAPY(S, cy);
    cv_text_on(cx + ink_in(f, s, 0), y, f, s, fg, bg);
}


/* ---------------------------------------------------------------- the cards --- */
static struct { char l[12], v[16]; int16_t r; uint8_t hot; const char *h; } pl_card[4];
static uint8_t pl_rec;                                  /* draw_column records (the bands draw) */
/* the mock-up's words for the cards' short labels (pairs: short, shown) */
static const char PL_WORD[] = "DLY\0DELAY\0REV\0SPACE\0"
                              "DENSITY\0DENS\0REVERB\0SPACE\0"
                              "LENGTH\0LEN\0CHORUS\0CHOR\0FEEDBK\0FDBK\0";   /* (beta36: short enough for the large face) */
/* (beta29, the owner: "it is not clear what each parameter does") a line for each name, shown while its knob turns
 * (play_top: where the tabs are): the name, what it does in Spanish capitals, then in English (beta43) */
C2_RO static const char PL_HELP[] =
    "KIT\0KIT A (SLOTS 1-8) O KIT B (9-16)\0KIT A (SLOTS 1-8) OR KIT B (9-16)\0" "TUNE\0AFINACION EN SEMITONOS\0TUNING IN SEMITONES\0" "LENGTH\0CUANTO DURA EL SONIDO\0HOW LONG THE SOUND LASTS\0"
    "TONE\0IZQ: MAS OSCURO  DER: MAS BRILLANTE\0LEFT: DARKER  RIGHT: BRIGHTER\0" "MORPH\0VA DEL SONIDO A AL B (B LO ELIGE TO)\0FROM SOUND A TO B (TO PICKS B)\0" "TO\0A DONDE VA EL MORPH: KIT O SLOT\0WHERE MORPH GOES: KIT OR SLOT\0"
    "BLEND\0COMO SE MEZCLAN LOS DOS KITS\0HOW THE TWO KITS MIX\0" "DRIVE\0SATURACION, MAS SUCIO\0SATURATION, DIRTIER\0" "FEEDBK\0FEEDBACK FM: DE LIMPIO A SIERRA A RUIDO\0FM FEEDBACK: CLEAN TO SAW TO NOISE\0"
    "FEEDBACK\0CUANTO VUELVEN LOS ECOS\0HOW MUCH THE ECHOES REPEAT\0" "CHOKE\0UN SONIDO NUEVO CORTA AL ANTERIOR\0A NEW SOUND CUTS THE LAST ONE\0"
    "TARGET\0A QUE SONIDOS DEL KIT AFECTA\0WHICH KIT SOUNDS IT AFFECTS\0" "SLOT\0QUE SAMPLE SUENA (1-16)\0WHICH SAMPLE PLAYS (1-16)\0"
    "START\0DESDE DONDE ARRANCA EL SAMPLE\0WHERE THE SAMPLE STARTS\0" "MODE\0COMO SE REPRODUCE\0HOW IT PLAYS\0" "DESTROY\0DEGRADA: MENOS BITS, MAS RUIDO\0DEGRADE: FEWER BITS, MORE NOISE\0"
    "KEYS\0PITCH AFINADO, FIXED FIJO, SLOTS 1 X TECLA\0PITCH TUNED, FIXED, SLOTS ONE PER KEY\0" "SLICES\0EN CUANTAS PARTES SE CORTA\0HOW MANY PARTS IT IS CUT INTO\0"
    "SPREAD\0ABRE LAS VOCES EN ESTEREO\0SPREADS THE VOICES IN STEREO\0" "CYCLE\0CADA NOTA TOCA LA PARTE SIGUIENTE\0EACH NOTE PLAYS THE NEXT PART\0"
    "FADE\0APAGA EL FINAL DEL SAMPLE\0FADES OUT THE END OF THE SAMPLE\0" "SKIP\0SALTEA PERIODOS: ROTO, UNA OCTAVA ABAJO\0SKIPS PERIODS: BROKEN, AN OCTAVE DOWN\0" "XFADE\0SUAVIZA EL CORTE DEL LOOP\0SMOOTHS THE LOOP SEAM\0"
    "STRETCH\0ESTIRA EL TIEMPO SIN CAMBIAR TONO\0STRETCHES TIME, SAME PITCH\0" "SHIFT\0CAMBIA EL TONO SIN CAMBIAR TIEMPO\0SHIFTS PITCH, SAME TIME\0"
    "CONTRAST\0IZQ: MAS PAREJO  DER: MAS GOLPE\0LEFT: EVENER  RIGHT: PUNCHIER\0" "DENSITY\0CUANTOS GRANOS POR SEGUNDO\0GRAINS PER SECOND\0"
    "VARIA\0VARIACION AL AZAR EN CADA GOLPE\0RANDOM VARIATION EACH HIT\0" "T.SRC\0ATAQUE TOMADO DE OTRO SLOT\0ATTACK TAKEN FROM ANOTHER SLOT\0" "TRANS\0TRANSPONE LAS NOTAS\0TRANSPOSES THE NOTES\0"
    "POS\0EN QUE PARTE DEL SAMPLE LEE\0WHERE IN THE SAMPLE IT READS\0" "SIZE\0TAMANO DE CADA GRANO / SALA\0SIZE OF EACH GRAIN / ROOM\0" "SPRAY\0DESORDEN EN LA POSICION\0SCATTERS THE POSITION\0"
    "DETUNE\0DESAFINA CADA GRANO AL AZAR\0DETUNES EACH GRAIN AT RANDOM\0" "REVERSE\0GRANOS AL REVES (PROBABILIDAD)\0BACKWARD GRAINS (CHANCE)\0"
    "TRAVEL\0COMO SE MUEVE LA LECTURA\0HOW THE READING MOVES\0" "SPEED\0VELOCIDAD DEL RECORRIDO\0HOW FAST IT TRAVELS\0" "REGION\0CUANTO DEL SAMPLE RECORRE\0HOW MUCH OF THE SAMPLE IT COVERS\0"
    "WINDOW\0FORMA DE CADA GRANO\0SHAPE OF EACH GRAIN\0" "PLAY\0CLOUD: NUBE  OSC: OSCILADOR\0CLOUD OR OSCILLATOR\0" "FORMANT\0COLOR DE LA VOZ, ARRIBA/ABAJO\0VOICE COLOUR, UP/DOWN\0"
    "SHIMMER\0GRANOS UNA OCTAVA ARRIBA\0GRAINS AN OCTAVE UP\0" "SRC\0QUE SE GRABA\0WHAT GETS RECORDED\0" "BARS\0CUANTO SE GRABA\0HOW LONG IT RECORDS\0" "RATE\0VELOCIDAD\0SAMPLE RATE\0"
    "DO\0OCT+ HACE LA ACCION\0OCT+ DOES IT\0" "GAIN\0VOLUMEN DE ENTRADA\0INPUT LEVEL\0" "THRU\0LA ENTRADA SUENA DIRECTA\0THE INPUT PLAYS THROUGH\0"
    "FREEZE\0CONGELA LO QUE ENTRA\0FREEZES THE INPUT\0" "VOICES\0CUANTAS VOCES SUENAN\0HOW MANY VOICES PLAY\0" "WIDTH\0ANCHO ESTEREO\0STEREO WIDTH\0"
    "DELAY\0ENVIO AL ECO\0SEND TO THE DELAY\0" "ATK\0ATAQUE: CUANTO TARDA EN SUBIR\0ATTACK: TIME TO RISE\0" "DEC\0DECAY: CUANTO TARDA EN BAJAR\0DECAY: TIME TO FALL\0"
    "SUS\0SUSTAIN: NIVEL MIENTRAS TOCAS\0SUSTAIN: LEVEL WHILE HELD\0" "REL\0COLA AL SOLTAR; AL MAX ONE ENTERO\0" "LEVEL\0VOLUMEN DE LA PISTA\0"
    "PAN\0IZQUIERDA / DERECHA\0" "CUT\0FRECUENCIA DEL FILTRO\0" "RES\0RESONANCIA DEL FILTRO\0"
    "FILTER\0TIPO DE FILTRO\0" "TYPE\0TIPO\0" "DIST\0ENVIO A LA DISTORSION\0" "CHORUS\0ENVIO AL CHORUS\0"
    "SPACE\0ENVIO A LA REVERB\0" "DLY\0ENVIO AL ECO\0" "REV\0ENVIO A LA REVERB\0" "TIME\0TIEMPO DEL ECO\0"
    "DEPTH\0CUANTO MODULA\0" "WAVE\0FORMA DE LA ONDA\0" "SHAPE\0FORMA\0" "AMP\0MODULA EL VOLUMEN\0"
    "PITCH\0MODULA LA AFINACION\0" "FADE\0ENTRADA GRADUAL\0" "SYNC\0AL TEMPO DE LA CANCION\0"
    "GLIDE\0DESLIZA ENTRE NOTAS\0" "POLY\0POLIFONICO O MONO\0" "OCT\0OCTAVAS QUE RECORRE\0"
    "GATE\0LARGO DE CADA NOTA\0" "ORDER\0ORDEN DE LAS NOTAS\0" "SWING\0SWING: CORRE LOS CONTRATIEMPOS\0"
    "PROB\0PROBABILIDAD DE QUE SUENE\0" "ROOT\0TONICA DE LA ESCALA\0" "SCALE\0ESCALA\0"
    "QUANT\0AJUSTA LAS TECLAS A LA ESCALA\0" "PROG\0PROGRESION DE ACORDES (OFF: NADA)\0"
    "EVOLVE\0VARIA LA PROGRESION CON EL TIEMPO\0" "SKIP\0PISTA QUE NO SIGUE LOS ACORDES\0"
    "DUCK\0EL KICK DE DRUM-S BAJA LAS OTRAS PISTAS\0" "D.REL\0CUANTO TARDA EN VOLVER EL DUCK\0" "MIX\0MEZCLA SECO / EFECTO\0" "DAMP\0OSCURECE LA COLA\0"
    "SCATTER\0DESORDENA LOS ECOS\0" "RIGHT\0TIEMPO DEL ECO DERECHO\0" "DIV\0DIVISION DEL TIEMPO\0"
    "LEN\0LARGO DEL PATRON\0" "PAT\0PATRON\0" "SLEW\0SUAVIZA LOS SALTOS\0" "STEREO\0ANCHO ESTEREO\0"
    "WIDE\0ANCHO ESTEREO\0" "CLIP\0LIMITA LOS PICOS\0" "PUNCH\0GOLPES DE DRUM-S MAS GORDOS\0"
    "HOLD\0MANTIENE LAS NOTAS\0" "UNISON\0VOCES DESAFINADAS JUNTAS\0";
/* (beta43, the owner: "podes hacerlo en espanol e ingles el sistema?") the help tables: a name, its line in Spanish,
 * then in English; MENU > DISPLAY > HELP picks (ES, EN, OFF: ui.c ui_help_off) */
#define pl_en ((ui_help_off & 4u) != 0u)
static const char *pl_tr(const char *es, const char *en) { return pl_en ? en : es; }
static const char *pl_look(const char *t, const char *label)
{
    uint32_t n;
    if (!bt_hw_seg())                                   /* (beta44: the tables in the second code segment) */
        return 0;
    for (n = 0; t[n]; n += str_len(t + n) + 1u, n += str_len(t + n) + 1u, n += str_len(t + n) + 1u)
        if (str_eq(t + n, label)) {
            n += str_len(t + n) + 1u;
            return pl_en ? t + n + str_len(t + n) + 1u : t + n;
        }
    return 0;
}
C2_RO static const char TM_HELP[] = "START\0DESDE DONDE QUEDA\0WHERE THE KEPT PART STARTS\0" "END\0HASTA DONDE QUEDA\0WHERE THE KEPT PART ENDS\0"
            "SLOT\0QUE SAMPLE (THIS: EL DEL TRACK)\0WHICH SAMPLE (THIS: THE TRACK'S)\0" "DO\0OCT+: CUT RECORTA, SAVE GUARDA\0OCT+: CUT TRIMS, SAVE STORES\0"
            "PUNCH\0ATAQUE Y CUERPO MAS FUERTES\0STRONGER ATTACK AND BODY\0" "SNAP\0EL CLICK DEL GOLPE\0THE CLICK OF THE HIT\0" "BOOM\0MAS GRAVES, MAS PANZA\0MORE LOWS, MORE THUMP\0"
            "DRIVE\0SATURA EL GOLPE, MAS DENSO\0DRIVES THE HIT, DENSER\0";
C2_RO static const char MO_HELP[] = "MORPH\0CUANTO VA HACIA EL OTRO SONIDO\0HOW FAR IT GOES TO THE OTHER SOUND\0"
            "TO\0EL OTRO SONIDO: UN SLOT\0THE OTHER SOUND: A SLOT\0" "BLEND\0COMO SE MEZCLAN LOS DOS\0HOW THE TWO MIX\0"
            "MOVE\0MORPH SE MUEVE SOLO, LENTO A RAPIDO\0MORPH MOVES BY ITSELF, SLOW TO FAST\0";
/* (beta46) FX > SLICER's pages; a MOD card's words its value's (HALF, STOP ..) */
C2_RO static const char SQ_HELP[] =
    "MODE\0GATE CORTA, STUT REPITE, SEQ: PASOS\0GATE CUTS, STUT REPEATS, SEQ: STEPS\0" "PAT\0QUE PATRON DE 16 PASOS\0WHICH 16-STEP PATTERN\0"
    "LEN\0CUANTOS PASOS SUENAN\0HOW MANY STEPS PLAY\0" "RATE\0EL LARGO DE CADA PASO\0HOW LONG EACH STEP IS\0"
    "DEPTH\0CUANTO CIERRA O REPITE\0HOW MUCH IT CUTS OR REPEATS\0" "MIX\0CUANTO EFECTO SOBRE LA MEZCLA\0HOW MUCH EFFECT OVER THE MIX\0"
    "STEP\0QUE PASO EDITAS\0WHICH STEP YOU EDIT\0" "RPT\0CUANTAS VECES SE REPITE EL PASO\0HOW MANY TIMES THE STEP REPEATS\0"
    "LOAD\0ELEGI UN PATRON Y APRETA OCT+\0PICK A PATTERN, PRESS OCT+\0" "FX\0ECOS Y REVERB ADENTRO TAMBIEN\0ECHOES AND REVERB IN TOO\0"
    "--\0SIN EFECTO\0NO EFFECT\0" "HALF\0MITAD DE VELOCIDAD: OCTAVA ABAJO\0HALF SPEED: AN OCTAVE DOWN\0"
    "STOP\0SE FRENA COMO UNA CINTA\0SLOWS DOWN LIKE A TAPE\0" "REV\0AL REVES DESDE EL PASO\0BACKWARDS FROM THE STEP\0"
    "SCR\0IDA Y VUELTA, COMO UN DISCO\0THERE AND BACK, LIKE A RECORD\0" "SPD\0CADA REPETICION MAS RAPIDA\0EACH REPEAT FASTER\0"
    "CHOP\0CORTA LA MEZCLA EN VIVO\0CUTS THE LIVE MIX\0" "GATE\0CORTA CADA REPETICION A LA MITAD\0CUTS EACH REPEAT IN HALF\0"
    "DEC\0CADA REPETICION MAS BAJA\0EACH REPEAT QUIETER\0" "LPF\0EL FILTRO SE VA CERRANDO\0THE FILTER CLOSES\0"
    "PAN\0LAS REPETICIONES IZQ / DER\0THE REPEATS LEFT / RIGHT\0" "CRU\0MENOS NIVELES, MAS SUCIO\0FEWER LEVELS, DIRTIER\0";
C2_RO static const char RS_HELP[] = "SRC\0QUE GRABAS: UN TRACK, MAIN O LA ENTRADA\0WHAT YOU RECORD: A TRACK, MAIN OR THE INPUT\0" "BARS\0CUANTO GRABA\0HOW LONG IT RECORDS\0"
            "TO\0EN QUE SLOT (THIS: EL DEL TRACK)\0INTO WHICH SLOT (THIS: THE TRACK'S)\0" "DO\0GO Y OCT+: GRABA EN EL SLOT\0GO, THEN OCT+: RECORDS INTO THE SLOT\0";
C2_RO static const char DL_HELP[] = "SOUND\0QUE GOLPE EDITAS (O TOCALO)\0WHICH HIT YOU EDIT (OR PLAY IT)\0" "TUNE\0AFINACION DE ESTE GOLPE\0TUNING OF THIS HIT\0"
            "DECAY\0MAS CORTO / MAS LARGO ESTE GOLPE\0SHORTER / LONGER THIS HIT\0" "LEVEL\0VOLUMEN DE ESTE GOLPE\0VOLUME OF THIS HIT\0" "PAN\0ESTE GOLPE A IZQ / DER\0THIS HIT LEFT / RIGHT\0"
            "TONE\0MAS OSCURO / BRILLANTE ESTE GOLPE\0DARKER / BRIGHTER THIS HIT\0" "SLOT\0OTRO SAMPLE PARA ESTE GOLPE\0ANOTHER SAMPLE FOR THIS HIT\0";
static void pl_record(uint32_t c, const char *label, const char *val, const char *unit, int32_t ratio, int hot)
{
    const char *w = PL_WORD;
    uint32_t n;
    (void)unit;                                         /* (the mock-up's balls: the value alone) */
    if (c >= 4u) return;
    pl_card[c].h = 0;
    if (cur_page()->id[0] == ID_TM0 || cur_page()->id[0] == ID_PK0)   /* (beta42) TRIM's words, PUNCH's */
        pl_card[c].h = pl_look(TM_HELP, label);
    if (cur_page()->id[0] == ID_MO0 || cur_page()->id[0] == ID_RS0)   /* (beta44) MORPH's, RESAMPLE's (TO: the slot) */
        pl_card[c].h = pl_look(cur_page()->id[0] == ID_RS0 ? RS_HELP : MO_HELP, label);
    if (cur_page()->graph == GR_SLCR) {                 /* (beta46) the SLICER's; T1..T6: the track goes in */
        pl_card[c].h = pl_look(SQ_HELP, label[0] == 'M' && label[1] == 'O' && label[2] == 'D' ? val : label);
        if (label[0] == 'T' && label[1] >= '1' && label[1] <= '6' && !label[2])
            pl_card[c].h = pl_tr("ESTA PISTA ENTRA AL SLICER", "THIS TRACK GOES INTO THE SLICER");
    }
    if (cur_page()->id[0] == ID_DL0)                    /* (beta36) SOUND: the words for one sound of the kit */
        pl_card[c].h = pl_look(DL_HELP, label);
    if (!pl_card[c].h)
        pl_card[c].h = pl_look(PL_HELP, label);
    str_cpy(pl_card[c].l, label, sizeof pl_card[c].l);
    for (; *w; w += str_len(w) + 1u, w += str_len(w) + 1u)
        if (str_eq(w, label)) { str_cpy(pl_card[c].l, w + str_len(w) + 1u, sizeof pl_card[c].l); break; }
    str_cpy(pl_card[c].v, val, sizeof pl_card[c].v);
    n = str_len(pl_card[c].v);
    if (n > 2u && pl_card[c].v[n - 2u] == '.' && pl_card[c].v[n - 1u] == '0') pl_card[c].v[n - 2u] = 0;   /* "-4.0": "-4" */
    if (str_eq(label, "PAN") && str_eq(val, "0")) str_cpy(pl_card[c].v, "C", sizeof pl_card[c].v);
    pl_card[c].r = (int16_t)ratio;
    pl_card[c].hot = (uint8_t)hot;
}
static uint32_t pl_cards_sig(void)
{
    uint32_t c, h = 0x811C9DC5u + ux.gen * 31u;
    for (c = 0; c < 4u; c++)
        h = str_hash(str_hash(h ^ (uint32_t)(pl_card[c].r + 7) * 2654435761u ^ pl_card[c].hot * 97u, pl_card[c].l), pl_card[c].v);
    return h;
}
static uint16_t pl_ball(uint32_t c)                     /* knob c's ball: the room's; the one being turned black */
{
    uint16_t bc = room_k[c & 3u];
    if (pl_card[c & 3u].hot) bc = bc == RM_BLACK || T_BG == RM_BLACK ? T_ACCENT : RM_BLACK;
    return bc == T_BG ? ux_mix(T_BG, T_TEXT, 20) : bc;
}
static void pl_sq(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);
/* (beta50, the owner: "las barras ... extremadamente altas, tapan animaciones ... los numeros muy chiquitos ... no me
 * gusta la diferenciacion con el color mas oscuro ... me gustaban los circulos") the four knobs as a low strip over the
 * physical knobs, 60 px each, 1 px of black between: each one flat ink of its room, its name small at the top, the
 * value big under it, and where the value stands a ball on a thin line along the bottom (a value with no range: no
 * line); the one turning: its name on a black tag; an action (LOAD, SAVE): OCT+ under its name */
static const aafont_t *pl_vface(const char *s, int32_t w)
{
    const char *p;
    for (p = s; *p && glyph_at(&AF_V, (uint8_t)*p) >= 0; p++) {}
    return !*p && text_w(&AF_V, s) <= w ? &AF_V : pl_face(s, w);
}
static void play_bot(void)
{
    static uint32_t drawn;
    uint32_t c, sig = pl_cards_sig() + room_now * 7919u;
    if (!ui.force && sig == drawn) return;
    drawn = sig;
    cv_oy = 0;
    cv_begin(240, PL_BOT_H, RM_BLACK);
    for (c = 0; c < 4u; c++) {
        const char *l = pl_card[c].l, *v = pl_card[c].v;
        int32_t x = 60 * (int32_t)c + (c ? 1 : 0), w = c ? 59 : 60, h = PL_BOT_H, ly = h - 6;
        uint16_t bc = room_k[c & 3u] == T_BG ? ux_mix(T_BG, T_TEXT, 22) : room_k[c & 3u], ik = pl_ink(bc);
        const aafont_t *f;
        char b[16];
        if (!l[0] && !v[0]) { pl_sq(x, 0, w, h, ux_mix(T_BG, T_TEXT, 8)); continue; }
        pl_sq(x, 0, w, h, bc);
        f = &AF_S;
        text_fit(b, sizeof b, l, f, w - 8);
        if (pl_card[c].hot) {                           /* (the one turning: its name on a black tag) */
            int32_t tw = text_w(f, b) + 8;
            pl_sq(x, 0, tw < w ? tw : w, 14, RM_BLACK);
            cv_text_on(x + 4, PL_CAPY(S, 7), f, b, bc, RM_BLACK);
        } else
            cv_text_on(x + 4, PL_CAPY(S, 7), f, b, ik, bc);
        {
            const char *vs = v[0] ? v : "OCT+";
            int32_t cy = pl_card[c].r >= 0 && v[0] ? 24 : 27, tw;
            f = pl_vface(vs, w - 6);
            text_fit(b, sizeof b, vs, f, w - 6);
            tw = text_w(f, b);
            cv_text_on(x + (w - tw) / 2, f == &AF_V ? PL_CAPY(V, cy) : f == &AF_L ? PL_CAPY(L, cy) : f == &AF_M ? PL_CAPY(M, cy) : PL_CAPY(S, cy), f, b, ik, bc);
        }
        if (pl_card[c].r >= 0 && v[0]) {               /* (the ball on its line: where the value stands) */
            int32_t r = pl_card[c].r < 0 ? 0 : pl_card[c].r > 1000 ? 1000 : pl_card[c].r, bx = x + 7 + (w - 14) * r / 1000;
            pl_sq(x + 6, ly, w - 12, 1, ux_mix(bc, ik, 45));
            pl_disc(PL_Q(bx) + 8, PL_Q(ly) + 8, PL_Q(4), ik, 256, 0);
        }
    }
    cv_blit(0, PL_BOT_Y);
}

/* ---------------------------------------------------------------- the header and the tabs --- */
static const char *pl_room_word(void)
{
    static const char W[RM_N][8] = {"TRACKS", "EDIT", "ENV", "LFO", "FX", "SEQ", "SCALE", "ARP", "MIX", "SAVE", "MENU", "EDIT", "GEN"};
    return W[room_now % RM_N];
}
static int pl_trk_room(void) { return room_now == RM_ENV || room_now == RM_LFO || room_now == RM_SEQ || room_now == RM_SCL ||
                                      room_now == RM_ARP; }
static int pl_home_tracks(void) { return ui.home && !ui.hlv && !ui.hset[0] && !ui.menu && !pl_layer; }
static uint32_t pl_menu_tabs(const char **nm, const char **tab, uint32_t *lv);   /* (ui_menu.c) */
/* (pl_layer: a layer's header, its word, no tabs; ui_draw.c) */
static int pl_flash(uint16_t *bg);
static int pl_fl;                                       /* (beta46) the stutter's ink is on: pm_slcr draws over it */
static void play_top_(void);
/* (beta46, the owner: "me gustaria que la pantalla entera cambie de color, y se pueden dejar estaticos solamente los
 * knobs") while the stutter plays, the header too in the step's ink (its words black or cream on it); the knobs stay */
static void play_top(void)
{
    static uint32_t was;
    uint16_t fb = 0, ob = ux.bg, ot = ux.text;
    uint32_t on = (uint32_t)pl_flash(&fb), key = on ? fb + 1u : 0u, f = ui.force;
    if (key != was) { was = key; ui.force = 1; }
    if (on) { ux.bg = fb; ux.text = pl_ink(fb); }
    play_top_();
    ux.bg = ob; ux.text = ot; ui.force = f;
}
static void play_top_(void)
{
    static uint32_t drawn;
    char ttl[24], sub[24], bpm[8];
    const char *nm[8], *tab[8], *help;
    uint8_t cnt[8];
    uint32_t lv = 0, at = 0, n = lz_on() && !pl_home_tracks() && !pl_layer ? tabs_now(nm, tab, cnt, &lv, &at) : 0u, k, sig, first = 0;
    uint16_t tc = trk_col(song.sel), mid = ux_mix(T_BG, T_TEXT, 60), pc = room_now == RM_LFO ? T_THEME : T_TEXT;
    sub[0] = 0;
    if (ui.menu == 1) n = pl_menu_tabs(nm, tab, &lv);  /* the menu: DISPLAY CONTROL AUDIO SYSTEM */
    if (pl_layer) {                                     /* a layer: its name, HOLD (locked: LOCKED) */
        str_cpy(ttl, str_nth("\0FX\0MIX\0SCALE\0SOUND\0SEQ\0REC\0SONG\0MACRO\0NAME", pl_layer < 10u ? pl_layer : 0u), sizeof ttl);
        str_cpy(sub, pl_layer == 9u ? "OCT- CANCEL" : "HOLD", sizeof sub);
    } else if (room_now == RM_EDIT || room_now == RM_GRAIN) {   /* EDIT: the sound's name, the engine after it */
        sound_name(TSEL, ttl);
        if (!ttl[0]) str_cpy(ttl, "EDIT", sizeof ttl);
        str_cpy(sub, trk_engp(TSEL)->name, sizeof sub);
    } else {
        str_cpy(ttl, room_now == RM_SEQ && n ? nm[lv] : pl_room_word(), sizeof ttl);   /* (SEQ: STEP, EUCLID ..) */
        if (pl_trk_room()) sound_name(TSEL, sub);
        if (room_now == RM_SAVE) {                      /* SAVE: the project's name */
            if (graph_project_used(0) && graph_project_name(0)[0]) str_cpy(sub, graph_project_name(0), sizeof sub);
            else project_cur_name(sub);
            if (!sub[0]) str_cpy(sub, "NO NAME", sizeof sub);
        }
    }
    if (ui.msg_t) str_cpy(sub, ui.msg, sizeof sub);    /* a message: where the sound's name was */
    fmt_int(bpm, song.g[G_BPM]);
    sig = str_hash(str_hash(str_hash(song.sel * 131u + room_now * 7u + ux.gen * 977u, ttl), sub), bpm) +
          (uint32_t)song.playing * 3u + (song.rec != 0u) * 5u + lv * 40503u + n * 7919u + pl_layer * 104729u;
    for (k = 0; k < n; k++) sig = (sig ^ str_hash(k, nm[k])) * 16777619u;
    {   /* (beta29) while a knob turns, what it does; on a kit, while a key is held, the sound it plays */
        uint32_t c;
        help = 0;
        for (c = 0; c < 4u && !pl_layer && ui.menu != 1 && !(ui_help_off & 1u); c++)
            if (pl_card[c].hot && pl_card[c].h) help = pl_card[c].h;
        if (!help && !pl_layer && drum_track(TSEL) && !song.grid)
            for (c = 0; c < 27u && !help; c++)
                if (((fm1_in.notes & ~kb_layer) >> c & 1u) && kb_trk[c] == song.sel && kb_note[c] != KB_SILENT)
                    help = drum_lane_name(TSEL, drum_note_lane(TSEL, kb_note[c]));
        if (help) sig = str_hash(sig + 0x5Bu, help);
    }
    if (!ui.force && sig == drawn) return;
    drawn = sig;
    {   /* (beta49, the owner: "B4 ... lo de arriba que ocupe toda la pantalla, sigo viendo vacios") one row of flat blocks,
         * edge to edge, 1 px of black between them: the track's square, a block a tab (the open one cream and wider, its
         * page after it), the tempo (cream playing, red recording); a knob turning or a message: the middle in its ink,
         * the words; no tabs (HOME, a layer): the room's or the sound's name */
        uint16_t dk = ux_mix(T_BG, T_TEXT, 16), dt = ux_mix(T_BG, T_TEXT, 72), cc = tc == T_BG ? T_TEXT : tc, tb;
        int32_t x0 = PL_TOP_H, x1 = 240 - 37, w = x1 - x0, hc = (PL_TOP_H - 1) / 2;
        char d[2] = {(char)('1' + song.sel % NTRK), 0}, b[44];
        const char *msg = ui.msg_t ? ui.msg : help;
        uint16_t mc = pc;
        uint32_t c;
        for (c = 0; c < 4u && !ui.msg_t; c++)
            if (pl_card[c].hot && help == pl_card[c].h) mc = room_k[c] == T_BG ? pc : room_k[c];
        (void)mid;
        cv_begin(240, PL_TOP_H, RM_BLACK);
        pl_sq(0, 0, PL_TOP_H - 1, PL_TOP_H - 1, cc);      /* the track */
        pl_text_f((PL_TOP_H - 1) / 2, hc, &AF_M, d, pl_ink(cc), cc);
        tb = song.rec ? RM_RED : song.playing ? RM_CREAM : dk;   /* the tempo */
        pl_sq(x1 + 1, 0, 240 - x1 - 1, PL_TOP_H - 1, tb);
        pl_text_f(x1 + 1 + (240 - x1 - 1) / 2, hc, &AF_M, bpm, tb == dk ? T_TEXT : pl_ink(tb), tb);
        if (msg) {                                        /* what the knob does, or a message */
            const aafont_t *hf = text_w(&AF_M, msg) <= w - 8 ? &AF_M : &AF_S;
            pl_sq(x0, 0, w, PL_TOP_H - 1, mc);
            text_fit(b, sizeof b, msg, hf, w - 8);
            pl_text_f(x0 + w / 2, hc, hf, b, pl_ink(mc), mc);
        } else if (n) {                                   /* the tabs */
            int32_t u, x = x0, bw;
            if (n > 5u) { first = lv < 2u ? 0u : lv + 3u > n ? n - 5u : lv - 2u; n = 5u; }
            u = (int32_t)n * 10 + 7;                      /* (the open one 1.7 of the others) */
            for (k = 0; k < n; k++) {
                int on = first + k == lv;
                const char *s = nm[first + k];
                bw = k + 1u == n ? x1 - x : w * (on ? 17 : 10) / u;
                if (tab[first + k] && text_w(&AF_S, s) > bw - 4) s = tab[first + k];
                if (on) {
                    uint16_t bg = pc;
                    pl_sq(x + 1, 0, bw - 1, PL_TOP_H - 1, bg);
                    str_cpy(b, s, sizeof b);
                    if (cnt[first + k] > 1u && text_w(&AF_S, b) + 22 <= bw - 4) {   /* its page: DELAY 2/3 */
                        str_cat(b, " ", sizeof b);
                        fmt_cat(b, (int32_t)at + 1);
                        str_cat(b, "/", sizeof b);
                        fmt_cat(b, cnt[first + k]);
                    }
                    {
                        char f[24];
                        const aafont_t *ff = text_w(&AF_M, b) <= bw - 4 ? &AF_M : &AF_S;
                        text_fit(f, sizeof f, b, ff, bw - 4);
                        pl_text_f(x + 1 + (bw - 1) / 2, hc, ff, f, pl_ink(bg), bg);
                    }
                } else {
                    char f[16];
                    uint32_t q;
                    pl_sq(x + 1, 0, bw - 1, PL_TOP_H - 1, dk);
                    str_cpy(f, s, sizeof f);                /* (cut short, no dots: SP, SEN) */
                    for (q = str_len(f); q > 1u && text_w(&AF_S, f) > bw - 4; ) f[--q] = 0;
                    pl_text_f(x + 1 + (bw - 1) / 2, hc, &AF_S, f, dt, dk);
                }
                x += bw;
            }
        } else {                                          /* no tabs: the name, the sound lighter after it */
            int32_t e;
            const aafont_t *tf = text_w(&AF_M, ttl) <= w - 10 ? &AF_M : &AF_S;
            pl_sq(x0 + 1, 0, w - 1, PL_TOP_H - 1, dk);
            text_fit(b, sizeof b, ttl, tf, w - 10);
            e = cv_text_on(x0 + 6, tf == &AF_M ? PL_CAPY(M, hc) : PL_CAPY(S, hc), tf, b, T_TEXT, dk);
            if (sub[0] && x1 - (e + 6) > 24) {
                text_fit(b, sizeof b, sub, &AF_S, x1 - (e + 6) - 4);
                cv_text_on(e + 6, PL_CAPY(S, hc), &AF_S, b, dt, dk);
            }
        }
    }
    cv_blit(0, 0);
}

/* ---------------------------------------------------------------- the rooms' objects --- */
static uint32_t pl_mid_sig;
static uint32_t pl_mid_kind;
enum { PM_NONE, PM_HOME, PM_SAMPLE, PM_GRAIN, PM_ENV, PM_LFO, PM_FX, PM_STEP, PM_MIX, PM_ROWS, PM_TEMPO, PM_LIB, PM_PARTS,
       PM_USER, PM_PRESETS, PM_SCALE, PM_HARM, PM_SCENE, PM_RING, PM_NOTE, PM_MSEQ, PM_GEN, PM_KIT, PM_REC,
       PM_ECHO, PM_SPACE, PM_DIST, PM_CHOR, PM_MST, PM_EQ, PM_TAPE, PM_SCULPT, PM_MORPH, PM_DSND, PM_TRIM, PM_PUNCH, PM_MO, PM_RS,
       PM_SLCR, PM_ARP, PM_ENG, PM_LIFE, PM_MAC, PM_GATE };
static uint32_t pl_kind(void)
{
    const page_t *pg = cur_page();
    if (pl_home_tracks()) return PM_HOME;
    if (ui.home && !ui.hlv && !ui.menu && !pl_layer) return ui.hset[0] == 1u ? PM_LIFE : PM_MAC;   /* (beta61) */
    if (ui.home && ui.hlv && !ui.menu && !pl_layer) {  /* (beta60) HOME TRACK: the track's sound, its engine's figure */
        const engine_t *e = trk_engp(TSEL);
        return e == &ENG_SAMPLE ? PM_SAMPLE : e == &ENG_GRAIN ? PM_GRAIN : e == &ENG_DRUM ? PM_KIT : PM_ENG;
    }
    if (pg->fam == FAM_EDIT && str_eq(pg->title, "EDIT 1")) {
        const engine_t *e = trk_engp(TSEL);
        if (e == &ENG_SAMPLE) return PM_SAMPLE;
        if (e == &ENG_GRAIN) return PM_GRAIN;
        if (e == &ENG_DRUM) return PM_KIT;              /* (beta18) */
    }
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_TM0)
        return PM_TRIM;                                 /* (beta42) */
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_PK0)
        return PM_PUNCH;
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_MO0)
        return PM_MO;                                   /* (beta44) */
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_RS0)
        return PM_RS;
    if (pg->fam == FAM_EDIT && pg->id[0] == ID_DL0)
        return PM_DSND;                                 /* (beta36) */
    if (pg->fam == FAM_EDIT && str_eq(pg->title, "EDIT 2") && trk_engp(TSEL) == &ENG_DRUM)
        return PM_MORPH;                                /* (beta30) */
    if (pg->fam == FAM_EDIT && str_eq(pg->title, "EDIT 4") && trk_engp(TSEL)->page_title[3] && str_eq(trk_engp(TSEL)->page_title[3], "REC"))
        return PM_REC;                                  /* (beta18) */
    switch (pg->graph) {
    case GR_ADSR: return pg->fam == FAM_ENV ? PM_ENV : PM_ROWS;
    case GR_LFO: return PM_LFO;
    case GR_FX: return PM_FX;
    case GR_ROLL: case GR_STEPS: case GR_COMP: case GR_MOTION: case GR_EVENTS:
        return drum_track(TSEL) ? PM_STEP : PM_NOTE;   /* ((beta34) a melodic track's STEP page too: the piano roll) */
    case GR_SCALE: return PM_SCALE;
    case GR_HARM: return PM_HARM;
    case GR_SCENE: return PM_SCENE;
    case GR_GEN: return PM_GEN;
    case GR_EUCLID: case GR_FUGUE: return PM_RING;
    case GR_MSEQ: return PM_MSEQ;
    case GR_SLCR: return PM_SLCR;                       /* (beta46) */
    case GR_SONG: return PM_PARTS;
    case GR_TRK: return PM_MIX;
    case GR_SLOTS: return save_level() == SV_PROJ ? PM_PARTS : PM_LIB;
    case GR_USER: return PM_USER;
    case GR_BROWSE: return PM_PRESETS;
    case GR_TOOLS: return PM_ROWS;
    case GR_ARP: return PM_ARP;                         /* (beta59) */
    case GR_NONE:
        if (pg->fam == FAM_ARP) return PM_ARP;
        if (str_eq(pg->title, "GLOBAL")) return PM_TEMPO;
        if (pg->fam == FAM_FX) {                        /* (beta20) the FX's objects */
            if (str_eq(pg->title, "DLY") || str_eq(pg->title, "DLY 2") || str_eq(pg->title, "DLY 3")) return PM_ECHO;
            if (str_eq(pg->title, "REVERB") || str_eq(pg->title, "REVERB 2")) return PM_SPACE;
            if (str_eq(pg->title, "DIST")) return PM_DIST;
            if (str_eq(pg->title, "CHORUS")) return PM_CHOR;
            if (str_eq(pg->title, "MASTER")) return PM_MST;
            if (str_eq(pg->title, "EQ")) return PM_EQ;
            if (str_eq(pg->title, "TAPE")) return PM_TAPE;
            if (str_eq(pg->title, "GATE")) return PM_GATE;   /* (beta62) */
            return PM_SCULPT;
        }
        return pg->fam == FAM_EDIT ? PM_SCULPT : PM_ROWS;
    default: return PM_ROWS;
    }
}
static int32_t pl_r(uint32_t c) { return pl_card[c & 3u].r < 0 ? 0 : pl_card[c & 3u].r; }   /* a card's 0..1000 */
static uint16_t pl_faint(int32_t pct) { return ux_mix(T_BG, T_TEXT, room_light() ? 22 + pct * 78 / 100 : pct); }   /* ((beta18) a light room: stronger) */
/* a ring of dashes round (cx, cy) (Q4): the one picked */
static void pl_dashes(int32_t cx, int32_t cy, int32_t r)
{
    int32_t a;
    for (a = 0; a < 65536; a += 65536 / 28)
        pl_disc(cx + og_cos((uint32_t)a) * r / 32768, cy + og_sin((uint32_t)a) * r / 32768, 22, T_TEXT, 256, 0);
}

/* ------------------------------------------------------------ motion (beta18) --- */
/* (docs/JIANT-EAR.es.md 0.27) The sound printed as it happens: each hit a burst of confetti (dots of the six inks,
 * overprinted; some of them pixels on a 3 px grid: the glitch), each grain a dot where it reads, each take a mosaic.
 * Every picture is a function of the animation's clock (ui.c anim_at): a burst is drawn from the time it began, nothing
 * is stepped, so any frame rate shows the same motion (and ANIM OFF / a heavy load: it stands still). What began it:
 * HOME a track's loudness jumping (mod.c track_env), DRUM-S a lane's hit and SAMPLER a note (their voices' age, eng_*.c),
 * GRAIN its grains themselves (eng_grain.c ear_gr), REC the take (smp_rec.c srec_lv) */
#define PL_LIFE 800u                                    /* a burst's life (ms) */
static uint32_t pl_hash(uint32_t a) { a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; a *= 0x846CA68Bu; return a ^ (a >> 16); }
static uint16_t pl_conf(uint32_t k)                     /* the confetti's seven: the six inks and paper */
{
    static const uint16_t C[6] = {RM_RED, RM_YEL, RM_PINK, RM_GREEN, RM_SKY, RM_COBALT};
    return k % 7u < 6u ? C[k % 7u] : room_light() ? RM_BLACK : RM_CREAM;
}
/* a square, px (the glitch's pixels, its blocks) */
static __attribute__((noinline)) void pl_sq(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t i, j;
    for (j = y < -cv_oy ? -cv_oy : y; j < y + h && j + cv_oy < (int32_t)cv_h; j++)
        for (i = x < 0 ? 0 : x; i < x + w && i < (int32_t)cv_w; i++)
            og_plot(i, j, c, 256);
}
/* (beta49) a picture's ground: the whole middle, whatever the offset its picture is drawn at (PL_MID_PAD); _h: down to
 * row h of the picture */
static void pl_ground_h(int32_t h, uint16_t c)
{
    int32_t oy = cv_oy;
    cv_oy = 0;
    pl_sq(0, 0, 240, h + oy, c);
    cv_oy = oy;
}
static void pl_ground(uint16_t c) { pl_ground_h((int32_t)cv_h, c); }
/* a burst t ms old from (cx, cy) px: n dots out every way, slowing, falling a little, shrinking; a third in c, the rest
 * the confetti's; pw how far (16: 20 .. 70 px); px: one in three a pixel square on the 3 px grid (the glitch) */
static __attribute__((noinline)) void pl_burst(int32_t cx, int32_t cy, uint32_t t, uint32_t s, uint32_t n, uint16_t c, int32_t pw, int px)
{
    uint32_t i, u = t * 256u / PL_LIFE, e = 256u - (256u - u) * (256u - u) / 256u;
    if (t >= PL_LIFE)
        return;
    for (i = 0; i < n; i++) {
        uint32_t h = pl_hash(s * 977u + i * 7919u);
        int32_t d = (20 + (int32_t)(h >> 9 & 63u) * 50 / 63) * pw * (int32_t)e / 4096;   /* (px) */
        int32_t x = PL_Q(cx) + og_cos(h & 0xFFFFu) * d / 2048, y = PL_Q(cy) + og_sin(h & 0xFFFFu) * d / 2048;
        int32_t r = (24 + (int32_t)(h >> 15 & 31u) * 2) * (int32_t)(256u - u) / 256;
        uint16_t k = (h >> 20) % 3u == 0u ? c : pl_conf(h >> 22);
        y += (int32_t)(u * u) * 10 / 256;               /* (Q4: ~10 px fallen by its end) */
        if (px && (h >> 28) % 3u == 0u) {
            int32_t q = (r >> 4) + 2;
            pl_sq((x >> 4) / 3 * 3, (y >> 4) / 3 * 3, q, q, k);
        } else if (r > 4)
            pl_disc(x, y, r, k, 256, 3);
    }
}
/* what began the bursts, looked at each frame (play_mid) */
static uint32_t pl_th[NTRK];                            /* a track's last hit (anim_at, ms; 0 none) */
static int16_t pl_te[NTRK];                             /* .. its loudness the frame before */
static uint32_t pl_lh[8];                               /* the track picked: its lanes' (DRUM-S) or voices' (SAMPLER) last hit */
static uint8_t pl_lt = 0xFF;                            /* .. which track that is */
static uint8_t pl_rst;                                  /* the recorder's state the frame before .. */
static uint32_t pl_rdone;                               /* .. and when its take came in (the mosaic scattered) */
static int pl_alive(uint32_t at) { return at && anim_at - at < PL_LIFE; }
static void pl_listen(void)
{
    uint32_t k, sel = song.sel % NTRK;
    const track_t *t = &trk[sel];
    ui_fol = pl_home_tracks() && song.playing ? 0x3Fu : 0u;   /* (HOME: every track's loudness followed, mod.c) */
    ui_fol |= (uint8_t)(1u << sel);                    /* (beta40, 41: the pictures breathe with the track picked) */
    for (k = 0; k < NTRK; k++) {                        /* a track's loudness jumping: a hit */
        int32_t e = track_env[k], p = pl_te[k];
        if (e > p + 900 + p / 3 && e > 2500 && anim_at - pl_th[k] > 90u)
            pl_th[k] = anim_at | 1u;
        pl_te[k] = (int16_t)e;
    }
    if (pl_lt != sel) {
        memset(pl_lh, 0, sizeof pl_lh);
        pl_lt = (uint8_t)sel;
    }
    if (t->engine == ENGI_DRUM || t->engine == ENGI_SAMPLE)
        for (k = 0; k < NVOICE; k++) {
            const voice_t *v = &t->v[k];
            const ear_v_t *ev = EV(t, v);
            uint32_t at, j;
            if (!v->active || ev->age >= 0xFFFFu)
                continue;
            at = (anim_at - (uint32_t)ev->age / 44u) | 1u;
            j = t->engine == ENGI_DRUM ? ev->lane & 7u : k & 7u;
            if ((int32_t)(at - pl_lh[j]) > 40)
                pl_lh[j] = at;
        }
    if (pl_rst == RQ_REC && srec.st != RQ_REC)
        pl_rdone = anim_at | 1u;
    pl_rst = srec.st;
}
static uint32_t pl_motion(void)                         /* something moving: drawn again each tick */
{
    uint32_t k, m = (uint32_t)pl_alive(pl_rdone);
    for (k = 0; k < NTRK; k++) m |= (uint32_t)pl_alive(pl_th[k]);
    for (k = 0; k < 8u; k++) m |= (uint32_t)pl_alive(pl_lh[k]);
    return m;
}

/* the loudness of each n-th of slot s (the blocks' heads) into pk; the loudest (1 at least) */
static __attribute__((noinline)) int32_t pl_peaks(const smp_t *s, int32_t *pk, uint32_t n)
{
    uint32_t nb = s && s->fr ? s->fr / SMP_BLK : 0u, i;
    int32_t mx = 1;
    for (i = 0; i < n; i++) {
        uint32_t a = nb * i / n, e = nb * (i + 1u) / n, j;
        int32_t m = 0;
        for (j = a; j < e; j++) {
            int32_t v = s->fmt == SMP_ULAW ? EAR_ULAW[s->d[j * SMP_BLK]] : (int16_t)(s->d[j * SMP_BB] | s->d[j * SMP_BB + 1u] << 8);
            if (v < 0) v = -v;
            if (v > m) m = v;
        }
        pk[i] = m;
        if (m > mx) mx = m;
    }
    return mx;
}
/* ------------------------------------------------------- flow (beta37) --- */
/* (docs/JIANT-EAR.es.md 0.46; the owner: "animaciones de gusanillo de colores, pelotitas que rebotan, masas que se mueven,
 * todo con un flow mas motion graphics", and the references sent with it: thick threads of colour, slinkies, loops, beads
 * running along lines) The sample pictures move all the time, as functions of the animation's clock (anim_at): SAMPLER
 * the sample as a spring of colour, as tall as the sound is loud, a ball running along it where each voice reads;
 * GRAIN threads hanging from where each grain reads up to a moving mass of inks; DRUM-S balls that jump off a thread */
static uint16_t fl_grad(uint32_t u)                     /* the six inks round a wheel: u / 256 one of them, between them mixed */
{
    static const uint16_t C[6] = {RM_RED, RM_YEL, RM_GREEN, RM_SKY, RM_COBALT, RM_PINK};
    uint32_t i = u >> 8;
    return ux_mix(C[i % 6u], C[(i + 1u) % 6u], (int32_t)(u & 255u) * 100 / 256);
}
static int16_t fl_pk[108];                              /* the spring's loudness, 108 columns (0 .. 256) */
static void fl_peaks(const smp_t *s, uint32_t n)
{
    int32_t pk[108], mx = pl_peaks(s, pk, n);
    uint32_t i;
    for (i = 0; i < n; i++)
        fl_pk[i] = (int16_t)pl_isqrt((uint32_t)(pk[i] * 65536 / mx));   /* (the square root: the quiet parts seen) */
}
/* a ball's hop t ms after it was thrown up h px: three bounces, each 0.6 as long and 0.36 as high; its height (Q4) and
 * *sq how squashed (0 .. 128: at the floor, as hard as it came down) */
static int32_t fl_hop(uint32_t t, int32_t h, int32_t *sq)
{
    uint32_t p = 300u + (uint32_t)h * 4u, i;
    *sq = 0;
    for (i = 0; i < 3u; i++, h = h * 36 / 100, p = p * 6u / 10u) {
        if (t < p) {
            int32_t u = (int32_t)(t * 256u / p), d = (int32_t)(t < p - t ? t : p - t);
            if (d < 40)
                *sq = (40 - d) * (h > 40 ? 40 : h) * 128 / 1600;
            return h * 64 * u * (256 - u) / 65536;
        }
        t -= p;
    }
    return 0;
}
/* (beta38; the owner: "que no coma cpu, que sea un resorte como el de la referencia que se mueva") one loop of the
 * spring: the ring between two ellipses round (cx, cy), rx ry its half axes and th its thickness (Q4), leaning sh / 256 px
 * a px down; drawn a row at a time (a square root a row, two spans of plain pixels, their ends antialiased): cheap */
static void fl_span(int32_t a, int32_t b, int32_t y, uint16_t c)   /* (a .. b Q4 along row y) */
{
    int32_t x0, x1, x;
    if (a < 0) a = 0;
    if (b > (int32_t)cv_w * 16 - 1) b = (int32_t)cv_w * 16 - 1;
    if (b <= a) return;
    x0 = a >> 4;
    x1 = b >> 4;
    if (x0 == x1) { og_plot(x0, y, c, (b - a) * 16); return; }
    og_plot(x0, y, c, (16 - (a & 15)) * 16);
    for (x = x0 + 1; x < x1; x++) og_plot(x, y, c, 256);
    og_plot(x1, y, c, (b & 15) * 16);
}
/* (beta40; the owner: "que el resorte se expanda cuando suena, y no tenga tanta deformacion y movimiento, tampoco
 * sombras, quiero que todo sea plano y con colores fuertes ... encarar la ui como figuras grandes, cambios de color de
 * pantalla, animaciones mas macro, superposiciones grandes; todo mas grande, que la pantalla entera sea lo que genera
 * variaciones") The sample pictures as big flat shapes in strong inks: each new note the whole picture changes colour
 * (a scene), a giant disc behind breathes with the sound, the spring over it stretches out and grows when it sounds */
static const uint16_t FL_INK[6] = {RM_RED, RM_YEL, RM_PINK, RM_GREEN, RM_SKY, RM_COBALT};
static uint16_t fl_ink(uint32_t i) { return FL_INK[i % 6u]; }
/* a solid ellipse (Q4), a row at a time */
static void fl_blob(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)
{
    int32_t y, y0 = (cy - ry) >> 4, y1 = (cy + ry) >> 4;
    if (ry < 16 || rx < 16) return;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    for (y = y0; y <= y1; y++) {
        int32_t dy = y * 16 + 8 - cy, f, w;
        if (dy <= -ry || dy >= ry) continue;
        f = dy * 256 / ry;
        w = rx * (int32_t)pl_isqrt((uint32_t)(65536 - f * f)) / 256;
        fl_span(cx - w, cx + w, y, c);
    }
}
/* (beta48; a viewer: "careful with the blue / red flashes and epilepsy triggers") the picture's ground changes colour at
 * most three times a second, whatever the music does (WCAG 2.3.1: no more than three flashes in any one second).
 * MENU > DISPLAY > FLASH: SOFT (factory: each change fades in over ~100 ms), ON (the limit, no fade), OFF (the ground
 * stays put: only the shapes on it move) */
#define FL_GAP 334u                                     /* ms between two changes of the ground, at least */
#define FL_FADE 100u                                    /* SOFT: the new ground fading in */
static uint32_t fl_mode(void) { uint32_t m = (ui_help_off >> 3) & 3u; return m > 2u ? 0u : m; }   /* 0 SOFT, 1 OFF, 2 ON */
static uint32_t fl_sc, fl_sat, fl_cht;                  /* the scene: one more at a new note (at: its time), at most 3 a
                                                         * second (fl_cht: when it last moved); OFF: none */
static uint32_t fl_scene(uint32_t at)
{
    if (at && at != fl_sat) {
        fl_sat = at;
        if (fl_mode() != 1u && anim_at - fl_cht >= FL_GAP) { fl_sc++; fl_cht = anim_at; }
    }
    return fl_sc;
}
static int32_t fl_fade(uint32_t since)                  /* SOFT: how far in the new ground is, 0 .. 100 */
{
    uint32_t e = anim_at - since;
    return fl_mode() || e >= FL_FADE ? 100 : (int32_t)(e * 100u / FL_FADE);
}
static uint16_t fl_sink(uint32_t i)                     /* a scene's ink (i: the scene, plus a step): faded in from the last */
{
    int32_t p = fl_fade(fl_cht);
    return p >= 100 ? FL_INK[i % 6u] : ux_mix(FL_INK[(i + 5u) % 6u], FL_INK[i % 6u], p);
}
static uint32_t fl_hv = 8u, fl_hp = 8u, fl_ht;          /* a held pick (the kit's last lane, the stutter's step; 8 none):
                                                         * the same limit; fl_hp the one before */
static uint32_t fl_hold(uint32_t want)
{
    if (want != fl_hv && anim_at - fl_ht >= FL_GAP) { fl_hp = fl_hv; fl_hv = want; fl_ht = anim_at; }
    return fl_hv;
}
static uint16_t fl_hmix(uint16_t now, uint16_t was) { int32_t p = fl_fade(fl_ht); return p >= 100 ? now : ux_mix(was, now, p); }
static int32_t pl_env(uint32_t k) { int32_t e = track_env[k % NTRK] * 1000 / 9000; return e > 1000 ? 1000 : e; }
static int32_t fl_e;                                    /* the loudness, smoothed: quick up, slower down (0 .. 1000) */
static int32_t fl_env(uint32_t ti)
{
    int32_t t = track_env[ti % NTRK] * 1000 / 9000;
    if (t > 1000) t = 1000;
    fl_e += (t - fl_e) / (t > fl_e ? 2 : 5);
    return fl_e;
}
/* (beta61, the owner: "home lo llevaria mas al estilo de kit") HOME: the six tracks as big balls in a row, each its colour,
 * as big as its level (muted: small and faint); a track's hit throws its ball up, bouncing down (as KIT's); the ground
 * the colour of the track hit last (at most 3 times a second; FLASH OFF: it stays); the one picked ringed; the sound's
 * name large, its engine after */
static void pm_home(void)
{
    uint32_t k, sel = song.sel % NTRK, last = NTRK, lt = 0;
    uint16_t bg, ink;
    char nm[20];
    for (k = 0; k < NTRK; k++)
        if (pl_th[k] && !trk[k].p[P_MUTE] && (last == NTRK || (int32_t)(pl_th[k] - lt) > 0)) { last = k; lt = pl_th[k]; }
    {
        uint32_t h = fl_mode() == 1u ? 8u : fl_hold(last < NTRK ? last : 8u), p = fl_mode() == 1u ? 8u : fl_hp;
        bg = fl_hmix(h < NTRK ? TRK_COL[h] : T_BG, p < NTRK ? TRK_COL[p] : T_BG);
    }
    ink = pl_ink(bg);
    pl_ground(bg);
    for (k = 0; k < NTRK; k++) {
        int32_t sq = 0, hy = 0, mu = trk[k].p[P_MUTE] != 0, r = PL_Q(mu ? 9 : 12 + (int32_t)trk_level(k) * 9 / 127), rx, ry, x = 22 + 39 * (int32_t)k, y;
        uint16_t c = mu ? ux_mix(bg, ink, 25) : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        if (!mu && pl_th[k] && anim_at - pl_th[k] < 2200u) hy = fl_hop(anim_at - pl_th[k], 48, &sq);
        if (c == bg) c = ink;
        rx = r + r * sq / 256;
        ry = r - r * sq / 256;
        y = PL_Q(108) - ry - hy;
        if (k == sel) pl_ring(PL_Q(x), y, rx + PL_Q(5), 28, ink, 256);
        fl_blob(PL_Q(x), y, rx, ry, c);
        pl_text_c(x, y >> 4, &AF_S, 0, d, pl_ink(c), c);
    }
    pl_sq(0, 109, 240, 2, ux_mix(bg, ink, 30));
    sound_name(&trk[sel], nm);
    if (!nm[0]) str_cpy(nm, trk_engp(&trk[sel])->name, sizeof nm);
    text_fit(nm, sizeof nm, nm, &AF_L, 140);
    {
        int32_t e = cv_text_on(10, PL_CAPY(L, 11), &AF_L, nm, ink, bg);
        cv_text_on(e + 8, PL_CAPY(L, 11) + AF_L_CAP_Y + AF_L_CAP_H - AF_M_CAP_H - AF_M_CAP_Y, &AF_M, trk_engp(&trk[sel])->name,
                   ux_mix(bg, ink, 60), bg);
    }
}
/* (beta61, the owner: "los resortes de sampler mas resorte") a coil from xa to xb round yc: n turns, each ry[i] tall (Q4)
 * in col[i]; the strand behind thin and dark, the one in front thick, leaning from one turn to the next */
static void pl_coil(int32_t xa, int32_t xb, int32_t yc, uint32_t n, const int32_t *ry, const uint16_t *col, int32_t th, uint16_t bg)
{
    uint32_t i, j, pass;
    int32_t pitch = (xb - xa) * 16 / (int32_t)(n ? n : 1u);
    pl_sm = 0;
    for (pass = 0; pass < 2u; pass++)
        for (i = 0; i < n; i++) {
            int32_t x0 = PL_Q(xa) + pitch * (int32_t)i, px = 0, py = 0;
            for (j = 0; j <= 12u; j++) {
                uint32_t a = j * 65536u / 12u;
                int32_t x = x0 + pitch * (int32_t)j / 12 + pitch * 2 / 5 * og_sin(a & 0xFFFFu) / 32768, y = PL_Q(yc) - ry[i] * og_cos(a & 0xFFFFu) / 32768;
                int front = j > 0u && j <= 6u;          /* (going down: in front) */
                if (j && front == (pass == 1u))
                    pl_seg(px, py, x, y, front ? th : th * 2 / 3, front ? col[i] : ux_mix(RM_BLACK, col[i], 50));
                px = x; py = y;
            }
        }
}
/* the spring: n turns from cx - half to cx + half px round the line yc; each as tall as the sample is loud there (fl_pk,
 * np columns) up to am px; lo .. hi (0 .. 1000 of the sample) in the scene's inks, blocks of five turns each, the rest
 * the ground's ink; round a voice (bx, 0 .. 1000) the turns grow */
static void fl_spring(int32_t cx, int32_t half, int32_t yc, int32_t am, uint32_t np, uint32_t n, int32_t lo, int32_t hi,
                      const int32_t *bx, uint32_t nb, int32_t th, uint32_t s, uint16_t bg)
{
    static const uint8_t R[4] = {1, 3, 4, 5};
    int32_t ry[32];
    uint16_t col[32];
    uint32_t i, j;
    if (n > 32u) n = 32u;
    for (i = 0; i < n; i++) {
        int32_t f = (int32_t)(i * 1000u / (n - 1u)), col_i = f * (int32_t)np / 1001, pk, op = 0;
        int32_t in = f >= lo && f <= hi;
        for (j = 0; j < nb; j++) {
            int32_t d = f - bx[j];
            d = d < 0 ? -d : d;
            if (d < 90 && (90 - d) * 3 > op) op = (90 - d) * 3;   /* (0 .. 270) */
        }
        pk = (fl_pk[col_i > 0 ? col_i - 1 : 0] + 2 * fl_pk[col_i] + fl_pk[col_i + 1 < (int32_t)np ? col_i + 1 : col_i]) / 4;
        ry[i] = PL_Q(8) + pk * am * 16 / 256 * (in ? 100 : 50) / 100;
        ry[i] += ry[i] * op / 400;
        col[i] = in ? fl_sink(s + R[(i / 5u) % 4u]) : ux_mix(bg, pl_ink(bg), 40);
    }
    pl_coil(cx - half, cx + half, yc, n, ry, col, th / 3, bg);
}
/* a row of beads along y from xa to xb (px), running: way 1 rightwards, -1 left, 2 there and back; the head an arrow */
static void fl_beads(int32_t xa, int32_t xb, int32_t y, int way, uint16_t c)
{
    int32_t i, w = xb - xa, ph = (int32_t)(anim_at / 12u % 12u);
    if (w < 12) w = 12;
    pl_sq(xa, y, w, 1, pl_faint(30));
    if (way == 2) {                                    /* (PING: a ball there and back on the line) */
        int32_t u = (int32_t)(anim_at % 1600u), x = xa + w * (u < 800 ? u : 1600 - u) / 800;
        pl_disc(PL_Q(x), PL_Q(y) + 8, PL_Q(4), c, 256, 0);
        return;
    }
    for (i = 0; i < w; i += 12) {
        int32_t x = way > 0 ? xa + i + ph : xb - i - ph;
        if (x >= xa && x <= xa + w)
            pl_disc(PL_Q(x), PL_Q(y) + 8, 28, c, 256, 0);
    }
    {
        int32_t hx = way > 0 ? xa + w + 2 : xa - 2, d = way > 0 ? 1 : -1;
        int16_t q[6] = {(int16_t)PL_Q(hx + 6 * d), (int16_t)(PL_Q(y) + 8), (int16_t)PL_Q(hx - 2 * d), (int16_t)PL_Q(y - 6),
                        (int16_t)PL_Q(hx - 2 * d), (int16_t)PL_Q(y + 7)};
        pl_poly(q, 3, c, 256);
    }
}
/* EDIT SAMPLER (beta40): the picture one strong ink, another each new note; a giant disc of a second ink behind,
 * breathing with the sound; over it the sample as a flat spring, its rings as tall as the sample is loud, gathered in
 * the middle when silent and stretched out across the screen, taller, as it sounds; START and the end two posts; each
 * voice a ball on the spring where it reads, the rings growing round it; under it MODE as beads running its way */
static void pm_sample(void)
{
    const track_t *t = TSEL;
    uint32_t slot = (uint32_t)clamp(t->p[P_E0], 0, 15), mode = (uint32_t)clamp(t->p[P_E3], 0, 5), k, nb = 0, last = 0, s;
    uint32_t ti = (uint32_t)(t - trk) % NTRK;
    const smp_t *sm = smp_get(slot);
    int32_t st = t->p[P_E1], ln = t->p[P_E2], lo, hi, bx[NVOICE], ex = fl_env(ti), half, am;
    uint16_t bg, ink;
    char b[24];
    const aafont_t *f;
    static const char *const MN[6] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE"};
    lo = st * 1000 / 128;
    hi = lo + (ln + 1) * (1000 - lo) / 128;
    if (sm && sm->fr) {
        fl_peaks(sm, 32);
        for (k = 0; k < NVOICE && t->engine == ENGI_SAMPLE; k++) {   /* where each voice reads */
            const voice_t *v = &t->v[k];
            const ear_v_t *ev = EV(t, v);
            if ((int32_t)(pl_lh[k & 7u] - last) > 0) last = pl_lh[k & 7u];
            if (!v->active || ev->done || ev->slot[0] != slot)
                continue;
            bx[nb++] = (int32_t)((ev->pos[0] >> 16) % sm->fr * 1000u / sm->fr);
        }
    } else
        memset(fl_pk, 0, sizeof fl_pk);
    s = fl_scene(last);
    bg = fl_sink(s);
    ink = pl_ink(bg);
    pl_ground(bg);
    fl_blob(PL_Q(120), PL_Q(62), PL_Q(34 + ex * 70 / 1000), PL_Q(34 + ex * 70 / 1000), fl_sink(s + 2u));
    half = 62 + ex * 50 / 1000;                         /* (silent: gathered; sounding: across the screen) */
    if (last && anim_at - last < 900u)                  /* (beta61: a hit sets it springing, dying out) */
        half += 14 * og_sin(((anim_at - last) * 90u) & 0xFFFFu) / 32768 * (int32_t)(900u - (anim_at - last)) / 900;
    am = 12 + ex * 22 / 1000;
    for (k = 0; k < 2u; k++) {                          /* START and the end: posts */
        int32_t x = 120 - half + 2 * half * (k ? hi : lo) / 1000;
        pl_sq(x - 1, 62 - am - 14, 3, 2 * am + 28, ink);
        pl_disc(PL_Q(x) + 8, PL_Q(62 - am - 14), PL_Q(pl_card[1u + k].hot ? 6 : 4), ink, 256, 0);
    }
    fl_spring(120, half, 62, am, 32, 11, lo, hi, bx, nb, 72, s, bg);
    if (mode == 5u) {                                   /* SLICE: the cuts */
        int32_t ns = ear_x(t, SAMPLE_X, 1), i;
        for (i = 1; i < ns && ns > 1; i++)
            pl_sq(120 - half + 2 * half * (lo + (hi - lo) * i / ns) / 1000, 62 - am - 6, 2, 2 * am + 12, ink);
    }
    for (k = 0; k < nb; k++) {                          /* the voices: balls */
        int32_t x = 120 - half + 2 * half * bx[k] / 1000;
        pl_disc(PL_Q(x), PL_Q(62), PL_Q(10), ink, 256, 0);
        pl_disc(PL_Q(x), PL_Q(62), PL_Q(6), bg, 256, 0);
    }
    fl_beads(120 - half + 2 * half * lo / 1000, 120 - half + 2 * half * hi / 1000, 110, mode == 4u ? -1 : mode == 3u ? 2 : 1, ink);
    if (mode == 2u)                                     /* LOOP: the way back round, a ring */
        pl_ring(PL_Q(120 - half + 2 * half * lo / 1000) - 112, PL_Q(110) + 8, 64, 20, ink, 256);
    str_cpy(b, sm && sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);    /* the slot's name, large */
    f = pl_face(b, 120);
    {
        int32_t e = cv_text_on(10, f == &AF_L ? PL_CAPY(L, 11) : PL_CAPY(M, 11), f, b, ink, bg);
        char d[12] = "";
        fmt_cat(d, (int32_t)slot + 1);
        if (sm && sm->fr) { str_cat(d, " \xB7 ", sizeof d); fmt_cat(d, (int32_t)(44 >> sm->sh)); str_cat(d, "K", sizeof d); }
        cv_text_on(e + 6, PL_CAPY(S, 13), &AF_S, d, ink, bg);
    }
    {   /* MODE: a pill on the right */
        int32_t w = text_w(&AF_M, MN[mode]) + 16;
        pl_pill(232 - w, 2, w, 18, ink, bg);
        pl_text_f(232 - w / 2, 11, &AF_M, MN[mode], bg, ink);
    }
}
static int trk_any_voice(const track_t *t) { uint32_t k; for (k = 0; k < NVOICE; k++) if (t->v[k].active) return 1; return 0; }
static void fl_wave(const int16_t *lv, uint32_t n, int32_t x0, int32_t x1, int32_t yc, int32_t am, uint32_t lo, uint32_t hi,
                    uint32_t upto, uint16_t c, uint16_t o);
static uint32_t ear_target(const track_t *t);           /* (smp_bank.c) */
/* (beta51) the night's inks: flat, on black */
#define PL_ORANGE 0xFC43u                               /* #ff8a1f */
static const uint16_t PL_NI[8] = {RM_RED, RM_YEL, RM_PINK, RM_GREEN, RM_SKY, RM_LILAC, PL_ORANGE, RM_CREAM};
#define PL_YT (-(int32_t)PL_MID_PAD)                    /* (a picture's top and bottom rows, its 120-row frame centred) */
#define PL_YB ((int32_t)PL_MID_H - (int32_t)PL_MID_PAD)
/* EDIT GRAIN (beta42, the owner: "grain y sampler son practicamente iguales, deberian ser diferentes"): not a spring but
 * a cloud: the sample a strip of bars along the bottom (POS .. REGION in the ink, the rest dim), each grain a big disc
 * rising off it from where it reads as it lives, as big as its window is open and as SIZE (another ink backwards, one
 * faster); idle, three discs breathing over the region; each new note the screen another ink (beta54: back, the owner
 * prefers the balls to beta51's forest of fireflies) */
static void pm_grain(void)
{
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, k, j, s, nb = 0;
    int32_t pos = clamp(t->p[P_E1], 0, 127), size = clamp(t->p[P_E2], 0, 127);
    int32_t lo = pos * 1000 / 128, hi = lo + ear_x(t, GRAIN_X, 2) * (1000 - lo) / 127 + 20;
    const smp_t *sm = smp_get(grain_slot(t) < SMP_N ? grain_slot(t) : 0u);
    uint16_t bg, ink;
    if (hi > 1000) hi = 1000;
    if (sm && sm->fr && grain_slot(t) < SMP_N) fl_peaks(sm, 72);
    else memset(fl_pk, 0, sizeof fl_pk);
    s = fl_scene(pl_th[ti]) + 3u;
    bg = fl_sink(s);
    ink = pl_ink(bg);
    pl_ground(bg);
    for (k = 0; k < GR_NV && t->engine == ENGI_GRAIN; k++) {
        const voice_t *v = &t->v[k];
        const ear_v_t *ev = EV(t, v);
        uint32_t fr, w, lw = 0xFFFFFFFFu;
        const smp_t *gs;
        if (!v->active)
            continue;
        gs = gr_smp(ev->slot[0]);
        fr = gs ? gs->fr : 0u;
        if (!fr)
            continue;
        w = smp_live_w() % fr;
        for (j = 0; j < GR_N; j++) {
            const grain_t *g = &ear_gr[ti][k][j];
            uint32_t a = (uint32_t)(g->inc < 0 ? -g->inc : g->inc);
            if (g->on && a < lw) lw = a;
        }
        for (j = 0; j < GR_N; j++) {
            const grain_t *g = &ear_gr[ti][k][j];
            uint32_t f = (g->pos >> 16) % fr, inc = (uint32_t)(g->inc < 0 ? -g->inc : g->inc);
            int32_t a = g->len ? (int32_t)((uint32_t)g->age * 256u / g->len) : 0, fx, x, r;
            if (!g->on)
                continue;
            if (a > 256) a = 256;
            nb++;
            fx = ev->slot[0] >= SMP_LIVE ? 1000 - (int32_t)(((w + fr - f) % fr) * 1000u / fr) : (int32_t)(f * 1000u / fr);
            x = 12 + 216 * fx / 1000 + g->pan / 3;
            r = (a < 128 ? a : 256 - a) * PL_Q(10 + size * 30 / 127) / 128 + PL_Q(4);
            fl_blob(PL_Q(x), PL_Q(84 - a * 66 / 256), r, r, g->inc < 0 ? fl_sink(s + 5u) : inc > lw + lw / 2u ? fl_sink(s + 1u) : fl_sink(s + 2u));
        }
    }
    if (!nb)                                            /* (idle: the region breathing) */
        for (k = 0; k < 3u; k++) {
            int32_t ph = (int32_t)((anim_at / 7u + k * 340u) % 1000u), r = 14 + (ph < 500 ? ph : 1000 - ph) * 26 / 500;
            fl_blob(PL_Q(12 + 216 * (lo + (hi - lo) * (int32_t)(1u + k * 2u) / 6) / 1000), PL_Q(70 - ph * 40 / 1000),
                    PL_Q(r), PL_Q(r), fl_sink(s + 1u + k));
        }
    fl_wave(fl_pk, 72, 12, 228, 104, 12, (uint32_t)(72 * lo / 1000), (uint32_t)(72 * hi / 1000 + 1), 72u, ink,
            ux_mix(bg, ink, 35));
}
/* a .. b over x0 .. x1, eased as the mock-up's curves */
static int32_t pl_ease(int32_t a, int32_t b, int32_t x, int32_t x0, int32_t x1)
{
    int32_t u;
    if (x1 <= x0) return b;
    u = (x - x0) * 32768 / (x1 - x0);
    u = (int32_t)(32768 - og_cos((uint32_t)u >> 1)) / 2;   /* (1 - cos(pi u)) / 2 */
    return a + (b - a) * u / 32768;
}
/* (beta51, the owner's mock "una sola forma") ENV: the envelope one flat shape filling the picture, each stretch the
 * colour of its knob: the attack cream, the decay yellow, the sustain pink, the release sky; a node at each corner
 * (the one turning bigger), the stretches named along the bottom */
static void pm_env(void)
{
    static const char N[4][4] = {"ATK", "DEC", "SUS", "REL"};
    int32_t base = PL_YB - 2, top = PL_YT + 8, x1 = 16 + pl_r(0) * 56 / 1000, x2 = x1 + 18 + pl_r(1) * 56 / 1000,
            ys = base - 4 - pl_r(2) * (base - top - 4) / 1000, x3 = 240 - (16 + pl_r(3) * 66 / 1000), xs[5], k;
    int16_t q[8];
    if (x3 < x2 + 8) x3 = x2 + 8;
    q[0] = 0; q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(x1); q[3] = (int16_t)PL_Q(top);
    q[4] = (int16_t)PL_Q(x1); q[5] = (int16_t)PL_Q(base);
    pl_poly(q, 3, RM_CREAM, 256);
    q[0] = (int16_t)PL_Q(x1); q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(x1); q[3] = (int16_t)PL_Q(top);
    q[4] = (int16_t)PL_Q(x2); q[5] = (int16_t)PL_Q(ys); q[6] = (int16_t)PL_Q(x2); q[7] = (int16_t)PL_Q(base);
    pl_poly(q, 4, RM_YEL, 256);
    pl_sq(x2, ys, x3 - x2, base - ys, RM_PINK);
    q[0] = (int16_t)PL_Q(x3); q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(x3); q[3] = (int16_t)PL_Q(ys);
    q[4] = (int16_t)PL_Q(240); q[5] = (int16_t)PL_Q(base);
    pl_poly(q, 3, RM_SKY, 256);
    xs[0] = 0; xs[1] = x1; xs[2] = x2; xs[3] = x3; xs[4] = 240;
    for (k = 0; k < 4; k++)
        if (xs[k + 1] - xs[k] >= text_w(&AF_M, N[k]) + 8)
            cv_text_on(xs[k] + (k ? 5 : 3), PL_CAPY(M, base - 12), &AF_M, N[k], RM_BLACK, pl_px(xs[k] + (k ? 5 : xs[1] - 4), base - 12));
    pl_disc(PL_Q(x1), PL_Q(top), PL_Q(pl_card[0].hot ? 7 : 4), RM_BLACK, 256, 0);
    pl_disc(PL_Q(x2), PL_Q(ys), PL_Q(pl_card[1].hot || pl_card[2].hot ? 7 : 4), RM_BLACK, 256, 0);
    pl_disc(PL_Q(x3), PL_Q(ys), PL_Q(pl_card[3].hot ? 7 : 4), RM_BLACK, 256, 0);
}
/* (beta54, the owner's mock "pelota en la onda"; the forest of beta51-53 dropped: "prefiero las pelotitas") LFO: the
 * wave a thick stroke of discs in yellow, pink and green, in runs that travel with it, filling the picture's height
 * (DEPTH how tall), a big cream ball riding it; where it goes in a pill */
static void pm_lfo(void)
{
    const track_t *t = TSEL;
    static const char DN[4][7] = {"PITCH", "FILTER", "SHAPE", "AMP"};
    static const uint8_t DP[4] = {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP};
    static const uint16_t TC[3] = {RM_YEL, RM_PINK, RM_GREEN};
    uint32_t span = 0xFFFFFFFFu / 160u, ph0 = t->lfo_ph - 150u * span, k;
    int32_t am = 66, x;
    for (k = 0; k < 4u; k++)
        if (str_eq(pl_card[k].l, "DEPTH") && pl_card[k].r >= 0) am = 16 + pl_card[k].r * 54 / 1000;
    pl_ground(RM_BLACK);
    for (x = -4; x <= 244; x += 8) {                    /* the stroke: discs, a colour a run of two or three */
        uint32_t ph = ph0 + (uint32_t)x * span;
        pl_disc(PL_Q(x), PL_Q(60) - lfo_wave((track_t *)t, ph) * am * 16 / 32768, PL_Q(11), TC[pl_hash(ph >> 27) % 3u], 256, 0);
    }
    pl_disc(PL_Q(150), PL_Q(60) - lfo_wave((track_t *)t, t->lfo_ph) * am * 16 / 32768, PL_Q(22), RM_CREAM, 256, 0);
    for (k = 0; k < 4u; k++)                            /* where it goes: the first destination it has */
        if (t->p[DP[k]]) {
            int32_t w = text_w(&AF_S, DN[k]) + 16;
            pl_pill(232 - w, PL_YT + 6, w, 18, RM_CREAM, pl_px(232 - w, PL_YT + 6));
            pl_text_f(232 - w / 2, PL_YT + 15, &AF_S, DN[k], RM_BLACK, RM_CREAM);
            break;
        }
}
/* (beta55, the owner: "sends puede mejorar") FX SENDS: four balls over the four knobs' columns, each its send's ink
 * and as big as its send, on the night; the track's sound falls into each as drops, as many and as fast as its send and
 * as loud as the track plays; behind each, faint, how big it can get; its name over it */
static void pm_fx(void)
{
    static const uint16_t C[4] = {RM_RED, RM_SKY, RM_LILAC, RM_GREEN};
    static const char N[4][7] = {"DIST", "DELAY", "SPACE", "CHORUS"};
    uint32_t i, k;
    int32_t ex = fl_env(song.sel % NTRK);
    pl_ground(RM_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = 30 + 60 * (int32_t)i, v = pl_r(i), r = 5 + v * 21 / 1000 + ex * v / 1000 * 4 / 1000, yb = 92, n = 2 + v / 90;
        pl_disc(PL_Q(x) + 8, PL_Q(yb), PL_Q(27), ux_mix(RM_BLACK, C[i], 22), 256, 0);   /* (how big it can get) */
        for (k = 0; k < (uint32_t)n && v; k++) {        /* the drops falling into it */
            int32_t y = PL_YT + 24 + (int32_t)((anim_at * (uint32_t)(4 + v / 50) / 100u + k * 211u) % (uint32_t)(yb - PL_YT - 24));
            pl_disc(PL_Q(x + (int32_t)(pl_hash(k * 13u + i) % 13u) - 6), PL_Q(y), PL_Q(3), C[i], 256, 0);
        }
        pl_disc(PL_Q(x) + 8, PL_Q(yb), PL_Q(r), C[i], 256, 0);
        if (pl_card[i].hot) pl_ring(PL_Q(x) + 8, PL_Q(yb), PL_Q(31), 24, RM_CREAM, 256);
        pl_text_c(x, PL_YT + 11, &AF_S, 0, N[i], pl_card[i].hot ? RM_CREAM : C[i], RM_BLACK);
    }
}
/* (beta56, the owner: "el step sequencer que sea tipo piano roll con todos los canales visibles") SEQ STEP (a drum
 * track): the kit as a grid, a row a sound (its name at the left, the lane KNOB 2 picked lighter), the sixteen steps
 * across; each hit a ball in its sound's ink, an accent bigger and ringed, a chance lighter; the step playing a light
 * band, the cursor's marked at the top and the bottom; past LEN dark */
/* (beta60, the owner: "el modo seleccion del secuenciador no muestra la seleccion") the steps selected (SEQ EDIT's START
 * END, or step keys held): a sky band behind them, a sky bar over and under them; 0 none, else 1 << 16 | first | last << 8 */
static int seq_sel(const track_t *t, uint32_t *lo, uint32_t *n, uint32_t len);
static uint32_t pl_sel(const track_t *t, uint32_t len)
{
    uint32_t a, n;
    return seq_sel(t, &a, &n, len) ? 1u << 16 | a | (a + n - 1u) << 8 : 0u;
}
static void pl_sel_col(uint32_t sv, uint32_t st, int32_t x, int32_t w, int32_t y, int32_t h)
{
    if (!sv || st < (sv & 255u) || st > (sv >> 8 & 255u)) return;
    pl_sq(x, y, w, h, ux_mix(RM_BLACK, RM_SKY, 30));
    pl_sq(x, PL_YT, w, 4, RM_SKY);
    pl_sq(x, PL_YB - 4, w, 4, RM_SKY);
}
static void pm_step(void)
{
    const track_t *t = TSEL;
    uint32_t i, l, base = (uint32_t)ui.bank * 16u, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    int32_t rh = (PL_YB - PL_YT - 8) / NLANE, gy = PL_YT + 4 + (PL_YB - PL_YT - 8 - rh * NLANE) / 2, gx = 46, cw = 12;
    uint32_t sv = pl_sel(t, len);
    pl_ground(RM_BLACK);
    for (l = 0; l < NLANE; l++) {                       /* the rows, the names */
        int32_t y = gy + (int32_t)l * rh;
        int sel = l == ui.lane % NLANE;
        pl_sq(0, y, 240, rh - 1, ux_mix(RM_BLACK, RM_CREAM, sel ? 20 : l & 1u ? 7 : 11));
        cv_text_on(4, PL_CAPY(S, y + rh / 2), &AF_S, N_DL_LANE[l], sel ? RM_CREAM : PL_NI[l], pl_px(4, y + 2));
    }
    for (i = 0; i < 16u; i++) {                         /* the columns: playing, past LEN, the cursor, the beats */
        int32_t x = gx + (int32_t)i * cw;
        pl_sel_col(sv, base + i, x, cw, gy, rh * NLANE - 1);
        if (base + i == pl) pl_sq(x, gy, cw, rh * NLANE - 1, ux_mix(RM_BLACK, RM_CREAM, 34));
        if (base + i >= len) pl_sq(x, gy, cw, rh * NLANE - 1, RM_BLACK);
        if (!(i & 3u)) pl_sq(x, gy, 1, rh * NLANE - 1, RM_BLACK);
        if (base + i == ui.cursor) { pl_sq(x + 1, PL_YT, cw - 2, 3, RM_CREAM); pl_sq(x + 1, PL_YB - 3, cw - 2, 3, RM_CREAM); }
    }
    for (i = 0; i < 16u && base + i < len; i++) {       /* the hits */
        const step_t *st = &t->step[(base + i) % NSTEP];
        uint32_t m = step_lanes_of(t, st), ac = step_accents_of(t, st);
        int32_t x = gx + (int32_t)i * cw + cw / 2;
        for (l = 0; l < NLANE; l++) {
            int32_t y = gy + (int32_t)l * rh + rh / 2;
            uint16_t c = PL_NI[l];
            if (!((m >> l) & 1u)) { pl_disc(PL_Q(x), PL_Q(y), 14, ux_mix(RM_BLACK, RM_CREAM, 22), 256, 0); continue; }
            if (st->probability && st->probability < 100u) c = ux_mix(RM_BLACK, c, 50);
            if ((ac >> l) & 1u) pl_ring(PL_Q(x), PL_Q(y), PL_Q(6) + 4, 20, RM_CREAM, 256);
            pl_disc(PL_Q(x), PL_Q(y), PL_Q((ac >> l) & 1u ? 5 : 4), c, 256, 0);
        }
    }
}
/* GLO MIX: six slanted bars, one a track, overprinted where they lean on each other, as tall as its level; a ball with
 * its number at the top (the one chosen black) */
static void pm_mix(void)
{
    uint32_t k, sel = song.sel % NTRK;
    for (k = 0; k < NTRK; k++) {
        int32_t x = 22 + (int32_t)k * 36, l = (int32_t)trk_level(k), y = 108 - l * 88 / 127;
        int16_t q[8];
        q[0] = (int16_t)PL_Q(x - 12); q[1] = (int16_t)PL_Q(116); q[2] = (int16_t)PL_Q(x + 16); q[3] = (int16_t)PL_Q(116);
        q[4] = (int16_t)PL_Q(x + 30); q[5] = (int16_t)PL_Q(y); q[6] = (int16_t)PL_Q(x + 2); q[7] = (int16_t)PL_Q(y);
        pl_poly(q, 4, trk[k].p[P_MUTE] ? pl_faint(22) : TRK_COL[k], 256);
    }
    for (k = 0; k < NTRK; k++) {
        int32_t x = 22 + (int32_t)k * 36 + 16, y = 112 - (int32_t)trk_level(k) * 90 / 127;
        uint16_t bc = k == sel ? RM_BLACK : trk[k].p[P_MUTE] ? pl_faint(30) : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        pl_disc(PL_Q(x), PL_Q(y - 2), PL_Q(10), bc, 256, 0);
        pl_text_c(x, y - 2, &AF_S, 0, d, pl_ink(bc), bc);
    }
}
/* a value's row: its name at the left, the value at the right, under them a pill that fills to it with the knob's ball
 * at its end (an enumeration: the value in a pill of the knob's colour) */
static void pl_row(uint32_t c, int32_t x0, int32_t x1, int32_t y)
{
    const char *l = pl_card[c].l, *v = pl_card[c].v;
    uint16_t bc = pl_ball(c), lc = pl_card[c].hot ? T_TEXT : pl_faint(70);
    char b[16];
    int32_t w = x1 - x0;
    if (!l[0] && !v[0]) return;
    text_fit(b, sizeof b, l, &AF_S, w / 2);
    cv_text_on(x0, PL_CAPY(S, y + 9), &AF_S, b, lc, T_BG);
    text_fit(b, sizeof b, v[0] ? v : "OCT+", &AF_M, w / 2);
    if (pl_card[c].r >= 0 && v[0]) {
        int32_t fx = 10 + pl_card[c].r * (w - 10) / 1000;
        cv_text_r(x1, PL_CAPY(M, y + 9), &AF_M, b, T_TEXT, T_BG);
        int16_t q[8];
        q[0] = (int16_t)PL_Q(x0 + 2); q[1] = (int16_t)PL_Q(y + 19); q[2] = (int16_t)PL_Q(x0 + w + 2); q[3] = (int16_t)PL_Q(y + 19);
        q[4] = (int16_t)PL_Q(x0 + w - 2); q[5] = (int16_t)PL_Q(y + 27); q[6] = (int16_t)PL_Q(x0 - 2); q[7] = (int16_t)PL_Q(y + 27);
        pl_poly(q, 4, pl_faint(14), 256);              /* (its track, a slanted bar) */
        q[2] = (int16_t)PL_Q(x0 + fx + 2); q[4] = (int16_t)PL_Q(x0 + fx - 2);
        pl_poly(q, 4, bc, 256);                         /* (the value, overprinted on it) */
        pl_disc(PL_Q(x0 + fx - 5) + 8, PL_Q(y + 23), PL_Q(7), bc, 256, 0);
    } else {
        int32_t tw = text_w(&AF_M, b) + 16;
        pl_pill(x1 - tw, y, tw, 19, bc, T_BG);
        pl_text_c(x1 - tw / 2, y + 9, &AF_M, 1, b, pl_ink(bc), bc);
    }
}
static void pm_rows(void)
{
    uint32_t c;
    for (c = 0; c < 4u; c++) pl_row(c, 12, 228, 12 - (int32_t)PL_MID_PAD + 42 * (int32_t)c);   /* (beta50: the 174 rows) */
}
/* GLO GLOBAL: the tempo a big ball that bounces on the beat, its number inside; SWING, CLOCK, TUNE as rows beside it */
static void pm_tempo(void)
{
    uint32_t c;
    int32_t bpm = song.g[G_BPM] > 0 ? song.g[G_BPM] : 120, ph = (int32_t)((fm1_ms * (uint32_t)bpm / 60u) % 1000u), up = 0;
    char b[8];
    uint16_t bc = pl_ball(0);
    if (song.playing) up = (int32_t)(og_sin((uint32_t)(ph * 32768 / 1000)) * 16 / 32768);   /* (half a sine a beat) */
    if (up < 0) up = -up;
    pl_oval(PL_Q(58), PL_Q(118), PL_Q(30 - up / 2), PL_Q(4), pl_faint(18), 256);   /* its shadow */
    pl_disc(PL_Q(58 - 4 - up / 3), PL_Q(68 - up - 3), PL_Q(38), RM_SKY, 256, 3);   /* (its inks out of register) */
    pl_disc(PL_Q(58 + 4 + up / 3), PL_Q(68 - up + 3), PL_Q(38), RM_PINK, 256, 3);
    pl_disc(PL_Q(58), PL_Q(68 - up), PL_Q(34), bc, 256, 3);
    fmt_int(b, bpm);
    cv_text_on(58 + ink_in(&AF_V, b, 0), 68 - up - AF_V_CAP_H / 2 - AF_V_CAP_Y, &AF_V, b, pl_ink(bc), pl_px(58, 68 - up));
    pl_text_c(58, 68 - up + 20, &AF_S, 0, "BPM", pl_ink(bc), pl_px(58, 68 - up + 20));
    for (c = 1; c < 4u; c++) pl_row(c, 112, 228, 14 - (int32_t)PL_MID_PAD + 50 * ((int32_t)c - 1));
}
/* SAVE PROJECTS: the eight projects as balls over the knobs' columns, full where they hold music (their parts A-D the
 * four dots under them), the one open ringed, the one picked with dashes */
C2_FN static void pm_lib(void)   /* (beta60, the owner: "estas paginas estan muy simples y aburridas") */
{
    uint32_t i, j, pk = song_save_target % NSONG;
    char nm[16];
    for (i = 0; i < NSONG; i++) {                       /* each project a ball, its parts as balls round it */
        int cur = i == song_cur && !song_draft, pick = i == pk;
        uint32_t m = cur ? (uint32_t)(graph_project_used(0) | graph_project_used(1) << 1 | graph_project_used(2) << 2 | graph_project_used(3) << 3) :
                           lib.mask[i] & 15u;
        int32_t s16 = og_sin((anim_at * (pick ? 9u : 3u) + i * 9000u) & 0xFFFFu), x = 30 + 60 * (int32_t)(i % 4u),
                y = 14 + 56 * (int32_t)(i / 4u) - (pick ? (s16 < 0 ? -s16 : s16) * 10 / 32768 : m ? s16 * 2 / 32768 : 0);
        uint16_t c = cur ? T_TEXT : m ? (TRK_COL[i % 6u] == T_BG ? RM_COBALT : TRK_COL[i % 6u]) : pl_faint(18);
        char d[3];
        fmt_int(d, (int32_t)i + 1);
        if (m || cur)
            for (j = 0; j < 4u; j++) {                  /* the parts: full the ones kept, orbiting */
                uint32_t an = anim_at * (pick ? 40u : 12u) + j * 16384u + i * 5000u;
                int32_t px = x + 25 * og_cos(an & 0xFFFFu) / 32768, py = y + 19 * og_sin(an & 0xFFFFu) / 32768;
                pl_disc(PL_Q(px) + 8, PL_Q(py), PL_Q((m >> j) & 1u ? 5 : 3), (m >> j) & 1u ? PL_NI[j] : pl_faint(30), 256, 0);
            }
        pl_disc(PL_Q(x) + 8, PL_Q(y), PL_Q(m || cur ? 17 : 11), c, 256, 0);
        if (pick) pl_dashes(PL_Q(x) + 8, PL_Q(y), PL_Q(m || cur ? 31 : 17));
        pl_text_c(x, y, &AF_M, 1, d, cur ? T_BG : m ? pl_ink(c) : pl_faint(55), c);
    }
    if (pk == song_cur && !song_draft) project_cur_name(nm);   /* the one picked: its name, large */
    else str_cpy(nm, lib.name[pk], sizeof nm);
    if (!nm[0]) str_cpy(nm, pk == song_cur || lib.mask[pk] ? pl_tr("SIN NOMBRE", "NO NAME") : pl_tr("VACIO", "EMPTY"), sizeof nm);
    {
        char w[24];
        uint32_t a = 0, b = 0;
        for (; nm[a] && b < 22u; a++) { w[b++] = nm[a]; if (nm[a] == ' ') w[b++] = ' '; }   /* (AF_L's space is thin) */
        w[b] = 0;
        pl_text_f(120, 132, pl_face(w, 220), w, T_TEXT, pl_px(120, 132));
    }
}
/* SAVE PART SLOTS: the project's four parts as big balls (the one picked dashed, the one playing bouncing), its arrange
 * under them as pills, a part's colour each, as long as its bars */
C2_FN static void pm_parts(void)   /* (beta60) the parts as balls, the arrange a train of balls, the row playing hopped on */
{
    uint32_t i, sel = ((uint32_t)song.g[G_SLOT] - 1u) & 3u, n = chain_config.count;
    int32_t x = 8, y = 92, hop = og_sin((anim_at * 8u) & 0xFFFFu);
    hop = (hop < 0 ? -hop : hop) * 12 / 32768;
    for (i = 0; i < 4u; i++) {
        int used = graph_project_used(i), on = live.cur == (int8_t)i && song.playing;
        int32_t cx = 30 + 60 * (int32_t)i, cy = 22 - (on ? hop : 0);
        uint16_t c = used ? (TRK_COL[i] == T_BG ? RM_COBALT : TRK_COL[i]) : pl_faint(18);
        char l[2] = {(char)('A' + i), 0};
        pl_disc(PL_Q(cx) + 8, PL_Q(cy), PL_Q(used ? 22 : 15), c, 256, 0);
        if (i == sel) pl_dashes(PL_Q(cx) + 8, PL_Q(cy), PL_Q(used ? 29 : 21));
        cv_text_on(cx + ink_in(&AF_V, l, 0), cy - AF_V_CAP_H / 2 - AF_V_CAP_Y, &AF_V, l, used ? pl_ink(c) : pl_faint(55), c);
    }
    pl_sq(0, y - 1, 240, 3, pl_faint(30));             /* the arrange: a ball a row, as big as its bars */
    if (!n) {
        for (i = 0; i < 12u; i++) pl_disc(PL_Q(14 + 19 * (int32_t)i), PL_Q(y), PL_Q(4), pl_faint(35), 256, 0);
        pl_text_c(120, 126, &AF_S, 0, pl_tr("ROW: AGREGA FILAS", "ROW: ADD ROWS"), pl_faint(60), pl_px(120, 126));
        return;
    }
    for (i = 0; i < n && i < CHAIN_ROWS; i++) {
        const chain_row_t *r = &chain_config.row[i];
        int32_t rr = 6 + (int32_t)r->bars * 2;
        char b[2] = {(char)('A' + (r->slot & 3u)), 0};
        uint16_t c = graph_project_used(r->slot & 3u) ? (TRK_COL[r->slot & 3u] == T_BG ? RM_COBALT : TRK_COL[r->slot & 3u]) : pl_faint(30);
        if (rr > 16) rr = 16;
        if (x + 2 * rr > 236) { if (y > 92) break; x = 8; y = 132; pl_sq(0, y - 1, 240, 3, pl_faint(30)); }
        pl_disc(PL_Q(x + rr), PL_Q(y), PL_Q(rr), c, 256, 0);
        if (rr >= 9) pl_text_c(x + rr, y, &AF_S, 0, b, pl_ink(c), c);
        if (chain.running && chain.row == i) {
            pl_ring(PL_Q(x + rr), PL_Q(y), PL_Q(rr + 3), 24, RM_CREAM, 256);
            pl_disc(PL_Q(x + rr), PL_Q(y - rr - 8 - hop), PL_Q(6), RM_CREAM, 256, 0);
        }
        x += 2 * rr + 4;
    }
}
/* SAVE PRESETS (the user's): the slot picked, its name large; the 32 slots as dots, full where one is kept */
static void pm_user(void)
{
    uint32_t k;
    char b[16], nm[13];
    up_slot_label(b, ui.uslot);
    cv_text_on(12, PL_CAPY(S, 10), &AF_S, b, pl_faint(60), T_BG);
    if (up_used(ui.uslot)) up_name(ui.uslot, nm); else str_cpy(nm, "EMPTY", sizeof nm);
    cv_text_on(12, PL_CAPY(M, 28), &AF_M, nm, up_used(ui.uslot) ? T_TEXT : pl_faint(45), T_BG);
    for (k = 0; k < UP_SLOTS; k++) {
        int32_t x = 24 + (int32_t)(k & 7u) * 55 / 2, y = 54 + (int32_t)(k >> 3) * 20;
        int used = up_used(k), sel = k == ui.uslot;
        if (sel) pl_disc(PL_Q(x), PL_Q(y), PL_Q(10), T_ACCENT, 256, 0);
        if (used) pl_disc(PL_Q(x), PL_Q(y), PL_Q(7), sel ? pl_ink(T_ACCENT) : T_TEXT, 256, 0);
        else pl_ring(PL_Q(x), PL_Q(y), PL_Q(6), 32, sel ? pl_ink(T_ACCENT) : pl_faint(40), 256);
    }
}
/* SAVE LIBRARY: the sounds as pills, the one playing filled */
static void pm_presets(void)
{
    uint32_t total, cur = preset_pos(&total), i, first, k, e;
    if (!total) { pl_text_c(120, 64, &AF_M, 1, "NO PRESETS", pl_faint(50), T_BG); return; }
    first = cur < 3u ? 0u : cur - 3u;                   /* (beta50: seven, the 174 rows) */
    if (total > 7u && first + 7u > total) first = total - 7u;
    for (i = first; i < total && i < first + 7u; i++) {
        int32_t y = 3 - (int32_t)PL_MID_PAD + (int32_t)(i - first) * 24;
        int sel = i == cur;
        char nm[13];
        e = preset_at(i, &k);
        if (e == NENGINES) up_name(k, nm); else str_cpy(nm, ENGINES[e]->presets[k].name, sizeof nm);
        if (sel) pl_pill(8, y, 224, 22, T_TEXT, T_BG);
        cv_text_on(20, PL_CAPY(M, y + 11), &AF_M, nm, sel ? T_BG : pl_faint(65), sel ? T_TEXT : T_BG);
        if (e != NENGINES && e != TSEL->eng_req)
            cv_text_r(220, PL_CAPY(S, y + 11), &AF_S, ENGINES[e]->name, sel ? T_BG : pl_faint(45), sel ? T_TEXT : T_BG);
    }
}
/* SCL KEY: an octave as balls, the white keys below, the black above between them; the scale's notes full (their name
 * in them), ROOT larger in the theme's colour, the rest a faint ring; the last note played a ring of dashes; the key's
 * name on top */
static void pm_scale(void)
{
    static const uint8_t WK[7] = {0, 2, 4, 5, 7, 9, 11}, BK[5] = {1, 3, 6, 8, 10}, BX[5] = {0, 1, 3, 4, 5};
    const track_t *t = TSEL;
    uint32_t mask = scale_mask(t) & 0xFFFu, rt = (uint32_t)clamp(t->p[P_ROOT], 0, 11), i;
    const char *u = "";
    char b[32];
    str_cpy(b, NOTE_NM(rt), 4);
    str_cat(b, " ", 2);
    if (bt_hw_seg()) str_cat(b, SCL_LONG[(uint32_t)t->p[P_SCALE] % NELEM(SCL_LONG)], 30 - str_len(b));
    else param_format(&TP[P_SCALE], t->p[P_SCALE], b + str_len(b), &u);
    text_fit(b, sizeof b, b, &AF_M, 216);
    cv_text_on(12, PL_CAPY(M, 10), &AF_M, b, T_TEXT, T_BG);
    for (i = 0; i < 12u; i++) {
        uint32_t k, n = i, in, root;
        int32_t x, y, r;
        uint16_t c;
        if (i < 7u) { n = WK[i]; x = 25 + (int32_t)i * 32; y = 100; r = 15; }
        else { k = i - 7u; n = BK[k]; x = 41 + (int32_t)BX[k] * 32; y = 60; r = 13; }
        in = (mask >> ((n + 12u - rt) % 12u)) & 1u;
        root = n == rt;
        if (root) r += 3;
        c = root ? T_THEME : T_TEXT;
        if (in) pl_disc(PL_Q(x), PL_Q(y), PL_Q(r), c, 256, 0);
        else pl_ring(PL_Q(x), PL_Q(y), PL_Q(r - 2), 32, pl_faint(35), 256);
        if (last_note % 12u == n) pl_dashes(PL_Q(x), PL_Q(y), PL_Q(r + 5));
        if (in) pl_text_c(x, y, &AF_S, 0, NOTE_NM(n), pl_ink(c), c);
    }
}
/* SCL PROG: the progression's chords as balls in a row, each its name and degree, the one playing dark and lifted;
 * under them where the progression is, a pill filling */
static void pm_harm(void)
{
    static const uint16_t HC[4] = {RM_YEL, RM_PINK, RM_CREAM, RM_SKY};
    const track_t *t = trk;
    uint32_t i, m, np = 0, off = !song.g[G_HPROG] || !hm_n, n = off ? 4u : hm_n, now = song.playing && !off ? hm_now() : 9u;
    uint8_t pc[12];
    char b[8];
    while (t < trk + trk_live - 1 && drum_track(t)) t++;
    m = scale_mask(t);
    if (__builtin_popcount(m & 0xFFFu) != 7) m = 0xAB5u;
    for (i = 0; i < 12u; i++) if ((m >> i) & 1u) pc[np++] = (uint8_t)i;
    for (i = 0; i < n; i++) {
        int32_t x = 120 + ((int32_t)i * 2 - (int32_t)n + 1) * 28, y = i == now ? 48 : 56;
        uint32_t d = off ? i : (uint32_t)hm_dg_at(i) % 7u;
        uint16_t c = off ? pl_faint(20) : i == now ? T_TEXT : HC[i & 3u];
        pl_disc(PL_Q(x), PL_Q(y), PL_Q(32), c, 256, 3);
        if (off) str_cpy(b, "-", 2); else chord_nm(b, pc, d, (uint32_t)t->p[P_ROOT]);
        pl_text_c(x, y - 4, &AF_M, 1, b, pl_ink(c), pl_px(x, y - 4));
        if (!off) pl_text_c(x, y + 12, &AF_S, 0, RN7[d], pl_ink(c), pl_px(x, y + 12));
    }
    pl_pill(16, 100, 208, 8, pl_faint(18), T_BG);
    if (now < n) pl_pill(16, 100, 208 * (int32_t)(now + 1u) / (int32_t)n, 8, T_THEME, pl_faint(18));
    if (off) pl_text_c(120, 116, &AF_S, 0, "PROG OFF", pl_faint(60), T_BG);
}
/* SCL SCENE: a row a track, its ball, its role (KEEP faint), the track picked in a pill */
static void pm_scene(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        int32_t y = 12 + (int32_t)i * 21;
        uint32_t r = drum_track(t) && scn_role[i] != SC_DRUM ? SC_KEEP : scn_role[i];
        const char *rn = scn_on == 8u ? "PRESS" : scn_on >= 2u && i == scn_on - 2u ? "LEADS" : drum_track(t) && r == SC_KEEP ? "KIT" : SC_ROLE[r];
        uint16_t c = i < trk_live ? TRK_COL[i] : pl_faint(20), ink = r == SC_KEEP ? pl_faint(50) : T_TEXT, bg = T_BG;
        char d[2] = {(char)('1' + i), 0};
        if (i == sc_trk) { pl_pill(30, y - 10, 150, 20, T_TEXT, T_BG); bg = T_TEXT; ink = T_BG; }
        pl_disc(PL_Q(16), PL_Q(y), PL_Q(9), c, 256, 0);
        if (c == T_BG) pl_ring(PL_Q(16), PL_Q(y), PL_Q(9), 24, T_TEXT, 256);
        pl_text_c(16, y, &AF_S, 0, d, c == T_BG ? T_TEXT : RM_BLACK, c);
        cv_text_on(42, PL_CAPY(M, y), &AF_M, rn, ink, bg);
    }
    pl_text_c(208, 40, &AF_S, 0, scn_on ? "ON" : "OFF", scn_on ? T_THEME : pl_faint(50), T_BG);
}
/* (beta51, the owner's mock "vista previa") SEQ GEN: what will sound, six rows, a track each, its sixteen steps in its
 * colour; the step playing lighter; a throw shakes it a moment */
static void pm_gen(void)
{
    uint32_t i, r, sh = gn_t0 && fm1_ms - gn_t0 < 360u ? 360u - (fm1_ms - gn_t0) : 0u;
    int32_t rh = (PL_YB - PL_YT) / 6;
    pl_ground(RM_BLACK);
    for (r = 0; r < NTRK; r++) {
        const track_t *t = &trk[r];
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) % 16u : 99u;
        int me = r == song.sel % NTRK;                  /* (beta60: the track thrown; the others faint) */
        int32_t y = PL_YT + (int32_t)r * rh + 1, dx = sh && me ? (int32_t)(og_sin(fm1_ms * 900u + r * 9000u) * (int32_t)sh / 32768 / 60) : 0;
        uint16_t c = TRK_COL[r] == RM_BLACK ? RM_CREAM : TRK_COL[r];
        if (!me) c = ux_mix(RM_BLACK, c, 40);
        for (i = 0; i < 16u; i++) {
            const step_t *s = &t->step[i % len];
            int on = r < trk_live && s->time == ST_NOTE && (s->n || s->hit);
            pl_sq((int32_t)i * 15 + 1 + dx, y, 14, rh - 1, on ? c : ux_mix(RM_BLACK, RM_CREAM, i == pl ? 30 : (i & 3u) ? 12 : 17));
        }
    }
}
/* SEQ EUCLID / FUGUE: the pattern round a ring, the steps with a note full, the one playing the accent; FUGUE's heads
 * as coloured balls on their steps; in the middle the hits over the steps */
static void pm_ring(void)
{
    static const uint16_t HC[3] = {RM_RED, RM_COBALT, RM_PINK};
    const track_t *t = TSEL;
    uint32_t i, len = (uint32_t)clamp(t->p[P_SLEN], 1, 32), hits = 0, pl = song.playing ? seq_src(t, t->seq_idx) % len : 0xFFFFu;
    uint32_t ti = song.sel % NTRK;
    int32_t rr = 50;
    int16_t q[64];
    uint32_t nq = 0;
    char b[12];
    for (i = 0; i < len; i++) {                         /* the hits: a polygon through them (on a circle: convex) */
        const step_t *s = &t->step[i];
        uint32_t a = 49152u + i * 65536u / len;
        if (s->time != ST_NOTE || !(s->n || s->hit)) continue;
        q[2u * nq] = (int16_t)(PL_Q(120) + og_cos(a) * PL_Q(rr) / 32768);
        q[2u * nq + 1u] = (int16_t)(PL_Q(62) + og_sin(a) * PL_Q(rr) / 32768);
        nq++;
    }
    if (nq >= 3u) pl_poly(q, nq, RM_PINK, 256);
    else if (nq == 2u) pl_band(q[0] >> 4, q[1] >> 4, q[2] >> 4, q[3] >> 4, 8, RM_PINK);
    if (pl < len) {                                     /* the playhead: a hand from the middle, overprinted */
        uint32_t a = 49152u + pl * 65536u / len;
        pl_band(120, 62, 120 + og_cos(a) * rr / 32768, 62 + og_sin(a) * rr / 32768, 7, T_THEME == T_BG ? RM_COBALT : T_THEME);
    }
    for (i = 0; i < len; i++) {
        const step_t *s = &t->step[i];
        uint32_t a = 49152u + i * 65536u / len;
        int32_t x = PL_Q(120) + og_cos(a) * PL_Q(rr) / 32768, y = PL_Q(62) + og_sin(a) * PL_Q(rr) / 32768;
        int has = s->time == ST_NOTE && (s->n || s->hit);
        hits += (uint32_t)has;
        if (i == pl) pl_disc(x, y, PL_Q(9), RM_RED, 256, 0);
        else if (has) pl_disc(x, y, PL_Q(len > 20u ? 5 : 7), T_TEXT, 256, 0);
        else pl_ring(x, y, PL_Q(4), 28, pl_faint(40), 256);
    }
    if (cur_page()->graph == GR_FUGUE)
        for (i = 0; i < FG_HEADS; i++) {
            uint32_t a;
            if (!fg_set[ti][i].rate) continue;
            a = 49152u + (song.playing ? fg_head[ti][i].idx % len : i * len / 3u) * 65536u / len;
            pl_disc(PL_Q(120) + og_cos(a) * PL_Q(rr - 16 - 8 * (int32_t)i) / 32768, PL_Q(62) + og_sin(a) * PL_Q(rr - 16 - 8 * (int32_t)i) / 32768,
                    PL_Q(6), HC[i], 256, 0);
        }
    fmt_int(b, (int32_t)hits);
    str_cat(b, "/", 2);
    fmt_int(b + str_len(b), (int32_t)len);
    pl_text_c(120, 62, &AF_M, 1, b, T_TEXT, pl_px(120, 62));
}
/* (beta51, the owner's mock "rollo a pantalla completa") SEQ's notes as a piano roll filling the picture: a row a
 * semitone, the white keys' rows lighter than the black keys', each C named; each note a flat bar as long as it lasts
 * (its TIEs, else the track's GATE) in an ink by its pitch, a chance lighter, an accent a red dot at its head; the step
 * playing a light band; the cursor's step marked at the top and the bottom */
static void pm_note(void)
{
    const track_t *t = TSEL;
    uint32_t i, j, base = (uint32_t)ui.bank * 16u, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    int32_t lo = 127, hi = 0, rows, rh, gy, sw = 15, n, gate = clamp(t->p[P_SGATE], 1, 127);
    uint32_t sv = pl_sel(t, len);
    char nm[8];
    for (i = 0; i < 16u; i++) {
        const step_t *s = &t->step[(base + i) % NSTEP];
        if (s->time == ST_NOTE)
            for (j = 0; j < s->n && j < 4u; j++) {
                if (s->note[j] < lo) lo = s->note[j];
                if (s->note[j] > hi) hi = s->note[j];
            }
    }
    if (hi < lo) lo = hi = 60;
    lo -= 1; hi += 1;
    if (hi - lo < 12) { lo -= (12 - (hi - lo)) / 2; hi = lo + 12; }
    if (hi - lo > 18) { lo = (lo + hi) / 2 - 9; hi = lo + 18; }   /* (beta51: rows tall enough to read) */
    rows = hi - lo + 1;
    rh = (PL_YB - PL_YT - 8) / rows;
    gy = PL_YT + 4 + (PL_YB - PL_YT - 8 - rows * rh) / 2;
    pl_ground(RM_BLACK);
    for (n = lo; n <= hi; n++)                          /* the rows */
        pl_sq(0, gy + (hi - n) * rh, 240, rh, ux_mix(RM_BLACK, RM_CREAM, (0x54Au >> (n % 12)) & 1u ? 6 : n % 12 ? 13 : 19));
    for (i = 0; i < 16u; i++) {
        int32_t x = (int32_t)i * sw;
        pl_sel_col(sv, base + i, x, sw, gy, rows * rh);
        if (base + i == pl) pl_sq(x, gy, sw, rows * rh, ux_mix(RM_BLACK, RM_CREAM, 34));
        if (base + i >= len) pl_sq(x, gy, sw, rows * rh, RM_BLACK);
        if (base + i == ui.cursor) { pl_sq(x + 1, PL_YT, sw - 2, 3, RM_CREAM); pl_sq(x + 1, PL_YB - 3, sw - 2, 3, RM_CREAM); }
    }
    for (n = lo; n <= hi; n++)
        if (n % 12 == 0 && rh >= 5) {
            note_name(nm, (uint32_t)n);
            cv_text_on(2, PL_CAPY(S, gy + (hi - n) * rh + rh / 2), &AF_S, nm, ux_mix(RM_BLACK, RM_CREAM, 55), pl_px(2, gy + (hi - n) * rh));
        }
    for (i = 0; i < 16u; i++) {                         /* the notes */
        const step_t *s = &t->step[(base + i) % NSTEP];
        uint32_t k = i + 1u;
        int32_t x0 = (int32_t)i * sw + 1, w;
        if (s->time != ST_NOTE || !s->n || base + i >= len)
            continue;
        while (k < 16u && base + k < len && t->step[(base + k) % NSTEP].time == ST_TIE)
            k++;
        w = k > i + 1u ? (int32_t)(k - i) * sw - 2 : 3 + (sw - 5) * (gate > 100 ? 100 : gate) / 100;
        for (j = 0; j < s->n && j < 4u; j++) {
            int32_t nn = s->note[j], y;
            uint16_t c = PL_NI[(uint32_t)nn * 7u % 6u];
            if (nn < lo || nn > hi)
                continue;
            y = gy + (hi - nn) * rh;
            if (s->probability && s->probability < 100u) c = ux_mix(RM_BLACK, c, 55);
            pl_sq(x0, y + (rh > 4 ? 1 : 0), w, rh > 4 ? rh - 2 : rh, c);
            if (!j && s->flags & SF_ACCENT)
                pl_disc(PL_Q(x0 + 3), PL_Q(y) + rh * 8, PL_Q(rh > 8 ? 4 : 3), RM_RED, 256, 0);
        }
    }
}
/* LFO MSEQ: sixteen pills filling with the levels, past LEN faint, the step picked capped with the accent's ball */
static void pm_mseq(void)
{
    const track_t *t = TSEL;
    uint32_t i, k, len = t->p[P_MSLEN] > 0 ? (uint32_t)t->p[P_MSLEN] : 1u;
    int32_t x, y;
    for (k = 0; k < 2u; k++)                            /* the values a ridge of soft lomas (eased step to step); a second
                                                         * print of it, the accent's, out of register */
        for (x = 8; x < 232; x++) {
            int32_t u = (x - 8) * 16, j = u / 224, f = u % 224, a = t->p[P_MS0 + j], b = t->p[P_MS0 + (j < 15 ? j + 1 : j)];
            int32_t h = (f < 150 ? a : pl_ease(a, b, f, 150, 224)) * 84 / 127 + 4, y0 = 106 - h - (int32_t)k * 6;
            uint16_t c = k ? T_ACCENT : (uint32_t)j >= len ? pl_faint(30) : T_THEME;
            for (y = y0; y < 110 - (int32_t)k * 6; y++) og_plot(x + (int32_t)k * 5, y, pl_op(x + (int32_t)k * 5, y, c), 256);
        }
    for (i = 0; i < 16u; i++)                           /* the base line, a tick a step; the step edited a ball */
        pl_disc(PL_Q(8 + 14 * (int32_t)i + 7), PL_Q(114), PL_Q(i == ms_ui_step ? 5 : 2), i == ms_ui_step ? RM_BLACK : pl_faint(45), 256, 0);
}

/* (beta40) DRUM-S EDIT 1 (KIT): the eight sounds as big balls in a row, overlapping, each its ink; a hit turns the
 * whole picture that sound's colour and throws its ball up, bouncing down; its name large (beta51: the dandelions tried
 * and dropped, the owner: "prefiero las pelotitas que saltan, son hermosas, simples y dinamicas") */
#define FK_X(k) (22 + (int32_t)(k) * 28)
#define FK_FLOOR 100
static uint16_t fk_col(uint32_t k) { return k < 6u ? fl_ink(k) : k == 6u ? RM_CREAM : RM_BLACK; }
static void pm_kit(void)
{
    uint32_t k, last = 8u, lt = 0, o;
    uint16_t bg, ink;
    for (k = 0; k < 8u; k++)
        if (pl_lh[k] && (last == 8u || (int32_t)(pl_lh[k] - lt) > 0)) { last = k; lt = pl_lh[k]; }
    {   /* (beta48: the ground follows the hits at most 3 times a second; FLASH OFF: it stays) */
        uint32_t h = fl_mode() == 1u ? 8u : fl_hold(last), p = fl_mode() == 1u ? 8u : fl_hp;
        bg = fl_hmix(h < 8u ? fk_col(h) : T_BG, p < 8u ? fk_col(p) : T_BG);
    }
    ink = pl_ink(bg);
    pl_ground(bg);
    for (o = 0; o < 8u; o++) {                          /* (the one hit last on top) */
        int32_t sq = 0, hy = 0, r = PL_Q(20), rx, ry;
        uint16_t c;
        char d[2];
        k = last < 8u ? (last + 1u + o) % 8u : o;
        if (pl_lh[k] && anim_at - pl_lh[k] < 2200u)
            hy = fl_hop(anim_at - pl_lh[k], 44, &sq);
        rx = r + r * sq / 256;
        ry = r - r * sq / 256;
        c = fk_col(k);
        if (c == bg) c = ink;
        fl_blob(PL_Q(FK_X(k)), PL_Q(FK_FLOOR) - ry - hy, rx, ry, c);
        d[0] = (char)('1' + k);
        d[1] = 0;
        pl_text_c(FK_X(k), (PL_Q(FK_FLOOR) - ry - hy) >> 4, &AF_S, 0, d, pl_ink(c), c);
    }
    cv_text_on(10, PL_CAPY(L, 12), &AF_L, last < 8u ? N_DL_LANE[last] : "KIT", ink, bg);
}
/* (beta36, beta41 flat) EDIT > SOUND, SOUND 2: the kit's eight sounds, two rows of four, big flat balls each its name
 * under it; the whole picture the colour of the one hit last; the one KNOB 1 picked ringed, each as large as its
 * LEVEL, moved by its PAN, a dot on the ones edited; a hit throws its ball up */
static void pm_dsnd(void)
{
    uint32_t ti = song.sel % NTRK, k, j, sel = (uint32_t)dl_lane & 7u, last = 8u, lt = 0;
    uint16_t bg, ink;
    for (k = 0; k < 8u; k++)
        if (pl_lh[k] && (last == 8u || (int32_t)(pl_lh[k] - lt) > 0)) { last = k; lt = pl_lh[k]; }
    {   /* (beta48: the ground follows the hits at most 3 times a second; FLASH OFF: it stays) */
        uint32_t h = fl_mode() == 1u ? 8u : fl_hold(last), p = fl_mode() == 1u ? 8u : fl_hp;
        bg = fl_hmix(h < 8u ? fk_col(h) : T_BG, p < 8u ? fk_col(p) : T_BG);
    }
    ink = pl_ink(bg);
    pl_ground(bg);
    for (k = 0; k < 8u; k++) {
        const int16_t *le = ds_le[ti][k];
        int32_t x = 32 + (int32_t)(k & 3u) * 58 + le[DL_PAN] / 6, y = k < 4u ? 30 : 84, sq = 0, ed = 0;
        int32_t r = PL_Q(k == sel ? 19 : 14) * (96 + le[DL_LVL]) / 96;
        uint16_t c = fk_col(k);
        if (c == bg) c = ink;
        for (j = 0; j < DL_N; j++) ed |= le[j];
        if (pl_lh[k] && anim_at - pl_lh[k] < 1600u)
            y -= fl_hop(anim_at - pl_lh[k], 14, &sq) >> 4;
        if (r < PL_Q(4)) r = PL_Q(4);
        if (k == sel)
            fl_blob(PL_Q(x), PL_Q(y), r + PL_Q(4), r + PL_Q(4), ink);
        fl_blob(PL_Q(x), PL_Q(y), r, r, c == ink && k == sel ? bg : c);
        if (ed)
            fl_blob(PL_Q(x + 15), PL_Q(y - 15), PL_Q(4), PL_Q(4), ink);
        cv_text_on(32 + (int32_t)(k & 3u) * 58 + ink_in(&AF_S, N_DL_LANE[k], 0), PL_CAPY(S, (k < 4u ? 30 : 84) + 26), &AF_S, N_DL_LANE[k], ink, bg);
    }
}
/* (beta42, the owner: "le falta una visualizacion mas clara cuando se samplea o resamplea del main o del usb ... con la
 * wave form"; "tampoco es claro donde estan alojados los samples, cuanta memoria hay disponible, si hay que borrar algo
 * para samplear") a sound as a waveform: n bars (lv 0 .. 256) mirrored round yc, am px at most, x0 .. x1; lo .. hi of
 * them in c, the rest in o; past upto a dot */
static void fl_wave(const int16_t *lv, uint32_t n, int32_t x0, int32_t x1, int32_t yc, int32_t am, uint32_t lo, uint32_t hi,
                    uint32_t upto, uint16_t c, uint16_t o)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t xa = x0 + (x1 - x0) * (int32_t)i / (int32_t)n, xb = x0 + (x1 - x0) * (int32_t)(i + 1u) / (int32_t)n, h;
        if (i >= upto) { pl_sq((xa + xb) / 2 - 1, yc - 1, 2, 2, o); continue; }
        h = 1 + lv[i] * am / 256;
        pl_sq(xa, yc - h, xb - xa > 2 ? xb - xa - 1 : 1, 2 * h, i >= lo && i < hi ? c : o);
    }
}
/* where the sixteen slots live, a strip along the bottom (y 92 .. 120): a cell each, RAM's red (recorded, not saved:
 * gone at power-off), FLASH's green (saved), yellow an edit of a saved or factory one not saved yet, the factory's dim;
 * slot k's taller; under it slot k's place in words and the RAM's room (free seconds at RATE rate, 0 .. 5) */
static const char *fl_where(const smp_t *s)
{
    return !s->fr ? pl_tr("VACIO", "EMPTY") : smp_in_arena(s) ? pl_tr("RAM, SIN GUARDAR", "RAM, NOT SAVED") : !s->user ? pl_tr("FABRICA", "FACTORY")
         : s->saved ? pl_tr("FLASH, GUARDADO", "FLASH, SAVED") : pl_tr("EDITADO, SIN GUARDAR", "EDITED, NOT SAVED");
}
static uint16_t fl_wcol(const smp_t *s)
{
    return !s->fr ? RM_BLACK : smp_in_arena(s) ? RM_RED : !s->user ? ux_mix(RM_BLACK, RM_CREAM, 40) : s->saved ? RM_GREEN : RM_YEL;
}
static void fl_slots(uint32_t k, uint32_t rate)
{
    uint32_t j, ff = smp_free_frames(rate), pc = smp_top * 100u / SMP_ARENA;
    char b[40];
    k %= SMP_N;
    pl_sq(0, 92, 240, 28, RM_BLACK);
    for (j = 0; j < SMP_N; j++) {
        int32_t x = 8 + (int32_t)j * 14;
        if (j == k) pl_sq(x - 1, 93, 14, 14, RM_CREAM);
        pl_sq(x + 1, 95, 10, 10, fl_wcol(&smp[j]));
    }
    str_cpy(b, "", sizeof b);
    fmt_cat(b, (int32_t)k + 1);
    str_cat(b, " ", sizeof b);
    str_cat(b, fl_where(&smp[k]), sizeof b);
    cv_text_on(8, PL_CAPY(S, 113), &AF_S, b, RM_CREAM, RM_BLACK);
    str_cpy(b, "RAM ", sizeof b);
    fmt_cat(b, (int32_t)pc);
    str_cat(b, ff < 4096u ? pl_tr("% LLENA", "% FULL") : pl_tr("% LIBRE ", "% FREE "), sizeof b);
    if (ff >= 4096u) {
        uint32_t ds = (uint32_t)(((uint64_t)ff * 10u << (rate % 3u)) / 44100u);
        if (ds < 10u) str_cat(b, "0", sizeof b);
        fmt_fix(b + str_len(b), (int32_t)ds, 1);
        str_cat(b, "S", sizeof b);
    }
    cv_text_on(232 - text_w(&AF_S, b), PL_CAPY(S, 113), &AF_S, b, ff < 4096u ? RM_RED : RM_CREAM, RM_BLACK);
}
/* (beta42) EDIT 4 (REC): what it records from, large (USB: the IN of the USB; MAIN the main out; T1..T6 a part alone),
 * the take as a waveform growing left to right while it records (the screen red), waiting for the bar the screen
 * yellow and a bar blinking, the take in: the slot's own waveform, a new ink wiping over from the right; the slots'
 * places and the RAM's room under it, and what to do when it is full */
static const char *const FL_SRC[] = {"USB", "MAIN", "USB+MAIN", "T1", "T2", "T3", "T4", "T5", "T6", "THIS"};
static void pm_rec(void)
{
    const track_t *t = TSEL;
    const engine_t *e = trk_engp(t);
    uint32_t i, st = srec.st, k = st != RQ_OFF ? srec.slot : ear_target(t) % SMP_N, n = 48u, upto = 48u;
    uint32_t src = st != RQ_OFF ? srec.src : (uint32_t)ear_x(t, e->xd, EX_SRC), rate = (uint32_t)ear_x(t, e->xd, EX_RATE);
    uint32_t s = fl_scene(pl_rdone) + 2u;
    int32_t gone = pl_alive(pl_rdone) ? (int32_t)((anim_at - pl_rdone) * 256u / PL_LIFE) : 256;
    const smp_t *sm = &smp[k];
    uint16_t bg = st == RQ_REC ? RM_RED : st == RQ_WAIT ? RM_YEL : fl_sink(s), ink;
    int16_t lv[48];
    char b[24];
    ink = pl_ink(bg);
    pl_ground_h(92, bg);
    if (st == RQ_REC || st == RQ_WAIT) {
        upto = st == RQ_REC ? srec.e.n * 48u / (srec.want | 1u) : 0u;
        for (i = 0; i < 48u; i++) lv[i] = (int16_t)pl_isqrt((uint32_t)srec_lv[i] << 8);
        if (st == RQ_REC && upto) {                     /* (the giant disc: how loud it comes in now) */
            int32_t r = 10 + lv[upto - 1u] * 50 / 256;
            fl_blob(PL_Q(12 + (int32_t)upto * 216 / 48), PL_Q(58), PL_Q(r), PL_Q(r), RM_PINK);
        }
    } else if (sm->fr) {
        fl_peaks(sm, 48);
        for (i = 0; i < 48u; i++) lv[i] = fl_pk[i];
        if (gone < 256) {                               /* (the take in: a new ink over it from the right) */
            int32_t r = gone * 300 / 256;
            fl_blob(PL_Q(228), PL_Q(58), PL_Q(r), PL_Q(r), fl_sink(s + 1u));
        }
    } else {
        memset(lv, 0, sizeof lv);
        upto = 0;
    }
    fl_wave(lv, n, 12, 228, 58, 30, 0, 48, upto, ink, ink);
    if (st == RQ_REC)                                   /* (the head writing) */
        pl_sq(12 + (int32_t)upto * 216 / 48, 24, 3, 68, ink);
    if (st == RQ_WAIT && (anim_at / 250u & 1u))
        pl_sq(12, 28, 5, 60, ink);
    str_cpy(b, FL_SRC[src % 10u], sizeof b);           /* (where from, large; into which slot) */
    i = (uint32_t)cv_text_on(10, PL_CAPY(L, 12), &AF_L, b, ink, bg);
    str_cpy(b, "> ", sizeof b);
    fmt_cat(b, (int32_t)k + 1);
    cv_text_on((int32_t)i + 6, PL_CAPY(M, 12), &AF_M, b, ink, bg);
    str_cpy(b, st == RQ_WAIT ? pl_tr("ESPERA", "WAIT") : st == RQ_REC ? "REC " : "OCT+ REC", sizeof b);
    if (st == RQ_REC) { fmt_cat(b, (int32_t)(srec.e.n * 100u / (srec.want | 1u))); str_cat(b, "%", sizeof b); }
    {
        int32_t w = text_w(&AF_S, b) + 14;
        pl_pill(232 - w, 4, w, 16, ink, bg);
        pl_text_f(232 - w / 2, 12, &AF_S, b, bg, ink);
    }
    if (st == RQ_OFF && smp_free_frames(rate) < 4096u)  /* (full: what to do) */
        cv_text_on(10, PL_CAPY(S, 82), &AF_S, pl_tr("LLENA: SAVE O RESET UN SLOT", "FULL: SAVE OR RESET A SLOT"), ink, bg);
    fl_slots(k, rate);
}
/* (beta42) EDIT > TRIM: the slot's waveform, START .. END its coloured stretch on one ink, what CUT throws away another
 * ink, the whole height (two posts, a ball on each, the knob turned bigger); the voices reading it, balls; its name,
 * how long it is and how long it will be; DO's pill; the slots' strip */
C2_FN static void pm_trim(void)
{
    const track_t *t = TSEL;
    uint32_t k = tm_v[2] > 0 ? (uint32_t)(tm_v[2] - 1) % SMP_N : ear_target(t) % SMP_N, j;
    const smp_t *sm = &smp[k];
    int32_t a = tm_v[0] < tm_v[1] ? tm_v[0] : tm_v[1], z = tm_v[0] < tm_v[1] ? tm_v[1] : tm_v[0];
    int32_t xa = 12 + 216 * a / 100, xb = 12 + 216 * z / 100;
    uint32_t s = fl_scene(pl_th[(uint32_t)(t - trk) % NTRK]);
    uint16_t bg = fl_sink(s), cut = RM_CREAM, ink = pl_ink(bg);
    static const char *const DO[3] = {"OCT+ ?", "OCT+ CUT", "OCT+ SAVE"};
    char b[32];
    if (sm->fr) fl_peaks(sm, 72); else memset(fl_pk, 0, sizeof fl_pk);
    pl_ground_h(92, bg);
    if (xa > 0) pl_sq(0, 0, xa, 92, cut);               /* (what CUT throws away: the other ink, whole height) */
    if (xb < 240) pl_sq(xb, 0, 240 - xb, 92, cut);
    fl_wave(fl_pk, 72, 12, 228, 56, 28, (uint32_t)(72 * a / 100), (uint32_t)((72 * z + 99) / 100), sm->fr ? 72u : 0u, ink,
            ux_mix(cut, RM_BLACK, 35));
    for (j = 0; j < 2u; j++) {                          /* START, END: posts */
        int32_t x = j ? xb : xa, hot = pl_card[j].hot;
        pl_sq(x - 1, 24, 3, 68, RM_BLACK);
        pl_disc(PL_Q(x) + 8, PL_Q(26), PL_Q(hot ? 8 : 5), RM_BLACK, 256, 0);
    }
    for (j = 0; j < NVOICE && sm->fr; j++) {            /* the voices reading it */
        const voice_t *v = &t->v[j];
        const ear_v_t *ev = EV(t, v);
        if (!v->active || ev->done || ev->slot[0] != k) continue;
        pl_disc(PL_Q(12 + (int32_t)((ev->pos[0] >> 16) % sm->fr * 216u / sm->fr)), PL_Q(56), PL_Q(7), RM_BLACK, 256, 0);
    }
    str_cpy(b, sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);
    j = (uint32_t)cv_text_on(10, PL_CAPY(M, 12), &AF_M, b, xa > 10 ? RM_BLACK : ink, xa > 10 ? cut : bg);
    if (sm->fr) {                                       /* how long, and how long after CUT */
        uint32_t ms = (uint32_t)(((uint64_t)sm->fr * 1000u << sm->sh) / 44100u);
        str_cpy(b, ms < 1000u ? "0" : "", sizeof b);
        fmt_fix(b + str_len(b), (int32_t)(ms / 10u), 2);
        if (a > 0 || z < 100) {
            uint32_t m2 = ms * (uint32_t)(z - a) / 100u;
            str_cat(b, m2 < 1000u ? "S > 0" : "S > ", sizeof b);
            fmt_fix(b + str_len(b), (int32_t)(m2 / 10u), 2);
        }
        str_cat(b, "S", sizeof b);
        cv_text_on((int32_t)j + 6, PL_CAPY(S, 12), &AF_S, b, xa > (int32_t)j + 40 ? RM_BLACK : ink, xa > (int32_t)j + 40 ? cut : bg);
    }
    {
        const char *d = DO[tm_v[3] % 3];
        int32_t w = text_w(&AF_S, d) + 14;
        pl_pill(232 - w, 4, w, 16, RM_BLACK, cut);
        pl_text_f(232 - w / 2, 12, &AF_S, d, RM_CREAM, RM_BLACK);
    }
    fl_slots(k, 1u);
}
/* (beta51, the owner's mock "capas") EDIT > PUNCH (DRUM-S): the hit as three flat layers, mirrored round the middle:
 * BOOM cobalt, the widest and longest, behind; the body red (PUNCH swells it, DRIVE squares its top off); SNAP yellow
 * in front, short; each hit drawn out again from the left */
C2_FN static void pm_punch(void)
{
    uint32_t ti = song.sel % NTRK;
    const int16_t *pk = ds_pk[ti];
    int32_t x, rev = pl_th[ti] ? (int32_t)(anim_at - pl_th[ti]) * 240 / 260 : 240, knee = 80 - pk[DP_DRIVE] * 44 / 100;
    pl_ground(RM_BLACK);
    if (rev > 240 || rev < 0) rev = 240;
    for (x = 0; x < rev; x += 2) {
        int32_t u = x * 1000 / 240, e = 1000 - u, h, hb, hs;
        e = e * e / 1000 * (1000 + pk[DP_PUNCH] * 8 * (u > 30 && u < 500)) / 1000;
        h = e * 80 / 1000;
        if (h > knee) h = knee + (h - knee) * (100 - pk[DP_DRIVE]) / 300;
        if (pk[DP_DRIVE]) h += (80 - h) * pk[DP_DRIVE] / 300;
        hb = pk[DP_BOOM] * (1000 - u / 2) / 1000 * 86 / 100;
        hs = h * (1000 - u) / 1000 * (35 + pk[DP_SNAP] / 2) / 100 + (x < 14 ? pk[DP_SNAP] * 30 / 100 * (14 - x) / 14 : 0);
        if (hb > 86) hb = 86;
        if (h > 84) h = 84;
        if (hs > h - 3) hs = h - 3;
        if (hb > h) pl_sq(x, 60 - hb, 2, 2 * hb, RM_COBALT);
        if (h > 0) pl_sq(x, 60 - h, 2, 2 * h, RM_RED);
        if (hs > 0) pl_sq(x, 60 - hs, 2, 2 * hs, RM_YEL);
    }
    cv_text_on(8, PL_CAPY(M, PL_YT + 12), &AF_M, "BOOM", RM_CREAM, pl_px(8, PL_YT + 12));
    cv_text_on(8, PL_CAPY(M, PL_YB - 12), &AF_M, "SNAP", RM_YEL, pl_px(8, PL_YB - 12));
}
/* (beta44) EDIT > MORPH: the part a big disc at the left, TO's sound one at the right, each as big as how much of it is
 * heard (MOVE: live, swinging); TO's waveform across between them in its ink; BLEND drawn: XFADE the two apart, LAYER
 * B on top of A, RING two rings, one in the other, FOLLOW B's wave as tall as the part is loud */
C2_FN static void pm_mo(void)
{
    uint32_t ti = song.sel % NTRK, s = fl_scene(pl_th[ti]), k = (uint32_t)clamp(mo_v[ti][1], 0, 15), bl = (uint32_t)mo_v[ti][2] & 3u;
    int32_t m = clamp(mo_v[ti][0], 0, 100), ra, rb, xa = 60, xb = 180;
    uint16_t bg = fl_sink(s), ca = fl_sink(s + 2u), cb = fl_sink(s + 4u), ink = pl_ink(bg);
    const smp_t *sm = &smp[k];
    char b[24];
    if (mo_v[ti][3] > 0) {                              /* (MOVE: where the triangle is now) */
        uint32_t tri = ear_mo[ti].ph >> 16;
        tri = tri & 0x8000u ? 0xFFFFu - tri : tri;
        m = m * (int32_t)tri >> 15;
    }
    ra = 12 + (100 - m) * 30 / 100;
    rb = 12 + m * 30 / 100;
    if (bl == MB_LAYER || bl == MB_RING) { xa = 120 - m * 30 / 100; xb = 120 + (100 - m) * 30 / 100; }
    pl_ground_h(92, bg);
    if (sm->fr) fl_peaks(sm, 48); else memset(fl_pk, 0, sizeof fl_pk);
    fl_wave(fl_pk, 48, 12, 228, 56, bl == MB_FOLLOW ? 8 + (int32_t)(ear_mo[ti].ef >> 9) : 8 + m / 5, 0, 48, sm->fr ? 48u : 0u, cb, cb);
    if (bl == MB_RING) {
        fl_blob(PL_Q(xa), PL_Q(56), PL_Q(ra + 10), PL_Q(ra + 10), ca);
        fl_blob(PL_Q(xa), PL_Q(56), PL_Q(ra), PL_Q(ra), bg);
        fl_blob(PL_Q(xb), PL_Q(56), PL_Q(rb + 10), PL_Q(rb + 10), cb);
        fl_blob(PL_Q(xb), PL_Q(56), PL_Q(rb), PL_Q(rb), bg);
    } else {
        fl_blob(PL_Q(xa), PL_Q(56), PL_Q(ra), PL_Q(ra), ca);
        fl_blob(PL_Q(xb), PL_Q(56), PL_Q(rb), PL_Q(rb), cb);
    }
    pl_disc(PL_Q(30 + m * 180 / 100), PL_Q(86), PL_Q(5), RM_BLACK, 256, 0);   /* (where it is between the two) */
    str_cpy(b, "> ", sizeof b);
    str_cat(b, sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 14);
    cv_text_on(10, PL_CAPY(L, 12), &AF_L, "MORPH", ink, bg);
    cv_text_on(120, PL_CAPY(M, 12), &AF_M, b, ink, bg);
}
/* (beta44) EDIT > RESAMPLE: where from, large, an arrow of balls travelling to the slot it goes into (its waveform);
 * recording, the screen filling red from the left as far as it got; the slots' strip */
C2_FN static void pm_rs(void)
{
    const track_t *t = TSEL;
    uint32_t st = srec.st, k = st != RQ_OFF ? srec.slot : rs_v[2] > 0 ? (uint32_t)(rs_v[2] - 1) % SMP_N : ear_target(t) % SMP_N, i;
    uint32_t s = fl_scene(pl_rdone) + 1u, src = st != RQ_OFF ? srec.src : (uint32_t)clamp(rs_v[0], 0, 9);
    uint16_t bg = st == RQ_WAIT ? RM_YEL : fl_sink(s), ink = pl_ink(bg);
    const smp_t *sm = &smp[k];
    char b[24];
    pl_ground_h(92, bg);
    if (st == RQ_REC)
        pl_sq(0, 0, (int32_t)(srec.e.n * 240u / (srec.want | 1u)), 92, RM_RED);
    if (sm->fr && st != RQ_REC) {
        fl_peaks(sm, 32);
        fl_wave(fl_pk, 32, 140, 228, 56, 22, 0, 32, 32u, ink, ink);
    }
    for (i = 0; i < 5u; i++) {                          /* (the arrow: balls going from the source to the slot) */
        int32_t x = 70 + (int32_t)((anim_at / 8u + i * 14u) % 70u);
        pl_disc(PL_Q(x), PL_Q(56), PL_Q(3 + (int32_t)i % 3), ink, 256, 0);
    }
    cv_text_on(10, PL_CAPY(L, 44), &AF_L, FL_SRC[src % 10u], ink, bg);
    str_cpy(b, "> ", sizeof b);
    fmt_cat(b, (int32_t)k + 1);
    cv_text_on(10, PL_CAPY(M, 12), &AF_M, b, ink, bg);
    str_cpy(b, st == RQ_WAIT ? pl_tr("ESPERA", "WAIT") : st == RQ_REC ? "REC" : rs_v[3] ? "OCT+ GO" : "DO: GO", sizeof b);
    {
        int32_t w = text_w(&AF_S, b) + 14;
        pl_pill(232 - w, 4, w, 16, ink, bg);
        pl_text_f(232 - w / 2, 12, &AF_S, b, bg, ink);
    }
    fl_slots(k, 1u);
}

/* (beta46) FX > SLICER (docs/JIANT-EAR.es.md 0.55): its steps as 16 blocks. SEQ: a step's ink its RPT, cut into as many
 * bands as it repeats; a mark under it for each modifier; the step edited a bar over it, the one playing black; past LEN
 * faint; the step edited spelled out at the foot. GATE / STUT: the pattern's open steps */
/* (beta46) the stutter's ink now: the playing step's (by RPT; every other repeat darker where a repeat is long enough to
 * see; GATE's and CHOP's shut half black); STUT and GATE: their ink on a step that cuts. None: 0 */
static int pl_flash(uint16_t *bg)
{
    uint32_t mode = (uint32_t)song.g[G_SLMODE] & 3u, want = 8u, h, p;
    if (fl_mode() == 1u || pl_kind() != PM_SLCR) return 0;   /* (FLASH OFF: never) */
    if (mode && song.playing) {                         /* (beta48: no black gate, no shading each repeat: the step's
                                                         * ink, at most 3 changes a second, faded in) */
        if (mode != SL_SEQ) want = (sl_pattern() >> (sl.idx % 16u)) & 1u ? 1u : 8u;
        else if (sq.fx) want = (uint32_t)clamp(sq_v[sq.i % SQ_N][0], 0, 7);
    }
    h = fl_hold(want);
    p = fl_hp;
    if (h == 8u && (p == 8u || fl_fade(fl_ht) >= 100)) return 0;
    *bg = fl_hmix(h < 8u ? fl_ink(h + 1u) : ux.bg, p < 8u ? fl_ink(p + 1u) : ux.bg);
    return 1;
}
/* (beta62, the owner: "paginas que no sean tan simples y alegres: espinas, glitches, ruido de color") FX GATE: two jaws
 * of thorns, red from above and bone from below, crooked and interleaved, round a yellow scribble (the sound); while a
 * gate is shut they bite, the thorns closing on it; open (the return heard) they spread; both GATEs at 0: wide open */
static void pm_gate(void)
{
    int32_t g = pl_r(0) > pl_r(1) ? pl_r(0) : pl_r(1), e = 0, gap, k, x;
    uint32_t open = !g || gt_h[0] || gt_h[1];
    int16_t q[6];
    for (k = 0; k < (int32_t)NTRK; k++) e += pl_env((uint32_t)k);
    e = e > 1000 ? 1000 : e;
    gap = open ? 50 - g * 20 / 1000 : 6 + (int32_t)(pl_hash(anim_at / 90u) % 5u);
    pl_ground(RM_BLACK);
    for (x = 0, k = 0; x < 248; x += 6, k++) {          /* the sound: a scribble, as loud as it is, squeezed by the jaws */
        int32_t a = (int32_t)(pl_hash((uint32_t)k * 31u + anim_at / 50u) % 41u) - 20, y = 60 + a * (4 + e * gap / 1000) / 20;
        if (k) pl_seg(PL_Q(x - 6), q[0], PL_Q(x), PL_Q(y), 20, RM_YEL);
        q[0] = (int16_t)PL_Q(y);
    }
    for (k = 0; k < 13; k++) {                          /* the thorns: from above, then below (between the others) */
        uint32_t h = pl_hash((uint32_t)k * 2654435761u + 7u);
        int32_t cx = k * 20 + 4, len = (int32_t)(h % 16u), lean = (int32_t)(h >> 8 & 15u) - 7, j;
        for (j = 0; j < 2; j++) {
            int32_t tip = j ? 60 + gap - len / 2 + (int32_t)(h >> 16 & 7u) : 60 - gap + len / 2 - (int32_t)(h >> 20 & 7u), base = j ? PL_YB : PL_YT;
            int32_t bx = cx + (j ? 10 : 0), w = 8 + (int32_t)(h >> (12 + j * 4) & 3u) * 2;
            q[0] = (int16_t)PL_Q(bx - w); q[1] = (int16_t)PL_Q(base); q[2] = (int16_t)PL_Q(bx + w); q[3] = (int16_t)PL_Q(base);
            q[4] = (int16_t)PL_Q(bx + lean); q[5] = (int16_t)PL_Q(tip);
            pl_poly(q, 3, j ? ux_mix(RM_BLACK, RM_CREAM, 78) : RM_RED, 256);
            q[0] = (int16_t)PL_Q(bx + lean / 2 - 3); q[1] = (int16_t)PL_Q((base + tip) / 2); q[2] = (int16_t)PL_Q(bx + lean / 2 + 3);   /* a barb */
            q[3] = (int16_t)PL_Q((base + tip) / 2 + (j ? 6 : -6)); q[4] = (int16_t)PL_Q(bx + lean + (k & 1 ? 9 : -9)); q[5] = (int16_t)PL_Q((base + tip) / 2 + (j ? -4 : 4));
            pl_poly(q, 3, j ? ux_mix(RM_BLACK, RM_CREAM, 78) : RM_RED, 256);
        }
    }
}
/* (beta62) a band of rows y0 .. y0 + h slipped dx px sideways (the glitch) */
static void pl_slip(int32_t y0, int32_t h, int32_t dx)
{
    int32_t y, x;
    for (y = y0; y < y0 + h && dx; y++) {
        uint16_t *r;
        if (y + cv_oy < 0 || y + cv_oy >= (int32_t)cv_h) continue;
        r = &cv_px[(uint32_t)(y + cv_oy) * cv_w];
        if (dx > 0) for (x = (int32_t)cv_w - 1; x >= dx; x--) r[x] = r[x - dx];
        else for (x = 0; x < (int32_t)cv_w + dx; x++) r[x] = r[x - dx];
    }
}
/* (beta62) colour noise: n specks of s px, the night's inks dimmed to pct, a new throw every 80 ms, over rows y0 .. y1 */
static void pl_noise(uint32_t n, int32_t s, int32_t pct, int32_t y0, int32_t y1, uint32_t seed)
{
    uint32_t i, f = anim_at / 80u * 40503u + seed;
    for (i = 0; i < n; i++) {
        uint32_t h = pl_hash(i * 2654435761u + f);
        pl_sq((int32_t)(h % 240u) / s * s, y0 + (int32_t)((h >> 8) % (uint32_t)(y1 - y0)) / s * s, s, s, ux_mix(RM_BLACK, PL_NI[(h >> 24) % 7u], pct));
    }
}
/* (beta49, B4: edge to edge) the stutter's 16 steps fill the whole middle, 1 px of the ground between them: each in its
 * RPT's ink with a band a repeat; OFF dark; past LEN darker; a mark a modifier in the step's foot; the step playing
 * hollow (its frame), the one edited a cream bar over it. GATE, STUT: the pattern's steps that cut */
C2_FN static void pm_slcr(void)
{
    uint32_t mode = (uint32_t)song.g[G_SLMODE] & 3u, seq = mode == SL_SEQ, len = seq ? (uint32_t)clamp(sq_len, 1, 16) : 16u;
    uint32_t sel = (uint32_t)(sq_ui[0] - 1) % SQ_N, pat = sl_pattern(), i, k;
    uint32_t play = mode && song.playing ? (seq ? sq.i : sl.idx % 16u) : 99u, edit = seq && cur_page()->id[0] == ID_SQ0;
    int32_t H = (int32_t)cv_h;
    pl_sq(0, 0, 240, H, T_BG);
    for (i = 0; i < 16u; i++) {
        int32_t x = (int32_t)i * 15, w = 14;
        uint32_t r = seq ? (uint32_t)clamp(sq_v[i][0], 0, 7) : 0u, on = seq ? (uint32_t)sq_fx(i) : ((pat >> i) & 1u) && mode;
        uint16_t c = i >= len ? pl_faint(8) : !on ? pl_faint(18) : pl_fl ? T_TEXT : seq ? (r ? fl_ink(r + 1u) : pl_faint(60)) : fl_ink(2);
        if (i == 15u) w = 15;
        pl_sq(x, 0, w, H, c);
        if (r && i < len && i != play) {                /* (its repeats: bands) */
            uint32_t n = SQ_RPT[r];
            for (k = 1; k < n; k++) pl_sq(x, H * (int32_t)k / (int32_t)n, w, 1, T_BG);
        }
        if (seq && i < len)
            for (k = 0; k < 4u; k++)
                if (sq_v[i][k + 1u] > 0) pl_sq(x + 3, H - 8 - (int32_t)k * 7, w - 6, 4, i == play ? T_TEXT : pl_ink(c));
        if (i == play) {                                /* (playing: hollow, a frame) */
            pl_sq(x, 0, w, H, T_BG);
            pl_sq(x, 0, w, 3, T_TEXT); pl_sq(x, H - 3, w, 3, T_TEXT); pl_sq(x, 0, 3, H, T_TEXT); pl_sq(x + w - 3, 0, 3, H, T_TEXT);
        }
        if (edit && i == sel) pl_sq(x, 0, w, 6, i == play ? T_TEXT : RM_CREAM == c ? RM_BLACK : RM_CREAM);
    }
    pl_noise(mode ? 220u : 130u, 3, 85, 0, H, 5u);     /* (beta62) colour noise over it; cutting: the rows slip */
    if (play < 16u && !pl_fl)
        for (k = 0; k < 4u; k++) {
            uint32_t h = pl_hash(anim_at / 60u * 31u + k * 977u);
            pl_slip((int32_t)(h % (uint32_t)H), 2 + (int32_t)(h >> 8 & 15u), (int32_t)(h >> 16 & 31u) - 15);
        }
}

/* ------------------------------------------------------ the FX and the engines' pages (beta20) --- */
/* (docs/JIANT-EAR.es.md 0.29) Every FX page an object of its own, moving (the echoes travelling, the space rippling, the
 * wave clipped, the chorus's rings turning, the master pumping, the EQ's hills, the tape's reels), drawn from the FX's
 * own values; the engines' pages (and any page left) a composition of four shapes, each in the colour of the knob that
 * moves it, over the engine's motif */
static int32_t pl_g(uint32_t id)                        /* a global's value, 0 .. 1000 */
{
    const param_desc_t *d = &GP[id];
    int32_t s = d->max - d->min;
    return s > 0 ? (clamp(song.g[id], d->min, d->max) - d->min) * 1000 / s : 0;
}
static int pl_has(uint32_t c) { return pl_card[c & 3u].r >= 0 && (pl_card[c & 3u].l[0] || pl_card[c & 3u].v[0]); }
static uint16_t pl_tone(int32_t v)                      /* 0 .. 1000: cobalt, sky, paper (dark to bright) */
{
    return v < 500 ? ux_mix(RM_COBALT, RM_SKY, v / 5) : ux_mix(RM_SKY, RM_CREAM, (v - 500) / 5);
}
/* (beta61, the owner: "le falta movimiento o rediseno") DELAY: on the night, the sound a cream ball at the left; its
 * repeats a row of balls after it, as far apart as TIME, smaller and dimmer as FEEDBK lets them die; each one hops in
 * its turn (a hop a repeat, the sound first), so a wave runs along the row and starts again; TONE their ink (dark sky to
 * bright yellow), MIX how strong; PING up and down in turn; DIGITAL squares, REVERSE rings. Never empty: they rest on
 * the floor between hops */
C2_FN static void pm_echo(void)
{
    static const uint16_t TI[3] = {RM_COBALT, RM_SKY, RM_YEL};
    int32_t tm = pl_g(G_DTIME), fq = pl_g(G_DFDBK) * 1229 / 1000, mx = pl_g(G_DMIX), amp = 1024, n, x;
    uint32_t typ = (uint32_t)song.g[G_DTYPE], ping = (uint32_t)song.g[G_DPING], per = 140u + (uint32_t)tm / 4u, t;
    uint16_t ic = TI[pl_g(G_DCOLOR) * 3 / 1001];
    pl_ground(RM_BLACK);
    pl_sq(0, 111, 240, 2, ux_mix(RM_BLACK, RM_CREAM, 18));
    for (n = 0, x = 24; n < 12 && x < 236 && amp >= 90; n++) {
        int32_t r = n ? 5 + amp * 11 / 1024 : 18, h = 20 + amp * 66 / 1024, y;
        t = (anim_at + 100000u - (uint32_t)n * per) % (per * 14u);
        y = t < per ? h * 4 * (int32_t)t * (int32_t)(per - t) / (int32_t)(per * per) : 0;
        if (ping && (n & 1)) y = -y;
        y = 110 - r - y;
        {
            uint16_t c = n ? ux_mix(RM_BLACK, ic, 30 + amp * (30 + mx * 40 / 1000) / 1024) : RM_CREAM;
            if (!n || typ == 0u) pl_disc(PL_Q(x), PL_Q(y), PL_Q(r), c, 256, 0);
            else if (typ == 1u) pl_sq(x - r, y - r, 2 * r, 2 * r, c);
            else pl_ring(PL_Q(x), PL_Q(y), PL_Q(r), PL_Q(2), c, 256);
        }
        x += n ? 4 + 2 * r + tm / 50 : 30 + tm / 40;
        if (n) amp = amp * fq / 1024;
        if (amp > 1300) amp = 1300;
    }
}
/* (beta55, the owner: "space puede mejorar") REVERB, REVERB 2: the space as rings of balls going out of a yellow
 * ball over the night, filling the picture: as far as SIZE, smaller and dimmer as they go and gone sooner with DAMP,
 * PRE a gap round the ball, WIDE stretching them, MOD wobbling them; each ring an ink (sky, lilac, pink); SPRING
 * (and the rest): squares */
C2_FN static void pm_space(void)
{
    static const uint16_t RC[3] = {RM_SKY, RM_LILAC, RM_PINK};
    int32_t sz = pl_g(G_RSIZE), dm = pl_g(G_RDAMP), pre = pl_g(G_RPRE), md = pl_g(G_RMOD), wd = pl_g(G_RWIDE), k,
            mx = 40 + sz * 120 / 1000, g = 18 + pre * 26 / 1000;
    uint32_t typ = (uint32_t)song.g[G_RTYPE], cy = (uint32_t)(anim_at / 12u);
    pl_ground(RM_BLACK);
    for (k = 0; k < 6; k++) {
        uint32_t ph = cy + (uint32_t)k * (uint32_t)mx / 6u, ring = ph / (uint32_t)mx;
        int32_t r = g + (int32_t)(ph % (uint32_t)mx), f = 1000 - (r - g) * 1000 / mx, i, n, d;
        f = f - (r - g) * dm / mx;                      /* (DAMP: gone sooner) */
        if (f <= 60) continue;
        d = PL_Q(1) + f * PL_Q(5) / 1000;
        n = 6 + r / 5;
        for (i = 0; i < n; i++) {
            uint32_t a = (uint32_t)i * 65536u / (uint32_t)n + ring * 5000u;
            int32_t w = r + md * og_sin((a * 3u + anim_at * 20u) & 0xFFFFu) / 32768 * 10 / 1000;
            int32_t x = 120 + w * og_cos(a & 0xFFFFu) / 32768 * (1000 + wd) / 1000, y = 60 + w * og_sin(a & 0xFFFFu) / 32768 * 3 / 4;
            uint16_t c = ux_mix(RM_BLACK, RC[ring % 3u], 25 + f * 75 / 1000);
            if (typ) pl_sq(x - d / 16, y - d / 16, d / 8 + 1, d / 8 + 1, c);
            else pl_disc(PL_Q(x), PL_Q(y), d, c, 256, 0);
        }
    }
    pl_disc(PL_Q(120), PL_Q(60), PL_Q(12), RM_YEL, 256, 0);
}
/* (beta51, the owner's mock "una onda que se va enredando") FX DIST: three red waves, tidy with little DIST, a tangled
 * scribble at full; TYPE how sharp their corners (SOFT round, HARD and FOLD broken); TONE their red toward orange;
 * NOISE another, yellow scribble over them */
C2_FN static void pm_dist(void)
{
    int32_t dr = pl_r(0), ty = pl_r(1), tn = pl_r(2), nz = pl_r(3), k, i, n = 30 + (ty > 333 ? -10 : 0) + dr / 20, jx, jy;
    uint32_t sd = anim_at / 140u;
    pl_ground(RM_BLACK);
    for (k = 0; k < (nz > 20 ? 4 : 3); k++) {
        int32_t px = 0, py = 0, m = k < 3 ? dr : (dr + nz) / 2 + 300;
        uint16_t c = k < 3 ? ux_mix(RM_RED, PL_ORANGE, tn * 70 / 1000) : RM_YEL;
        jx = m * m / 1000 * m / 1000 * 120 / 1000;     /* (tidy up to half, then the tangle) */
        jy = m * m / 1000 * m / 1000 * 90 / 1000 + 1;
        for (i = 0; i <= n; i++) {
            uint32_t h = pl_hash((uint32_t)(k * 977 + i) + sd * 7919u);
            int32_t x = i * 240 / n + (int32_t)(h % (uint32_t)(2 * jx + 1)) - jx,
                    y = 60 + (k < 3 ? (k - 1) * 30 : 0) + og_sin((anim_at * 30u + (uint32_t)i * 65536u / (uint32_t)n * 2u) & 0xFFFFu) * 18 / 32768 +
                        (int32_t)((h >> 11) % (uint32_t)(2 * jy + 1)) - jy;
            if (i) pl_seg(PL_Q(px), PL_Q(py), PL_Q(x), PL_Q(y), 20, c);
            px = x;
            py = y;
        }
    }
}
/* CHORUS: three rings, sky, pink, yellow (lights: white where all meet), turning round each other as fast as RATE,
 * as far apart as DEPTH, spread across by STEREO, as strong as MIX; dots riding them */
C2_FN static void pm_chor(void)
{
    static const uint16_t C[3] = {RM_SKY, RM_PINK, RM_YEL};
    int32_t rt = pl_r(0), dp = pl_r(1), st = pl_r(2), mx = pl_r(3), k, i;
    uint32_t a0 = anim_at * (uint32_t)(4 + rt / 12);
    for (k = 0; k < 3; k++) {
        uint32_t a = a0 + (uint32_t)k * 21845u;
        int32_t cx = 120 + (6 + dp * 22 / 1000) * og_cos(a & 0xFFFFu) / 32768 * (600 + st) / 1000, cy = 64 + (6 + dp * 22 / 1000) * og_sin(a & 0xFFFFu) / 32768 / 2;
        int32_t r = 30 + mx * 14 / 1000;
        pl_ring(PL_Q(cx), PL_Q(cy), PL_Q(r), PL_Q(5), C[k], 256);
        for (i = 0; i < 6; i++) {
            uint32_t b = (uint32_t)i * 10923u + a * 2u;
            pl_disc(PL_Q(cx + (r + 9) * og_cos(b & 0xFFFFu) / 32768), PL_Q(cy + (r + 9) * og_sin(b & 0xFFFFu) / 32768), 18, C[k], 256, 2);
        }
    }
}
/* (beta61) MASTER: the six tracks as small balls going round a big red one, each as big as it plays, falling into it on
 * its hits (all into one); the big ball on the beat: CLIP cuts it flat top and bottom, PUNCH throws a ring off it on each
 * beat, DUCK squeezes it after the beat and lets it go as slowly as RELEASE */
C2_FN static void pm_mst(void)
{
    int32_t cl = pl_r(0), pu = pl_r(1), du = pl_r(2), rl = pl_r(3), bpm = song.g[G_BPM] > 0 ? song.g[G_BPM] : 120, k;
    uint32_t per = 60000u / (uint32_t)bpm, t = anim_at % per;
    int32_t rel = 60 + rl * 5, sq = t < (uint32_t)rel ? du * (rel - (int32_t)t) / rel : 0, r = 36 - sq * 16 / 1000, cut = 36 - cl * 20 / 1000;
    pl_ground(RM_BLACK);
    for (k = 0; k < (int32_t)NTRK; k++) {               /* the tracks round it, pulled in by their sound */
        uint32_t a = anim_at * 9u + (uint32_t)k * 10923u;
        int32_t e = pl_env((uint32_t)k), d = 84 - e * 30 / 1000;
        uint16_t c = TRK_COL[k] == RM_BLACK ? RM_CREAM : TRK_COL[k];
        pl_disc(PL_Q(120) + d * og_cos(a & 0xFFFFu) / 2048, PL_Q(60) + d * og_sin(a & 0xFFFFu) / 3072, PL_Q(5 + e * 7 / 1000), c, 256, 0);
    }
    pl_disc(PL_Q(120), PL_Q(60), PL_Q(r), RM_RED, 256, 0);
    if (cut < r) {                                      /* (the clipper: the ball cut) */
        pl_sq(70, 60 - r - 2, 100, r - cut + 2, RM_BLACK);
        pl_sq(70, 60 + cut, 100, r - cut + 3, RM_BLACK);
        pl_sq(76, 60 - cut - 1, 88, 2, RM_YEL);
        pl_sq(76, 60 + cut, 88, 2, RM_YEL);
    }
    if (pu && t < 300u)                                 /* (PUNCH: the beat a ring thrown off it) */
        pl_ring(PL_Q(120), PL_Q(60), PL_Q(r + (int32_t)t * (10 + pu / 40) / 100), PL_Q(3), RM_YEL, 256);
}
/* (beta61) EQ: the sound as 26 columns of balls dancing with what plays, low at the left, high at the right; each band
 * lifts or sinks its columns as it boosts or cuts, in its knob's colour; its handle a big ball at its gain */
C2_FN static void pm_eq(void)
{
    int32_t c, x, i, e = 0;
    for (c = 0; c < (int32_t)NTRK; c++) e += pl_env((uint32_t)c);
    e = e > 1000 ? 1000 : e;
    pl_ground(RM_BLACK);
    for (i = 0, x = 6; i < 26; i++, x += 9) {
        int32_t g = 0, best = 0, bd = 999, y, h;
        for (c = 0; c < 4; c++) {
            int32_t d = x - (34 + c * 57), gc = clamp((pl_r((uint32_t)c) - 500) * 200 / 1000, -40, 50);
            if (d < 0) d = -d;
            if (d < bd) { bd = d; best = c; }
            if (d < 60) g += gc * (32768 + og_cos((uint32_t)((d * 32768 / 60) & 0xFFFF))) / 65536;
        }
        h = clamp(30 + g + (int32_t)(pl_hash((uint32_t)i * 7u + anim_at / 110u) % 30u) * (200 + e) / 1200, 4, 84);
        for (y = 0; y < h; y += 8) {
            pl_disc(PL_Q(x), PL_Q(60 - y), PL_Q(3), pl_ball((uint32_t)best), 256, 0);
            if (y) pl_disc(PL_Q(x), PL_Q(60 + y), PL_Q(3), ux_mix(RM_BLACK, pl_ball((uint32_t)best), 45), 256, 0);
        }
    }
    for (c = 0; c < 4; c++) {                           /* each band's handle, at its gain */
        int32_t g = clamp((pl_r((uint32_t)c) - 500) * 200 / 1000, -40, 50);
        pl_disc(PL_Q(34 + c * 57), PL_Q(60 - g), PL_Q(pl_card[c].hot ? 10 : 8), pl_ball((uint32_t)c), 256, 0);
        pl_ring(PL_Q(34 + c * 57), PL_Q(60 - g), PL_Q(pl_card[c].hot ? 12 : 10), 20, RM_CREAM, 256);
    }
}
/* (beta62) TAPE: colour noise, the hiss, denser and brighter with TAPE, its rows wavering with WOW; two black reels
 * turning in it, the tape between them a dark band */
C2_FN static void pm_tape(void)
{
    int32_t tp = pl_r(0), ww = pl_r(1), k, i, y;
    uint32_t a = anim_at * 30u + (uint32_t)(ww * og_sin((anim_at * 7u) & 0xFFFFu) / 32768 * 8);
    pl_ground(RM_BLACK);
    pl_noise(320u + (uint32_t)tp * 3u / 5u, 3, 38 + tp * 45 / 1000, PL_YT, PL_YB, 9u);
    for (y = PL_YT; y < PL_YB && ww; y += 6)            /* WOW: the rows waver */
        pl_slip(y, 6, ww * og_sin((uint32_t)(y * 2400) + anim_at * 45u) / 32768 * 7 / 1000);
    pl_sq(70, 92, 100, 8, ux_mix(RM_BLACK, RM_RED, 30 + tp / 25));
    for (k = 0; k < 2; k++) {
        int32_t cx = 70 + k * 100;
        pl_disc(PL_Q(cx), PL_Q(58), PL_Q(36), RM_BLACK, 256, 0);
        pl_ring(PL_Q(cx), PL_Q(58), PL_Q(36), 24, ux_mix(RM_BLACK, RM_CREAM, 60), 256);
        for (i = 0; i < 3; i++) {
            uint32_t b = a + (uint32_t)i * 21845u;
            pl_disc(PL_Q(cx + 22 * og_cos(b & 0xFFFFu) / 32768), PL_Q(58 + 22 * og_sin(b & 0xFFFFu) / 32768), PL_Q(6), k ? RM_SKY : RM_PINK, 256, 0);
        }
    }
}
/* (beta41; the owner: "mucho mejor, es por ahi, ahora dale asi entidad a cada motor") every page of an engine (all but
 * its own EDIT 1, MORPH, SOUND and REC) its figure, big and flat over a scene of strong ink that changes at each new
 * note: SAMPLER the spring, GRAIN discs going slowly round each other, DRUM-S its balls in a row, EXT bands breathing
 * with what comes in. The page's four knobs move the figure (0 .. 1000 each; none: the middle) */
static uint32_t fl_base(uint32_t e) { return e == ENGI_GRAIN ? 3u : e == ENGI_DRUM ? 1u : e == ENGI_INPUT ? 5u : 0u; }
static void pm_engine(void)
{
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, e = t->engine, s = fl_scene(pl_th[ti]) + fl_base(e), k;
    int32_t v[4], ex = fl_env(ti), i;
    uint16_t bg = fl_sink(s);
    for (k = 0; k < 4u; k++) v[k] = pl_has(k) ? pl_r(k) : 500;
    pl_ground(bg);
    if (e == ENGI_SAMPLE) {                             /* the spring: KNOB 1 how tall, 2 how long, 3 how thick, 4 the lean */
        static const uint8_t R[4] = {1, 3, 4, 5};
        int32_t n = 5 + v[1] * 7 / 1000, half = 40 + v[1] * 64 / 1000 + ex * 14 / 1000, ry = 16 + v[0] * 30 / 1000 + ex * 12 / 1000, rr[14];
        int32_t th = PL_Q(1) + v[2] * PL_Q(3) / 1000, sh = (v[3] - 500) * 12 / 500;
        uint16_t cc[14];
        fl_blob(PL_Q(120), PL_Q(60), PL_Q(30 + ex * 60 / 1000 + v[0] * 20 / 1000), PL_Q(30 + ex * 60 / 1000 + v[0] * 20 / 1000), fl_sink(s + 2u));
        for (i = 0; i < n; i++) {                       /* (beta61: a coil; KNOB 4 a wave running through it) */
            rr[i] = PL_Q(ry + sh * og_sin(((uint32_t)i * 9000u + anim_at * 20u) & 0xFFFFu) / 32768);
            cc[i] = fl_sink(s + R[(uint32_t)i * 4u / (uint32_t)n]);
        }
        pl_coil(120 - half, 120 + half, 60, (uint32_t)n, rr, cc, th, bg);
    } else if (e == ENGI_GRAIN) {                       /* discs: KNOB 1 how many, 2 how big, 3 how far apart, 4 how fast */
        int32_t n = 3 + v[0] * 5 / 1000, r = 16 + v[1] * 26 / 1000 + ex * 10 / 1000, sp = 8 + v[2] * 70 / 1000;
        uint32_t rot = anim_at * (uint32_t)(2 + v[3] * 14 / 1000);
        for (i = 0; i < n; i++) {
            uint32_t a = (uint32_t)i * 65536u / (uint32_t)n + rot;
            fl_blob(PL_Q(120) + sp * og_cos(a & 0xFFFFu) / 2048, PL_Q(60) + sp * og_sin(a & 0xFFFFu) / 4096, PL_Q(r), PL_Q(r),
                    fl_sink(s + 1u + (uint32_t)i % 5u));
        }
    } else if (e == ENGI_DRUM) {                        /* the balls: each as big as its knob (KNOB 1 .. 4 twice), hits bounce */
        uint32_t last = 8u, lt = 0, o;
        for (k = 0; k < 8u; k++)
            if (pl_lh[k] && (last == 8u || (int32_t)(pl_lh[k] - lt) > 0)) { last = k; lt = pl_lh[k]; }
        if (last < 8u && fl_mode() != 1u) {             /* (beta48: at most 3 a second) */
            uint32_t h = fl_hold(last);
            bg = fl_hmix(h < 8u ? fk_col(h) : bg, fl_hp < 8u ? fk_col(fl_hp) : bg);
            pl_ground(bg);
        }
        for (o = 0; o < 8u; o++) {
            int32_t sq = 0, hy = 0, r = PL_Q(12 + v[o & 3u] * 12 / 1000), rx, ry;
            uint16_t c;
            k = last < 8u ? (last + 1u + o) % 8u : o;
            if (pl_lh[k] && anim_at - pl_lh[k] < 2200u)
                hy = fl_hop(anim_at - pl_lh[k], 40, &sq);
            rx = r + r * sq / 256;
            ry = r - r * sq / 256;
            c = fk_col(k);
            if (c == bg) c = pl_ink(bg);
            fl_blob(PL_Q(FK_X(k)), PL_Q(104) - ry - hy, rx, ry, c);
        }
    } else {                                            /* (beta51, the owner's mock "un estallido de rayas") EXT: a burst
                                                         * of rays from the middle, each as long as what comes in (each
                                                         * its own share, moving), GAIN (KNOB 1) lengthens them all */
        pl_ground(RM_BLACK);
        for (k = 0; k < 28u; k++) {
            uint32_t h = pl_hash(k * 131u + anim_at / 120u), a = k * 65536u / 28u + (pl_hash(k) & 1023u);
            int32_t l = 10 + v[0] * 30 / 1000 + ex * (40 + (int32_t)(h % 110u)) / 1000;
            pl_seg(PL_Q(120), PL_Q(60), PL_Q(120) + og_cos(a & 0xFFFFu) * PL_Q(l) / 32768, PL_Q(60) + og_sin(a & 0xFFFFu) * PL_Q(l) / 32768,
                   18, PL_NI[k % 8u]);
        }
        pl_disc(PL_Q(120), PL_Q(60), PL_Q(3), RM_BLACK, 256, 0);
    }
}
/* (beta41) DRUM-S's MORPH page: two giant discs, A (the kit's sound) on the left and B (where TO sends it) on the
 * right, each as big as it sounds in the mix MORPH makes, overlapping in the middle; their names large */
static void pm_morph(void)
{
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, kit = (uint32_t)clamp(t->p[P_E0], 0, 1), to = (uint32_t)clamp(t->p[P_E6], 0, 16), k;
    uint32_t s = fl_scene(pl_th[ti]) + 1u;
    int32_t st = 0, mo = clamp(t->p[P_E4], 0, 127), ex = fl_env(ti);
    uint32_t lane = drums_lane(t, ear_last_note[ti] ? ear_last_note[ti] : 36u, &st), sl[2];
    uint16_t bg = fl_sink(s), ink = pl_ink(bg);
    char b[24];
    sl[0] = kit * 8u + lane;
    sl[1] = to ? to - 1u : (kit ^ 1u) * 8u + lane;
    pl_ground(bg);
    for (k = 0; k < 2u; k++) {
        int32_t w = k ? mo : 127 - mo, r = 18 + w * 46 / 127 + ex * 8 / 1000;
        fl_blob(PL_Q(k ? 160 : 80), PL_Q(64), PL_Q(r), PL_Q(r), fl_sink(s + (k ? 3u : 1u)));
    }
    for (k = 0; k < 2u; k++) {
        const smp_t *sm = smp_get(sl[k]);
        b[0] = (char)('A' + k);
        b[1] = ' ';
        b[2] = ' ';
        str_cpy(b + 3, sm && sm->fr ? sm->nm : pl_tr("VACIO", "EMPTY"), 12);
        if (k) { const aafont_t *f = pl_face(b, 150); cv_text_r(232, f == &AF_L ? PL_CAPY(L, 108) : PL_CAPY(M, 108), f, b, ink, bg); }
        else { const aafont_t *f = pl_face(b, 220); cv_text_on(10, f == &AF_L ? PL_CAPY(L, 12) : PL_CAPY(M, 12), f, b, ink, bg); }
    }
    str_cpy(b, "MORPH ", sizeof b);
    fmt_cat(b, mo * 100 / 127);
    str_cat(b, "%", sizeof b);
    cv_text_on(10, PL_CAPY(M, 108), &AF_M, b, ink, bg);
    (void)to;
}
/* any page left (the engines' EDIT 2 .., the rest of FX): four shapes, each the colour of the knob that moves it: KNOB 1
 * a disc (its size), KNOB 2 a band (its angle), KNOB 3 a halftone (its dots), KNOB 4 confetti in orbit (how many, how
 * far); the knob being turned pulses. Under them the engine's motif: DRUM-S's eight dots, SAMPLER's ovals, GRAIN's
 * grains, EXT's wave. The page's name sets where each lies */
static void pm_sculpt(void)
{
    const page_t *pg = cur_page();
    if (pg->fam == FAM_EDIT) {                          /* (beta41) the engine's own figure */
        pm_engine();
        return;
    }
    uint32_t sd = str_hash(0x9E3779B9u, pg->title) + (pg->fam == FAM_EDIT ? TSEL->engine * 77u : 0u), e = TSEL->engine, i;
    int32_t cx = 70 + (int32_t)(sd % 60u), cy = 60 + (int32_t)(sd >> 8 & 15u), pul = (int32_t)(anim_at / 3u & 255u);
    pul = pul < 128 ? pul : 255 - pul;
    if (pg->fam == FAM_EDIT) {                          /* the motif, faint */
        uint16_t m = ux_mix(T_BG, T_TEXT, 40);   /* ((beta30) stronger) */
        if (e == ENGI_DRUM) for (i = 0; i < 8u; i++) pl_disc(PL_Q(20 + (int32_t)i * 28), PL_Q(116), PL_Q(4), m, 256, 0);
        else if (e == ENGI_SAMPLE) for (i = 0; i < 14u; i++) pl_oval(PL_Q(16 + (int32_t)i * 15), PL_Q(112), PL_Q(4), PL_Q(4 + (int32_t)(pl_hash(i) % 9u)), m, 256);
        else if (e == ENGI_GRAIN) for (i = 0; i < 40u; i++) { uint32_t h = pl_hash(i * 7u + anim_at / 120u); pl_disc(PL_Q((int32_t)(h % 240u)), PL_Q(100 + (int32_t)(h >> 8) % 26), 10 + (int32_t)(h >> 16 & 15u), m, 256, 0); }
        else for (i = 0; i < 80u; i++) pl_disc(PL_Q(3 * (int32_t)i), PL_Q(114) - og_sin((i * 1800u + anim_at * 30u) & 0xFFFFu) * 6 * 16 / 32768, 10, m, 256, 0);
    }
    if (pl_has(2)) {                                    /* KNOB 3: a halftone, its dots as big as its value, a wave through */
        int32_t x, y, hx = 120 + (int32_t)(sd >> 12 & 63u), v = pl_r(2);
        for (y = 10; y < 100; y += 9)
            for (x = hx - 50; x < hx + 70 && x < 238; x += 9) {
                int32_t w = og_sin((uint32_t)(x * 500 + y * 300) + anim_at * 40u) / 2048;   /* (-16 .. 16) */
                int32_t r = 12 + v * 30 / 1000 + w + (pl_card[2].hot ? pul / 12 : 0);
                if (r > 4) pl_disc(PL_Q(x), PL_Q(y), r, pl_ball(2), 256, 3);
            }
    }
    if (pl_has(1)) {                                    /* KNOB 2: a band, its angle */
        uint32_t a = (uint32_t)(pl_r(1) * 32768 / 1000) + 49152u + (sd & 4095u);
        int32_t dx = 110 * og_cos(a & 0xFFFFu) / 32768, dy = 110 * og_sin(a & 0xFFFFu) / 32768;
        pl_band(cx + 30 - dx, cy - dy, cx + 30 + dx, cy + dy, 16 + (pl_card[1].hot ? pul / 16 : 0), pl_ball(1));
    }
    if (pl_has(0))                                      /* KNOB 1: a disc, its size, breathing */
        pl_disc(PL_Q(cx), PL_Q(cy), PL_Q(20 + pl_r(0) * 30 / 1000) + og_sin((anim_at * 20u) & 0xFFFFu) * 24 / 32768 + (pl_card[0].hot ? pul / 2 : 0),
                pl_ball(0), 256, 3);
    if (pl_has(3)) {                                    /* KNOB 4: confetti in orbit */
        int32_t v = pl_r(3), n = 5 + v * 19 / 1000, r = 30 + v * 24 / 1000;
        for (i = 0; i < (uint32_t)n; i++) {
            uint32_t a = i * 65536u / (uint32_t)n + anim_at * 12u;
            int32_t x = cx + r * og_cos(a & 0xFFFFu) / 32768, y = cy + r * og_sin(a & 0xFFFFu) / 32768 * 2 / 3;
            if (i % 3u == 2u) pl_sq(x / 3 * 3, y / 3 * 3, 4, 4, pl_ball(3));
            else pl_disc(PL_Q(x), PL_Q(y), 28 + (pl_card[3].hot ? pul / 8 : 0), pl_ball(3), 256, 3);
        }
    }
}
/* (beta61) HOME TRACKS 2/3, LIFE: the six tracks a ring of balls, each as big as it plays; the four knobs (how much each
 * moves the others) as balls running between them, one stream a knob in its colour, as many and as fast as it is up;
 * STEREO opens the ring wide. All at 0: the ring still, breathing */
C2_FN static void pm_life(void)
{
    int32_t k, j, w = 52 + pl_r(2) * 30 / 1000, sum = pl_r(0) + pl_r(1) + pl_r(2) + pl_r(3), px[NTRK], py[NTRK];
    pl_ground(RM_BLACK);
    for (k = 0; k < (int32_t)NTRK; k++) {
        uint32_t a = (uint32_t)k * 10923u + anim_at * 2u;
        px[k] = 120 + (w + 30) * og_cos(a & 0xFFFFu) / 32768;
        py[k] = 60 + w * og_sin(a & 0xFFFFu) / 32768 * 3 / 4;
    }
    for (k = 0; k < 4; k++) {                           /* the streams: track to track (a knob's pairs) */
        int32_t v = pl_r((uint32_t)k), m = (v + 199) / 200;
        for (j = 0; j < m * 3; j++) {
            uint32_t a = (uint32_t)(j % (int32_t)NTRK), b = (a + 1u + (uint32_t)k) % NTRK, f = (anim_at * (uint32_t)(1 + v / 150) / 4u + (uint32_t)j * 337u) % 1000u;
            pl_disc(PL_Q(px[a] + (px[b] - px[a]) * (int32_t)f / 1000), PL_Q(py[a] + (py[b] - py[a]) * (int32_t)f / 1000), PL_Q(3), pl_ball((uint32_t)k), 256, 0);
        }
    }
    for (k = 0; k < (int32_t)NTRK; k++) {
        int32_t e = pl_env((uint32_t)k), r = 11 + e * 9 / 1000 + (sum ? 0 : og_sin((anim_at * 6u + (uint32_t)k * 9000u) & 0xFFFFu) * 2 / 32768);
        uint16_t c = TRK_COL[k] == RM_BLACK ? RM_CREAM : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        pl_disc(PL_Q(px[k]), PL_Q(py[k]), PL_Q(r), c, 256, 0);
        pl_text_c(px[k], py[k], &AF_S, 0, d, pl_ink(c), c);
    }
}
/* (beta61) HOME TRACKS 3/3, MACROS: each macro a column of balls as tall as it is up, its knob's colour, a big ball on
 * top bobbing; at 0 the big ball rests on the floor */
C2_FN static void pm_mac(void)
{
    int32_t k, y;
    pl_ground(RM_BLACK);
    pl_sq(0, 109, 240, 2, ux_mix(RM_BLACK, RM_CREAM, 18));
    for (k = 0; k < 4; k++) {
        int32_t x = 30 + 60 * k, v = pl_r((uint32_t)k), top = 96 - v * 80 / 1000 + og_sin((anim_at * 7u + (uint32_t)k * 16000u) & 0xFFFFu) * (2 + v / 250) / 32768;
        for (y = 104; y > 8; y -= 9) if (y <= top + 12) pl_disc(PL_Q(x), PL_Q(y), PL_Q(2), ux_mix(RM_BLACK, pl_ball((uint32_t)k), 28), 256, 0);
        for (y = 104; y > top + 12; y -= 9) pl_disc(PL_Q(x + (int32_t)(pl_hash((uint32_t)(y + k * 50) + anim_at / 160u) % 3u) - 1), PL_Q(y), PL_Q(3), pl_ball((uint32_t)k), 256, 0);
        pl_disc(PL_Q(x), PL_Q(top), PL_Q(12), pl_ball((uint32_t)k), 256, 0);
    }
}
/* (beta59, the owner: "le hace falta una animacion a arp") ARP: the held notes as a stair of balls, low to high across
 * OCT octaves, each column as tall as its pitch and in its note's colour; a cream ball hops to the column sounding (a
 * CHORD's others lit too). Nothing held: C E G over two octaves, the ball walking up and down them. The MODE on a pill */
C2_FN static void pm_arp(void)
{
    static uint32_t hop_t0, hop_to;
    static int32_t hop_x0, hop_y0, hop_x, hop_y;
    const track_t *t = TSEL;
    uint8_t L[16];
    uint32_t n = t->nheld, o = t->p[P_AOCT] > 0 ? (uint32_t)t->p[P_AOCT] : 1u, i, j, N, cur = 0xFFu, lo, sp;
    if (!n) { L[0] = 60; L[1] = 64; L[2] = 67; n = 3; o = 2; }
    else for (i = 0; i < n; i++) {                      /* low to high */
        uint8_t v = t->held[i];
        for (j = i; j && L[j - 1u] > v; j--) L[j] = L[j - 1u];
        L[j] = v;
    }
    if (o > 4u) o = 4u;
    N = n * o > 32u ? 32u : n * o;
    lo = L[0];
    sp = L[n - 1u] + 12u * (o - 1u) - lo;
    if (!sp) sp = 1;
    int32_t W = 224 / (int32_t)N, r = W / 2 - 1 > 7 ? 7 : W / 2 - 1;
    if (r < 2) r = 2;
    pl_ground(RM_BLACK);
    if (!t->nheld) { uint32_t k = fm1_ms / 260u % (2u * N - 2u); cur = k < N ? k : 2u * N - 2u - k; }
    for (i = 0; i < N; i++) {
        uint32_t p = L[i % n] + 12u * (i / n), lit = i == cur || (t->nheld && (p == t->arp_note || p == t->arp_ch[0] || p == t->arp_ch[1] || p == t->arp_ch[2]));
        int32_t x = 8 + W * (int32_t)i + W / 2, top = 136 - 18 - (int32_t)((p - lo) * 100u / sp), y;
        uint16_t c = PL_NI[p % 12u % 7u];
        if (!lit) c = ux_mix(RM_BLACK, c, 55);
        else if (cur == 0xFFu) cur = i;
        for (y = 136; y > top; y -= 2 * r + 3) pl_disc(PL_Q(x), PL_Q(y), PL_Q(r), c, 256, 0);
        pl_disc(PL_Q(x), PL_Q(top), PL_Q(r + 2), c, 256, 0);
        if (i == cur && i != hop_to) { hop_x0 = hop_x; hop_y0 = hop_y; hop_to = i; hop_t0 = fm1_ms; }
        if (i == hop_to) { hop_x = x; hop_y = top - r - 13; }
    }
    if (cur != 0xFFu) {                                 /* the ball: a hop of 140 ms from where it was */
        int32_t u = (int32_t)(fm1_ms - hop_t0), bx = hop_x, by = hop_y;
        if (u < 140 && hop_x0) { bx = hop_x0 + (hop_x - hop_x0) * u / 140; by = hop_y0 + (hop_y - hop_y0) * u / 140 - 28 * 4 * u * (140 - u) / 19600; }
        pl_disc(PL_Q(bx), PL_Q(by), PL_Q(10), RM_CREAM, 256, 0);
    }
    {
        const char *m = str_nth((const char *)N_AMODE, (uint32_t)t->p[P_AMODE]);
        int32_t w = text_w(&AF_S, m) + 16;
        pl_pill(8, PL_YT + 6, w, 18, RM_CREAM, pl_px(8, PL_YT + 6));
        pl_text_f(8 + w / 2, PL_YT + 15, &AF_S, m, RM_BLACK, RM_CREAM);
    }
}
/* the object's signature: what it shows (it is drawn again when that changes) */
static uint32_t pm_sig(uint32_t kind)
{
    const track_t *t = TSEL;
    uint32_t h = kind * 2654435761u + pl_cards_sig() + song.sel * 977u + ux.gen * 31u + (uint32_t)song.playing * 7u, k;
    switch (kind) {
    case PM_HOME:
    case PM_MIX:
        for (k = 0; k < NTRK; k++)
            h = h * 31u + trk_level(k) * 3u + (uint32_t)trk[k].p[P_MUTE] + (song.playing ? seq_src(&trk[k], trk[k].seq_idx) * 101u : 0u);
        break;
    case PM_GRAIN: h += (uint32_t)t->p[P_E4] * 7u + (uint32_t)t->p[P_E2] * 131u + (uint32_t)t->p[P_E3] * 1031u + anim_tk / 3u * 2654435761u; break;
    case PM_SAMPLE: case PM_KIT: case PM_ARP: case PM_ENG: case PM_LIFE: case PM_MAC: case PM_GATE: h += anim_tk / 3u * 2654435761u; break;   /* (beta37: always moving) */
    case PM_DSND:
        h += anim_tk / 3u * 2654435761u;
        for (k = 0; k < DV_NLANE * DL_N; k++) h = h * 31u + (uint32_t)ds_le[song.sel % NTRK][k / DL_N][k % DL_N];
        h += (uint32_t)dl_lane * 977u;
        break;
    case PM_MORPH: h += anim_tk / 3u * 2654435761u + (uint32_t)t->p[P_E4] * 7u + (uint32_t)t->p[P_E6] * 131u + (uint32_t)t->p[P_E0] * 1031u + ear_last_note[(uint32_t)(t - trk) % NTRK] * 3u; break;
    case PM_REC: h += srec.st * 7u + srec.slot * 131u + smp_top * 3u + (uint32_t)t->p[EAR_X[EX_SRC]] * 977u +
                      (uint32_t)t->p[EAR_X[EX_RATE]] * 40503u + (srec.st == RQ_REC || srec.st == RQ_WAIT ? anim_tk / 4u : 0u) +
                      (pl_alive(pl_rdone) ? anim_tk * 2654435761u : 0u); break;
    case PM_MO: case PM_RS:                             /* (beta44) */
        h += anim_tk / 3u * 2654435761u + srec.st * 7u + smp_top * 3u;
        for (k = 0; k < 4u; k++) h = h * 31u + (uint32_t)mo_v[song.sel % NTRK][k] + (uint32_t)rs_v[k] * 7u;
        break;
    case PM_TRIM: case PM_PUNCH:                        /* (beta42) */
        h += anim_tk / 3u * 2654435761u + smp_top * 3u;
        for (k = 0; k < 4u; k++) h = h * 31u + (uint32_t)tm_v[k] + (uint32_t)ds_pk[song.sel % NTRK][k] * 7u;
        for (k = 0; k < SMP_N; k++) h = h * 3u + smp[k].fr + smp[k].saved * 5u + smp[k].user;
        break;
    case PM_LFO: h += (t->lfo_ph >> 25) + (uint32_t)t->p[P_LD_PIT] + (uint32_t)t->p[P_LD_FLT] * 3u + (uint32_t)t->p[P_LD_SHP] * 5u + (uint32_t)t->p[P_LD_AMP] * 7u; break;
    case PM_SCALE: h += (uint32_t)last_note * 7u + scale_mask(t) * 131u + (uint32_t)t->p[P_ROOT]; break;
    case PM_HARM: h += (hm_now() + 1u) * 40503u * song.playing + (uint32_t)song.g[G_HPROG] * 977u + hm_n * 131u; break;
    case PM_SCENE: h += scn_on * 7u + sc_trk * 131u; for (k = 0; k < NTRK; k++) h = h * 7u + scn_role[k]; break;
    case PM_GEN: h += (uint32_t)gn_v[3] * 7u + trk_live * 131u + song.sel * 977u + (gn_t0 && fm1_ms - gn_t0 < 400u ? ui.frame : 0u); break;
    case PM_RING: h += steps_sig(t) + (song.playing ? seq_src(t, t->seq_idx) * 13u + ui.frame / 2u : 0u); break;
    case PM_MSEQ: h += ms_ui_step * 7u; for (k = 0; k < 16u; k++) h = h * 33u + (uint32_t)t->p[P_MS0 + k]; break;
    case PM_SLCR:                                       /* (beta46) */
        h += (uint32_t)sq_len * 7u + (uint32_t)sq_ui[0] * 131u + (song.playing && song.g[G_SLMODE] ? (sq.i + 1u) * 977u + sl.idx * 40503u : 0u);
        for (k = 0; k < 16u; k++) h = h * 31u + (uint32_t)song.g[G_SLMODE + k];
        for (k = 0; k < SQ_N * 5u; k++) h = h * 33u + (uint32_t)sq_v[k / 5u][k % 5u];
        break;
    case PM_NOTE:
    case PM_STEP:
        h += ui.cursor * 7919u + ui.lane * 104723u + ui.bank * 31u + (song.playing ? seq_src(t, t->seq_idx) * 13u : 0u) + (uint32_t)t->p[P_SLEN] + (uint32_t)t->p[P_SGATE] * 3u + pl_sel(t, (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP)) * 2654435761u;
        for (k = 0; k < 16u; k++) {
            const step_t *s = &t->step[(ui.bank * 16u + k) % NSTEP];
            h = h * 33u + s->note[0] * 11u + s->time * 5u + s->n + s->hit * 7u + s->flags + s->acc + s->probability * 3u;
        }
        break;
    case PM_TEMPO: h += song.playing ? fm1_ms / 40u : 0u; break;
    case PM_LIB:
        h += song_save_target * 7u + song_cur * 131u + (uint32_t)song_draft * 3u + anim_tk / 3u * 2654435761u;
        for (k = 0; k < NSONG; k++) h = h * 33u + lib.mask[k];
        for (k = 0; k < 4u; k++) h = h * 3u + (uint32_t)graph_project_used(k);
        break;
    case PM_PARTS:
        h += (uint32_t)song.g[G_SLOT] * 7u + chain_config.count * 131u + graph_pname_sig + (song.playing ? anim_tk / 3u * 2654435761u + chain.row * 7u : 0u) + (uint32_t)(live.cur + 1) * 977u;
        for (k = 0; k < 4u; k++) h = h * 3u + (uint32_t)graph_project_used(k);
        for (k = 0; k < chain_config.count && k < CHAIN_ROWS; k++) h = h * 33u + chain_config.row[k].slot + chain_config.row[k].bars * 5u;
        break;
    case PM_USER: h += ui.uslot * 7u; for (k = 0; k < UP_SLOTS; k++) h = h * 3u + (uint32_t)up_used(k); break;
    case PM_PRESETS: { uint32_t tot; h += preset_pos(&tot) * 7u + tot * 131u + TSEL->eng_req; } break;
    default: break;
    }
    if (kind == PM_SAMPLE) h += (uint32_t)t->p[P_E0] * 7u + (uint32_t)t->p[P_E1] * 131u + (uint32_t)t->p[P_E2] * 1031u + (uint32_t)t->p[P_E3] * 40503u;
    if (kind == PM_HOME || kind == PM_SAMPLE || kind == PM_KIT || kind == PM_REC)
        h += pl_motion() ? anim_tk * 2654435761u : 0u;   /* (beta18: a burst flying, drawn each tick) */
    if (kind == PM_HOME) h += anim_tk / 2u * 40503u;    /* (beta18: the sphere turns, the night twinkles) */
    if (kind == PM_LFO) h += anim_at / 160u;
    if (kind >= PM_ECHO && kind <= PM_SCULPT) h += anim_tk / 3u * 2654435761u + (uint32_t)song.g[G_BPM];   /* (beta20: moving) */
    if (kind == PM_HOME && song.playing)
        for (k = 0; k < NTRK; k++) h = h * 7u + (uint32_t)track_env[k] / 2048u;
    return h;
}
/* (beta58, the owner: "un identificador de acordes ... cada vez que tocas 3 o mas notas aparezca la root y el acorde con
 * su extension escrito en la pantalla en un cartelito, que incluya acordes complejos") the notes held (seq.c ch_keys)
 * named as a chord: every note held tried as the root, each against the shapes below (the intervals from the root, a
 * bit each; the fifth may be left out), the simplest shape on the bass first; another bass than the root after a slash;
 * nothing that fits: the notes' names. Shown while held and 1.5 s after, a black label over the picture */
static const struct { uint16_t m; char s[9]; } PL_CH[] = {
    {0x091, ""}, {0x089, "MIN"}, {0x049, "DIM"}, {0x111, "AUG"}, {0x085, "SUS2"}, {0x0A1, "SUS4"},
    {0x891, "MAJ7"}, {0x491, "7"}, {0x489, "MIN7"}, {0x889, "MINMAJ7"}, {0x449, "MIN7-5"}, {0x249, "DIM7"},
    {0x291, "6"}, {0x289, "MIN6"}, {0x4A1, "7SUS4"}, {0x095, "ADD9"}, {0x08D, "MINADD9"}, {0x0B1, "ADD11"},
    {0x895, "MAJ9"}, {0x495, "9"}, {0x48D, "MIN9"}, {0x295, "6/9"}, {0x28D, "MIN6/9"}, {0x4A5, "9SUS4"},
    {0x4B5, "11"}, {0x4AD, "MIN11"}, {0x8B5, "MAJ11"}, {0x695, "13"}, {0xA95, "MAJ13"}, {0x68D, "MIN13"},
    {0x493, "7-9"}, {0x499, "7#9"}, {0x4D1, "7#11"}, {0x591, "7-13"}, {0x451, "7-5"}, {0x511, "7#5"},
    {0x8D1, "MAJ7#11"}, {0x911, "MAJ7#5"}, {0x89D, "MINMAJ9"}, {0x4D5, "9#11"}, {0x593, "7-9-13"}, {0x49B, "7-9#9"},
    {0x55B, "7ALT"}, {0x6D5, "13#11"}, {0x693, "13-9"}, {0x44D, "MIN9-5"}, {0x24D, "DIM9"}};
static uint32_t pl_ch_gen = 0xFFFFFFFFu, pl_ch_at, pl_ch_held;
static char pl_ch_nm[24];
static void pl_chord(void)
{
    uint32_t m = 0, n = 0, i, r, j, bass = 0xFFu, best = 0xFFFFu, br = 0, bj = 0;
    if (ch_gen == pl_ch_gen) return;
    pl_ch_gen = ch_gen;
    for (i = 0; i < 128u; i++)
        if ((ch_keys[i >> 5] >> (i & 31u)) & 1u) {
            if (bass == 0xFFu) bass = i % 12u;
            if (!((m >> (i % 12u)) & 1u)) n++;
            m |= 1u << (i % 12u);
        }
    if (n < 3u) {                                       /* (fewer: the last name stays 1.5 s from now) */
        if (pl_ch_held) pl_ch_at = fm1_ms | 1u;
        pl_ch_held = 0;
        return;
    }
    pl_ch_held = 1;
    for (r = 0; r < 12u; r++) {
        uint32_t rel;
        if (!((m >> r) & 1u)) continue;
        rel = ((m >> r) | (m << (12u - r))) & 0xFFFu;
        for (j = 0; j < NELEM(PL_CH); j++) {
            uint32_t t = PL_CH[j].m, sc;
            if (rel == t) sc = j;
            else if ((t & 0x80u) && rel == (t & ~0x80u) && n >= 3u) sc = j + 60u;   /* (no fifth) */
            else continue;
            sc += r == bass ? 0u : 200u;
            if (sc < best) { best = sc; br = r; bj = j; }
        }
    }
    if (best == 0xFFFFu) {                              /* (no shape: the notes) */
        pl_ch_nm[0] = 0;
        for (i = 0; i < 12u && str_len(pl_ch_nm) < 18u; i++)
            if ((m >> ((bass + i) % 12u)) & 1u) {
                if (pl_ch_nm[0]) str_cat(pl_ch_nm, " ", sizeof pl_ch_nm);
                str_cat(pl_ch_nm, NOTE_NM((bass + i) % 12u), sizeof pl_ch_nm);
            }
    } else {
        str_cpy(pl_ch_nm, NOTE_NM(br), sizeof pl_ch_nm);
        str_cat(pl_ch_nm, PL_CH[bj].s, sizeof pl_ch_nm);
        if (br != bass) { str_cat(pl_ch_nm, "/", sizeof pl_ch_nm); str_cat(pl_ch_nm, NOTE_NM(bass), sizeof pl_ch_nm); }
    }
    pl_ch_at = fm1_ms | 1u;
}
static int pl_ch_on(void) { return pl_ch_at && (pl_ch_held || fm1_ms - pl_ch_at < 1500u); }
static void pl_ch_draw(void)                            /* the label: top middle of the picture */
{
    const aafont_t *f = pl_face(pl_ch_nm, 200);
    int32_t w = text_w(f, pl_ch_nm) + 20, h = f == &AF_L ? 26 : 22;
    pl_pill(120 - w / 2, 6, w, h, RM_BLACK, pl_px(120 - w / 2, 6));
    pl_text_f(120, 6 + h / 2, f, pl_ch_nm, RM_CREAM, RM_BLACK);
}
/* the panel: the room's object; 0 = none (the page's graph there) */
static uint16_t pl_ob, pl_ot;
static void pl_unflash(void) { if (pl_fl) { ux.bg = pl_ob; ux.text = pl_ot; pl_fl = 0; } }
static int play_mid(void)
{
    uint32_t kind = pl_kind(), sig;
    if (kind == PM_NONE) {
        if (pl_mid_kind != PM_NONE) ui.force = 1;       /* (the graph's own redraw follows) */
        pl_mid_kind = PM_NONE;
        return 0;
    }
    pl_listen();
    {
        uint16_t fb = 0;
        pl_fl = kind == PM_SLCR && pl_flash(&fb);
        pl_chord();
        sig = pm_sig(kind) + (pl_fl ? (fb + 1u) * 2654435761u : 0u) + (pl_ch_on() ? str_hash(0x5bd1e995u, pl_ch_nm) | 1u : 0u);
        if (pl_fl) { pl_ob = ux.bg; pl_ot = ux.text; ux.bg = fb; ux.text = pl_ink(fb); }
    }
    if (!ui.force && kind == pl_mid_kind && sig == pl_mid_sig) { pl_unflash(); return 1; }
    pl_mid_kind = kind;
    pl_mid_sig = sig;
    cv_begin(240, kind == PM_HOME ? PL_BOT_Y - PL_HOME_Y : PL_MID_H, T_BG);
    cv_oy = kind == PM_HOME || kind == PM_SLCR ? 0 : (int32_t)PL_MID_PAD;   /* (beta49: the 120-row pictures centred) */
    switch (bt_hw_seg() ? kind : PM_NONE) {               /* (beta44: the pictures in the second code segment, seg2.c:
                                                         * missing, none; the screen says REINSTALL) */
    case PM_HOME: pm_home(); break;
    case PM_SAMPLE: pm_sample(); break;
    case PM_GRAIN: pm_grain(); break;
    case PM_ENV: pm_env(); break;
    case PM_LFO: pm_lfo(); break;
    case PM_FX: pm_fx(); break;
    case PM_STEP: pm_step(); break;
    case PM_MIX: pm_mix(); break;
    case PM_ROWS: pm_rows(); break;
    case PM_TEMPO: pm_tempo(); break;
    case PM_LIB: pm_lib(); break;
    case PM_PARTS: pm_parts(); break;
    case PM_USER: pm_user(); break;
    case PM_PRESETS: pm_presets(); break;
    case PM_SCALE: pm_scale(); break;
    case PM_HARM: pm_harm(); break;
    case PM_SCENE: pm_scene(); break;
    case PM_RING: pm_ring(); break;
    case PM_GEN: pm_gen(); break;
    case PM_NOTE: pm_note(); break;
    case PM_MSEQ: pm_mseq(); break;
    case PM_KIT: pm_kit(); break;
    case PM_REC: pm_rec(); break;
    case PM_TRIM: pm_trim(); break;
    case PM_PUNCH: pm_punch(); break;
    case PM_MO: pm_mo(); break;
    case PM_RS: pm_rs(); break;
    case PM_SLCR: pm_slcr(); break;
    case PM_ARP: pm_arp(); break;
    case PM_ENG: pm_engine(); break;
    case PM_LIFE: pm_life(); break;
    case PM_MAC: pm_mac(); break;
    case PM_GATE: pm_gate(); break;
    case PM_ECHO: pm_echo(); break;
    case PM_SPACE: pm_space(); break;
    case PM_DIST: pm_dist(); break;
    case PM_CHOR: pm_chor(); break;
    case PM_MST: pm_mst(); break;
    case PM_EQ: pm_eq(); break;
    case PM_TAPE: pm_tape(); break;
    case PM_SCULPT: pm_sculpt(); break;
    case PM_MORPH: pm_morph(); break;
    case PM_DSND: pm_dsnd(); break;
    default: break;
    }
    cv_oy = 0;
    if (pl_ch_on()) pl_ch_draw();                       /* (beta58) the chord played */
    cv_blit(0, kind == PM_HOME ? PL_HOME_Y : PL_MID_Y);
    pl_unflash();
    return 1;
}
