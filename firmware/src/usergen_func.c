/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.1b12) FUNC USER: one knob setting a whole piece (up to six FUNC parts, the tempo, the sends), from the approved
 * ports (usergen_tpl.h: definitiva, ref02, ref01, karplus, their holes marked), after the prototype (usergen/funcgen.mjs,
 * bit for bit: tests/usergen_test.c). SEED 0..3 are the ports themselves (SEED A 0: definitiva, its six texts exactly),
 * 4..191 invented: each hole a value of the seed's role (a hash of the seed, the role and the hole's name, so a
 * template may change without moving the others), the roles mixed as MATH USER's (usergen.c's knobs: MEZCLA, MUTA,
 * ROLES, SEED C D, RAREZA A B):
 *   RITMO   the kit (definitiva's, ref02's, ref01's, none), the masks, the tempo (80..130), the drums' tuning and decays
 *   TONO    the bass (def r02 r01 none), the lead (def r02 r01 karplus none), the pad (ref02's chords or none), timbres
 *   NOTAS   the key, the scale, the strings remapped in it (each the port's shape)
 *   ESPACIO the sends, stereo, sidechain amounts
 *   RAREZA  feedback y into pitch / cutoff, time warp, float bits, chaos, cellular automata as rhythm, bits of t on a
 *           filter or the Karplus excitation, a form switched by a chaos state (the library's: full rate)
 * Made in the main loop (OCT+ on FUNC's USER pages: ug_piece_apply), never in the audio; each part compiled (else the
 * port's own text). Mono (a part's chain is): the ports without o; their locals not the formula's names (a b n I ..) */
#ifndef USERGEN_FUNC_C
#define USERGEN_FUNC_C
#include "gz.h"
#include "usergen_tpl.h"

/* the families: tempo (hundredths), tonic (tenths, mod 12), the duck; the variants (parts by index in UGF_PART) */
static const struct { uint16_t bpm, tonic; uint8_t duck; } UGF_FAM[4] = {{8700, 44, 1}, {12000, 0, 0}, {11709, 79, 0}, {6000, 4, 0}};
enum { UGK_DEF, UGK_R02, UGK_R01, UGK_NONE, UGK_KS = 3 };
static const uint8_t UGF_KIT[4][4] = {{0, 1, 2, 255}, {9, 10, 11, 255}, {18, 255}, {255}};
static const uint8_t UGF_BASS[4][3] = {{3, 4, 255}, {8, 255}, {17, 255}, {255}};
static const uint8_t UGF_LEAD[5][5] = {{5, 255}, {6, 255}, {16, 255}, {12, 13, 14, 15, 255}, {255}};
/* the references (SEED 0..3): kit, bass, lead, pad, family */
static const uint8_t UGF_REF[4][5] = {{0, 0, 0, 1, 0}, {1, 1, 1, 0, 1}, {2, 2, 2, 1, 2}, {3, 3, 3, 1, 3}};
static const uint16_t UGF_KM[10] = {0x8888, 0x8080, 0x8A20, 0x8822, 0x8828, 0x88A8, 0x8208, 0x8892, 0x8889, 0xA0A0};
static const uint16_t UGF_SM[8] = {0x0808, 0x0809, 0x080A, 0x0848, 0x0828, 0x0088, 0x2808, 0x0818};
static const uint16_t UGF_HM[9] = {0x7777, 0x2222, 0xAAAA, 0x7F7F, 0xFFFF, 0x2A2A, 0x5555, 0x6B6B, 0x5F5F};
static const uint32_t UGF_LM[8] = {0x0D550D00u, 0x0D550D55u, 0xDDDD0D50u, 0x5555D500u, 0x0F0F0D55u, 0x5D5D5D5Du, 0x0DD50D00u, 0x55550000u};

static uint32_t ugf_fnv(uint32_t h, const char *s) { while (*s) h = (h ^ (uint8_t)*s++) * 16777619u; return h; }
static uint32_t ugf_fnvc(uint32_t h, char c) { return (h ^ (uint8_t)c) * 16777619u; }
static uint32_t ugf_fnvd(uint32_t h, uint32_t v) { char t[12]; uint32_t k = 0; do t[k++] = (char)('0' + v % 10u); while ((v /= 10u)); while (k) h = ugf_fnvc(h, t[--k]); return h; }
/* a byte of seed's role for a name's hash */
static uint32_t ugf_u(uint32_t seed, uint32_t role, uint32_t nh, uint32_t k) { return ug_h32(ug_h32(seed * 7919u + role * 131u + k * 977u + 1u) ^ nh) >> 24; }
static int32_t floor_div(int32_t a, int32_t b) { int32_t q = a / b; return q - ((a % b) && ((a < 0) != (b < 0))); }
static uint32_t ugf_q12(uint64_t a) { return (uint32_t)((a + 2048u) >> 12); }   /* a / 4096 rounded half up */
static uint32_t ugf_div(uint64_t a, uint32_t b)        /* a / b rounded half up; a < 2^47, b < 2^15 (16-bit limbs: 32-bit
                                                         * operations alone, no library helper in the RAM code) */
{
    uint64_t x = 2u * a + b;
    uint32_t d = 2u * b, r = 0, q = 0, k, l[3] = {(uint32_t)(x >> 32) & 0xFFFFu, (uint32_t)x >> 16, (uint32_t)x & 0xFFFFu};
    for (k = 0; k < 3u; k++) { uint32_t c = r << 16 | l[k]; q = q << 16 | c / d; r = c % d; }
    return q;
}

/* a seed's genome (lazy: a hole asks for its draw) */
typedef struct { uint32_t seed; uint8_t ref, kit, bass, lead, pad, fx, duck, rz, scale; uint16_t bpm, tonic; } ugf_g_t;
static uint32_t ugf_pick(uint32_t seed, uint32_t role, const char *nm, const uint8_t *w, uint32_t n)
{
    uint32_t sum = 0, i, u, s = 0;
    for (i = 0; i < n; i++) sum += w[i];
    u = (ugf_u(seed, role, ugf_fnv(2166136261u, nm), 0) * sum) >> 8;
    for (i = 0; i < n; i++) { s += w[i]; if (u < s) return i; }
    return 0;
}
static void ugf_genome(ugf_g_t *g, uint32_t seed, uint32_t rz)
{
    static const uint8_t WK[4] = {40, 35, 20, 5}, WB[4] = {45, 30, 20, 5}, WL[5] = {35, 25, 20, 15, 5}, WP[2] = {30, 70}, WF[4] = {40, 30, 20, 10};
    g->seed = seed; g->rz = (uint8_t)rz;
    if (seed < 4u) {
        const uint8_t *r = UGF_REF[seed];
        g->ref = 1; g->kit = r[0]; g->bass = r[1]; g->lead = r[2]; g->pad = r[3]; g->fx = r[4];
        g->bpm = UGF_FAM[r[4]].bpm; g->duck = UGF_FAM[r[4]].duck; g->tonic = UGF_FAM[r[4]].tonic; g->scale = 255;
        return;
    }
    g->ref = 0;
    g->kit = (uint8_t)ugf_pick(seed, 0, "kit", WK, 4);
    g->bpm = (uint16_t)((80u + ((ugf_u(seed, 0, ugf_fnv(2166136261u, "bpm"), 0) * 50u) >> 8)) * 100u);
    g->bass = (uint8_t)ugf_pick(seed, 1, "bass", WB, 4);
    g->lead = (uint8_t)ugf_pick(seed, 1, "lead", WL, 5);
    g->pad = (uint8_t)ugf_pick(seed, 1, "pad", WP, 2);
    g->fx = (uint8_t)ugf_pick(seed, 3, "fx", WF, 4);
    g->duck = ugf_u(seed, 3, ugf_fnv(2166136261u, "duck"), 0) < 128u;
    g->tonic = (uint16_t)(((ugf_u(seed, 2, ugf_fnv(2166136261u, "tonic"), 0) * 12u) >> 8) * 10u + (ugf_u(seed, 2, ugf_fnv(2166136261u, "det"), 0) < 77u ? 4u : 0u));
    g->scale = (uint8_t)((ugf_u(seed, 2, ugf_fnv(2166136261u, "scale"), 0) * 7u) >> 8);
}
static uint32_t ugf_factor(const ugf_g_t *g, uint32_t id, uint32_t k)
{
    if (g->ref) return 4096u;
    return (uint32_t)(((uint64_t)UGF_NAME[id].lo * ug_exp2q(ugf_u(g->seed, UGF_NAME[id].role, UGF_NAME[id].h, k) * UGF_NAME[id].l2 / 255u) + 32768u) >> 16);
}
static uint32_t ugf_choice(const ugf_g_t *g, uint32_t id, uint32_t n, uint32_t k)
{
    return g->ref ? 0u : (ugf_u(g->seed, UGF_NAME[id].role, UGF_NAME[id].h, k) * n) >> 8;
}
static uint32_t ugf_mask(const ugf_g_t *g, uint32_t id, uint32_t lit, uint32_t k)
{
    uint32_t b = UGF_NAME[id].bank, u;
    if (g->ref || b == 255u) return lit;
    u = ugf_u(g->seed, 0, UGF_NAME[id].h, k);
    return b == 0u ? UGF_KM[(u * 10u) >> 8] : b == 1u ? UGF_SM[(u * 8u) >> 8] : b == 2u ? UGF_HM[(u * 9u) >> 8] : UGF_LM[(u * 8u) >> 8];
}

/* the mixer: a role's two genomes and its hand-over (0 .. 256; 256: B's alone) */
typedef struct { ugf_g_t g[6]; uint8_t a[4], b[4]; uint16_t f[4]; uint8_t salt[UGF_NNAME]; uint32_t muta, mseed; } ugf_mx_t;
static void ugf_mixer(ugf_mx_t *x, const ug_kn_t *kn)
{
    uint32_t P[4] = {0, 1, 2, 3}, h = ug_h32(kn->a * 193u + kn->b + 1u), i, r, m = kn->mez * 1024u / 127u;
    memset(x, 0, sizeof *x);
    ugf_genome(&x->g[0], kn->a, kn->rza);
    ugf_genome(&x->g[1], kn->b, kn->rzb);
    if (kn->c >= 0) ugf_genome(&x->g[2], (uint32_t)kn->c, kn->rza);
    if (kn->d >= 0) ugf_genome(&x->g[3], (uint32_t)kn->d, kn->rzb);
    for (i = 3; i; i--) { uint32_t j = h % (i + 1u), q = P[i]; h = ug_h32(h); P[i] = P[j]; P[j] = q; }
    for (r = 0; r < 4u; r++) {
        uint32_t o = kn->own[r], rank = 0, f;
        if (o && (o <= 2u || (o == 3u ? kn->c : kn->d) >= 0)) { x->a[r] = x->b[r] = (uint8_t)(o - 1u); continue; }
        while (P[rank] != r) rank++;
        f = m < rank * 256u ? 0u : m - rank * 256u > 256u ? 256u : m - rank * 256u;
        if (f >= 256u) { x->a[r] = x->b[r] = 1; } else { x->a[r] = 0; x->b[r] = 1; x->f[r] = (uint16_t)f; }
    }
    x->muta = kn->muta;
    x->mseed = kn->a * 191u + kn->b + 7u;
    if (kn->muta >= 64u) {                              /* a cross: one role from a reference (its own genome, slot 4) */
        uint32_t v = kn->muta - 64u;
        ugf_genome(&x->g[4], (v >> 2) & 3u, 0);
        x->a[v & 3u] = x->b[v & 3u] = 4; x->f[v & 3u] = 0;
    }
}
#define UGF_A(x, r) (&(x)->g[(x)->a[r]])
#define UGF_B(x, r) (&(x)->g[(x)->b[r]])
static int32_t ugf_lerp(int32_t a, int32_t b, uint32_t f) { return a + ((b - a) * (int32_t)f >> 8); }   /* (floor: an arithmetic shift) */
static uint32_t ugf_nud(const ugf_mx_t *x, uint32_t nh, uint32_t k) { return ugf_u(x->mseed, 9, ugf_fnvd(ugf_fnvc(nh, 'n'), x->muta), k); }
static int ugf_nudging(const ugf_mx_t *x) { return x->muta && x->muta < 64u; }
static uint32_t ugf_mfactor(const ugf_mx_t *x, uint32_t id)
{
    uint32_t r = UGF_NAME[id].role, k = x->salt[id], f = x->f[r];
    int32_t v = (int32_t)ugf_factor(UGF_A(x, r), id, k);
    if (f) v = ugf_lerp(v, (int32_t)ugf_factor(UGF_B(x, r), id, k), f);
    if (ugf_nudging(x) && ugf_nud(x, UGF_NAME[id].h, 0) < x->muta * 256u / 90u)
        v += floor_div(v * ((int32_t)ugf_nud(x, UGF_NAME[id].h, 1) - 128) * (int32_t)x->muta, 24192);
    return (uint32_t)v;
}
static uint32_t ugf_mchoice(const ugf_mx_t *x, uint32_t id, uint32_t n)
{
    uint32_t r = UGF_NAME[id].role, c = ugf_choice(UGF_A(x, r), id, n, x->salt[id]);
    if (ugf_nudging(x) && ugf_nud(x, UGF_NAME[id].h, 2) < x->muta * 256u / 400u) c = (ugf_nud(x, UGF_NAME[id].h, 3) * n) >> 8;
    return c;
}
static uint32_t ugf_mmask(const ugf_mx_t *x, uint32_t id, uint32_t lit)
{
    uint32_t f = x->f[0], k = x->salt[id], ma = ugf_mask(UGF_A(x, 0), id, lit, k), mb = ugf_mask(UGF_B(x, 0), id, lit, k), m = 0, L = lit > 0xFFFFu ? 32u : 16u, i;
    for (i = 0; i < L; i++) m |= ((f * L > ((i * 7u + 3u) % L) * 256u + 128u ? mb : ma) >> i & 1u) << i;
    if (ugf_nudging(x))
        for (i = 0; i < L; i++) if (ugf_u(x->mseed, 9, ugf_fnvd(ugf_fnvc(ugf_fnvd(UGF_NAME[id].h, i), 'n'), x->muta), 4) < x->muta * 256u / 1500u) m ^= 1u << i;
    return m;
}
static uint32_t ugf_tonic(const ugf_mx_t *x) { return (x->f[2] >= 128u ? UGF_B(x, 2) : UGF_A(x, 2))->tonic; }
static uint32_t ugf_rz(const ugf_mx_t *x, uint32_t r) { uint32_t f = x->f[r]; int32_t a = UGF_A(x, r)->rz; return f ? (uint32_t)ugf_lerp(a, UGF_B(x, r)->rz, f) : (uint32_t)a; }
/* a note string in the genome's scale (each distinct note moved -2 .. 2 before it), the port's when a reference */
static void ugf_remap(const ugf_g_t *g, uint32_t nh, int32_t vt, const char *lit, uint32_t n, char *o)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t v = lit[i] >= '0' && lit[i] <= '9' ? lit[i] - '0' : lit[i] >= 'a' && lit[i] <= 'z' ? lit[i] - 'a' + 10 : lit[i] >= 'A' && lit[i] <= 'Z' ? lit[i] - 'A' + 10 : -1;
        int32_t rel, oc, pc, best, d = 99, s, nn;
        uint32_t L = UG_SCN[g->scale], j;
        if (g->ref || v < 0) { o[i] = lit[i]; continue; }
        rel = v - vt + (int32_t)((ugf_u(g->seed, 2, ugf_fnvc(ugf_fnvc(nh, ':'), lit[i]), 0) * 5u) >> 8) - 2;
        oc = rel >= 0 ? rel / 12 : -((11 - rel) / 12); pc = rel - oc * 12; best = 0;
        for (j = 0; j <= L; j++) { s = j < L ? (int32_t)ug_deg(g->scale, j) : 12; if ((s > pc ? s - pc : pc - s) < d) { d = s > pc ? s - pc : pc - s; best = s; } }
        nn = vt + oc * 12 + best;
        while (nn < 0) nn += 12;
        while (nn > 35) nn -= 12;
        o[i] = "0123456789abcdefghijklmnopqrstuvwxyz"[nn];
    }
}

/* ---------------------------------------------------------------- holes -> text */
static uint32_t ugf_lit1000(const char *s, uint32_t n)   /* "4.83" -> 4830, ".2" -> 200 */
{
    uint32_t i = 0, v = 0, f = 0, d = 0;
    for (; i < n && s[i] != '.'; i++) v = v * 10u + (uint32_t)(s[i] - '0');
    if (i < n) for (i++; i < n && d < 3u; i++, d++) f = f * 10u + (uint32_t)(s[i] - '0');
    while (d < 3u) { f *= 10u; d++; }
    return v * 1000u + f;
}
static void ugf_fmt(ug_s_t *o, uint32_t v, const char *lit, uint32_t ln)   /* thousandths, as the literal when equal */
{
    uint32_t dec = v >= 100000u ? 0u : v >= 10000u ? 1u : v >= 1000u ? 2u : 3u, q = dec == 0u ? 1000u : dec == 1u ? 100u : dec == 2u ? 10u : 1u;
    uint32_t i;
    if (lit && v == ugf_lit1000(lit, ln)) { for (i = 0; i < ln; i++) ug_c(o, lit[i]); return; }
    ug_q(o, (int32_t)ugf_div(v, q), dec);
}
/* a large text (a FUNC part: 255 + the holes' room) */
typedef struct { char b[400]; uint32_t n; } ugf_t;
static void ugf_c(ugf_t *o, char c) { if (o->n < sizeof o->b - 1u) o->b[o->n++] = c; o->b[o->n] = 0; }
static void ugf_s(ugf_t *o, const char *s, uint32_t n) { while (n--) ugf_c(o, *s++); }
/* a template (markers) filled: bpm in hundredths; plain: the literals as they are */
static void ugf_fill(ugf_t *o, const char *tp, const ugf_mx_t *x, uint32_t bpm, uint32_t fam, int plain)
{
    int32_t d = (int32_t)ugf_tonic(x) - (int32_t)UGF_FAM[fam].tonic;
    d = ((d % 120) + 120) % 120; if (d >= 60) d -= 120;
    o->n = 0; o->b[0] = 0;
    while (*tp) {
        uint32_t kind = (uint8_t)*tp, id, ln;
        const char *lit;
        ug_s_t v;
        if (kind < 1u || kind > 6u) { ugf_c(o, *tp++); continue; }
        id = (uint8_t)tp[1] & 127u; lit = tp + 2;
        for (ln = 0; lit[ln] != 0x7F; ln++) {}
        tp = lit + ln + 1;
        v.n = 0; v.b[0] = 0;
        if (plain) {
            const char *s = lit; uint32_t n = ln;
            if (kind == 5u) { while (*s != ':') s++, n--; s++; n--; }
            if (kind == 6u) { for (n = 0; s[n] != '|' && n < ln; n++) {} }
            ugf_s(o, s, n);
            continue;
        }
        switch (kind) {
        case 1: case 2: {
            uint32_t w = ugf_q12((uint64_t)ugf_lit1000(lit, ln) * ugf_mfactor(x, id));
            if (kind == 2u && bpm != UGF_FAM[fam].bpm) w = ugf_div((uint64_t)w * UGF_FAM[fam].bpm, bpm);
            ugf_fmt(&v, w, lit, ln); ugf_s(o, v.b, v.n); break; }
        case 3: {
            uint32_t l = 0, i, m;
            for (i = 2; i < ln; i++) l = l * 16u + (uint32_t)(lit[i] <= '9' ? lit[i] - '0' : (lit[i] | 32) - 'a' + 10);
            m = ugf_mmask(x, id, l);
            if (m == l) ugf_s(o, lit, ln);
            else { uint32_t sh = 28u; ugf_s(o, "0x", 2); while (sh > 12u && !(m >> sh & 15u)) sh -= 4u;   /* (4 digits at least) */
                   for (;; sh -= 4u) { ugf_c(o, "0123456789ABCDEF"[m >> sh & 15u]); if (!sh) break; } }
            break; }
        case 4: ugf_fmt(&v, (uint32_t)((int32_t)ugf_lit1000(lit, ln) + d * 100), lit, ln); ugf_s(o, v.b, v.n); break;
        case 5: {
            int32_t vt = 0; const char *s = lit; uint32_t n, i, f = x->f[2];
            char sa[48], sb[48];
            while (*s != ':') vt = vt * 10 + (*s++ - '0');
            s++; n = ln - (uint32_t)(s - lit); if (n > 47u) n = 47u;
            ugf_remap(UGF_A(x, 2), UGF_NAME[id].h, vt, s, n, sa);
            if (f) ugf_remap(UGF_B(x, 2), UGF_NAME[id].h, vt, s, n, sb);
            for (i = 0; i < n; i++) ugf_c(o, f && f * 16u > ((i * 7u + 3u) & 15u) * 256u + 128u ? sb[i] : sa[i]);
            break; }
        case 6: {
            uint32_t no = 1, i, c, k = 0;
            for (i = 0; i < ln; i++) no += lit[i] == '|';
            c = ugf_mchoice(x, id, no);
            for (i = 0; i < ln; i++) { if (lit[i] == '|') { k++; continue; } if (k == c) ugf_c(o, lit[i]); }
            break; }
        }
    }
}

/* ---------------------------------------------------------------- RAREZA's mods on a template (markers kept) */
static const char *const UGF_MOD[10] = {"y>pitch", "y>cut", "tw", "fb", "lz>lvl", "ca rhythm", "t-bits>cut", "t-bits>ks", "lg>env", "lz form"};
static const uint8_t UGF_MROLE[10] = {1, 1, 2, 1, 3, 0, 0, 0, 0, 0};
static uint32_t ugf_find(const ugf_t *t, const char *s, uint32_t from)   /* the place of s in t from from, or ~0 */
{
    uint32_t n = 0, i;
    while (s[n]) n++;
    for (i = from; i + n <= t->n; i++) if (!memcmp(t->b + i, s, n)) return i;
    return ~0u;
}
static uint32_t ugf_hole(const ugf_t *t, uint32_t kind, const uint8_t *ids, uint32_t nid)   /* the first hole of kind with one of ids */
{
    uint32_t i, j;
    for (i = 0; i + 1u < t->n; i++)
        if ((uint8_t)t->b[i] == kind) for (j = 0; j < nid; j++) if (((uint8_t)t->b[i + 1] & 127u) == ids[j]) return i;
    return ~0u;
}
static uint32_t ugf_hend(const ugf_t *t, uint32_t at) { while (at < t->n && (uint8_t)t->b[at] != 0x7Fu) at++; return at + 1u; }
static void ugf_ins(ugf_t *t, uint32_t at, const char *s, uint32_t n)   /* (a copy: no memmove) */
{
    ugf_t c = *t;
    uint32_t i;
    if (t->n + n >= sizeof t->b) return;
    t->n = at;
    for (i = 0; i < n; i++) t->b[t->n++] = s[i];
    for (i = at; i < c.n; i++) t->b[t->n++] = c.b[i];
    t->b[t->n] = 0;
}
static void ugf_amt(ug_s_t *o, uint32_t k, uint32_t lo, uint32_t sp) { ugf_fmt(o, lo + k * sp / 256u, 0, 0); }
/* mod m on t (the prototype's RMODS, in its order): 1 when it applies */
static uint32_t ugf_rmod(ugf_t *t, uint32_t m, uint32_t k)
{
    static const uint8_t KEY[1] = {UGN_N_KEY}, CUT[3] = {UGN_T_BC, UGN_T_MC, UGN_T_CC}, CUT2[5] = {UGN_R_HC, UGN_R_SF, UGN_T_BC, UGN_T_MC, UGN_T_CC},
                         MK[3] = {UGN_R_KM, UGN_R_SM, UGN_R_HM}, ML[2] = {UGN_R_LM, UGN_R_KM}, CAR[5] = {30, 90, 110, 150, 45};
    ug_s_t a = {{0}, 0}, b = {{0}, 0};
    uint32_t at, e;
    switch (m) {
    case 0:                                             /* y>pitch: after the key, + y * amount */
        if (ugf_find(t, "sx(", 0) == ~0u && ugf_find(t, "nw(", 0) == ~0u && ugf_find(t, "hz(", 0) == ~0u) return 0;
        if ((at = ugf_hole(t, 4, KEY, 1)) == ~0u) return 0;
        ug_a(&a, "+y*"); ugf_amt(&a, k, 1000, 11000); ugf_ins(t, ugf_hend(t, at), a.b, a.n); return 1;
    case 1:                                             /* y>cut: the cutoff times (1 + y * amount) */
        if ((at = ugf_hole(t, 1, CUT, 3)) == ~0u) return 0;
        ug_a(&a, "*(1+y*"); ugf_amt(&a, k, 300, 900); ug_c(&a, ')'); ugf_ins(t, ugf_hend(t, at), a.b, a.n); return 1;
    case 2: {                                           /* tw: the notes' index warped */
        uint32_t q;
        if ((at = ugf_find(t, "sx(\"", 0)) == ~0u) return 0;
        q = at + 4u; while (q < t->n && t->b[q] != '"') q++;
        if (q + 1u >= t->n || t->b[q + 1] != ',') return 0;
        e = q + 2u; while (e < t->n && t->b[e] != ')') e++;
        if (e >= t->n) return 0;
        ug_c(&a, ','); ugf_amt(&a, k, 200, 700); ug_c(&a, ')');
        ugf_ins(t, e, a.b, a.n); ugf_ins(t, q + 2u, "tw(", 3); return 1; }
    case 3: case 4: {                                   /* fb / lz>lvl: on what the part returns */
        uint32_t r = ugf_find(t, "return ", 0);
        if (r == ~0u || t->n < 2u || t->b[t->n - 1] != '}' || t->b[t->n - 2] != ';') return 0;
        if (m == 3u && ugf_find(t, "return [", 0) != ~0u) return 0;
        if (m == 3u) {
            ug_a(&a, ";return q+fb(q*"); ugf_amt(&a, k, 1000, 3000); ug_a(&a, ")*"); ugf_amt(&a, k, 150, 300);
            ugf_ins(t, t->n - 2u, a.b, a.n);              /* (then "let q=" in "return "'s place) */
            { ugf_t c = *t; uint32_t i; t->n = r; ugf_s(t, "let q=", 6); for (i = r + 7u; i < c.n; i++) ugf_c(t, c.b[i]); }
            return 1;
        }
        ug_a(&a, ")*(1+lz("); ugf_amt(&a, k, 50, 400); ug_a(&a, ",0)*"); ugf_amt(&a, k, 300, 400); ug_c(&a, ')');
        ugf_ins(t, t->n - 2u, a.b, a.n); ugf_ins(t, r + 7u, "(", 1); return 1; }
    case 5: {                                           /* ca rhythm: a kit's mask anded with a cellular automaton */
        uint32_t i;
        for (i = 0; i + 4u < t->n; i++)
            if (!memcmp(t->b + i, "ag(", 3) && (uint8_t)t->b[i + 3] == 3u && (((uint8_t)t->b[i + 4] & 127u) == MK[0] || ((uint8_t)t->b[i + 4] & 127u) == MK[1] || ((uint8_t)t->b[i + 4] & 127u) == MK[2])) break;
        if (i + 4u >= t->n) return 0;
        e = ugf_hend(t, i + 3u);
        { char hole[40]; uint32_t hn = e - (i + 3u);
          if (hn > sizeof hole) return 0;
          memcpy(hole, t->b + i + 3u, hn);
          ug_a(&a, "ca("); ug_d(&a, CAR[(k * 5u) >> 8]); ug_a(&a, ",P/4)&");
          ug_c(&b, '|');
          ugf_ins(t, e, "&0x8000", 7); ugf_ins(t, e, hole, hn); ugf_ins(t, e, b.b, b.n); ugf_ins(t, i + 3u, a.b, a.n); }
        return 1; }
    case 6:                                             /* t-bits>cut */
        if ((at = ugf_hole(t, 1, CUT2, 5)) == ~0u) return 0;
        ug_a(&a, "*((t>>"); ug_d(&a, (int32_t)(12u + ((k * 3u) >> 8))); ug_a(&a, "&t>>"); ug_d(&a, (int32_t)(14u + ((k * 3u) >> 8))); ug_a(&a, "&3)+1)/2");
        ugf_ins(t, ugf_hend(t, at), a.b, a.n); return 1;
    case 7: {                                           /* t-bits>ks: the excitation from t's bits */
        uint32_t s = ugf_find(t, "ks(rnd(T)*", 0), c, c2;
        if (s == ~0u) return 0;
        c = s + 10u; while (c < t->n && t->b[c] != ',') c++;   /* (the prototype's [^,]* then "*2,") */
        if (c < 2u || c >= t->n || t->b[c - 1] != '2' || t->b[c - 2] != '*') return 0;
        c2 = c;
        ug_a(&a, "ks(fix((t>>"); ug_d(&a, (int32_t)(3u + ((k * 4u) >> 8))); ug_a(&a, "&t>>"); ug_d(&a, (int32_t)(7u + ((k * 3u) >> 8))); ug_a(&a, "&1)*2)-1)*");
        { ugf_t c0 = *t; uint32_t i; t->n = s; ugf_s(t, a.b, a.n); for (i = s + 10u; i < c0.n; i++) ugf_c(t, c0.b[i]); (void)c2; }
        return 1; }
    case 8: {                                           /* lg>env: an envelope's rate breathing with chaos */
        uint32_t s = ugf_find(t, "ev(", 0), c;
        if (s == ~0u) return 0;
        c = s + 3u; while (c < t->n && t->b[c] != ',') c++;
        if (c >= t->n) return 0;
        ug_a(&a, "(1.5+lg("); ugf_amt(&a, k, 3600, 390); ug_c(&a, ','); ugf_amt(&a, k, 2000, 6000); ug_a(&a, "))*");
        ugf_ins(t, c + 1u, a.b, a.n); return 1; }
    case 9: {                                           /* lz form: a mask switched by a chaos state */
        char hole[40]; uint32_t hn;
        if ((at = ugf_hole(t, 3, ML, 2)) == ~0u) return 0;
        e = ugf_hend(t, at); hn = e - at;
        if (hn > sizeof hole) return 0;
        memcpy(hole, t->b + at, hn);
        ug_a(&a, "(lz("); ugf_amt(&a, k, 20, 50); ug_a(&a, ",0)>0?");
        ug_a(&b, k < 128u ? "^0xFFFF)" : "^0x5A5A)");
        ugf_ins(t, e, b.b, b.n); ugf_ins(t, e, hole, hn); ugf_ins(t, e, ":", 1); ugf_ins(t, at, a.b, a.n);
        return 1; }
    }
    return 0;
}
/* the template of part p (unpacked) with RAREZA's mods, at most keep of them; the mods used, a bit each */
static uint32_t ugf_rarify(ugf_t *t, uint32_t p, const ugf_mx_t *x, uint32_t keep)
{
    uint32_t m, used = 0, nu = 0;
    if (!UG_RAREZA) return 0;                           /* (usergen.c: the forms not in the FVM yet) */
    for (m = 0; m < 10u; m++) {
        uint32_t r = UGF_MROLE[m], rz = ugf_rz(x, r), u, k, h;
        const ugf_g_t *g;
        ugf_t c;
        if (!rz || nu >= keep) continue;
        g = x->f[r] >= 128u ? UGF_B(x, r) : UGF_A(x, r);
        h = ugf_fnv(UGF_PART[p].h, UGF_MOD[m]);
        u = ugf_u(g->seed, 4, h, 0); k = ugf_u(g->seed, 5, h, 0);
        if (u * 127u >= rz * 140u) continue;
        c = *t;
        if (ugf_rmod(&c, m, k)) { *t = c; used |= 1u << m; nu++; }
    }
    return used;
}
static void ugf_tpl(ugf_t *t, uint32_t p)              /* part p's template, unpacked (gz_get: the main loop's buffer) */
{
    const uint8_t *z = gz_get(UGF_Z + UGF_BLK[UGF_PART[p].blk][0], UGF_BLK[UGF_PART[p].blk][1]) + UGF_PART[p].off;
    t->n = 0;
    while (*z && t->n < sizeof t->b - 1u) t->b[t->n++] = (char)*z++;
    t->b[t->n] = 0;
}

/* ---------------------------------------------------------------- the piece */
/* the piece made: its parts (UGF_PART indices) and RAREZA's mods (a bit each), its tempo (hundredths), its FX's
 * family, the duck, the sends' factor (%); the texts go to emit as each is made (no room for six at once) */
typedef struct { uint8_t n, part[6]; uint16_t mods[6]; uint16_t bpm; uint8_t fx, duck, snd; } ugf_piece_t;
typedef void (*ugf_emit_t)(uint32_t i, uint32_t part, const char *src, uint32_t n);
/* the work space (the project scratch's, as math_poll's: one main-loop job at a time) */
typedef struct { gq_work_t w; ugf_mx_t x; ugf_t t, r, f; } ugf_work_t;
static void ugf_piece(ugf_piece_t *pc, const ug_kn_t *kn, ugf_work_t *W, ugf_emit_t emit)
{
    static const uint8_t DROP[6] = {7, 4, 15, 14, 2, 11};   /* (over six: chords, bass-pw, str4, str3, hat, hat) */
    ugf_mx_t *x = &W->x;
    uint32_t i, kit, bass, lead, pad, keys[16], nk = 0, bpm;
    const ugf_g_t *gk, *gt, *ge;
    ugf_mixer(x, kn);
    gk = x->f[0] >= 256u ? UGF_B(x, 0) : UGF_A(x, 0);
    gt = x->f[1] >= 256u ? UGF_B(x, 1) : UGF_A(x, 1);
    ge = x->f[3] >= 256u ? UGF_B(x, 3) : UGF_A(x, 3);
    kit = gk->kit; bass = gt->bass; lead = gt->lead; pad = gt->pad; pc->fx = ge->fx; pc->duck = ge->duck;
    bpm = x->f[0] ? (uint32_t)ugf_lerp(UGF_A(x, 0)->bpm, UGF_B(x, 0)->bpm, x->f[0]) : UGF_A(x, 0)->bpm;
    pc->bpm = (uint16_t)bpm;
    for (i = 0; UGF_KIT[kit][i] != 255u; i++) keys[nk++] = UGF_KIT[kit][i];
    for (i = 0; UGF_BASS[bass][i] != 255u; i++) keys[nk++] = UGF_BASS[bass][i];
    for (i = 0; UGF_LEAD[lead][i] != 255u; i++) keys[nk++] = UGF_LEAD[lead][i];
    if (pad == 0u) keys[nk++] = 7;
    for (i = 0; i < 6u && nk > 6u; i++) {
        uint32_t j, q = 0;
        for (j = 0; j < nk; j++) if (keys[j] != DROP[i]) keys[q++] = keys[j];
        nk = q;
    }
    pc->snd = (uint8_t)(ugf_mfactor(x, UGN_E_SND) * 100u / 4096u);
    pc->n = 0;
    for (i = 0; i < nk; i++) {
        uint32_t p = keys[i], nm, k, used = 0, ok = 0;
        ugf_tpl(&W->t, p);
        W->r = W->t;
        { uint32_t u = ugf_rarify(&W->r, p, x, 99); for (nm = 0; u; u &= u - 1u) nm++; }
        for (k = 0; k <= nm && !ok; k++) {              /* (all its mods, then one fewer .. none) */
            W->r = W->t;
            used = ugf_rarify(&W->r, p, x, nm - k);
            ugf_fill(&W->f, W->r.b, x, bpm, UGF_PART[p].fam, 0);
            if (W->f.n > 255u) { ugf_fill(&W->f, W->t.b, x, bpm, UGF_PART[p].fam, 0); used = 0; }
            if (W->f.n > 255u) continue;
            { fvm_err_t e; if (fvm_compile(&W->w.cc, FVM_FULL(&W->w.pg), W->f.b, W->f.n, &e)) continue; }   /* (it compiles) */
            ok = 1;
        }
        if (!ok) { ugf_fill(&W->f, W->t.b, x, bpm, UGF_PART[p].fam, 1); used = 0; }   /* (the port's own text) */
        if (emit) emit(pc->n, p, W->f.b, W->f.n);
        pc->part[pc->n] = (uint8_t)p; pc->mods[pc->n] = (uint16_t)used; pc->n++;
    }
}
static void *proj_work(void);                           /* (project.c: the project scratch, its room checked there) */
/* OCT+ on a FUNC part's USER pages: the piece of its knobs written into the tracks (T1 .. Tn FUNC, RUN PLAY, its text
 * CUSTOM, level, pan, sends; the others muted), the tempo the piece's */
static void ugf_put(uint32_t i, uint32_t p, const char *src, uint32_t n)
{
    track_t *t = &trk[i % NTRK];
    int32_t lv = UGF_PART[p].lvl;
    (void)n;
    if (trk_eng(t) != ENGI_FUNC) set_engine_of(t, ENGI_FUNC);
    t->p[P_E1] = RW_FUNC;
    t->p[P_E0] = 5;                                     /* RUN PLAY */
    t->p[P_E7] = 0;                                     /* FORM CUSTOM: its text */
    t->p[P_E6] = 0;
    t->p[P_MUTE] = 0;
    t->p[P_LEVEL] = (int16_t)clamp(lv * 104 / 100, 40, 127);
    t->p[P_PAN] = (int16_t)clamp(UGF_PART[p].pan * 64 / 100, -64, 63);
    t->p[P_DLY] = (int16_t)clamp(UGF_PART[p].dly * 127 / 100, 0, 127);
    t->p[P_REV] = (int16_t)clamp(UGF_PART[p].rev * 127 / 100, 0, 127);
    lyr_set(i % NTRK, src);
}
static void ug_piece_apply(uint32_t tr)
{
    ugf_work_t *W = (ugf_work_t *)proj_work();
    ug_kn_t kn;
    ugf_piece_t ugf_last;
    uint32_t k, snd;
    static char msg[25] __attribute__((section(".pool")));
    memcpy(msg, "PIEZA: 0 PARTES, 000 BPM", 25);
    ug_knobs(tr, (uint32_t)clamp(trk[tr % NTRK].p[P_E2], 0, 191), (uint32_t)clamp(trk[tr % NTRK].p[P_E3], 0, 127), &kn);
    ugf_piece(&ugf_last, &kn, W, ugf_put);
    snd = ugf_last.snd;
    for (k = 0; k < NTRK; k++) {
        track_t *t = &trk[k];
        if (k >= ugf_last.n) { t->p[P_MUTE] = 1; continue; }
        t->p[P_DLY] = (int16_t)(t->p[P_DLY] * (int32_t)snd / 100);
        t->p[P_REV] = (int16_t)(t->p[P_REV] * (int32_t)snd / 100);
        t->p[P_E2] = trk[tr % NTRK].p[P_E2]; t->p[P_E3] = trk[tr % NTRK].p[P_E3];   /* (SEED A, MEZCLA on every part; SEED B
                                                         * and MUTA's slots are FUNC's GROOVE there: theirs wait for room) */
    }
    song.g[G_BPM] = (int16_t)((ugf_last.bpm + 50u) / 100u);
    msg[7] = (char)('0' + ugf_last.n);
    msg[17] = (char)('0' + song.g[G_BPM] / 100 % 10); msg[18] = (char)('0' + song.g[G_BPM] / 10 % 10); msg[19] = (char)('0' + song.g[G_BPM] % 10);
    ui_message(msg);
}
#endif
