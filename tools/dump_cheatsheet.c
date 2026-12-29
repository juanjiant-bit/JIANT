/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (V10.9.77) The cheat sheets' facts, read from the firmware itself (tools/gen_cheatsheets.py makes the pages):
 * every page's title and its four knobs as the screen names them (a synth track and a DRUM track), every engine's
 * EDIT knobs and preset count, and every hold layer's keys (F3 .. G5 white, the 11 black) as its keyboard map names
 * them. JSON on stdout.
 *   cc -O1 -w -DFELUCCA_VERSION="..." -Ibuild/gen -Ifirmware/src -Itests tools/dump_cheatsheet.c -lm && ./a.out */
#define UI_RENDER_NO_MAIN 1
#include "ui_render.c"

static void js(const char *s)
{
    putchar('"');
    for (; s && *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') printf("\\%c", c);
        else if (c == 0xB7) printf("\\u00b7");
        else if (c < 32 || c > 126) printf("\\u%04x", c);
        else putchar(c);
    }
    putchar('"');
}

static void pages(const char *what)
{
    uint32_t i, k, first = 1;
    printf("\"%s\":[", what);
    for (i = 0; i < NPAGES; i++) {
        const page_t *pg = &PAGES[i];
        if (!pg->title[0] || !page_visible(i)) continue;
        printf(first ? "{" : ",{");
        first = 0;
        printf("\"title\":"); js(pg->title);
        printf(",\"fam\":%u,\"knobs\":[", (unsigned)pg->fam);
        for (k = 0; k < 4u; k++) {
            int16_t *vp = 0;
            const param_desc_t *d = page_desc(pg, k, &vp);
            if (k) putchar(',');
            js(d && d->label ? d->label : "");
        }
        printf("]}");
    }
    printf("]");
}

int main(void)
{
    uint32_t e, k, l, p;
    char nm[24];
    setup(S_SAVE_PROJ);
    printf("{\"version\":"); js(FELUCCA_VERSION);
    song.sel = 0; set_engine_of(TSEL, ENGI_ANALOG); frame();
    printf(",");
    pages("synth");
    song.sel = 0; set_engine_of(TSEL, ENGI_DRUM); frame();
    printf(",");
    pages("drum");
    printf(",\"engines\":[");
    for (e = 0; e < NENGINES; e++) {
        const engine_t *en = ENGINES[e];
        uint32_t i, first = 1;
        if (!en || !en->name || !en->name[0]) continue;
        song.sel = 0; set_engine_of(TSEL, e); frame();
        if (e) putchar(',');
        printf("{\"id\":%u,\"name\":", (unsigned)e); js(en->name);
        printf(",\"presets\":%u,\"pages\":[", (unsigned)en->npresets);
        for (i = 0; i < NPAGES; i++) {            /* its EDIT pages as the screen shows them (page_desc: aliases, modes) */
            const page_t *pg = &PAGES[i];
            uint32_t has = 0;
            for (k = 0; k < 4u; k++) has |= pg->id[k] >= P_E0 && pg->id[k] <= P_E0 + 7;
            if (!has || !page_visible(i)) continue;
            printf(first ? "{" : ",{");
            first = 0;
            printf("\"title\":"); js(pg->title[0] ? pg->title : en->page_title[0]);
            printf(",\"knobs\":[");
            for (k = 0; k < 4u; k++) {
                int16_t *vp = 0;
                const param_desc_t *d = page_desc(pg, k, &vp);
                if (k) putchar(',');
                printf("{\"label\":"); js(d && d->label ? d->label : "");
                if (d && d->fmt == F_ENUM && d->names && d->max - d->min < 40) {
                    int32_t v;
                    printf(",\"names\":[");
                    for (v = d->min; v <= d->max; v++) {
                        char val[24]; const char *u = "";
                        val[0] = 0; param_format(d, v, val, &u);
                        if (v > d->min) putchar(',');
                        js(val);
                    }
                    putchar(']');
                }
                putchar('}');
            }
            printf("]}");
        }
        printf("]}");
    }
    printf("],\"layers\":{");
    for (l = 1; l < LAYER_N; l++) {
        static const char *const LN[LAYER_N] = {"", "FX", "GLO", "SCL", "EDIT", "SEQ", "REC", "SAVE", "MACRO"};
        uint32_t drum;
        if (l > 1) putchar(',');
        printf("\"%s\":{", LN[l]);
        for (drum = 0; drum < 2u; drum++) {
            song.sel = 0; set_engine_of(TSEL, drum ? ENGI_DRUM : ENGI_ANALOG); frame();
            ui.ly = (uint8_t)l;
            printf("%s\"%s\":{\"white\":[", drum ? "," : "", drum ? "drum" : "synth");
            for (p = 0; p < 16u; p++) {
                nm[0] = 0;
                ly_keyname(l, 0, p, nm);
                if (p) putchar(',');
                js(nm);
            }
            printf("],\"black\":[");
            for (p = 0; p < 11u; p++) {
                nm[0] = 0;
                ly_keyname(l, 1, p, nm);
                if (p) putchar(',');
                js(nm);
            }
            printf("]}");
            ui.ly = 0;
        }
        printf("}");
    }
    printf("}}\n");
    return 0;
}
