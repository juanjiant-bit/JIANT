/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.1b12 flash diet) the factory formulas packed as one bzblk block (fvm_bank.c FVM_BANK_Z, matches FVM_ZW back at
 * most): fvm_bank_to unpacks every one of them as written (tests/fvm_bank_texts.h, the generator's own texts), in any
 * order, its length right, nothing past its 256 B; fvm_bank's BYTE / FLOAT the same */
#define UI_TEST_NO_MAIN
#include "ui_test.c"
#include "fvm_bank_texts.h"
int main(void)
{
    static char o[300];
    uint32_t i, k, bad = 0, n = sizeof FVM_TEXTS / sizeof FVM_TEXTS[0], over = 0;
    for (k = 0; k < 2u * n; k++) {
        i = k < n ? k : (k * 37u) % n;               /* (in order, then shuffled: no state between calls) */
        memset(o, 0x55, sizeof o);
        uint32_t len = fvm_bank_to(i, o);
        if (len != strlen(FVM_TEXTS[i]) || strcmp(o, FVM_TEXTS[i])) { bad++; printf("fvm_bank: %u differs: %s\n", i, o); }
        for (uint32_t j = 257; j < sizeof o; j++) over |= o[j] != 0x55;
    }
    for (i = 0; i < FVM_NBYTE; i++)
        bad += strcmp(fvm_bank(0, i), FVM_TEXTS[i]) != 0 || strcmp(fvm_bank(1, i), FVM_TEXTS[FVM_NBYTE + i]) != 0;
    printf("fvm_bank: %u texts (%u B) packed to %u B, every one unpacked as written, twice, in two orders %s\n", n,
           FVM_ZRAW, (unsigned)sizeof FVM_BANK_Z, bad || over || n != FVM_NTEXT ? "FAIL" : "PASS");
    return bad || over || n != FVM_NTEXT;
}
