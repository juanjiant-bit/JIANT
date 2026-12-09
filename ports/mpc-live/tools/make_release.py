#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""JIANT FM for the standalone MPCs and the Force: the release zip and its Open MPC catalog entry.

    python3 ports/mpc-live/tools/make_release.py VERSION --armv7 BIN --aarch64 BIN [--allow-dirty]

The zip is unpacked at the top of a USB drive or SD card (FAT32 / exFAT):

    autorun.sh                     MPC OS 3.10.1's AUTORUN SCRIPT (Developer mode): YES starts JIANT FM
    JIANT-FM/jiant-fm.sh           the launcher (stops the MPC app, runs JIANT from RAM, starts the MPC app again)
    JIANT-FM/bin/armv7/jiant-fm    Gen1 MPCs and the Force         JIANT-FM/bin/aarch64/jiant-fm   Gen2 MPCs
    JIANT-FM/jiant-fm.conf, README.txt, SHA256SUMS, licenses/

Writes ports/mpc-live/dist/JIANT-FM-MPC-<VERSION>.zip, its .sha256, and catalog/jiant-fm.json (the Open MPC
catalog's alt_os entry: docs/CATALOG_SPEC.md of open-mpc/mpc-vst-plugins) for the GitHub release
ports-live-<VERSION> of juanjiant-bit/JIANT. Byte for byte the same zip for the same binaries and commit.
"""
import argparse
import hashlib
import json
import re
import subprocess
import zipfile
from pathlib import Path
from time import gmtime

HERE = Path(__file__).resolve().parents[1]
ROOT = HERE.parents[1]
REPO = "juanjiant-bit/JIANT"
VERSION = re.compile(r"V\d+(\.\d+){1,3}-live\d+")
EM = {"armv7": 40, "aarch64": 183}                # ELF e_machine: ARM, AArch64
CLASS = {"armv7": 1, "aarch64": 2}                # ELFCLASS32, ELFCLASS64

# the stock MPC programs JIANT was checked beside (md5 of /usr/bin/MPC, as open-mpc's patches.json pins them;
# jiant-fm.sh logs the device's own). Gen1's 3.10.1 hash: to be added from a tester's jiant-fm.log.
STOCK = [{"version": "3.10.1", "binary_hash": "b24b7955d904a5779059287e4793ea0f"}]   # Gen2 MPC OS 3.10.1 (official)
MODELS = ["MPC Live", "MPC Live II", "MPC One", "MPC One+", "MPC X", "MPC X SE", "MPC Key 37", "MPC Key 61", "Force",
          "MPC Live III", "MPC One G2", "MPC Key G2", "MPC XL"]


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()


def check_elf(path, arch):
    head = Path(path).read_bytes()[:20]
    if head[:4] != b"\x7fELF" or head[4] != CLASS[arch] or int.from_bytes(head[18:20], "little") != EM[arch]:
        raise SystemExit(f"{path}: not an {arch} build (ports/mpc-live/build.sh {arch})")
    return Path(path).read_bytes()


def entry(version, url, sha256, commit):
    tag = f"ports-live-{version}"
    return {
        "id": "jiant-fm",
        "device": "mpc",
        "models": MODELS,
        "title": "JIANT FM",
        "summary": ("JIANT BIO (JIANT FM) " + version.split("-")[0] + ", the M-VAVE FM-1's open firmware, as the MPC's whole "
                    "instrument: six tracks of FM, analog, drum, sample and granular engines, sequencer and song generator, "
                    "JIANT's screen at 2x on the touch screen, the pads, Q-Links and buttons as its panel. Started from a "
                    "drive with Developer mode's AUTORUN SCRIPT (or SSH); EXIT gives the MPC app back. Not yet tried on "
                    "hardware: testers welcome."),
        "author": "Juan Jiant",
        "license": "GPL-3.0-only",
        "repo": REPO,
        "version": version,
        "release": f"https://github.com/{REPO}/releases/tag/{tag}",
        "docs": f"https://github.com/{REPO}/blob/{commit}/ports/mpc-live/README.md",
        "screenshot": f"https://raw.githubusercontent.com/{REPO}/{commit}/ports/mpc-live/docs/jiant-fm-mpc-live.png",
        "download": {"url": url, "sha256": sha256},
        "stock_firmware": STOCK,
        "tested": [],
        "footprint": {
            "rootfs_writes": False,
            "without_media": "stock",
            "uninstall": "Delete autorun.sh and the JIANT-FM folder from the drive (JIANT-FM/data holds the music and samples).",
        },
        "boot_skip": ("Nothing starts by itself: MPC OS asks AUTORUN SCRIPT when the drive is inserted (Developer mode on); "
                      "answer NO, or take the drive out, and the MPC stays stock."),
        "user_data": {"changes_stock_data": False, "writes_outside": ["/run/jiant-fm"]},
        "content": {"source_complete": True, "third_party_cleared": True, "no_manufacturer_branding": True},
        "flags": {"root": True, "kernel_modules": False, "usb_gadget": False, "network": []},
    }


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("version", help="such as V10.8.92-live1")
    ap.add_argument("--armv7", required=True)
    ap.add_argument("--aarch64", required=True)
    ap.add_argument("--allow-dirty", action="store_true", help="package uncommitted changes (not for sending)")
    a = ap.parse_args()
    if not VERSION.fullmatch(a.version):
        raise SystemExit("version: like V10.8.92-live1")
    if git("status", "--porcelain", "--untracked-files=no") and not a.allow_dirty:
        raise SystemExit("commit first: a release names the commit its source is at")
    commit = git("rev-parse", "--short=12", "HEAD")
    top = "JIANT-FM"
    files = {
        f"{top}/bin/armv7/jiant-fm": check_elf(a.armv7, "armv7"),
        f"{top}/bin/aarch64/jiant-fm": check_elf(a.aarch64, "aarch64"),
        f"{top}/jiant-fm.sh": (HERE / "release/jiant-fm.sh").read_bytes(),
        f"{top}/jiant-fm.conf": (HERE / "release/jiant-fm.conf").read_bytes(),
    }
    files[f"{top}/SHA256SUMS"] = "".join(
        hashlib.sha256(data).hexdigest() + "  " + name[len(top) + 1:] + "\n" for name, data in sorted(files.items())).encode()
    files[f"{top}/VERSION"] = f"{a.version} {commit}\n".encode()
    files["autorun.sh"] = (HERE / "release/autorun.sh").read_text().replace("{version}", a.version).encode()
    files[f"{top}/README.txt"] = ((HERE / "release/README.txt").read_text().replace("{version}", a.version)
                                  .replace("{commit}", commit).replace("{source}", f"https://github.com/{REPO}").encode())
    files[f"{top}/licenses/LICENSE-GPL-3.0.txt"] = (ROOT / "LICENSE").read_bytes()
    files[f"{top}/licenses/JIANT-LICENSING.md"] = (ROOT / "LICENSING.md").read_bytes()
    files[f"{top}/licenses/OFL-ChakraPetch.txt"] = (ROOT / "assets/fonts/OFL-ChakraPetch.txt").read_bytes()
    for lic in sorted((ROOT / "LICENSES").glob("*.txt")):
        files[f"{top}/licenses/{lic.name}"] = lic.read_bytes()
    name = f"JIANT-FM-MPC-{a.version}.zip"
    out = HERE / "dist" / name
    out.parent.mkdir(parents=True, exist_ok=True)
    date = gmtime(int(git("log", "-1", "--format=%ct")))[:6]
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for n in sorted(files):
            info = zipfile.ZipInfo(n, date)
            info.compress_type = zipfile.ZIP_DEFLATED
            mode = 0o755 if n.endswith(".sh") or n.endswith("/jiant-fm") else 0o644
            info.external_attr = (0o100000 | mode) << 16
            info.create_system = 3
            z.writestr(info, files[n])
    digest = hashlib.sha256(out.read_bytes()).hexdigest()
    out.with_name(name + ".sha256").write_text(f"{digest}  {name}\n")
    url = f"https://github.com/{REPO}/releases/download/ports-live-{a.version}/{name}"
    cat = HERE / "catalog" / "jiant-fm.json"
    cat.parent.mkdir(parents=True, exist_ok=True)
    cat.write_text(json.dumps(entry(a.version, url, digest, commit), indent=2) + "\n")
    print(f"{out} ({out.stat().st_size // 1024} KiB) at {commit}\nSHA256 {digest}\n{cat}")


if __name__ == "__main__":
    main()
