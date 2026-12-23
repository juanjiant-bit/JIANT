#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
# Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""Build a complete FM-1 update package (.fwsc) from scratch, with no vendor
material in it:

  flash.bin  head [0, 0x4000): flash header (JieLi SDK default values), JLFS
             entries, the SDK SPL (uboot.boot, Apache-2.0), an isd_config blob
             of our own that decodes to the chip key; the head is never written
             by Felucca's loader, it only has to look like a package head
             app area 0x4000..: app_area_head, Felucca app.bin, the SDK
             cfg_tool.bin and eq_cfg_hw.bin, the region descriptors, SFC-encrypted
             with the chip key
  ota.bin    Felucca's own update loader (firmware/loader)
  bt.bin     (V10.12, optional) the Bluetooth segment, written by that loader at 0xEA000
  c2.bin     (seg2, optional) the second code segment, written by that loader at 0xC8000 (all of
             [0xC8000, 0xD0000): its sectors past the segment erased)

The layout values (offsets, flags, descriptor addresses, header fields) are
facts of the FM-1 flash layout and the SDK file formats.

The three SDK files (uboot.boot, cfg_tool.bin, eq_cfg_hw.bin) are Apache-2.0, not GPL:
ship LICENSES/Apache-2.0.txt with every package (LICENSING.md; make_site.py and
build.py --release do).

  fm1pkg_make.py APP.bin OTA.bin OUT.fwsc [--product FM-1_9XY] [--key 0x980F] [--bt bt.bin] [--c2 c2.bin]
                [--board fm1|smk37]

--board smk37 (the M-VAVE SMK-37, same AC791N, SPL and loader; after Melodee's fm1pkg_make.py) selects the SMK's
flash layout: flash.bin is the stock PRCT, 0x9D000 bytes, and the app area carries the stock v016 region table (VM,
PRCT, BTIF, USRTRIM, USRFLASH, USR) byte for byte, so a later return to stock sees the same regions. app.bin's slot
(APP_SLOT) is the FM-1's: app.bin's region still ends at 0x92FFE. (V10.8.92) The SMK's second code segment (c2.bin)
is not an entry: it lies in flash.bin's tail, at 0x93000 (SMK_C2), enciphered as the app area, written with the app by
any installer.
"""
import argparse
import os
import struct
from pathlib import Path

# (JIANT 0.9.13) the app slot grows from the stock 0x8DFBC to 0x8EA90 (+2772 B): the encrypted region (app_area_head
# block + cfg_tool.bin + the cfg directory with eq_cfg_hw.bin) now ends at 0x92FFE, inside flash.bin [0, 0x93000)
# that every Felucca/JIANT loader already writes whole (0xFF padding up to 0x93000 until 0.9.12): no loader change.
# firmware/app.ld's XIP LENGTH is this value (tools/build.py checks it).
APP_SLOT = 0x8EA90
FLASH_SIZE = 0x93000
BOARD = "fm1"
# (SMK-37, after Melodee's fm1pkg_make.py) the region descriptors after app.bin / cfg_tool.bin, per board: (offset,
# size or None for FLASH_SIZE, flags, resvd, index, 16 name bytes or a name). The bytes after the names are SDK packer
# fields (VM size, "CODE", "AUTO"). The FM-1's are the four this file always wrote.
REGIONS = {
    "fm1": [(0x93000, 352256, 0x12, 0x80, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),     # VM
            (0, None, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),         # PRCT
            (0xE9000, 0x1000, 0x92, 0x80, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")),  # BTIF
            (0xEA000, 0x12000, 0x92, 0x81, 1, "USR")],
    # the SMK-37's stock v016 package's region table
    "smk37": [(0x9D000, 0x23000, 0x12, 0x81, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),    # VM
              (0, None, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),        # PRCT
              (0xC0000, 0x1000, 0x92, 0x82, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")), # BTIF
              (0xC1000, 0x1000, 0x92, 0x81, 0, bytes.fromhex("5553525452494d00ffffffffffffffff")), # USRTRIM
              (0xC2000, 0x29000, 0x92, 0x81, 0, bytes.fromhex("555352464c41534800ffffffffffffff")), # USRFLASH
              (0xF4000, 0xA000, 0x92, 0x81, 1, "USR")],
}
BOARDS = {"fm1": 0x93000, "smk37": 0x9D000}          # FLASH_SIZE = PRCT = the end of what the update loader writes
# smk37: one board under two model names; each build carries its model's name (identity, loader, update record)
MODELS = {"pro": "SMK-37 Pro", "elite": "SMK-37 Elite"}


def set_board(board):
    """select the flash layout of a board ("fm1", the default, or "smk37")"""
    global BOARD, FLASH_SIZE
    if board not in BOARDS:
        raise SystemExit(f"fm1pkg_make: unknown board {board!r} (fm1, smk37)")
    BOARD = board
    FLASH_SIZE = BOARDS[board]


KEY = 0x980F
# flash header: JieLi SDK defaults (burner_size 544, VID "0.01", flash_size 0xFF000,
# fs_ver 0x10, PID "AC791N_STORY"), plain, without its CRC
FLASH_HDR = bytes.fromhex("20022f104cc900f00f001010a4ff4e5d0b41e0cd781dc856417fb367cf9f")
UFW_CHIP = b"AC791N"
SDK = None


def _crc_table():
    t = []
    for i in range(256):
        c = i << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else (c << 1)
        t.append(c & 0xFFFF)
    return t


_T = _crc_table()


def crc16(data, crc=0):
    for b in data:
        crc = ((crc << 8) & 0xFFFF) ^ _T[((crc >> 8) ^ b) & 0xFF]
    return crc


def enc(buf, off, size, key=0xFFFF):
    """JieLi ENC stream cipher (in place)"""
    for i in range(size):
        buf[off + i] ^= key & 0xFF
        key = ((key << 1) ^ (0x1021 if key & 0x8000 else 0)) & 0xFFFF


def sfc(buf, off, size, base, key):
    """SFC cipher: ENC per 32-byte block, key mixed with the block address"""
    for i in range(0, size, 32):
        enc(buf, off + i, min(size - i, 32), key ^ ((off + i - base) >> 2))


def chipkey_decode(d):
    """chip key from the 32-byte isd_config blob"""
    thesum = sum(d[:16]) & 0xFF
    thesum = 0xAA if thesum >= 0xE0 else 0x55 if thesum <= 0x10 else thesum
    return sum(1 << i for i in range(16) if (d[16 + i] ^ d[15 - i]) < thesum)


def entry(dcrc, offset, size, flags, resvd, index, name, fill=0xFF):
    if isinstance(name, bytes):                     # 16 raw bytes: name + the packer's trailing fields
        nm = name
    else:
        nm = name.encode() + b"\0"
        nm = nm + bytes([fill]) * (16 - len(nm))
    body = struct.pack("<HIIBBH16s", dcrc, offset & 0xFFFFFFFF, size & 0xFFFFFFFF, flags, resvd, index, nm)
    return struct.pack("<H", crc16(body)) + body


def key_blob(key):
    """32 bytes that chipkey_decode() turns into `key` (+ CRC16)"""
    d = bytearray([0x10] * 16) + bytearray(16)        # sum 0 -> threshold 0x55
    for i in range(16):
        d[16 + i] = d[15 - i] ^ (0x00 if key >> i & 1 else 0xFF)
    assert chipkey_decode(bytes(d)) == key
    return bytes(d) + struct.pack("<H", crc16(d))


def sdk_file(rel):
    root = Path(SDK or os.environ.get("AC79_SDK", ""))
    path = root / "cpu" / "wl82" / "tools" / rel
    try:
        return path.read_bytes()
    except OSError as e:
        raise SystemExit(f"fm1pkg_make: {path}: {e.strerror}. Set AC79_SDK to a JieLi AC79 SDK checkout.")


# (V10.8.92, SMK-37) the second code segment in the SMK's flash.bin: the app area's tail [0x93000, 0x9D000) (app.bin's
# region ends at 0x92FFE; hal/fm1_flash_map.h FL_SEG2_*), enciphered with the chip key at its offset as the rest of the
# app area and read deciphered through XIP (the plain window from 0x9D000, FL_PLAIN_LO)
SMK_C2 = (0x93000, 0x9D000)
# (V10.9.07, SMK-37 RAM-only build: the generator) the segment goes on past the app area into the VM, which that build
# never stores in: [0x9D000, 0xAD000) (hal/fm1_flash_map.h FL_SEG3_*), plain (the plain XIP window starts there, as
# the FM-1's plain segments lie above its VM start), its bytes past SMK_C2's an entry of their own, "c3.bin" (type
# 202), written there by the SMK's update loader (ldr_core.c 3d); a segment that fits SMK_C2 has no c3.bin
SMK_C3 = (0x9D000, 0xAD000)
# (V10.9.56-bt) the Bluetooth segment right after it, in the same c3.bin (the second segment's part filled up with 0xFF):
# hal/fm1_flash_map.h FL_EXT_*
SMK_BT = (0xAD000, 0xBA000)
C3_TYPE = 202


def smk_c3(c2, bt=None):
    """(SMK-37) the second segment's bytes past the app area's tail (the VM part, c3.bin), or None; bt: the Bluetooth
    segment behind them, at SMK_BT"""
    n = SMK_C2[1] - SMK_C2[0]
    if bt:
        bt_check(bt, "bt.bin", *SMK_BT)
        part = smk_c3(c2) or b""
        return part + b"\xFF" * (SMK_BT[0] - SMK_C3[0] - len(part)) + bytes(bt)
    if not c2 or len(c2) <= n:
        return None
    if len(c2) > SMK_C3[1] - SMK_C2[0]:
        raise SystemExit(f"c2: {len(c2)} B, past the VM part's end ({SMK_C3[1]:#x})")
    return bytes(c2[n:])


def flash_image(app, key, c2=None):
    spl = sdk_file("uboot.boot")                         # SDK SPL, BANKCB-encoded as in the SDK
    cfg_tool = sdk_file("cfg_tool.bin")
    eq = sdk_file("cfg/eq_cfg_hw.bin")
    isd = key_blob(key) + b"[FELUCCA]\r\n"
    f = bytearray(b"\xFF" * FLASH_SIZE)
    # ---- head
    spl_off = 0xA0
    isd_off = spl_off + len(spl)
    assert isd_off + len(isd) <= 0x4000
    f[spl_off:spl_off + len(spl)] = spl
    f[isd_off:isd_off + len(isd)] = isd
    top = (entry(crc16(spl), spl_off, len(spl), 0x00, 0x00, 0, "uboot.boot") +
           entry(crc16(isd), isd_off, len(isd), 0x02, 0x80, 0, "isd_config.ini") +
           entry(0xFFFF, 0x4000, 0xFFFFFFFF, 0x81, 0xFF, 0, "app_dir_head") +
           entry(0xFFFF, 0xFF000, 0x1000, 0x12, 0x01, 0xFFFF, "key_mac"))
    hdr = struct.pack("<H", crc16(FLASH_HDR)) + FLASH_HDR
    head = bytearray(hdr + top)
    for o in range(0, len(head), 32):                   # header and each JLFS entry: ENC 0xFFFF
        enc(head, o, 32)
    f[0:len(head)] = head
    # ---- app area (plain first, then SFC)
    if len(app) > APP_SLOT:
        raise SystemExit(f"app is {len(app)} B, the slot is {APP_SLOT} B")
    app = app + b"\xFF" * (APP_SLOT - len(app))
    blk = 0x120 + APP_SLOT + len(cfg_tool)              # app_area_head block size
    area = bytearray(b"\xFF" * blk)
    area[0x120:0x120 + APP_SLOT] = app
    area[0x120 + APP_SLOT:blk] = cfg_tool
    ents = [entry(crc16(app), 0x120, APP_SLOT, 0x82, 0xFF, 0, "app.bin"),
            entry(crc16(cfg_tool), 0x120 + APP_SLOT, len(cfg_tool), 0x82, 0xFF, 0, "cfg_tool.bin"),
            # region descriptors; the bytes after the names are SDK packer fields (VM size, "CODE", "AUTO")
            *(entry(0xFFFF, o, FLASH_SIZE if sz is None else sz, fl, rs, ix, nm)
              for o, sz, fl, rs, ix, nm in REGIONS[BOARD])]
    assert 32 * (1 + len(ents)) <= 0x120, "the entries overrun app.bin (app_area_head + 0x120)"
    area[32:32 + len(b"".join(ents))] = b"".join(ents)
    area[0:32] = entry(crc16(area[32:blk]), 0x02000120, blk, 0x83, 0xFF, 0, "app_area_head")
    # nested cfg directory right after the block: SDK default EQ table
    eq_e = entry(crc16(eq), 0x40, len(eq), 0x82, 0xFF, 1, "eq_cfg_hw.bin")
    cfg_body = eq_e + eq
    cfg = entry(crc16(cfg_body), 0x20, 0x20 + len(cfg_body), 0x83, 0xFF, 1, "cfg") + cfg_body
    region = bytearray(area + cfg)
    if 0x4000 + len(region) > FLASH_SIZE:               # the loaders write flash.bin [0x4000, FLASH_SIZE) only
        raise SystemExit(f"app region ends at {0x4000 + len(region):#x}, past flash.bin ({FLASH_SIZE:#x})")
    sfc(region, 0, len(region), 0, key)
    f[0x4000:0x4000 + len(region)] = region
    if c2:                                              # (SMK-37) its second code segment, in flash.bin's tail
        if BOARD == "fm1":
            raise SystemExit("flash_image: the FM-1's c2.bin is an entry of its own (ufw), not in flash.bin")
        lo, hi = SMK_C2
        if 0x4000 + len(region) > lo or hi > FLASH_SIZE:
            raise SystemExit(f"c2: [{lo:#x}, {hi:#x}) is not in flash.bin's tail (the app region ends at "
                             f"{0x4000 + len(region):#x})")
        bt_check(c2, "c2.bin", lo, SMK_C3[1], C2_MAGIC)   # (whole: its VM part's look-alikes too)
        c2 = c2[:hi - lo]                               # (V10.9.07: the rest, plain, is c3.bin: smk_c3)
        f[lo:lo + len(c2)] = c2
        # (smkfix) enciphered with the chip key as the app area it lies in (the SFC's cipher is keyed by the offset
        # from the app area's start, 0x4000 = XIP 0x02000000): the CPU reads it deciphered, as it reads app.bin. Left
        # plain (6a61bb5e) it is read through the decryption as garbage wherever the plain window does not cover it
        sfc(f, lo, len(c2), 0x4000, key)
    for s in range(0x5000, FLASH_SIZE + 1, 0x1000):     # no 4K-256 slot of the image may read as an update record
        r = f[s - 0x100:s - 0x100 + 80]                  # (what the SPL and ldr_core.c look for: magic + CRC16)
        if r[6] == 0x41 and r[7] == 0x54 and (r[0] | r[1]) and struct.unpack_from("<H", r)[0] == crc16(r[2:80]):
            raise SystemExit(f"the image has an update-record look-alike at {s - 0x100:#x}")
    return bytes(f)


# (V10.12) the Bluetooth segment (firmware/bt/bt_seg.c): a third entry, "bt.bin", after ota.bin (whatever reads the first
# two finds them where they were). Felucca's update loader (firmware/loader/ldr_core.c) writes it at flash 0xEA000
# (FL_EXT_LO, plain: the XIP window from 0x93000 up is unencrypted) after the app area; the app checks it before use
BT_TYPE = 200
BT_BASE, BT_END, BT_MAGIC = 0xEA000, 0xFC000, 0x3154424A


def FM1_XIP(off):
    return 0x02000000 + off - 0x4000


# (seg2) the second code segment (src/seg2.c, app.ld C2SEG): a fourth entry, "c2.bin", written by the loader at flash
# 0xC8000 (FL_SEG2_LO, plain as the Bluetooth segment), the rest of [0xC8000, 0xD0000) erased; never 0xD0000 and up
C2_TYPE = 201
C2_BASE, C2_END, C2_MAGIC = 0xC8000, 0xD0000, 0x3243424A


def bt_check(bt, name="bt.bin", base=BT_BASE, end=BT_END, magic=BT_MAGIC):
    """the segment as the loader writes it: its header, its size, and no 4K-256 slot that reads as an update record"""
    if len(bt) <= 32 or struct.unpack_from("<I", bt)[0] != magic or len(bt) > end - base:
        raise SystemExit(f"{name}: {len(bt)} B, not a segment for [{base:#x}, {end:#x})")
    if struct.unpack_from("<I", bt, 4)[0] != len(bt) - 32:
        raise SystemExit(f"{name}: the header's length is not the payload's")
    f = bt + b"\xFF" * (-len(bt) % 0x1000)
    for s in range(0x1000, len(f) + 1, 0x1000):
        r = f[s - 0x100:s - 0x100 + 80]
        if r[6] == 0x41 and r[7] == 0x54 and (r[0] | r[1]) and struct.unpack_from("<H", r)[0] == crc16(r[2:80]):
            raise SystemExit(f"{name} has an update-record look-alike at {base + s - 0x100:#x}")


def c2_check(c2):
    bt_check(c2, "c2.bin", C2_BASE, C2_END, C2_MAGIC)


def ufw(flash, ota, product, bt=None, c2=None, c3=None):
    files = [(0, "flash.bin", flash), (100, "ota.bin", ota)]
    if c2 and BOARD != "fm1":
        raise SystemExit("ufw: the SMK-37's c2.bin goes inside flash.bin (flash_image), never an entry")
    if c3 and BOARD == "fm1":
        raise SystemExit("ufw: c3.bin is the SMK-37's (its second segment's VM part)")
    if bt:
        bt_check(bt)
        files.append((BT_TYPE, "bt.bin", bt))
    if c2:
        c2_check(c2)
        files.append((C2_TYPE, "c2.bin", c2))
    if c3:                                              # (V10.9.07, SMK-37) the second segment's VM part
        if len(c3) > SMK_BT[1] - SMK_C3[0]:
            raise SystemExit(f"c3.bin: {len(c3)} B, more than [{SMK_C3[0]:#x}, {SMK_BT[1]:#x})")
        files.append((C3_TYPE, "c3.bin", c3))
    off, ents, data = 0x400, [], bytearray()
    for i, (typ, name, d) in enumerate(files):
        off = (off + 0xFF) & ~0xFF
        e = bytearray(0x50)
        struct.pack_into("<HHHHIII", e, 0, typ, i, crc16(d), 0, off, len(d), (len(d) + 31) & ~31)
        e[0x40:0x40 + len(name)] = name.encode()
        ents.append((e, off, d))
        off += len(d)
    total = off
    hdr = bytearray(0x40)
    struct.pack_into("<IH", hdr, 4, total, len(files))
    struct.pack_into("<HHH", hdr, 10, 0x0004, 0x0200, 0)     # header fields as written by the SDK packer
    hdr[16:16 + len(UFW_CHIP)] = UFW_CHIP
    lst = bytearray()
    for e, _, _ in ents:
        x = bytearray(e)
        enc(x, 0, 0x50)
        lst += x
    struct.pack_into("<H", hdr, 2, crc16(lst))
    struct.pack_into("<H", hdr, 0, crc16(hdr[2:0x40]))
    enc(hdr, 0, 0x40)
    logical = bytearray(b"\xFF" * total)
    logical[0:0x40] = hdr
    logical[0x40:0x40 + len(lst)] = lst
    for e, o, d in ents:
        logical[o:o + len(d)] = d
    # .fwsc: one marker byte after each of the first 20 0x2F-byte blocks (the identity)
    if len(product) > 20 or any((ord(c) + i + 1) & 0xFF == 0x7D for i, c in enumerate(product)):
        raise SystemExit(f"product {product!r}: at most 20 characters, none encoding to the unused marker")
    raw = bytearray()
    for i in range(20):
        ch = product[i] if i < len(product) else None
        m = (ord(ch) + i + 1) & 0xFF if ch else 0x7D
        raw += logical[i * 0x2F:(i + 1) * 0x2F] + bytes([m])
    raw += logical[20 * 0x2F:]
    return bytes(raw)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("app", type=Path)
    ap.add_argument("ota", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--product", default="FM-1_900")
    ap.add_argument("--key", type=lambda s: int(s, 0), default=KEY)
    ap.add_argument("--sdk", type=Path, help="JieLi AC79 SDK checkout (default: $AC79_SDK)")
    ap.add_argument("--bt", type=Path, help="the Bluetooth segment (build/bt.bin), a third entry")
    ap.add_argument("--c2", type=Path, help="the second code segment (build/c2.bin): the FM-1's a fourth entry, the "
                    "SMK-37's inside flash.bin")
    ap.add_argument("--board", choices=sorted(BOARDS), default="fm1")
    a = ap.parse_args()
    global SDK
    SDK = a.sdk
    set_board(a.board)
    if a.board != "fm1" and a.bt:
        raise SystemExit("fm1pkg_make: --bt is the FM-1's (the SMK-37 has no Bluetooth segment)")
    c2 = a.c2.read_bytes() if a.c2 else None
    if a.board == "fm1":
        pkg = ufw(flash_image(a.app.read_bytes(), a.key), a.ota.read_bytes(), a.product, a.bt.read_bytes() if a.bt else None,
                  c2)
    else:
        pkg = ufw(flash_image(a.app.read_bytes(), a.key, c2), a.ota.read_bytes(), a.product, c3=smk_c3(c2))
    a.out.write_bytes(pkg)
    print(f"package {a.out}: {len(pkg)} B, identity {a.product}, chip key {a.key:#06x}")


if __name__ == "__main__":
    main()
