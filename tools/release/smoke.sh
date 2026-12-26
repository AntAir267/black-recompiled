#!/usr/bin/env bash
# The release's smoke test: plays a built BLACK, headless and scripted, as far as the game gets
# today: logos, title, new game, films, briefing, then 45 s standing in Mission 1's first room.
# About 5 minutes (7 at worst): the films play at their own speed. Builds nothing; needs bash and coreutils only.
#
# Usage: tools/release/smoke.sh PROGRAM GAMEFOLDER
#   SMOKE_OUT    where the log, frame dumps and saves go (default work/release-smoke)
#   SMOKE_DEBUG  more RECOMP_DEBUG settings; crash_test=hang:40 and crash_test=segv:40 must FAIL
# Exit 0 = PASS. 1 = FAIL: it crashed, ended, hung, reached a missing function, never got to
# Mission 1, or the picture stopped changing there. 2 = wrong arguments.
set -uo pipefail
[[ $# -eq 2 && -x "$1" && -f "$2/default.xbe" ]] || { echo "usage: $0 PROGRAM GAMEFOLDER" >&2; exit 2; }
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BIN="$(realpath "$1")"; GAME="$(realpath "$2")"
OUT="${SMOKE_OUT:-$ROOT/work/release-smoke}"
REACH=480        # Mission 1 must have loaded by now (240 s on a GTX 1060, 350 s seen elsewhere)
STAY=45          # then this long in it
rm -rf "$OUT/fb" "$OUT/save" "$OUT/run.log"
mkdir -p "$OUT/fb" "$OUT/save"
L="$OUT/run.log"
: > "$L"
RECOMP_PAD_SCRIPT="$(cat "$ROOT/tools/pad-level00.txt")" RECOMP_HANG_WATCHDOG=30 \
RECOMP_DEBUG="fb_dump=$OUT/fb/f,fb_dump_flips=150${SMOKE_DEBUG:+,$SMOKE_DEBUG}" \
    "$BIN" --headless --game-dir "$GAME" --save-dir "$OUT/save" > "$L" 2>&1 &
PID=$!
stop() {    # only the program started here
    kill -INT "$PID" 2>/dev/null || return 0
    for _ in {1..20}; do kill -0 "$PID" 2>/dev/null || break; sleep 0.5; done
    kill -KILL "$PID" 2>/dev/null
    wait "$PID" 2>/dev/null
}
trap 'stop; exit 1' INT TERM
fail() { echo "SMOKE FAIL: $1 (log: $L)"; stop; exit 1; }
BAD='\[CRASH\] signal|\[CRASH\] report:|\[HANG\] |Failed to resolve VA|^\[STUB\] unresolved'
check() {
    local bad
    bad=$(grep -a -m1 -E "$BAD" "$L") && fail "$bad"
    kill -0 "$PID" 2>/dev/null || { wait "$PID"; fail "the game ended by itself, exit $?"; }
}
start=$SECONDS
until grep -a -q 'Level_00.Unit_01\.bin' "$L"; do
    check
    ((SECONDS - start < REACH)) || fail "Mission 1 not reached in $REACH s"
    sleep 2
done
reached=$((SECONDS - start)); touch "$OUT/reached"
while ((SECONDS - start < reached + STAY)); do check; sleep 2; done
# The picture: enough new dumps since Mission 1 loaded, the newest one recent, the last ones not all alike.
mapfile -t new < <(find "$OUT/fb" -name '*.bmp' -newer "$OUT/reached" -printf '%T@ %p\n' | sort -n | cut -d' ' -f2-)
((${#new[@]} >= 4)) || fail "only ${#new[@]} pictures in $STAY s of Mission 1"
age=$(($(date +%s) - $(stat -c %Y "${new[-1]}")))
((age <= 15)) || fail "no new picture for the last $age s"
kinds=$(sha256sum "${new[@]: -4}" | cut -c1-64 | sort -u | wc -l)
((kinds >= 2)) || fail "the picture stopped changing"
check
stop
echo "SMOKE PASS: Mission 1 after $reached s, ${#new[@]} pictures in it, still moving after $STAY s"
