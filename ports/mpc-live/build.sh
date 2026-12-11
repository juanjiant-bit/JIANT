#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# JIANT FM for the standalone MPCs and the Force (ports/mpc-live).
#   ports/mpc-live/build.sh [host]    this machine's build: build/mpc-live/host/jiant-fm (a fake device: --headless)
#   ports/mpc-live/build.sh test      host build, then its tests (tests/live_test.cpp, launcher_test.sh, --selftest, --headless,
#                                     --persist-write/-read), and the MPC Sample app's control-map test
#   ports/mpc-live/build.sh armv7     Gen1 MPCs and the Force (32-bit ARM hard-float, glibc 2.36 or older needed)
#   ports/mpc-live/build.sh aarch64   Gen2 MPCs (Live III, One, Key)
#   ports/mpc-live/build.sh qemu      the two cross builds' --version and --selftest under qemu-user (skipped
#                                     when qemu-arm / qemu-aarch64 or an ARM glibc to run them with is missing)
#   ports/mpc-live/build.sh release VERSION   both cross builds, then dist/JIANT-FM-MPC-<VERSION>.zip
# The cross builds use zig's clang (pip install ziglang), which brings glibc stubs for any version and libc++:
# nothing to install on the MPC, no libdrm or ALSA development files (libasound is opened at run time).
# Python 3 with Pillow, numpy and fontTools makes the firmware's generated headers and the app's font.
set -eu
cd "$(dirname "$0")/../.."
B=build/mpc-live
ZIG="${ZIG:-python3 -m ziglang}"
GLIBC=2.36
[ -f build/gen/felucca_tables.h ] || python3 -c "import sys; sys.path.insert(0, 'tools'); import build; build.generate()"
[ "$B/gen/live_font.h" -nt ports/mpc-live/tools/gen_font.py ] || python3 ports/mpc-live/tools/gen_font.py "$B/gen/live_font.h"

SRC="ports/mpc-live/src/live_app.cpp ports/mpc-live/src/ui.cpp ports/mpc-live/src/media.cpp ports/mpc-live/src/hw_linux.cpp \
     ports/mpc-sample/src/jiant/sample_files.cpp"
INC="-Iports/mpc-live/src -Iports/mpc-sample/src -Iports/core -I$B/gen"
CXXFLAGS="-std=c++17 -O2 -Wall -Wextra -Wno-missing-field-initializers -ffp-contract=off"

# build ARCH CC CXX AR CPUFLAGS [LINKFLAGS]: the core (ports/core/build.sh) and the app into $B/ARCH
build() {
    arch=$1; cc=$2; cxx=$3; ar=$4; cpu=$5; ld=${6:-}
    out="$B/$arch"
    mkdir -p "$out"
    CC="$cc $cpu" AR="$ar" CORE_OUT="$out/core" sh ports/core/build.sh >/dev/null
    objs=""
    for s in $SRC ports/mpc-live/src/main.cpp; do
        o="$out/$(basename "$s" .cpp).o"
        # shellcheck disable=SC2086
        $cxx $cpu $CXXFLAGS $INC -c "$s" -o "$o" &
        objs="$objs $o"
    done
    wait
    # shellcheck disable=SC2086
    $cxx $cpu $ld -o "$out/jiant-fm" $objs "$out/core/libjiant_core.a" -lm -ldl -lpthread
    echo "mpc-live: $out/jiant-fm"
}

cross() {   # armv7 | aarch64
    case "$1" in
    armv7) t="arm-linux-gnueabihf.$GLIBC"; cpu="-mcpu=cortex_a7" ;;   # (A17 Gen1, A53 Force: both run Cortex-A7 code)
    aarch64) t="aarch64-linux-gnu.$GLIBC"; cpu="-mcpu=cortex_a55" ;;
    esac
    build "$1" "$ZIG cc -target $t" "$ZIG c++ -target $t" "$ZIG ar" "$cpu -g0" "-s"
    file "$B/$1/jiant-fm" 2>/dev/null || true
}

qemu_run() {   # arch qemu sysroot
    q=$(command -v "$2" || command -v "$2-static" || true)
    if [ -z "$q" ]; then echo "qemu: $2 not installed: skipped"; return 0; fi
    if [ ! -d "$3" ]; then echo "qemu: no ARM glibc in $3 (apt install libc6-armhf-cross libc6-arm64-cross): skipped"; return 0; fi
    "$q" -L "$3" "$B/$1/jiant-fm" --version
    "$q" -L "$3" "$B/$1/jiant-fm" --selftest
}

case "${1:-host}" in
host)
    build host "${CC:-cc}" "${CXX:-c++}" "${AR:-ar}" ""
    ;;
test)
    build host "${CC:-cc}" "${CXX:-c++}" "${AR:-ar}" ""
    H="$B/host"
    # the tests: the surface maps, the app with its touches, lights and samples
    objs=""
    for s in $SRC; do objs="$objs $H/$(basename "$s" .cpp).o"; done
    # shellcheck disable=SC2086
    ${CXX:-c++} $CXXFLAGS $INC -o "$H/live_test" ports/mpc-live/tests/live_test.cpp $objs "$H/core/libjiant_core.a" -lm -ldl -lpthread
    rm -rf "$H/t" && mkdir -p "$H/t"
    "$H/live_test" "$H/t"
    "$H/jiant-fm" --version
    "$H/jiant-fm" --selftest "$H/selftest.wav"
    rm -rf "$H/headless" && "$H/jiant-fm" --headless "$H/headless"
    rm -rf "$H/persist" && mkdir -p "$H/persist"
    "$H/jiant-fm" --persist-write "$H/persist" && "$H/jiant-fm" --persist-read "$H/persist"
    # the device loop itself (hw_linux.cpp) with ALSA's null PCM and no screen, for two seconds, when this machine
    # has libasound (its threads, the audio thread's blocks, leaving cleanly)
    if [ -e /usr/share/alsa/alsa.conf ]; then
        rm -rf "$H/device" && mkdir -p "$H/device"
        printf 'audio=null\ndisplay=none\nseconds=2\n' > "$H/device/test.conf"
        "$H/jiant-fm" --data "$H/device/data" --config "$H/device/test.conf" 2> "$H/device/log.txt" || { cat "$H/device/log.txt"; exit 1; }
        grep -q "audio: null 44100 Hz" "$H/device/log.txt" && grep -q "leaving: .* blocks=[1-9]" "$H/device/log.txt" \
            || { cat "$H/device/log.txt"; echo "the device loop did not run"; exit 1; }
        echo "device loop (ALSA null, no screen): ok"
    fi
    # the launcher on a stand-in MPC (systemctl and friends recorded)
    sh ports/mpc-live/tests/launcher_test.sh "$H/launcher"
    # the MPC Sample app's control map and SAMPLE BROWSER logic, which this app shares
    ${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -Iports/mpc-sample/src -o "$H/panel_map_test" ports/mpc-sample/tests/panel_map_test.cpp
    "$H/panel_map_test" >/dev/null && echo "mpc-sample panel_map_test: ok"
    ;;
armv7|aarch64)
    cross "$1"
    ;;
qemu)
    [ -x "$B/armv7/jiant-fm" ] || cross armv7
    [ -x "$B/aarch64/jiant-fm" ] || cross aarch64
    qemu_run armv7 qemu-arm "${ARM_SYSROOT:-/usr/arm-linux-gnueabihf}"
    qemu_run aarch64 qemu-aarch64 "${AARCH64_SYSROOT:-/usr/aarch64-linux-gnu}"
    ;;
release)
    V="${2:?a version, as V10.9.07-live1}"
    cross armv7
    cross aarch64
    shift 2
    python3 ports/mpc-live/tools/make_release.py "$V" --armv7 "$B/armv7/jiant-fm" --aarch64 "$B/aarch64/jiant-fm" "$@"
    ;;
*)
    echo "usage: $0 [host|test|armv7|aarch64|qemu|release VERSION]" >&2
    exit 2
    ;;
esac
