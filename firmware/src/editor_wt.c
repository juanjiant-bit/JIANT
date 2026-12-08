/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.3b5, editor protocol 1.7) the user wavetables (wt_store.c) for JIANT Studio's converter (web/wavetables): list,
 * send, delete, rename, move, read back. web/EDITOR_PROTOCOL.md "v1.7: user wavetables" has the payloads (JIANT FM
 * follows it). Numbers agreed with JIANT FM: 101..106 these, 107..110 reserved. Modelled on the full backup (65..67):
 * 7-bit bytes, u32 as five 7-bit groups (ed_bk_u32), binary as pack7 (256 bytes a piece), one request a reply, the
 * transport stopped before any write, a transfer stale after 10 s quiet, a USB reset or proj_wire reused (rc 5).
 * rc: 0 done, 1 a bad request, 2 the record's CRC or header wrong (nothing changed), 3 playing (STOP first), 4 the flash
 * failed, 5 stale (begin again), 6 an empty slot. (The second code segment's, as ed_command.) */
enum { ED_WT_LIST = 101, ED_WT_BEGIN, ED_WT_DATA, ED_WT_END, ED_WT_OP, ED_WT_GET };
#if FELUCCA_FLASH
C2_IN static void ed_wt_u14(uint32_t v) { ed_b(v & 127u); ed_b(v >> 7 & 127u); }
C2_IN static uint32_t ed_wt_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t rc = !flash_ok ? 4u : 0u, k = n ? a[0] : 127u, i;
    if (cmd < ED_WT_LIST || cmd > ED_WT_GET)
        return 0;
    if (cmd == ED_WT_LIST) {                             /* -> 1, rc, slots, sectors, free, then each slot (25 bytes) */
        uint32_t used = 0, u = wt_used();                /* (v1.4b3: 6 slots, 6 sectors, as JIANT FM; was 8) */
        for (i = 0; i < WT_NU; i++)
            if (wt_live(i)) used++;
        ed_b(1); ed_b(n ? 1u : rc); ed_b(WT_NU); ed_b(WT_NU); ed_b(WT_NU - used);
        for (i = 0; i < WT_NU; i++) {
            const uint8_t *h = 0;
            uint32_t j, st = !wt_live(i) ? 0u : (wt_m.has >> i & 1u) ? 1u : 2u;
            if (st) (void)wt_record(i, 0, &h);
            ed_b(st);
            ed_b(st ? h[5] & 127u : 0u); ed_b(st ? h[7] & 127u : 0u); ed_b(st ? h[9] & 127u : 0u); ed_b(st ? h[8] & 127u : 0u);
            ed_b(u >> i & 1u);                           /* (the music playing uses it) */
            ed_wt_u14(st ? wt_mgen(i) : 0u);
            ed_bk_u32(st ? wt_le32(h + 24) : 0u);
            for (j = 0; j < 12u; j++) ed_b(st && h[12u + j] >= 0x20u && h[12u + j] < 0x7Fu ? h[12u + j] : ' ');
        }
        return 1;
    }
    if (cmd == ED_WT_GET) {                              /* slot, off u32, count (2) -> slot, rc, off, count, pack7 */
        uint32_t off = n == 8u ? ed_bk_r32(a + 1) : 0u, cnt = n == 8u ? (uint32_t)a[6] | (uint32_t)a[7] << 7 : 0u, size = 0;
        const uint8_t *p = 0;
        if (!rc && (n != 8u || a[5] > 15u || !cnt || cnt > 256u)) rc = 1;
        if (!rc && !(size = wt_record(k, off, &p))) rc = 6;
        if (!rc && (off >= size || cnt > size - off || (off < WT_HDR && off + cnt > WT_HDR))) rc = 1;
        ed_b(k & 127u); ed_b(rc); ed_bk_u32(rc ? 0u : off); ed_wt_u14(rc ? 0u : cnt);
        if (!rc) ed_bk_pack(p, cnt);
        return 1;
    }
    if (cmd == ED_WT_DATA) {                             /* slot, off u32, pack7 -> slot, rc, next off */
        uint32_t off = n >= 7u ? ed_bk_r32(a + 1) : 0u, cnt = n > 7u && a[5] <= 15u ? ed_unpack7(a + 6, n - 6u, st_buf, 256u) : 0u;
        if (!rc && (wt_x.usb != usb.resets || fm1_ms - wt_x.ms > 10000u)) wt_x.on = 0;
        if (!rc) rc = !wt_x.on ? 5u : !cnt ? 1u : ed_flash_stop() ? 3u : wt_data(k, off, st_buf, cnt);
        if (!rc) wt_x.ms = fm1_ms;
        ed_b(k & 127u); ed_b(rc); ed_bk_u32(wt_x.pos);
        return 1;
    }
    if (!rc && ed_flash_stop()) rc = 3;                  /* (the writes: the transport stopped, as a save) */
    if (cmd == ED_WT_BEGIN) {                            /* slot, size u32, crc u32 -> slot, rc */
        if (!rc) rc = n != 11u || a[5] > 15u || a[10] > 15u ? 1u : wt_begin(k, ed_bk_r32(a + 1), ed_bk_r32(a + 6));
        if (!rc) wt_x.usb = usb.resets, wt_x.ms = fm1_ms;
        ed_b(k & 127u); ed_b(rc);
        return 1;
    }
    if (cmd == ED_WT_END) {                              /* slot [, 1: abort] -> slot, rc, id u32 */
        uint32_t id = 0;
        if (n == 2u && a[1] == 1u) { if (wt_x.on && wt_x.slot == k) wt_x.on = 0; rc = rc == 4u ? 4u : 0u; }
        else if (!rc) rc = n != 1u ? 1u : wt_x.usb != usb.resets || fm1_ms - wt_x.ms > 10000u ? (wt_x.on = 0, 5u) : wt_end(k, &id);
        ed_b(k & 127u); ed_b(rc); ed_bk_u32(id);
        if (!rc && id) { ui_message("TABLE RECEIVED"); sync_reload = 1; }
        return 1;
    }
    /* WT_OP: op, slot a [, b | name 12] -> op, rc */
    if (!rc) {
        uint32_t op = n ? a[0] : 127u;
        rc = n < 2u ? 1u : op == 0u && n == 2u ? wt_op(0, a[1], 0, 0) : op == 1u && n == 14u ? wt_op(1, a[1], 0, a + 2) :
             op == 2u && n == 3u ? wt_op(2, a[1], a[2], 0) : 1u;
        if (!rc) ui_message(op == 0u ? "TABLE DELETED" : op == 1u ? "TABLE RENAMED" : "TABLE MOVED");
    }
    ed_b(n ? a[0] & 127u : 127u); ed_b(rc);
    return 1;
}
#endif
