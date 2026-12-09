#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# release/jiant-fm.sh on a stand-in MPC: uname, systemctl, systemd-run, md5sum and logger replaced by scripts that
# record what they were asked, jiant-fm by a stub. Checks: the start hands over to its own unit; a run stops the MPC
# app and starts it again when JIANT leaves, and when JIANT fails; a build that cannot start leaves MPC alone.
# Usage: launcher_test.sh SCRATCH_DIR
set -eu
T=$1
HERE=$(cd "$(dirname "$0")/.." && pwd)
rm -rf "$T" && mkdir -p "$T/fake" "$T/drive/JIANT-FM/bin/armv7" "$T/run"
cp "$HERE/release/jiant-fm.sh" "$HERE/release/jiant-fm.conf" "$T/drive/JIANT-FM/"
CALLS="$T/calls"
for tool in systemctl systemd-run logger md5sum strings; do
    printf '#!/bin/sh\necho "%s $*" >> "%s"\n' "$tool" "$CALLS" > "$T/fake/$tool"
done
printf '#!/bin/sh\necho armv7l\n' > "$T/fake/uname"
# systemctl cat acvs.service: the stock unit exists
printf '#!/bin/sh\necho "systemctl $*" >> "%s"\n[ "$1" = cat ] && [ "$2" != acvs.service ] && exit 1\nexit 0\n' "$CALLS" > "$T/fake/systemctl"
stub() {   # the program: $1 its exit code in a run
    printf '#!/bin/sh\necho "jiant-fm $*" >> "%s"\n[ "$1" = --version ] && exit %s\nexit %s\n' "$CALLS" "${2:-0}" "$1" \
        > "$T/drive/JIANT-FM/bin/armv7/jiant-fm"
}
chmod +x "$T/fake/"*
fails=0
check() {   # what, then patterns that must match lines of the calls in this order
    what=$1; shift
    at=0
    for want in "$@"; do
        n=$(tail -n +"$((at + 1))" "$CALLS" | grep -n -m1 -e "$want" | cut -d: -f1)
        if [ -z "$n" ]; then
            echo "  FAIL  $what (no '$want' after the earlier ones)"; cat "$CALLS"; fails=$((fails + 1)); return
        fi
        at=$((at + n))
    done
    echo "  ok    $what"
}
run() { : > "$CALLS"; PATH="$T/fake:$PATH" JIANT_FM_RUN="$T/run" "$@" || true; }

stub 0
run sh "$T/drive/JIANT-FM/jiant-fm.sh"
check "start: a unit of its own (systemd-run), nothing stopped yet" "systemd-run --unit=jiant-fm .* run"
grep -q "systemctl stop acvs" "$CALLS" && { echo "  FAIL  start stopped MPC itself"; fails=$((fails + 1)); }
run env JIANT_FM_UNIT=1 sh "$T/drive/JIANT-FM/jiant-fm.sh" run
check "run: the build checked, MPC stopped, JIANT on the drive's data, MPC started again" \
    "jiant-fm --version" "systemctl stop acvs" "jiant-fm --data .*/JIANT-FM/data --config .*jiant-fm.conf" "systemctl start acvs"
[ -x "$T/run/jiant-fm" ] && echo "  ok    the program copied to RAM, executable" || { echo "  FAIL  not in RAM"; fails=$((fails + 1)); }
stub 139
run env JIANT_FM_UNIT=1 sh "$T/drive/JIANT-FM/jiant-fm.sh" run
check "JIANT crashing: MPC started again" "systemctl stop acvs" "jiant-fm --data" "systemctl start acvs"
stub 0 1
run env JIANT_FM_UNIT=1 sh "$T/drive/JIANT-FM/jiant-fm.sh" run
if grep -q "systemctl stop" "$CALLS"; then echo "  FAIL  a build that does not start stopped MPC"; fails=$((fails + 1));
else echo "  ok    a build that does not start: MPC left running"; fi
grep -q "MPC left running" "$T/drive/JIANT-FM/jiant-fm.log" && echo "  ok    and the log says so" \
    || { echo "  FAIL  log"; fails=$((fails + 1)); }
[ "$fails" = 0 ] && echo "launcher_test: all passed" || { echo "launcher_test: $fails FAILED"; exit 1; }
