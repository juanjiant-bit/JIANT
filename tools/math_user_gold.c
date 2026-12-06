/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.8.75) tests/math_user_gold.h's maker: built inside a JIANT BYTE checkout (its tests/, beside its hostsim.c), it
 * compiles each formula of tools/math_user_corpus.txt with BYTE's own fvm_compile, serializes the instructions as JIANT
 * FM's math_user.c reads them, runs them with BYTE's fvm_run and prints JSON (tools/math_user_gold.py writes the header):
 *   cp tools/math_user_gold.c BYTE/tests/ && cd BYTE && cc -O1 -w -Wno-implicit-function-declaration -Ibuild/gen \
 *      -Ifirmware/src tests/math_user_gold.c -lm -o mug && ./mug < FM/tools/math_user_corpus.txt > gold.json
 * golden vectors from JIANT BYTE's own FVM (fvm.c): each formula compiled by BYTE's compiler, serialized to JIANT FM's
 * MATH USER bytecode, run by BYTE's machine. stdin: formulas, one a line ("@Bnn" a BYTE bank formula). stdout: JSON */
#include <stdarg.h>
#define main hostsim_main
#include "hostsim.c"
#undef main
#include "../firmware/src/fvm.c"
#include "../firmware/src/fvm_bank.c"
static fvm_cc_t cc;
static fvm_scratch_t scr;
static int32_t st[FVM_MAXSTATE];
static fvm_ins_t ins[FVM_MAXINS];
static void leb(uint8_t *o, int *n, uint32_t k) { do { uint8_t b = k & 127u; k >>= 7; o[(*n)++] = b | (k ? 128u : 0u); } while (k); }
static int ser(const fvm_prog_t *p, uint8_t *o)
{
    int n = 0; uint32_t i;
    o[n++] = (uint8_t)(p->ty | (p->npool ? 2u : 0u));
    if (p->npool) { o[n++] = p->npool; for (i = 0; i < p->npool; i++) o[n++] = p->pool[i]; }
    for (i = 0; i < p->n; i++) {
        const fvm_ins_t *in = &p->ins[i];
        uint32_t op = in->op, md = in->md;
        if (op == FO_PH || op == FO_LP || op == FO_HP || op == FO_SAVE || op == FO_MUSIC || op == FO_EU || md > FM_ARR) return -(int)op - 1;
        if (md == FM_ARR && in->k == FA_T) { o[n++] = (uint8_t)(op | 3u << 6); continue; }   /* t: md 3, no byte */
        o[n++] = (uint8_t)(op | (md == FM_STK ? 0u : md == FM_IMM ? 1u : 2u) << 6);
        if (op == FO_TAB || md == FM_IMM) leb(o, &n, in->k);
        else if (md == FM_UNI) o[n++] = (uint8_t)in->k;
        else if (md == FM_ARR) o[n++] = (uint8_t)(128u | in->k);
    }
    return n;
}
#define NT 4160
int main(void)
{
    char line[1024], src[1024];
    int first = 1;
    printf("[\n");
    while (fgets(line, sizeof line, stdin)) {
        uint32_t len = (uint32_t)strcspn(line, "\r\n"), i, k;
        fvm_prog_t p; fvm_err_t e; uint8_t code[512]; int n;
        line[len] = 0;
        if (!len || line[0] == '#') continue;
        if (line[0] == '@') { k = (uint32_t)atoi(line + 2) - 1u; fvm_bank_to(line[1] == 'F' ? FVM_NBYTE + k : k, src); }
        else strcpy(src, line);
        fvm_prog_init(&p, ins, FVM_MAXINS);
        uint32_t rc = fvm_compile(&cc, &p, src, (uint32_t)strlen(src), &e);
        printf("%s{\"src\":\"", first ? "" : ",\n"); first = 0;
        for (i = 0; src[i]; i++) { if (src[i] == '"' || src[i] == '\\') putchar('\\'); putchar(src[i]); }
        printf("\",\"rc\":%u", rc);
        if (rc) { printf(",\"pos\":%u}", e.pos); continue; }
        n = ser(&p, code);
        printf(",\"ty\":%u,\"depth\":%u,\"nins\":%u", p.ty, p.depth, p.n);
        if (n < 0) { printf(",\"unsup\":%d}", -n - 1); continue; }
        printf(",\"code\":[");
        for (i = 0; i < (uint32_t)n; i++) printf("%s%u", i ? "," : "", code[i]);
        printf("]");
        {   /* outputs: a 1, 7, 16; t 0 .. 4095 then 64 hashed; w = t * 2654435761 */
            static const uint32_t AS[3] = {1, 7, 16};
            printf(",\"hash\":[");
            for (k = 0; k < 3; k++) {
                uint32_t h = 2166136261u, t0;
                for (t0 = 0; t0 < NT; t0 += FVM_BLK) {
                    uint32_t T[FVM_BLK], W[FVM_BLK], o[FVM_BLK], j;
                    fvm_env_t en = {{T, W, 0, 0, 0}, {0}, st};
                    en.u[FU_A] = AS[k]; en.u[FU_NOTE] = 60; en.u[FU_VEL] = 100;
                    for (j = 0; j < FVM_BLK; j++) {
                        uint32_t x = t0 + j;
                        T[j] = x < 4096u ? x * (k + 1u) : fvm_hash(x * 7919u + k);
                        W[j] = T[j] * 2654435761u;
                    }
                    memset(st, 0, sizeof st);
                    fvm_run(&p, &en, &scr, FVM_BLK, o);
                    for (j = 0; j < FVM_BLK; j++) h = (h ^ o[j]) * 16777619u;
                    if (!t0 && !k) { printf("%u", h); }
                }
                printf("%s%u", k ? "," : ",", h);
            }
            printf("]");
        }
        printf("}");
    }
    printf("\n]\n");
    return 0;
}
