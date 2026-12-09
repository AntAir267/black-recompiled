/**
 * Hooks on the title's own functions: the generated body runs as sub_X_gen,
 * and calls, tail jumps and the dispatch entry reach the sub_X defined here
 * first. Found by the lifter's --exclude-manual scan of this file (regen.sh),
 * so a change to the set of wrapped functions needs a regeneration.
 *
 * Everything here is for bring-up: without its variable each hook only calls
 * the game's own code.
 */

#include <stdio.h>
#include <stdlib.h>

#include "recomp_types.h"

/* ── ReadFile, 0x0002419A (XAPILIB; stdcall: handle, buffer, bytes,
 * &bytes read, overlapped) [Ghidra's name].
 *
 * BLACK_READ_TRACE=<bytes> logs every read of that size (0 or unset: off):
 * the buffer, what came back, and the code addresses on the stack, to find
 * who places Level_00's Unit_01.bin pieces 0x40010 apart. */
extern void sub_0002419A_gen(void);

void sub_0002419A(void)
{
    static long want = -1;
    const uint32_t esp = g_esp;
    const uint32_t buf = MEM32(esp + 8), bytes = MEM32(esp + 12), got = MEM32(esp + 16);

    if (want < 0) {
        const char *e = getenv("BLACK_READ_TRACE");
        want = e ? strtol(e, NULL, 0) : 0;
    }
    sub_0002419A_gen();
    if (want > 0 && bytes == (uint32_t)want) {
        uint32_t i, n = 0;
        fprintf(stderr, "[BLACK] ReadFile buf=0x%08X bytes=0x%X ret=%u read=0x%X stack:",
                buf, bytes, g_eax, got ? MEM32(got) : 0);
        for (i = 0; i < 0x200 && n < 12; i += 4) {
            const uint32_t v = MEM32(esp + i);
            if (v >= 0x00011000u && v < 0x00268880u) {   /* .text */
                fprintf(stderr, " +%X:%08X", i, v);
                n++;
            }
        }
        fprintf(stderr, "\n");
    }
}
