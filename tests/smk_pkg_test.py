#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# (after Melodee's tests/smk_pkg_test.py, Copyright (C) 2026 M. Geisler (genkigenki/makkuro))
"""An SMK-37 package (tools/build.py --board smk37): its identity, flash.bin the stock PRCT size (0x9D000), the app
area carrying the stock v016 region table exactly (VM, PRCT, BTIF, USRTRIM, USRFLASH, USR), app.bin the build's
felucca.bin, the encrypted region ending inside flash.bin, JIANT's own update loader, and no update-record
look-alike. (V10.9.07) The RAM-only build's second segment goes on into the VM: its bytes past the app area's tail
are the entry c3.bin (202), plain, for [0x9D000, 0xAD000): with flash.bin's tail deciphered, the build's c2.bin. With a stock M-VAVE v016 package (read only, never linked or copied) the region table's bytes at flash
0x4060..0x411F are compared with the stock one's too: the bytes the SMK build's board check (ota.c) and a later return
to stock rely on.
  smk_pkg_test.py PACKAGE.fwsc PRODUCT APP.bin [STOCK.fwsc]"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1_install as I  # noqa: E402
import fm1pkg_make as M  # noqa: E402

failed = 0
RT_OFF, RT_LEN = 0x4060, 0xC0          # the region table in flash.bin (ota.c OTA_RT_OFF / OTA_RT_LEN)
STOCK_TABLE = [(0x9D000, 0x23000, 0x12, 0x81, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),
               (0, 0x9D000, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),
               (0xC0000, 0x1000, 0x92, 0x82, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")),
               (0xC1000, 0x1000, 0x92, 0x81, 0, bytes.fromhex("5553525452494d00ffffffffffffffff")),
               (0xC2000, 0x29000, 0x92, 0x81, 0, bytes.fromhex("555352464c41534800ffffffffffffff")),
               (0xF4000, 0xA000, 0x92, 0x81, 1, b"USR\0" + b"\xff" * 12)]


def ok(cond, what):
    global failed
    print(f"smk pkg: {what:<84} {'ok' if cond else 'FAIL'}")
    failed += not cond


def entries(image):
    """the UFW entry list: [(type, offset, length, crc16)]"""
    hdr = bytearray(image[:0x40])
    M.enc(hdr, 0, 0x40)
    n = struct.unpack_from("<H", hdr, 8)[0]
    out = []
    for i in range(n):
        e = bytearray(image[0x40 + i * 0x50:0x90 + i * 0x50])
        M.enc(e, 0, 0x50)
        typ, _, crc = struct.unpack_from("<HHH", e, 0)
        off, size = struct.unpack_from("<II", e, 8)
        out.append((typ, off, size, crc))
    return out


def logical(raw, blocks):
    """the package without its marker bytes (I.logical_image's, for any block count)"""
    out = bytearray()
    for i in range(blocks):
        out += raw[i * 0x30:i * 0x30 + 0x2F]
    return bytes(out + raw[blocks * 0x30:])


def flash_of(raw):
    """(image, entries, flash.bin, its UFW CRC16). JIANT's packages interleave 20 blocks; the stock SMK-37 Pro v016
    file 36 (the marker 0x7D past its identity; Melodee's fm1_install.py block_count): the count whose flash.bin
    passes its CRC"""
    for blocks in [20] + list(range(21, 64)):
        image = logical(raw, blocks)
        ents = {t: (o, n, c) for t, o, n, c in entries(image)}
        o, n, c = ents.get(0, (0, 0, 0))
        if n and M.crc16(image[o:o + n]) == c:
            break
    return image, ents, bytes(image[o:o + n]), c


def area_entries(flash):
    area = bytearray(flash[0x4000:0x4000 + 0x400])
    M.sfc(area, 0, len(area), 0, M.KEY)
    ents = []
    for k in range(1, 12):
        e = bytes(area[k * 32:(k + 1) * 32])
        if M.crc16(e[2:]) != struct.unpack_from("<H", e)[0]:
            break
        dcrc, eoff, esize, flags, resvd, index = struct.unpack_from("<HIIBBH", e, 2)
        ents.append((eoff, esize, flags, resvd, index, e[16:32]))
    return area, ents


raw = Path(sys.argv[1]).read_bytes()
want_product = sys.argv[2]
app = Path(sys.argv[3]).read_bytes()
image, ents, flash, fcrc = flash_of(raw)
ok(I.product_of(raw) == want_product, f"identity {I.product_of(raw)!r} (want {want_product!r})")
ok(len(flash) == 0x9D000 and M.crc16(flash) == fcrc, f"flash.bin {len(flash):#x} B (the stock PRCT 0x9D000), its CRC16")
ok(100 in ents and b"FELUCCA-LOADER-1" in raw, "ota.bin: JIANT's own update loader (FELUCCA-LOADER-1)")
ok(set(ents) in ({0, 100}, {0, 100, M.C3_TYPE}),
   "flash.bin, ota.bin (and c3.bin, 202) only: no Bluetooth segment (bt.bin, 200) nor c2.bin (201: inside flash.bin)")
area, aents = area_entries(flash)
ok([e[5][:7] for e in aents[:2]] == [b"app.bin", b"cfg_too"], "app.bin, cfg_tool.bin first")
ok(aents[2:] == STOCK_TABLE, "region table == stock v016 (VM, PRCT, BTIF, USRTRIM, USRFLASH, USR), nothing else")
ok(0x4000 + 32 * (1 + len(aents)) <= 0x4120 and aents[0][0] == 0x120 and aents[0][1] == M.APP_SLOT,
   f"the table ends by 0x4120, app.bin at +0x120, its slot {M.APP_SLOT:#x}")
plain = bytearray(flash[0x4000:0x4000 + 0x120 + M.APP_SLOT])
M.sfc(plain, 0, len(plain), 0, M.KEY)
ok(bytes(plain[0x120:0x120 + len(app)]) == app and len(app) <= M.APP_SLOT,
   f"app.bin is this build's app ({len(app)} B of the {M.APP_SLOT} B slot)")
last = max(i for i in range(0x93000) if flash[i] != 0xFF)
ok(last < 0x93000, f"the encrypted region ends at {last + 1:#x}, inside the FM-1's app area too (< 0x93000)")
# (V10.8.92) the second code segment in flash.bin's tail (fm1pkg_make.SMK_C2), (smkfix) enciphered with the chip key at
# its offset as the app area (the CPU reads it deciphered, below the plain window FL_PLAIN_LO 0x9D000): deciphered, its
# header ("JBC2", the payload's length and CRC-32), the rest of the tail erased; the same bytes as the build's c2.bin
import zlib  # noqa: E402
lo, hi = M.SMK_C2
seg = bytearray(flash[lo:hi])
M.sfc(seg, 0, len(seg), -(lo - 0x4000), M.KEY)
mg, n, crc = struct.unpack_from("<III", seg, 0)
c2 = Path(sys.argv[3]).with_name("c2.bin")
c3 = b""
if M.C3_TYPE in ents:                  # (V10.9.07) its VM part: plain, the entry c3.bin
    o3, n3, crc3 = ents[M.C3_TYPE]
    c3 = bytes(image[o3:o3 + n3])
    look3 = [M.SMK_C3[0] + s - 0x100 for s in range(0x1000, len(c3) + 0x1000, 0x1000)
             if (c3 + b"\xff" * 0x1000)[s - 0x100 + 6:s - 0x100 + 8] == b"AT" and
             struct.unpack_from("<H", c3 + b"\xff" * 0x1000, s - 0x100)[0] ==
             M.crc16((c3 + b"\xff" * 0x1000)[s - 0x100 + 2:s - 0x100 + 80])]
    ok(not look3, "no 4K-256 slot of c3.bin (at 0x9D000) reads as an update record")
    ok(M.crc16(c3) == crc3, "c3.bin: its CRC16")
    bto = M.SMK_BT[0] - M.SMK_C3[0]
    if n3 > bto:                       # (V10.9.56-bt) the Bluetooth segment behind the second one's part
        bt, part = c3[bto:], 32 + n - (hi - lo)
        ok(M.SMK_BT == (0xAD000, 0xBA000) and len(bt) <= M.SMK_BT[1] - M.SMK_BT[0] and
           struct.unpack_from("<III", bt) == (0x3154424A, len(bt) - 32, zlib.crc32(bt[32:]) & 0xFFFFFFFF) and
           bt == Path(sys.argv[3]).with_name("bt.bin").read_bytes() and b"JIANT SMK-37\0" in bt and b"JIANT FM-1\0" not in bt,
           f"the Bluetooth segment at {M.SMK_BT[0]:#x}, plain: {len(bt)} B, its CRC, this build's, its own name")
        want = struct.pack("<III", 0x544E5742, len(bt) - 32, zlib.crc32(bt[32:]) & 0xFFFFFFFF)
        ok(app.count(want) == 1, "the app asks for exactly this Bluetooth segment")
        ok(part > 0 and c3[part:bto] == b"\xff" * (bto - part), "0xFF between the two segments")
        c3 = c3[:part]
        n3 = part
    ok(0 < n3 <= M.SMK_C3[1] - M.SMK_C3[0] and M.SMK_C3 == (0x9D000, 0xAD000) and
       32 + n == hi - lo + n3, f"c3.bin: the segment's VM part, {n3} B of [{M.SMK_C3[0]:#x}, {M.SMK_C3[1]:#x}), plain, "
       "its CRC16, flash.bin's tail full before it")
whole = bytes(seg) + c3 if c3 else bytes(seg[:32 + n])
ok((lo, hi) == (0x93000, 0x9D000) and mg == 0x3243424A and 0 < n <= M.SMK_C3[1] - lo - 32 and
   struct.unpack_from("<I", flash, lo)[0] != 0x3243424A and
   zlib.crc32(whole[32:32 + n]) & 0xFFFFFFFF == crc and
   (c3 or flash[lo + 32 + n:hi] == b"\xff" * (hi - lo - 32 - n)) and
   (not c2.exists() or c2.read_bytes() == whole[:32 + n]),
   f"the second code segment at {lo:#x}, enciphered as the app area ({min(32 + n, hi - lo)} B of {hi - lo}" +
   (f", {len(c3)} B more in c3.bin" if c3 else "") + "), its CRC, the rest 0xFF")
ok(flash[:0x4000] != b"\xff" * 0x4000, "head present (never written by JIANT's loader)")
look = [s - 0x100 for s in range(0x5000, len(flash) + 1, 0x1000)
        if flash[s - 0x100 + 6] == 0x41 and flash[s - 0x100 + 7] == 0x54 and
        struct.unpack_from("<H", flash, s - 0x100)[0] == M.crc16(flash[s - 0x100 + 2:s - 0x100 + 80])]
ok(not look, "no 4K-256 slot of flash.bin reads as an update record")
ok(len(raw) < 0x9D000 + 0x10000 + (ents[M.C3_TYPE][1] if M.C3_TYPE in ents else 0), f"package {len(raw)} B")
if len(sys.argv) > 4:                  # the stock M-VAVE v016 package of the same model: data only, read here
    sraw = Path(sys.argv[4]).read_bytes()
    _, _, sflash, _ = flash_of(sraw)
    _, sents = area_entries(sflash)
    ok(len(sflash) == len(flash), f"stock {Path(sys.argv[4]).name}: flash.bin {len(sflash):#x} B, the same size")
    ok(sents[2:] == STOCK_TABLE, "stock package: its region table decodes to the table this test expects")
    ok(sflash[RT_OFF:RT_OFF + RT_LEN] == flash[RT_OFF:RT_OFF + RT_LEN],
       "flash 0x4060..0x411F byte for byte the stock package's (the SFC-enciphered region table)")
print("SMK PACKAGE TEST FAILED" if failed else "smk package test passed")
sys.exit(1 if failed else 0)
