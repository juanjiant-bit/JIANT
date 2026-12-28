/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (WAVE, editor protocol 1.7) the user wavetables U1..U6: JIANT BYTE's protocol (web/EDITOR_PROTOCOL.md "1.7"), its
 * .jwt record (a 256-byte header, then the frames: 128 codes each), stored in flash 0xD0000..0xD7FFF:
 *   0xD0000..0xD5FFF  six table sectors, a table's codes in one (32 frames of 8 bits at most), the least erased free
 *                     one written; only when all six slots hold a table is a slot's own sector rewritten in place
 *                     (a power cut then loses that table, which lists as damaged)
 *   0xD6000 / 0xD7000 the directory, a storage.c A/B object (OBJ_WTDIR, its commit record last): each slot's header
 *                     as it came, its sector, a generation, each sector's erase count
 * A table is its slot's only once the directory commits (WT_END), so a power cut leaves the old table or the new one;
 * every table is checked again (its CRC) at power-on (wt_boot). MOVE and RENAME rewrite only the directory.
 * RAM: none of its own but a few bytes (wt, eng_wave.c wvs; .pool): an upload's header and each request's directory
 * are staged in the main loop's staging RAM (project.c proj_wire_u, as the backup's: proj_wire_gen marks it
 * rewritten). Playing (eng_wave.c): the audio draws a table's frames itself (BYTE's dynamic grid, wv_user / wv_draw),
 * reading its codes and header from the flash through XIP: what it reads (wvs: each slot's sector, the directory's
 * current copy, the played slots) changes here only all at once, the interrupts off (the second core parked), and
 * never to a sector or copy being written (an upload writes a free sector, or a slot's own one only once the slot is
 * out of play; the directory the copy not current). Not played (kept and listed): the 16-bit format and the DRUM-W
 * rows (an 8-bit table only plays). */
#define WT_NSLOT WV_NU                               /* six slots (eng_wave.c U1..U6) */
#define WT_NSEC 6u                                   /* table sectors */
#define WT_SEC(k) (0xD0000u + (k) * ST_SECTOR)
#define WT_HDR 256u
#define WT_FMAX 32u                                  /* frames a played table holds at most (8 bits: a sector) */
enum { ED_WT_LIST = 101, ED_WT_BEGIN, ED_WT_DATA, ED_WT_END, ED_WT_OP, ED_WT_GET };   /* (107..110 reserved) */
typedef struct {
    uint8_t hdr[WT_NSLOT][WT_HDR];                   /* each slot's .jwt header (as it came; RENAME its name) */
    uint8_t sec[WT_NSLOT], rsv[2];                   /* its sector (0xFF: empty) */
    uint16_t gen[WT_NSLOT];                          /* u14, +1 each change of the slot: written, deleted, renamed, moved */
    uint32_t ers[WT_NSEC];                           /* each sector's erases (the least erased free one taken) */
} wt_dir_t;
#define WT_PIECE (proj_wire_u.raw + sizeof proj_wire_u.raw - 2u * WT_HDR)   /* a request's 256 bytes */
#define WT_PEND (proj_wire_u.raw + sizeof proj_wire_u.raw - WT_HDR)         /* an upload's header, until WT_END */
_Static_assert(WT_SEC(WT_NSEC) == 0xD6000u && sizeof(wt_dir_t) <= ST_PAYLOAD_MAX &&
               sizeof(wt_dir_t) + 2u * WT_HDR <= sizeof proj_wire_u.raw, "the wavetables' flash and staging");
_Static_assert(WV_USEC(1) == WT_SEC(1) && WV_UHDR(1, 2) == 0xD6000u + ST_SECTOR + ST_PAYLOAD_OFF + 2u * WT_HDR && WV_FMAX == WT_FMAX, "eng_wave.c reads the slots where they are");
static struct {
    uint8_t val, dmg, put;                           /* bit s: slot s whole / damaged; uploading */
    uint8_t pslot, psec, pusb;                       /* the upload's slot and sector, its USB session (its low byte) */
    uint16_t psize, ppos;                            /* .. its size, next offset */
    uint32_t pcrc, pms;                              /* .. its CRC, last request */
} wt __attribute__((section(".pool")));

static uint32_t wt_rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
/* a .jwt v1 header as BYTE's reader checks it (magic, version, frames 1..64, 128 points, 8 or 16 bits, the encoding,
 * the size): its data bytes, 0 refused; FM: one sector at most */
static uint32_t wt_hdr_len(const uint8_t *h)
{
    uint32_t f = h[5], b = h[7], n = f * 16u * b;
    if (wt_rd32(h) != 0x3154574Au || h[4] != 1u || !f || f > 64u || h[6] != 7u || (b != 8u && b != 16u) || h[9] > 1u ||
        wt_rd32(h + 28) != n || n > ST_SECTOR)
        return 0;
    return n;
}
/* the CRC-32 running in *c over n code bytes of sector k (read in pieces): 0, or the read failed */
static int wt_codes_crc(uint32_t *c, uint32_t k, uint32_t n)
{
    uint8_t b[128];
    uint32_t o;
    for (o = 0; o < n; o += sizeof b) {
        uint32_t m = n - o < sizeof b ? n - o : sizeof b;
        if (st_read(WT_SEC(k) + o, b, m))
            return -1;
        *c = st_crc32_add(*c, b, m);
    }
    return 0;
}
/* the parts' halves playing a slot of mask m: drawn again (eng_wave.c wv_user; the interrupts off) */
static void wt_redo(uint32_t m)
{
    uint32_t ti, h;
    for (ti = 0; ti < NTRK; ti++)
        for (h = 0; h < 2u; h++)
            if (wv[ti].want[h] > WT_NF && ((m >> (wv[ti].want[h] - 1u - WT_NF)) & 1u))
                wv[ti].have[h] = 0;
}
/* the slots of mask m as the audio reads them, all at once (the interrupts off, the second core parked): the
 * directory's copy c, each slot's sector in d, bit s of val / dmg / play its state, its halves drawn again */
static void wt_take(int c, const wt_dir_t *d, uint32_t m, uint32_t val, uint32_t dmg, uint32_t play)
{
    uint32_t s, f = irq_save();
    wvs.cur = (uint8_t)(c < 0 ? 0 : c);
    for (s = 0; s < WT_NSLOT; s++)
        if ((m >> s) & 1u)
            wvs.sec[s] = (uint8_t)(d && d->sec[s] < WT_NSEC ? d->sec[s] : 0xFFu);
    wt.val = (uint8_t)((wt.val & ~m) | (val & m));
    wt.dmg = (uint8_t)((wt.dmg & ~m) | (dmg & m));
    wvs.play = (uint8_t)((wvs.play & ~m) | (play & m));
    wt_redo(m);
    irq_restore(f);
}
/* a header's table playable (8 bits, a sector of codes at most) */
static uint32_t wt_playable(const uint8_t *h) { return h[7] == 8u && h[5] <= WT_FMAX; }
/* power-on: the directory's current copy, every table checked (its header right, the CRC of bytes 32..end its own:
 * whole, played when 8-bit; a sector but not whole: damaged) */
static __attribute__((noinline)) void wt_boot(void)
{
    st_hdr_t h;
    int c = st_current(OBJ_WTDIR, &h);
    const wt_dir_t *d = c < 0 || h.len != sizeof(wt_dir_t) ? 0 : (const wt_dir_t *)st_buf;
    uint32_t s, val = 0, dmg = 0, play = 0;
    wt.put = 0;
    for (s = 0; d && s < WT_NSLOT; s++) {
        const uint8_t *hd = d->hdr[s];
        uint32_t k = d->sec[s], n = k < WT_NSEC ? wt_hdr_len(hd) : 0u, cc = st_crc32_add(0xFFFFFFFFu, hd + 32, WT_HDR - 32u);
        int ok = n && !wt_codes_crc(&cc, k, n) && ~cc == wt_rd32(hd + 24);
        val |= (uint32_t)ok << s;
        dmg |= (uint32_t)(k < WT_NSEC && !ok) << s;
        play |= (uint32_t)(ok && wt_playable(hd)) << s;
    }
    wt_take(c, d, (1u << WT_NSLOT) - 1u, val, dmg, play);
}
/* the directory into the staging RAM (none in flash: a blank one); 0 when it cannot be read but a slot is stored */
static __attribute__((noinline)) wt_dir_t *wt_dir(void)
{
    wt_dir_t *d = (wt_dir_t *)proj_wire_u.raw;
    uint32_t s, any = 0;
    proj_wire_gen++;                                 /* (a backup's copy there: stale, editor_backup.c) */
    if (st_load(OBJ_WTDIR, d, sizeof *d) == (int)sizeof *d)
        return d;
    for (s = 0; s < WT_NSLOT; s++)
        any |= wvs.sec[s] < WT_NSEC;
    memset(d, 0, sizeof *d);
    memset(d->sec, 0xFF, sizeof d->sec);
    return any ? 0 : d;
}
/* d committed (rc 0; 4 the flash failed: the old directory stays), then the slots of mask m taken as given */
static uint32_t wt_save(const wt_dir_t *d, uint32_t m, uint32_t val, uint32_t dmg, uint32_t play)
{
    st_hdr_t h;
    if (st_save(OBJ_WTDIR, d, sizeof *d))
        return 4u;
    wt_take(st_current(OBJ_WTDIR, &h), d, m, val, dmg, play);
    return 0;
}
static __attribute__((noinline)) uint32_t wt_used(uint32_t s)              /* 1: a part's A or B is slot s */
{
    uint32_t ti;
    for (ti = 0; ti < NTRK; ti++)
        if (trk[ti].engine == ENGI_WAVE && (trk[ti].p[P_E0] == (int16_t)(WT_NF + s) || trk[ti].p[P_E4] == (int16_t)(WT_NF + s)))
            return 1;
    return 0;
}

/* 102 WT_BEGIN: slot, size u32, crc u32 */
static __attribute__((noinline)) uint32_t wt_begin(const uint8_t *a, uint32_t n)
{
    uint32_t s, size, k, best = 0xFFu, held = 0, i;
    wt_dir_t *d;
    if (n != 11u || a[0] >= WT_NSLOT || a[5] > 15u || a[10] > 15u)
        return 1;
    size = ed_bk_r32(a + 1);
    if (size < WT_HDR + 128u || size > WT_HDR + ST_SECTOR || (size - WT_HDR) % 128u)
        return 1;
    if (!flash_ok)
        return 4;
    if (ed_flash_stop())
        return 3;
    if (!(d = wt_dir()))
        return 4;
    s = a[0];
    wt.put = 0;
    for (i = 0; i < WT_NSLOT; i++)
        if (d->sec[i] < WT_NSEC)
            held |= 1u << d->sec[i];
    for (k = 0; k < WT_NSEC; k++)
        if (!((held >> k) & 1u) && (best == 0xFFu || d->ers[k] < d->ers[best]))
            best = k;
    if (best == 0xFFu) {                             /* every sector a table's: this slot's own, rewritten in place */
        if (d->sec[s] >= WT_NSEC)
            return 4;
        best = d->sec[s];
        k = irq_save();                              /* (out of play first: the audio reads no sector being written) */
        wt.val &= (uint8_t)~(1u << s);
        wt.dmg |= (uint8_t)(1u << s);
        wvs.play &= (uint8_t)~(1u << s);
        irq_restore(k);
    }
    if (st_erase(WT_SEC(best)))
        return 4;
    wt.put = 1; wt.pslot = (uint8_t)s; wt.psec = (uint8_t)best; wt.psize = (uint16_t)size; wt.pcrc = ed_bk_r32(a + 6);
    wt.ppos = 0; wt.pusb = (uint8_t)usb.resets; wt.pms = fm1_ms;
    return 0;
}
static int wt_live(uint32_t s)                   /* the upload into slot s still open */
{
    if (wt.put && wt.pslot == s && wt.pusb == (uint8_t)usb.resets && fm1_ms - wt.pms <= 15000u)
        return 1;
    wt.put = 0;
    return 0;
}
/* 103 WT_DATA: slot, offset u32, pack7 (in order): the header staged, the codes into the sector */
static __attribute__((noinline)) uint32_t wt_data(const uint8_t *a, uint32_t n)
{
    uint8_t *c = WT_PIECE;
    uint32_t cnt, o, k;
    if (n < 7u || a[5] > 15u)
        return 1;
    if (!wt_live(a[0]))
        return 5;
    if (ed_bk_r32(a + 1) != wt.ppos)
        return 1;
    cnt = ed_unpack7(a + 6, n - 6u, c, WT_HDR);
    if (!cnt || cnt > wt.psize - wt.ppos)
        return 1;
    if (ed_flash_stop())
        return 3;
    proj_wire_gen++;
    o = wt.ppos;
    k = o >= WT_HDR ? 0u : WT_HDR - o < cnt ? WT_HDR - o : cnt;
    memcpy(WT_PEND + o, c, k);
    if (cnt > k && st_prog(WT_SEC(wt.psec) + o + k - WT_HDR, c + k, cnt - k)) {
        wt.put = 0;
        return 4;
    }
    wt.ppos = (uint16_t)(wt.ppos + cnt);
    wt.pms = fm1_ms;
    return 0;
}
/* 104 WT_END: slot [, 1 abort]: the record checked end to end (its CRC, the header's own), then the directory */
static __attribute__((noinline)) uint32_t wt_end(const uint8_t *a, uint32_t n, uint32_t *id)
{
    const uint8_t *hd = WT_PEND;
    uint32_t len, c, s;
    wt_dir_t *d;
    *id = 0;
    if (!n || n > 2u || (n == 2u && a[1] > 1u))
        return 1;
    if (!wt_live(a[0]))
        return 5;
    if (n == 2u && a[1]) {                           /* aborted: the slot as it was (rewritten in place: damaged) */
        wt.put = 0;
        return 0;
    }
    if (ed_flash_stop())
        return 3;
    wt.put = 0;
    if (wt.ppos != wt.psize)
        return 1;
    len = wt_hdr_len(hd);
    c = st_crc32_add(0xFFFFFFFFu, hd, WT_HDR);
    if (!len || len != wt.psize - WT_HDR || wt_codes_crc(&c, wt.psec, len) || ~c != wt.pcrc)
        return 2;
    c = st_crc32_add(0xFFFFFFFFu, hd + 32, WT_HDR - 32u);
    if (wt_codes_crc(&c, wt.psec, len) || ~c != wt_rd32(hd + 24))
        return 2;
    if (!(d = wt_dir()))
        return 4;
    s = wt.pslot;
    memcpy(d->hdr[s], hd, WT_HDR);
    d->sec[s] = wt.psec;
    d->gen[s] = (uint16_t)((d->gen[s] + 1u) & 0x3FFFu);
    d->ers[wt.psec]++;
    if (wt_save(d, 1u << s, 1u << s, 0, wt_playable(hd) << s))   /* (its CRC checked above: whole) */
        return 4;
    *id = wt_rd32(hd + 24);
    return 0;
}
static uint32_t wt_swap(uint32_t b, uint32_t s, uint32_t t)   /* bits s and t of b swapped */
{
    return (b & ~(1u << s | 1u << t)) | ((b >> s) & 1u) << t | ((b >> t) & 1u) << s;
}
/* 105 WT_OP: 0 DELETE slot, 1 RENAME slot + 12 B, 2 MOVE slot, to (the two swapped): the directory only */
static __attribute__((noinline)) uint32_t wt_op(const uint8_t *a, uint32_t n)
{
    uint32_t s, t, i, m, val, dmg, play;
    wt_dir_t *d;
    if (n < 2u || a[0] > 2u || a[1] >= WT_NSLOT || (a[0] == 0u && n != 2u) || (a[0] == 1u && n != 14u) ||
        (a[0] == 2u && (n != 3u || a[2] >= WT_NSLOT)))
        return 1;
    for (i = 0; a[0] == 1u && i < 12u; i++)
        if (a[2 + i] < 0x20u || a[2 + i] > 0x7Eu)
            return 1;
    if (!flash_ok)
        return 4;
    if (ed_flash_stop())
        return 3;
    if (!(d = wt_dir()))
        return 4;
    s = a[1];
    t = a[0] == 2u ? a[2] : s;
    if (d->sec[s] >= WT_NSEC && d->sec[t] >= WT_NSEC)
        return 6;
    if (wt.put && (wt.pslot == s || wt.pslot == t))
        wt.put = 0;                                  /* (an upload into either: dropped) */
    m = 1u << s | 1u << t;
    val = wt.val, dmg = wt.dmg, play = wvs.play;     /* (RENAME: the slot's state as it is) */
    if (a[0] == 0u) {
        d->sec[s] = 0xFFu;
        memset(d->hdr[s], 0, WT_HDR);
        val = dmg = play = 0;
    } else if (a[0] == 1u)
        memcpy(d->hdr[s] + 12, a + 2, 12);
    else if (s != t) {                               /* (MOVE: the two slots' everything swapped, their states too) */
        uint16_t g = d->gen[s];
        uint8_t k = d->sec[s];
        for (i = 0; i < WT_HDR; i++) {
            uint8_t x = d->hdr[s][i];
            d->hdr[s][i] = d->hdr[t][i];
            d->hdr[t][i] = x;
        }
        d->sec[s] = d->sec[t]; d->sec[t] = k;
        d->gen[s] = d->gen[t]; d->gen[t] = g;
        val = wt_swap(val, s, t), dmg = wt_swap(dmg, s, t), play = wt_swap(play, s, t);
    }
    for (i = 0; i < WT_NSLOT; i++)                   /* (each slot changed: its generation + 1) */
        if ((m >> i) & 1u)
            d->gen[i] = (uint16_t)((d->gen[i] + 1u) & 0x3FFFu);
    return wt_save(d, m, val, dmg, play);
}
/* 106 WT_GET's piece into WT_PIECE: slot, offset u32, count u14 (1..256), within the header or within the codes */
static __attribute__((noinline)) uint32_t wt_get(const uint8_t *a, uint32_t n)
{
    uint8_t *c = WT_PIECE, h[4];
    uint32_t s = a[0], off = ed_bk_r32(a + 1), cnt = (uint32_t)a[6] | (uint32_t)a[7] << 7, base;
    if (n != 8u || s >= WT_NSLOT || a[5] > 15u || !cnt || cnt > 256u)
        return 1;
    if (!flash_ok)
        return 4;
    if (wvs.sec[s] >= WT_NSEC)
        return 6;
    proj_wire_gen++;
    base = st_sector(OBJ_WTDIR, wvs.cur) + ST_PAYLOAD_OFF + s * WT_HDR;
    if (off < WT_HDR)
        return off + cnt > WT_HDR ? 1u : st_read(base + off, c, cnt) ? 4u : 0u;
    return st_read(base + 28u, h, 4) ? 4u : off - WT_HDR + cnt > wt_rd32(h) || off - WT_HDR + cnt > ST_SECTOR ? 1u :
           st_read(WT_SEC(wvs.sec[s]) + off - WT_HDR, c, cnt) ? 4u : 0u;
}
static __attribute__((noinline)) const wt_dir_t *wt_list_dir(void)   /* WT_LIST's directory (0: unreadable) */
{
    return flash_ok ? wt_dir() : 0;
}
/* 101..106: 1 handled (the reply built). (Only the reply here: the requests' globals in the workers above, so the
 * reply's counter ed_n stays used alone, out of the merged globals the sound's recorded code reaches) */
static __attribute__((noinline)) int ed_wt_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t rc, s, i, id;
    if (cmd < ED_WT_LIST || cmd > ED_WT_GET)
        return 0;
#if FELUCCA_SAMPLER == 3
    ed_b(1); ed_b(5); ed_b(0); ed_b(0); ed_b(0);          /* (V10.9.73) SAMPLER's bank in their flash: no user tables (LIST:
                                                         * none, every other command refused) */
    (void)a; (void)n;
    return 1;
#endif
    s = n ? a[0] : 127u;
    switch (cmd) {
    case ED_WT_LIST: {                               /* 1 (the format), rc, nslot, nsec, free, 25 B a slot (its gen and
                                                      * used: an empty one's too) */
        const wt_dir_t *d = n ? 0 : wt_list_dir();
        uint32_t fr = WT_NSEC;
        rc = n ? 1u : d ? 0u : 4u;
        for (i = 0; d && i < WT_NSLOT; i++)
            fr -= d->sec[i] < WT_NSEC;
        ed_b(1); ed_b(rc); ed_b(WT_NSLOT); ed_b(WT_NSEC); ed_b(d ? fr : 0u);
        for (s = 0; s < WT_NSLOT; s++) {
            const uint8_t *h = d ? d->hdr[s] : 0;
            uint32_t st = !d || d->sec[s] >= WT_NSEC ? 0u : ((wt.val >> s) & 1u) ? 1u : 2u, g = d ? d->gen[s] : 0u;
            ed_b(st); ed_b(st ? h[5] : 0u); ed_b(st ? h[7] : 0u); ed_b(st ? h[9] : 0u); ed_b(st ? h[8] : 0u);
            ed_b(d ? wt_used(s) : 0u); ed_b(g & 127u); ed_b((g >> 7) & 127u); ed_bk_u32(st ? wt_rd32(h + 24) : 0u);
            for (i = 0; i < 12u; i++)
                ed_b(st ? h[12 + i] : 0u);
        }
        break;
    }
    case ED_WT_BEGIN:
        rc = wt_begin(a, n);
        ed_b(s); ed_b(rc);
        break;
    case ED_WT_DATA:
        rc = wt_data(a, n);
        ed_b(s); ed_b(rc); ed_bk_u32(wt.put ? wt.ppos : 0u);
        break;
    case ED_WT_END:
        rc = wt_end(a, n, &id);
        ed_b(s); ed_b(rc); ed_bk_u32(id);
        break;
    case ED_WT_OP:
        rc = wt_op(a, n);
        ed_b(n ? a[0] : 127u); ed_b(rc);
        break;
    default: {                                       /* WT_GET */
        uint32_t cnt = n == 8u ? (uint32_t)a[6] | (uint32_t)a[7] << 7 : 0u;
        rc = n == 8u ? wt_get(a, n) : 1u;
        ed_b(s); ed_b(rc); ed_bk_u32(n == 8u ? ed_bk_r32(a + 1) : 0u); ed_b(rc ? 0u : cnt & 127u); ed_b(rc ? 0u : cnt >> 7);
        if (!rc)
            ed_bk_pack(WT_PIECE, cnt);
        break;
    }
    }
    return 1;
}
