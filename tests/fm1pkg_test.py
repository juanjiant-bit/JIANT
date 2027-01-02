# SPDX-License-Identifier: GPL-3.0-only
"""Check both views of the FM-1 segments without a toolchain or SDK."""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from fm1pkg_make import crc16, enc, ufw


def segment(magic, size):
    return struct.pack("<4sI", magic, size - 32).ljust(size, b"\x5a")


def check(bt, c2):
    raw = ufw(b"flash", b"loader", "FM-1_909", bt, c2)
    image = bytearray(b"".join(raw[i:i + 47] for i in range(0, 960, 48)) + raw[960:])
    enc(image, 0, 0x40)
    hcrc, lcrc, total, count = struct.unpack_from("<HHIH", image)
    assert total == len(image) and crc16(image[2:0x40]) == hcrc
    assert crc16(image[0x40:0x40 + count * 0x50]) == lcrc
    entries, offsets = [], {}
    for i in range(count):
        off = 0x40 + i * 0x50
        enc(image, off, 0x50)
        typ, index, crc, _, start, size, _, addr = struct.unpack_from("<HHHHIIII", image, off)
        name = bytes(image[off + 0x40:off + 0x50]).split(b"\0")[0]
        data = image[start:start + size]
        assert index == i and len(data) == size and crc16(data) == crc
        entries.append((typ, name, addr, data))
        offsets[name] = start

    files = [(0, b"flash.bin", 0, b"flash"), (100, b"ota.bin", 0, b"loader")]
    resources = []
    if bt:
        files.append((200, b"bt.bin", 0, bt))
        resources.append((101, b"bt.flash", 0xEA000, bt.ljust((len(bt) + 4095) & ~4095, b"\xff")))
    if c2:
        files.append((201, b"c2.bin", 0, c2))
        resources.append((101, b"c2.flash", 0xC8000, c2.ljust(0x8000, b"\xff")))
    assert entries == files + resources
    for _, name, _, _ in resources:
        assert offsets[name] == offsets[name.replace(b".flash", b".bin")]


if __name__ == "__main__":
    for bt in (None, segment(b"JBT1", 4096), segment(b"JBT1", 4100)):
        for c2 in (None, segment(b"JBC2", 100), segment(b"JBC2", 0x8000)):
            check(bt, c2)
