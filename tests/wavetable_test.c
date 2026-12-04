/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.3b5) The user wavetables' storage and protocol (wt_store.c, editor_wt.c) against simulated NOR flash:
 *   directory    A/B with a commit record (OBJ_WTDIR), the newest valid copy at power-on, a damaged one passed over
 *   slots        a table into a free sector (the least erased), CRC-32 checked before the commit; replaced, its old
 *                sector untouched until reused; all eight full, rewritten in place (let go first)
 *   protocol     WT_LIST / BEGIN / DATA / END / OP / GET round trips (101..106): the record read back byte for byte;
 *                every refusal (arguments, CRC, playing, stale, empty) and nothing changed by it
 *   power cuts   during the data, the directory's payload, its record: the old table or the new one, never neither
 *                (in place: that one table lost, "damaged", the rest kept)
 *   map          nothing written outside 0xD0000 .. 0xD7FFF and 0xDA000 .. 0xDBFFF; the full backup (65..67) unchanged
 *   cc -O1 -Ibuild/gen -Ifirmware/src -Itests -o build/wavetable tests/wavetable_test.c -lm */
#include <stdint.h>
static uint8_t nor[0x100000], flash_ok = 1;              /* the SPI NOR (before the firmware: wt_play.c reads it in place) */
#define WT_XIP(off) (nor + (off))
#define main hostsim_main
#include "hostsim.c"
#undef main

static int32_t fm1_enc_take(uint32_t e) { (void)e; return 0; }
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }
static void lcd_wake_now(void) {}
static void lcd_panel(uint32_t m) { (void)m; }
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{ (void)x; (void)y; (void)w; (void)h; (void)p; }
#define FELUCCA_FLASH 1
#include "../firmware/src/gfx.c"
#include "../firmware/src/panel.c"
#include "../firmware/src/ui.c"
static void panel_setup(void) {}

static uint32_t ops, cut_at;                             /* flash writes and erases so far; the power cut at the cut_at-th (0 none) */
static int cut(void) { return cut_at && ++ops >= cut_at; }
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off) { if (cut()) return -8; memset(nor + off, 0xFF, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i;
    if (cut_at && ops + 1u >= cut_at) {                  /* (the cut: half this page programmed, then nothing) */
        for (i = 0; i < n / 2u; i++) nor[off + i] &= s[i];
        ops++;
        return -8;
    }
    if (cut_at) ops++;
    for (i = 0; i < n; i++) nor[off + i] &= s[i];        /* (a NOR write only clears bits) */
    return 0;
}
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
static uint32_t fl_jedec_ram(void) { return 0; }
static void fl_plain_window_init(void) {}
#define FL_FAR(fn) (fn)
#include "../firmware/src/storage.c"
#include "../firmware/src/upreset.c"
#include "../firmware/src/project.c"
#include "legacy_proj.h"

enum { ED_BACKUP_LIST = 65, ED_BACKUP_GET, ED_BACKUP_PUT };
static uint8_t rep[4096];
static uint32_t rep_n;
static void ed_b(uint32_t v) { if (rep_n < sizeof rep) rep[rep_n++] = (uint8_t)(v & 127u); }
static uint32_t ed_unpack7(const uint8_t *a, uint32_t na, uint8_t *out, uint32_t max)
{
    uint32_t n = 0;
    while (na && n < max) {
        uint32_t m = *a++, j;
        na--;
        uint32_t k = na > 7u ? 7u : na;
        if (!k || n + k > max || (m >> k))
            return 0;
        for (j = 0; j < k; j++, na--)
            out[n++] = (uint8_t)(*a++ | ((m >> j) & 1u) << 7);
    }
    return na ? 0u : n;
}
static void fm1_wdt_feed(void) {}
static int ed_flash_stop(void) { return transport_busy(); }
#include "../firmware/src/editor_backup.c"
#include "../firmware/src/editor_wt.c"
#include "wt_jwt.h"

static int nfail;
static void check(const char *what, int ok) { printf("wavetable: %-90s %s\n", what, ok ? "ok" : "FAIL"); nfail += !ok; }

static uint32_t call(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    rep_n = 0;
    ed_wt_handle(cmd, a, n);
    return rep_n;
}
static void put32(uint8_t *a, uint32_t v) { for (uint32_t i = 0; i < 5u; i++) a[i] = (uint8_t)((v >> (7u * i)) & 127u); }
static uint32_t get32(const uint8_t *a) { return (uint32_t)a[0] | (uint32_t)a[1] << 7 | (uint32_t)a[2] << 14 | (uint32_t)a[3] << 21 | (uint32_t)a[4] << 28; }
static uint32_t pack7(uint8_t *o, const uint8_t *p, uint32_t n)
{
    uint32_t k = 0;
    while (n) {
        uint32_t g = n > 7u ? 7u : n, m = 0, i;
        for (i = 0; i < g; i++) m |= (uint32_t)(p[i] >> 7) << i;
        o[k++] = (uint8_t)m;
        for (i = 0; i < g; i++) o[k++] = p[i] & 127u;
        p += g, n -= g;
    }
    return k;
}
static uint32_t wcrc(const uint8_t *r, uint32_t n) { return ~tj_crc(0xFFFFFFFFu, r, n); }
static uint32_t begin(uint32_t k, uint32_t size, uint32_t crc)
{
    uint8_t a[11] = {(uint8_t)k};
    put32(a + 1, size); put32(a + 6, crc);
    call(ED_WT_BEGIN, a, 11);
    return rep[1];
}
static uint32_t data(uint32_t k, uint32_t off, const uint8_t *p, uint32_t n)
{
    uint8_t a[6 + 300] = {(uint8_t)k};
    put32(a + 1, off);
    call(ED_WT_DATA, a, 6u + pack7(a + 6, p, n));
    return rep[1];
}
static uint32_t end(uint32_t k, uint32_t *id)
{
    uint8_t a[1] = {(uint8_t)k};
    call(ED_WT_END, a, 1);
    if (id) *id = get32(rep + 2);
    return rep[1];
}
/* a whole table: begin, 256-byte pieces, end; the first failing rc or the end's */
static uint32_t send(uint32_t k, const uint8_t *r, uint32_t n)
{
    uint32_t rc = begin(k, n, wcrc(r, n)), off;
    for (off = 0; !rc && off < n; off += 256u)
        rc = data(k, off, r + off, n - off < 256u ? n - off : 256u);
    return rc ? rc : end(k, 0);
}
static uint32_t op(uint32_t o, uint32_t a, uint32_t b, const char *name)
{
    uint8_t q[14] = {(uint8_t)o, (uint8_t)a, (uint8_t)b};
    uint32_t n = o == 0u ? 2u : o == 2u ? 3u : 14u;
    if (o == 1u) for (uint32_t i = 0, z = 0; i < 12u; i++) z |= !name[i], q[2 + i] = (uint8_t)(z ? ' ' : name[i]);
    call(ED_WT_OP, q, n);
    return rep[1];
}
/* slot k read back whole into r (GET, 256-byte pieces): its size, 0 on a refusal */
static uint32_t readback(uint32_t k, uint8_t *r, uint32_t size)
{
    uint32_t off;
    for (off = 0; off < size; off += 256u) {
        uint8_t a[8] = {(uint8_t)k};
        uint32_t c = size - off < 256u ? size - off : 256u;
        put32(a + 1, off); a[6] = c & 127u; a[7] = (uint8_t)(c >> 7);
        call(ED_WT_GET, a, 8);
        if (rep[1] || get32(rep + 2) != off || (rep[7] | rep[8] << 7) != c || ed_unpack7(rep + 9, rep_n - 9u, r + off, c) != c)
            return 0;
    }
    return size;
}
typedef struct { uint32_t st, nf, use, gen, crc; char name[13]; } slot_t;
static uint32_t list(slot_t *s, uint32_t *free)
{
    call(ED_WT_LIST, 0, 0);
    if (rep_n != 5u + 8u * 25u || rep[0] != 1u || rep[2] != 8u || rep[3] != 8u)
        return 99;
    *free = rep[4];
    for (uint32_t k = 0; k < 8u; k++) {
        const uint8_t *p = rep + 5 + k * 25u;
        s[k].st = p[0]; s[k].nf = p[1]; s[k].use = p[5]; s[k].gen = p[6] | p[7] << 7; s[k].crc = get32(p + 8);
        memcpy(s[k].name, p + 13, 12); s[k].name[12] = 0;
    }
    return rep[1];
}
static void reboot(void) { memset(&wt_m, 0, sizeof wt_m); memset(&wt_x, 0, sizeof wt_x); wt_boot(); }
static uint32_t sec_of(uint32_t k) { return wt_msec(k); }

static uint8_t T[10][256 + 4096], R[256 + 4096];
static uint32_t TN[10];
static uint8_t snap[0x100000];
static int outside_same(void)
{
    for (uint32_t i = 0; i < sizeof nor; i++)
        if (!((i >= 0xD0000u && i < 0xD8000u) || (i >= 0xDA000u && i < 0xDC000u)) && nor[i] != snap[i])
            return 0;
    return 1;
}

int main(void)
{
    slot_t s[8];
    uint32_t fr, id, k, i;
    memset(nor, 0xFF, sizeof nor);
    host_tracks_init();
    for (k = 0; k < 10u; k++) {
        char nm[16];
        snprintf(nm, sizeof nm, "TABLE %u", k);
        TN[k] = tj_make(T[k], nm, k == 4u ? 9u : 32u, k + 1u, k & 1u, k == 3u);
    }
    for (i = 0; i < sizeof nor; i += 4096u) memset(nor + i, (int)(i >> 12 & 0x7Fu), 4096);   /* (old bytes everywhere) */
    memset(nor + 0xDA000u, 0xFF, 0x2000);
    memcpy(snap, nor, sizeof nor);
    reboot();
    check("power-on, no directory: every slot empty, eight free (the old bytes in the region ignored)",
          list(s, &fr) == 0 && fr == 8u && !s[0].st && !s[7].st && !wt_m.has && wt_x.dc == 2u);
    check("a send: BEGIN, DATA in pieces, END: rc 0 and the table's id",
          begin(2, TN[0], wcrc(T[0], TN[0])) == 0 && data(2, 0, T[0], 256) == 0 && data(2, 256, T[0] + 256, 100) == 0 &&
          data(2, 356, T[0] + 356, 256) == 0);
    for (i = 612; i < TN[0]; i += 256u) data(2, i, T[0] + i, TN[0] - i < 256u ? TN[0] - i : 256u);
    check("  END: rc 0, the id its header's CRC", end(2, &id) == 0 && id == wcrc(T[0] + 32, TN[0] - 32u) &&
          id == (T[0][24] | T[0][25] << 8 | T[0][26] << 16 | (uint32_t)T[0][27] << 24));
    check("LIST: slot 3 (U3) holds it: 32 frames, its name, generation 1, its id; seven free",
          list(s, &fr) == 0 && fr == 7u && s[2].st == 1u && s[2].nf == 32u && !strcmp(s[2].name, "TABLE 0     ") &&
          s[2].gen == 1u && s[2].crc == id && !s[0].st && (wt_m.has & wt_m.ok) == 4u);
    check("GET: the record read back byte for byte", readback(2, R, TN[0]) == TN[0] && !memcmp(R, T[0], TN[0]));
    check("the frames in a sector of 0xD0000.., the header in the directory (0xDA000 / 0xDB000)",
          sec_of(2) < 8u && !memcmp(nor + 0xD0000u + sec_of(2) * 4096u, T[0] + 256, 4096) &&
          !memcmp(nor + 0xDA000u + wt_x.dc * 4096u + 256u + 2u * 256u, T[0], 256));
    reboot();
    check("power-on again: the directory read, the table checked against its CRC, plays",
          list(s, &fr) == 0 && s[2].st == 1u && s[2].crc == id && wt_m.has == 4u && wt_m.nf[2] == 32u);
    {   /* refusals: nothing changes */
        uint32_t d0 = wt_x.dseq, sec = sec_of(2);
        check("BEGIN refused: a slot past 8, a size not 256 + n x 128, more than 32 frames (rc 1)",
              begin(8, TN[0], 0) == 1u && begin(1, 300, 0) == 1u && begin(1, 256, 0) == 1u && begin(1, 256 + 33 * 128, 0) == 1u);
        T[1][300] ^= 1;
        check("a record whose CRC is not the one announced: END rc 2, the slot as it was", send(2, T[1], TN[1]) == 2u &&
              list(s, &fr) == 0 && s[2].crc == id && sec_of(2) == sec && wt_x.dseq == d0);
        T[1][300] ^= 1;
        memcpy(R, T[1], TN[1]); R[400] ^= 0x10;                 /* (announced right, its own CRC wrong) */
        check("a record whose header CRC is wrong: END rc 2, nothing written", send(4, R, TN[1]) == 2u && list(s, &fr) == 0 && !s[4].st);
        memcpy(R, T[1], TN[1]); R[7] = 16; tj_le32(R + 24, wcrc(R + 32, TN[1] - 32u));
        check("a 16-bit table (not this firmware's): END rc 2", send(4, R, TN[1]) == 2u && !(wt_m.ok >> 4 & 1u));
        check("DATA at another offset than the next: rc 1", begin(4, TN[1], wcrc(T[1], TN[1])) == 0 && data(4, 256, T[1] + 256, 256) == 1u);
        check("  .. or past the record: rc 1", data(4, 0, T[1], 256) == 0 && data(4, 256 + 4096, T[1], 1) == 1u);
        proj_wire_gen++;                                  /* (a project saved meanwhile: proj_wire reused) */
        check("the staging reused (a project save, a backup): DATA and END stale (rc 5)", data(4, 256, T[1] + 256, 256) == 5u &&
              end(4, 0) == 5u);
        check("a USB reset mid-transfer: stale (5)", begin(4, TN[1], wcrc(T[1], TN[1])) == 0 && (usb.resets++, data(4, 0, T[1], 256)) == 5u);
        check("ten seconds quiet: stale (5)", begin(4, TN[1], wcrc(T[1], TN[1])) == 0 && (fm1_ms += 10001u, data(4, 0, T[1], 256)) == 5u);
        song.playing = 1;
        check("playing (the transport did not stop): BEGIN, END, OP rc 3", begin(4, TN[1], 0) == 3u && end(4, 0) == 3u && op(0, 2, 0, 0) == 3u);
        song.playing = 0;
        check("WT_END abort (slot, 1): rc 0, nothing committed", begin(4, TN[1], wcrc(T[1], TN[1])) == 0 &&
              (call(ED_WT_END, (const uint8_t[]){4, 1}, 2), rep[1] == 0u) && end(4, 0) == 5u && !(wt_m.has >> 4 & 1u));
        check("GET refused: an empty slot (6), a piece across the header's end, past the record, over 256 (1)",
              (call(ED_WT_GET, (const uint8_t[]){5, 0, 0, 0, 0, 0, 16, 0}, 8), rep[1] == 6u) &&
              (call(ED_WT_GET, (const uint8_t[]){2, 0x7F, 1, 0, 0, 0, 2, 0}, 8), rep[1] == 1u) &&
              (call(ED_WT_GET, (const uint8_t[]){2, 0, 36, 0, 0, 0, 1, 0}, 8), rep[1] == 1u) &&
              (call(ED_WT_GET, (const uint8_t[]){2, 0, 0, 0, 0, 0, 1, 2}, 8), rep[1] == 1u));
        check("a malformed LIST (arguments): rc 1", (call(ED_WT_LIST, (const uint8_t[]){1}, 1), rep[1] == 1u));
        check("nothing of it changed the directory or the table", wt_x.dseq == d0 && sec_of(2) == sec && wt_m.crc[2] == id &&
              !memcmp(nor + 0xD0000u + sec * 4096u, T[0] + 256, 4096));
    }
    {   /* replaced: a free sector, the old one kept until reused */
        uint32_t old = sec_of(2);
        uint8_t keep[4096];
        memcpy(keep, nor + 0xD0000u + old * 4096u, 4096);
        check("U3 replaced: rc 0, into another sector, the old one untouched, generation 2",
              send(2, T[1], TN[1]) == 0 && sec_of(2) != old && !memcmp(nor + 0xD0000u + old * 4096u, keep, 4096) &&
              list(s, &fr) == 0 && s[2].gen == 2u && s[2].crc != id && fr == 7u);
        check("the mirror plays the new one (its id, MULAW 0, gains on)", wt_m.crc[2] == s[2].crc && wt_m.gf[2] == 1u && wt_m.ok == 4u);
    }
    {   /* ops */
        uint32_t c2 = wt_m.crc[2];
        uint32_t r1 = op(1, 2, 0, "VOX AH");
        check("RENAME U3: its name, its id and frames the same", r1 == 0 && list(s, &fr) == 0 &&
              !strcmp(s[2].name, "VOX AH      ") && s[2].crc == c2 && readback(2, R, TN[1]) && !memcmp(R + 256, T[1] + 256, 4096));
        check("MOVE U3 to U6 (empty): U6 holds it, U3 empty, no data moved", op(2, 2, 5, 0) == 0 && list(s, &fr) == 0 &&
              !s[2].st && s[5].st == 1u && s[5].crc == c2 && wt_m.has == 32u);
        check("send U1, then MOVE U6 to U1: swapped", send(0, T[2], TN[2]) == 0 && op(2, 5, 0, 0) == 0 && list(s, &fr) == 0 &&
              s[0].crc == c2 && s[5].crc == wcrc(T[2] + 32, TN[2] - 32u) && !strcmp(s[0].name, "VOX AH      "));
        check("DELETE U6: empty, its sector free (7 free)", op(0, 5, 0, 0) == 0 && list(s, &fr) == 0 && !s[5].st && fr == 7u);
        check("DELETE / RENAME an empty slot: rc 6; MOVE two empty: 6; a bad op: 1",
              op(0, 5, 0, 0) == 6u && op(1, 6, 0, "X") == 6u && op(2, 6, 7, 0) == 6u && op(2, 3, 3, 0) == 1u &&
              (call(ED_WT_OP, (const uint8_t[]){3, 1}, 2), rep[1] == 1u));
    }
    {   /* all eight full, a rewrite in place; wear */
        for (k = 1; k < 8u; k++) send(k, T[k + 1u], TN[k + 1u]);
        check("eight tables: no sector free", list(s, &fr) == 0 && fr == 0u && wt_m.has == 0xFFu);
        uint32_t sec = sec_of(3);
        check("U4 rewritten with all eight full: in its own sector (in place), plays the new one",
              send(3, T[0], TN[0]) == 0 && sec_of(3) == sec && list(s, &fr) == 0 && s[3].crc == id && wt_m.has == 0xFFu);
        check("  .. while it is written, U4 let go (the others play)", begin(3, TN[1], wcrc(T[1], TN[1])) == 0 && wt_m.has == 0xF7u &&
              (call(ED_WT_END, (const uint8_t[]){3, 1}, 2), 1));
        reboot();
        check("  .. a rewrite in place abandoned: U4 damaged at power-on (LIST 2, \"U4 ?\"), the rest play",
              list(s, &fr) == 0 && s[3].st == 2u && wt_m.has == 0xF7u && (wt_m.bad >> 3 & 1u));
        char v[8];
        wt_label(3, v, 6);
        check("  .. its label \"U4 ?\"", !strcmp(v, "U4 ?"));
        op(0, 7, 0, 0); op(0, 6, 0, 0); op(0, 5, 0, 0);
        uint32_t mn = 0xFFFFFFFFu, mx = 0;
        for (i = 0; i < 60u; i++) send(7, T[i % 10u], TN[i % 10u]);
        for (k = 0; k < 8u; k++) {
            uint32_t e = wt_mers(k);
            if (sec_of(0) == k || sec_of(1) == k || sec_of(2) == k || sec_of(3) == k || sec_of(4) == k) continue;
            mn = e < mn ? e : mn, mx = e > mx ? e : mx;
        }
        check("wear: 60 sends into one slot spread over the free sectors (the least erased first)", mx - mn <= 1u && mx >= 15u);
    }
    {   /* power cuts */
        uint32_t c7 = wt_m.crc[7], d0 = wt_x.dseq, n;
        for (n = 1; n < 40u; n++) {                  /* (a cut at every write of a send into U8, then a power-on) */
            uint32_t rc;
            ops = 0, cut_at = n;
            rc = send(7, T[(n % 9u) + 1u], TN[(n % 9u) + 1u]);
            cut_at = 0;
            if (!rc) break;
            reboot();
            if (list(s, &fr) || s[7].crc != c7 || !(wt_m.has >> 7 & 1u)) break;
        }
        check("a power cut at any write of a send (data, the directory's pages, its record): the old table plays", n >= 20u && wt_x.dseq >= d0);
        reboot();
        check("  .. and once it completes, the new one", list(s, &fr) == 0 && (s[7].crc != c7 || n >= 40u));
        nor[0xDA000u + wt_x.dc * 4096u + 256u + 100u] ^= 1;   /* (the current copy's payload damaged) */
        uint32_t was = wt_x.dc;
        reboot();
        check("a directory copy damaged: the other one read (the one before it)", wt_x.dc == (was ^ 1u) && list(s, &fr) == 0);
    }
    check("nothing written outside 0xD0000 .. 0xD7FFF, 0xDA000 .. 0xDBFFF", outside_same());
    {   /* the full backup unchanged by the tables (old backups, old installers) */
        call(ED_BACKUP_LIST, 0, 0);
        rep_n = 0; ed_backup_handle(ED_BACKUP_LIST, 0, 0);
        check("the full backup (BACKUP_LIST) still its 35 objects, no table among them", rep[0] == 1u && rep[1] == 0u && rep[2] == 35u);
    }
    check("INFO's 'T': 8 slots, 32 frames (editor_wt.c / editor.c)", WT_NS == 8u && WT_MAXF == 32u && OBJ_WTDIR == 65u);
    printf("wavetable: %s\n", nfail ? "FAILED" : "all ok");
    return nfail != 0;
}
