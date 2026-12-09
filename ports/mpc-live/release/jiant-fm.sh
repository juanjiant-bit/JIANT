#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# JIANT FM on a standalone MPC or Force: takes the stock MPC app's place until EXIT, then gives it back.
#   sh jiant-fm.sh          (or the drive's autorun.sh, YES on MPC OS's AUTORUN SCRIPT question in Developer mode)
#   sh jiant-fm.sh probe    what the machine offers (screen, touch, audio, MIDI), into jiant-fm.log; nothing taken
# It runs from this folder on the drive and RAM only: the program is copied to /run (the drives are mounted
# noexec), the music and samples are kept in data/ next to this script, nothing is written to the system. Leaving
# JIANT (EXIT on the screen, or SHIFT + MAIN held 2 s) starts MPC again; so does any failure of JIANT; a restart of
# the machine always comes up as stock.
D=$(cd "$(dirname "$0")" && pwd)
LOG="$D/jiant-fm.log"
UNIT=jiant-fm
R=${JIANT_FM_RUN:-/run/jiant-fm}     # (the program in RAM; another folder only for the tests)
log() { echo "$(date '+%F %T' 2>/dev/null) $*" >> "$LOG"; logger -t jiant-fm "$*" 2>/dev/null; }

case "$(uname -m)" in
armv7*|armv8l|armhf) A=armv7 ;;
aarch64|arm64) A=aarch64 ;;
*) echo "jiant-fm: not an MPC ($(uname -m))" >&2; exit 1 ;;
esac

mpc_unit() {   # the stock app's service: acvs (stock), inmusic-mpc (some modified firmware)
    for u in acvs inmusic-mpc; do
        systemctl cat "$u.service" >/dev/null 2>&1 && { echo "$u"; return; }
    done
    echo acvs
}

prepare() {    # the program into RAM, and does it start at all (before MPC is stopped)
    mkdir -p "$R" || return 1
    cp "$D/bin/$A/jiant-fm" "$R/jiant-fm.new" && chmod 755 "$R/jiant-fm.new" && mv "$R/jiant-fm.new" "$R/jiant-fm" || return 1
    "$R/jiant-fm" --version >> "$LOG" 2>&1
}

case "${1:-start}" in
start)
    # in a unit of its own: the AUTORUN SCRIPT's unit (or an SSH session) may end, JIANT goes on
    if [ -z "$JIANT_FM_UNIT" ] && command -v systemd-run >/dev/null 2>&1; then
        systemctl stop "$UNIT" 2>/dev/null
        systemctl reset-failed "$UNIT" 2>/dev/null
        systemd-run --unit="$UNIT" --collect --quiet --setenv=JIANT_FM_UNIT=1 /bin/sh "$D/jiant-fm.sh" run \
            || { log "systemd-run failed"; exit 1; }
        exit 0
    fi
    exec /bin/sh "$D/jiant-fm.sh" run
    ;;
run)
    : > "$LOG"
    log "JIANT FM from $D on $(uname -m), $(cat /sys/firmware/devicetree/base/inmusic,product-code 2>/dev/null | tr -d '\0')"
    # the stock MPC program this runs beside (the catalog pins these; JIANT changes nothing of it)
    log "stock MPC: $(md5sum /usr/bin/MPC 2>/dev/null | cut -d' ' -f1) $(strings /usr/bin/MPC 2>/dev/null | grep -m1 -o 'MPC [0-9][0-9.]* ([0-9a-f]*)')"
    if ! prepare; then
        log "the program does not start here: MPC left running"
        exit 1
    fi
    MPC=$(mpc_unit)
    log "stopping $MPC"
    systemctl stop "$MPC"
    sleep 1
    trap 'log "starting $MPC again"; systemctl start "$MPC"' EXIT
    trap 'exit 0' TERM INT
    mkdir -p "$D/data"
    "$R/jiant-fm" --data "$D/data" --config "$D/jiant-fm.conf" >> "$LOG" 2>&1
    log "JIANT left (code $?)"
    ;;
probe)
    prepare || exit 1
    "$R/jiant-fm" --probe >> "$LOG" 2>&1
    cat "$LOG"
    ;;
*)
    echo "usage: sh jiant-fm.sh [start|probe]" >&2
    exit 2
    ;;
esac
