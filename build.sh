#!/usr/bin/env bash
# Configure (first time, or after a pin move) and build the Linux binary into
# bin/, against the pinned AntBox copy named by ANTBOX_PIN
# (../antbox-pinned-<pin>; XBOXRECOMP_DIR overrides).
# SDL2, glslang and the other development files come from /usr, or from an
# unpacked sysroot named by BLACK_SYSROOT (its usr/ folder).
# Usage: ./build.sh [ninja args...]     JOBS=N sets the job count (default 6)
set -euo pipefail
BLACK="$(cd "$(dirname "$0")" && pwd)"
PIN="$(cut -c1-8 "$BLACK/ANTBOX_PIN")"
TK="${XBOXRECOMP_DIR:-$BLACK/../antbox-pinned-$PIN}"
S="${BLACK_SYSROOT:-/usr}"
[[ -d "$S" ]] || S=/usr
B="${BLACK_BUILD_DIR:-$BLACK/build/linux}"
# Reconfigure when the toolkit tree changed (a pin move), so the build never
# keeps the old runtime.
if [[ -f "$B/CMakeCache.txt" ]] && ! grep -qx "XBOXRECOMP_DIR:PATH=$TK" "$B/CMakeCache.txt"; then
    rm -rf "$B"
fi
if [[ ! -f "$B/build.ninja" ]]; then
    SYS=()
    if [[ "$S" != /usr ]]; then
        SYS=(-DSDL2_DIR="$S/lib/x86_64-linux-gnu/cmake/SDL2"
             -Dglslang_DIR="$S/lib/x86_64-linux-gnu/cmake/glslang"
             -DCMAKE_PREFIX_PATH="$S"
             -DCMAKE_C_FLAGS="-isystem $S/include/x86_64-linux-gnu"
             -DCMAKE_CXX_FLAGS="-isystem $S/include/x86_64-linux-gnu")
    fi
    cmake -S "$BLACK" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DXBOXRECOMP_DIR="$TK" -DBLACK_BIN_DIR="${BLACK_BIN_DIR:-$BLACK/bin}" \
        -DCMAKE_C_COMPILER=clang-20 -DCMAKE_CXX_COMPILER=clang++-20 \
        -DCMAKE_EXE_LINKER_FLAGS=--ld-path=/usr/lib/llvm-20/bin/ld.lld \
        "${SYS[@]}"
fi
nice ninja -C "$B" -j"${JOBS:-6}" "$@"
