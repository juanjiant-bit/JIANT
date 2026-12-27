#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# (JIANT EAR on the M-VAVE SMK-37, docs/SMK37-EAR.md) the SMK-37 board's host tests, after the JIANT FM SMK-37 port's
# steps in its run_tests.sh. Run from the repo root (tests/run_tests.sh runs it at its end); the package steps run once
# the SMK packages are built (./build.sh --board smk37 [--model elite]) and the FM-1's (./build.sh). SMK_STOCK=folder
# holding M-VAVE's SMK37-Pro-V16.fwsc / SMK37-Elite-V16.fwsc compares the region table with the stock's bytes too.
set -e
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
cd "$(dirname "$0")/.."
OUT=build/host
mkdir -p "$OUT"
CC="${CC:-cc} -O1 -Wall -Wno-unused-function"
fail=0
run() { echo "== $1"; shift; "$@" || fail=1; }

# the flash map and its guards, EAR's store and sample bank on it, the board check, the loader
$CC -DBOARD_SMK37=1 -Ifirmware/hal -o "$OUT/smk_flash_test" tests/smk_flash_test.c
run "SMK-37 flash map + EAR's store and sample bank: never the head, BTIF/USRTRIM, USR, 0xFE000, key_mac; the stock marker only released" \
    "$OUT/smk_flash_test"
smk_driver_guard() {                              # the RAM driver checks FL_GUARD (FL_PROTECTED on the SMK) itself
    [ "$(grep -c '!FL_GUARD(off, 0x1000u)\|!FL_GUARD(off, n)' firmware/hal/fm1_flash.h)" = 2 ] &&
        ! grep -q 'FL_RANGE_OK(off, 0x1000u) ||\|!FL_RANGE_OK(off, n) ||' firmware/hal/fm1_flash.h
}
run "SMK-37 flash driver: fl_erase4k_ram / fl_prog_ram refuse what FL_GUARD refuses" smk_driver_guard
$CC -w -DBOARD_SMK37=1 -Ifirmware/hal -o "$OUT/smk_map_test" tests/smk_map_test.c
run "SMK-37 controls (Rhythmer's layout): the printed buttons, K1-K8, all 37 key ids through the key path, pads PLAY / STEPS, fader banks, wheels, pedal" \
    "$OUT/smk_map_test"
smk_key_path() {                                  # seq.c's key path holds the 37 keys (KB_NK) and maps the outer ten
    grep -q '^#define KB_NK 37u' firmware/src/seq.c && grep -q 'n = 53 + smk_kb_off(k) + kb_home(t);' firmware/src/seq.c &&
        grep -q 'uint32_t cur = smk_kb_block(), ch, k;' firmware/src/seq.c &&
        ! grep -n 'kb_[a-z]*\[27\]' firmware/src/seq.c && grep -q 'for (k = 0; k < KB_NK; k++)' firmware/src/midi_control.c &&
        grep -q 'uint8_t velx\[37\]' firmware/src/vel_kb.h
}
run "SMK-37 key path: seq.c's key arrays are 37 keys (KB_NK), the outer ten mapped (smk_kb_off, EAR's kb_home), the 27 from smk_kb_block" \
    smk_key_path
smk_ram_only() {                                  # RAM-only unless FELUCCA_SMK_FLASH=1: the store's and the OTA's writes refuse
    grep -q '^#define SMK_MAY_WRITE (FELUCCA_SMK_FLASH && flash_ok)$' firmware/src/storage_hw.c &&
        [ "$(grep -c 'if (!SMK_MAY_WRITE)' firmware/src/storage_hw.c)" = 2 ] &&
        [ "$(grep -c 'if (!SMK_MAY_WRITE)' firmware/src/ota_hw.c)" = 2 ] &&
        grep -q '^#define FELUCCA_SMK_FLASH 0 ' firmware/src/smk_opts.h &&
        grep -q '^#define FELUCCA_BT 0 ' firmware/src/smk_opts.h &&
        grep -q '^#if FELUCCA_FLASH && !(BOARD_SMK37 && !FELUCCA_SMK_FLASH)' firmware/src/smp_bank.c
}
run "SMK-37 RAM-only by default: every store / OTA erase and write refused unless FELUCCA_SMK_FLASH=1, no sample bank; no Bluetooth" \
    smk_ram_only
$CC -w -DBOARD_SMK37=1 -Ifirmware/hal -o "$OUT/smk_keys_test" tests/smk_keys_test.c
run "SMK-37 keybed (hal/smk_input.h, Melodee's test): two contacts, bounces, re-strikes, outer keys, pads, curves" \
    "$OUT/smk_keys_test"
PRO=build/smk37-pro/ear-smk37-pro.fwsc
if [ -f "$PRO" ] && [ -f build/felucca.fwsc ]; then
    $CC -w -DOWN_PKG=1 -DBOARD_SMK37=1 -Ifirmware/hal -o "$OUT/ota_test_smk" tests/ota_test.c
    run "SMK-37 M-UPGRADE entry: staging 0xBB000, the model's record, the board check (-15 FM-1 package, -16 table)" \
        "$OUT/ota_test_smk" "$PRO" build/felucca.fwsc
    head -c 200000 build/smk37-pro/felucca.bin > "$OUT/smk_old_app.bin"
    python3 tools/fm1pkg_make.py --board smk37 --product "SMK-37 Pro_800" "$OUT/smk_old_app.bin" \
        build/smk37-pro/loader/ota.bin "$OUT/smk_old.fwsc" >/dev/null
    # an SMK package carrying the FM-1's Bluetooth segment (fm1pkg_make refuses to make one: made here)
    python3 -c 'import sys; sys.path.insert(0, "tools"); import fm1pkg_make as m; m.set_board("smk37")
a = open("build/smk37-pro/felucca.bin", "rb").read(); o = open("build/smk37-pro/loader/ota.bin", "rb").read()
b = open("build/bt.bin", "rb").read(); open(sys.argv[1], "wb").write(m.ufw(m.flash_image(a, m.KEY), o, "SMK-37 Pro_809", b))' \
        "$OUT/smk_bt.fwsc" 2>/dev/null || rm -f "$OUT/smk_bt.fwsc"
    $CC -DBOARD_SMK37=1 -Ifirmware/hal -o "$OUT/smk_ldr_test" tests/smk_ldr_test.c
    run "SMK-37 update loader: the app area 0x4000-0x9CFFF only, the record at 0xBFF00, FM-1 and Bluetooth packages refused" \
        "$OUT/smk_ldr_test" "$OUT/smk_old.fwsc" "$PRO" build/felucca.fwsc \
        $( [ -f "$OUT/smk_bt.fwsc" ] && echo "$OUT/smk_bt.fwsc")
else
    echo "== skip SMK-37 M-UPGRADE entry and update loader (./build.sh and ./build.sh --board smk37 first)"
fi
for m in pro elite; do
    P=build/smk37-$m/ear-smk37-$m.fwsc
    [ -f "$P" ] || { echo "== skip SMK-37 $m package (./build.sh --board smk37 --model $m)"; continue; }
    [ $m = pro ] && N="SMK-37 Pro" || N="SMK-37 Elite"
    [ $m = pro ] && S=SMK37-Pro-V16.fwsc || S=SMK37-Elite-V16.fwsc
    STOCK=""
    [ -n "${SMK_STOCK:-}" ] && [ -f "$SMK_STOCK/$S" ] && STOCK="$SMK_STOCK/$S"
    run "SMK-37 $m package: identity ${N}_809 (EAR's family 8), flash.bin 0x9D000, the second segment inside it, the stock v016 region table${STOCK:+ (= $S's bytes)}" \
        python3 tests/smk_pkg_test.py "$P" "${N}_809" "build/smk37-$m/felucca.bin" $STOCK
done
# the word-accessed overlays (ui.c anim_st in gfx.c dc_hash, the sample arena) on 4 bytes in every linked image
ELFS=$(ls build/felucca.elf build/smk37-pro/felucca.elf build/smk37-elite/felucca.elf 2>/dev/null || true)
if [ -n "$ELFS" ]; then
    run "linked images: ui.c anim_st (in dc_hash) and smp.c's arena on a 4-byte boundary (no misaligned word access)" \
        python3 tests/pool_align_test.py $ELFS
fi
${CC:-cc} -O1 -Wall -Wno-unused-function -o /tmp/smk_usb_midi_test tests/smk_usb_midi_test.c && /tmp/smk_usb_midi_test || fail=1   # (V10.9.56) USB > MIDI
[ $fail -eq 0 ] && echo "SMK-37 HOST TESTS PASSED" || { echo "SMK-37 HOST TESTS FAILED"; exit 1; }
