#!/usr/bin/env bash
# Boot check for BLACK on AntBox.
# Headless, RUN_SECS (default 120 s): no crash, no unresolved call or stub
# reached, and frames flipping (a frame dump every 600 flips into work/check/fb).
# Grows with bring-up: opening movies, title, first mission. Log markers as
# Eve of Destruction's check (same AntBox pin).
#
# Usage: tools/check.sh [BIN]   (default bin/black)
#   BLACK_GAME_DIR   the game files (default ~/.local/share/black-native/game)
#   BLACK_PAD_SCRIPT a RECOMP_PAD_SCRIPT timeline (bring-up runs; none by default)
#   FB_FLIPS         flips between frame dumps (default 600)
set -uo pipefail
BLACK="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$BLACK/bin/black}"
GAME="${BLACK_GAME_DIR:-$HOME/.local/share/black-native/game}"
SECS="${RUN_SECS:-120}"
OUT="$BLACK/work/check"
# Saves live outside work/check: AntBox makes ~5 GB of sparse partition images
# there, and they would make work/check slow to copy.
SAVES="$BLACK/work/check-saves"
rm -rf "$OUT" "$SAVES"; mkdir -p "$OUT/fb" "$SAVES"

[[ -n "${BLACK_PAD_SCRIPT:-}" ]] && export RECOMP_PAD_SCRIPT="$BLACK_PAD_SCRIPT"
RECOMP_DEBUG="fb_dump=$OUT/fb/f,fb_dump_flips=${FB_FLIPS:-600}" RECOMP_HANG_WATCHDOG=30 \
    timeout -s INT "$SECS" "$BIN" --headless --game-dir "$GAME" --save-dir "$SAVES" \
    > "$OUT/run.log" 2>&1
rc=$?
L="$OUT/run.log"
fail=()
[[ $rc -eq 124 || $rc -eq 130 ]] || fail+=("exit $rc (expected the $SECS s timeout)")
grep -q '\[CRASH\] signal' "$L" && fail+=("crash: $(grep -m1 -A1 '\[CRASH\] signal' "$L" | tail -1)")
grep -q 'Failed to resolve VA' "$L" && fail+=("unresolved calls: $(grep -o 'Failed to resolve VA 0x[0-9A-F]*' "$L" | sort -u | tr '\n' ' ')")
grep -q '^\[STUB\] unresolved' "$L" && fail+=("stubs reached: $(grep -o '^\[STUB\] unresolved 0x[0-9A-F]*' "$L" | sort -u | tr '\n' ' ')")
flips=$(grep -c '\[GPU\] flip [0-9]*: frame dump' "$L")
((flips >= 1)) || fail+=("no frame dumps (nothing flipped ${FB_FLIPS:-600} times)")
{
    echo "black check $(date -Is) $BIN"
    echo "frame dumps $flips"
    if ((${#fail[@]})); then printf 'FAIL: %s\n' "${fail[@]}"; else echo PASS; fi
} | tee "$OUT/summary.txt"
((${#fail[@]} == 0))
