/* SPDX-License-Identifier: GPL-3.0-only
 * (V10.9.78) Every page of every engine in the visual layout (ui_vis 1, as the device draws them), its four columns at
 * their defaults, their minimums and their maximums, once the columns have glided into place (~8 frames): no text over
 * another, none past the screen's edge. ui_render.c's own pass draws a frame each (the columns mid-glide). */
#define UI_RENDER_NO_MAIN 1
#include "ui_render.c"
int main(void)
{
    uint32_t e, i, c, n = 0, bad = 0;
    char name[64], line[512];
    FILE *t = tmpfile();
    if (!t) return 2;
    rep = t;
    ut_vis = 1;
    for (e = 0; e < NENGINES; e++) {
        if (!eng_ok(e)) continue;
        for (i = 0; i < NPAGES; i++) {
            state(); pal(UI_JIANT_INDEX); eng(e);
            ui.home = 0; ui.page = (uint8_t)i; page_entered();
            if (!page_visible(i)) continue;
            snprintf(name, sizeof name, "%s/%s", ENGINES[e]->name, PAGES[i].title);
            cur_name = name;
            for (int pass = 0; pass < 3; pass++) {
                int16_t keep[4] = {0}, *vps[4] = {0};
                for (c = 0; c < 4u; c++) {
                    int16_t *vp; const param_desc_t *d = page_desc(cur_page(), c, &vp);
                    if (!d || !d->label || d->label[0] == '-' || !vp) continue;
                    vps[c] = vp; keep[c] = *vp;
                    if (pass == 1) *vp = (int16_t)d->min; else if (pass == 2) *vp = (int16_t)d->max;
                }
                for (int f = 0; f < 12; f++) draw(-1);
                draw(-1); lint(); n++;
                for (c = 0; c < 4u; c++) if (vps[c]) *vps[c] = keep[c];
            }
        }
    }
    rewind(t);
    while (fgets(line, sizeof line, t))
        if (!strncmp(line, "LINT", 4) && (strstr(line, " overlaps ") || strstr(line, " off the screen ") || strstr(line, " cut by its canvas "))) {
            bad++;
            fputs(line, stdout);
        }
    printf("vis_lint: %u screens in the visual layout, %u texts over another or past the edge%s\n", n, bad, bad ? " FAIL" : " ok");
    return bad ? 1 : 0;
}
