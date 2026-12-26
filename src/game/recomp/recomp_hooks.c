/**
 * Hooks on the title's own functions: the generated body runs as sub_X_gen,
 * and calls, tail jumps and the dispatch entry reach the sub_X defined here
 * first. Found by the lifter's --exclude-manual scan of this file (regen.sh),
 * so a change to the set of wrapped functions needs a regeneration.
 *
 * The added menu pages (options_page.c) hang on some of them; the rest are for
 * bring-up, and without their variable only call the game's own code.
 */

#include <stdio.h>
#include <stdlib.h>

#include "recomp_types.h"
#include "options_page.h"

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


/* ── The port's settings on the game's options screens (options_page.c). ── */

/* The menu input: eax -> this frame's input [verified: 0x00118A80]. */
extern void sub_00118B70_gen(void);
void sub_00118B70(void)
{
    const uint32_t id = g_eax;

    sub_00118B70_gen();
    black_page_input(id);
}

/* The front end's update (cdecl: the manager, [0x2D199C]). */
extern void sub_00124330_gen(void);
void sub_00124330(void)
{
    const uint32_t ui = MEM32(g_esp + 4);

    sub_00124330_gen();
    black_page_update(ui);
}

/* A text field's update before it is drawn ([esp+4] the field), and the
 * game's text maker it calls, which draws what the field's variable's NAME
 * (+0x54 of its argument) stands for: "$KEY", "&KEY", or what follows a "_"
 * as written [verified: decompiles of 0x00102D90 and 0x001184D0]. */
extern void sub_00102D90_gen(void);
extern void sub_00118A20_gen(void);
static uint32_t s_words_now;

void sub_00102D90(void)
{
    const uint32_t was = s_words_now;

    s_words_now = black_page_words(MEM32(g_esp + 4));
    sub_00102D90_gen();
    s_words_now = was;
}

void sub_00118A20(void)
{
    const uint32_t d = MEM32(g_esp + 4), name = MEM32(d + 0x54);

    if (s_words_now)
        MEM32(d + 0x54) = s_words_now;
    sub_00118A20_gen();
    if (s_words_now)
        MEM32(d + 0x54) = name;
}
