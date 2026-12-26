/*
 * options_page.c - the port's settings on the game's own options screens.
 *
 * A row, VIDEO SETTINGS, under the last row of the main menu's options
 * (OptionsMenuXbox) and the pause menu's (PauseMenuOptionXbox). Choosing it
 * hides the screen's rows and shows ours in their place, on the same page:
 * up and down move, left and right (or A) change a setting, B goes back.
 * Every row is a clone of one of the screen's, made and drawn by the game's
 * own movie engine, so font, colours, highlight, selector and sounds are the
 * game's. The settings' values,
 * steps, "offered here" and "after a restart" are AntBox's
 * (xbox_settings_rows.h), which its overlay reads too.
 *
 * The main menu (blacktitlemenu2 before a first mission, blacktitlemenu after)
 * gets QUIT GAME as its last row the same way: A asks for a second press, A
 * again ends the program as the overlay's Quit game does; up or B takes it back.
 *
 * The offsets of the front end's manager and the way guest functions are
 * called follow Black-2006-Recomp by portingpete and sp00nz (MIT).
 */
#include "options_page.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <SDL.h>

#include "recomp_types.h"

#if defined(XBOXRECOMP_HAVE_OVERLAY) && defined(__has_include)
#if __has_include("xbox_settings_rows.h")
#include "xbox_settings.h"
#include "xbox_settings_rows.h"
#define HAVE_PAGE 1
#endif
#endif

#if !defined(HAVE_PAGE)

void black_page_input(uint32_t id) { (void)id; }
void black_page_update(uint32_t ui) { (void)ui; }
uint32_t black_page_words(uint32_t field) { (void)field; return 0; }

#else

#define LOGP "[PAGE] "

extern void sub_00101420(void);     /* call a movie function: eax path; name, result, count, arguments */
extern void sub_00101720(void);     /* get a movie variable: eax path; result */
extern void sub_00101790(void);     /* set a movie variable: path, value */
extern uint32_t xbox_HeapAlloc(uint32_t size, uint32_t alignment);

/* This frame's menu input [verified: 0x00118A80]. */
enum { IN_NONE, IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_CONFIRM, IN_BACK };

/* ── the movie engine ───────────────────────────────────────────────── */

static uint32_t s_mem;              /* guest scratch: 8 slots of 128 bytes */

static uint32_t put(int slot, const char *s)
{
    const uint32_t at = s_mem + (uint32_t)slot * 128u;
    snprintf((char *)XBOX_PTR(at), 128, "%s", s);
    return at;
}

static void get(uint32_t at, char *out, size_t n)
{
    size_t i;
    for (i = 0; i + 1 < n && MEM8(at + i); i++)
        out[i] = (char)MEM8(at + i);
    out[i] = 0;
}

/* A cdecl guest function: the arguments below the caller's stack, every
 * register as it was afterwards. */
static void call(void (*fn)(void), uint32_t eax, const uint32_t *args, int n)
{
    const uint32_t r[8] = { g_eax, g_ecx, g_edx, g_ebx, g_esi, g_edi, g_esp, g_seh_ebp };

    g_esp = (g_esp - 0x200u) & ~15u;
    while (n-- > 0) {
        g_esp -= 4;
        MEM32(g_esp) = args[n];
    }
    g_esp -= 4;
    MEM32(g_esp) = 0;
    g_eax = eax;
    fn();
    g_eax = r[0]; g_ecx = r[1]; g_edx = r[2]; g_ebx = r[3];
    g_esi = r[4]; g_edi = r[5]; g_esp = r[6]; g_seh_ebp = r[7];
}

static void var(const char *clip, const char *name, char *out, size_t n)
{
    char path[128];
    uint32_t a;

    snprintf(path, sizeof path, "%s.%s", clip, name);
    a = put(1, "");
    call(sub_00101720, put(0, path), &a, 1);
    get(a, out, n);
}

static double num(const char *clip, const char *name)
{
    char v[64];
    var(clip, name, v, sizeof v);
    return atof(v);
}

static void set(const char *clip, const char *name, double value)
{
    char path[128], v[32];
    uint32_t a[2];

    snprintf(path, sizeof path, "%s.%s", clip, name);
    snprintf(v, sizeof v, "%g", value);
    a[0] = put(2, path);
    a[1] = put(3, v);
    call(sub_00101790, 0, a, 2);
}

static void clip_do(const char *clip, const char *what)
{
    uint32_t a[3] = { put(4, what), 0, 0 };
    call(sub_00101420, put(7, clip), a, 3);
}

/* ── words of our own ───────────────────────────────────────────────── */

/* By the name of the clip two levels above the text field; "$FE_OPTIONS" is
 * the page's title, by its variable's name instead. */
#define WORDS 24
static struct { char clip[12]; uint32_t text; int on, changed; } s_words[WORDS];

static void words(const char *clip, const char *text)
{
    char was[64];
    int i;

    for (i = 0; i < WORDS && s_words[i].clip[0] && strcmp(s_words[i].clip, clip); i++)
        ;
    if (i == WORDS || (!s_words[i].text && !(s_words[i].text = xbox_HeapAlloc(64, 16))))
        return;
    get(s_words[i].text, was, sizeof was);
    snprintf(s_words[i].clip, sizeof s_words[i].clip, "%s", clip);
    if (!text) {                                    /* the game's own again */
        s_words[i].changed |= s_words[i].on;
        s_words[i].on = 0;
        return;
    }
    if (s_words[i].on && !strcmp(was + 1, text))
        return;
    snprintf((char *)XBOX_PTR(s_words[i].text), 64, "_%s", text);   /* "_": drawn as written */
    s_words[i].on = s_words[i].changed = 1;
}

uint32_t black_page_words(uint32_t field)
{
    uint32_t inner, clip, data, name;
    const char *who = NULL, *by_var;
    int i;

    if (!s_words[0].clip[0])
        return 0;
    data = MEM32(field + 0x48);
    inner = MEM32(field + 0x44);
    clip = inner ? MEM32(inner + 0x44) : 0;
    name = clip ? MEM32(clip + 8) : 0;
    if (name)
        who = (const char *)XBOX_PTR(name + 8);
    by_var = MEM32(data + 0x1C) ? (const char *)XBOX_PTR(MEM32(data + 0x1C) + 8) : "";
    for (i = 0; i < WORDS && s_words[i].clip[0]; i++)
        if ((who && !strcmp(who, s_words[i].clip)) || !strcmp(by_var, s_words[i].clip)) {
            if (s_words[i].changed)                 /* make it again, as 0x000FEF90 asks for it */
                MEM32(data + 0x6C) = (MEM32(data + 0x6C) & ~1u) | 2u;
            s_words[i].changed = 0;
            return s_words[i].on ? s_words[i].text : 0;
        }
    return 0;
}

/* ── the two screens ────────────────────────────────────────────────── */

typedef struct {
    const char *page, *parent, *row, *last;     /* the row to clone, the last row of its list */
    float x, y, step, value_x, up, up_vol;      /* ours: the first row, its value; the screen's rows go up by,
                                                   and its volumes, which have a wider gap above them */
    float entry_y, note_y, bar;                 /* the entry; the note; the selector's width, percent, for a value */
    const char *own[16];                        /* what the settings take the place of; none: our row is QUIT GAME */
} screen_t;

/* [verified: the pages' own data] */
static const screen_t k_screens[] = {
    { "OptionsMenuXbox", "Main.TextAnim", "Playerprofile_Text", "Playerprofile_Text",
      -18, -84, 27, 160, 0, 0, 19, 72, 130,
      { "Playerprofile_Text", "PictureSetup_Text", "SoundSetup_Text", "ControllerSetup_Text" } },
    /* Its music bar ends 19 above the button prompts: the rows go up to make room for ours between them. */
    { "PauseMenuOptionXbox", "Main", "ToggleCrouch", "MusicVolume",
      -104, -88, 27, 165, 22, 30, 128, 72, 100,
      { "ToggleCrouch", "ToggleCrouchOn_Text", "ToggleCrouchOff_Text", "InvertLook", "InvertLookOn_Text",
        "InvertLookOff_Text", "Vibration", "VibrationOn_Text", "VibrationOff_Text", "SFXVolume", "Sound_Volume",
        "MusicVolume", "Music_Volume" } },
    { "blacktitlemenu", "Main.TextAnim", "operatorprofile_text", "operatorprofile_text",
      -38, 0, 25, 0, 0, 0, -9.5f, 0, 100, { NULL } },
    { "blacktitlemenu2", "Main.TextAnim", "options_text", "options_text",
      -25.5f, 0, 25, 0, 0, 0, -34.5f, 0, 100, { NULL } },
};
#define SCREENS ((int)(sizeof k_screens / sizeof k_screens[0]))

/* Short words where the toolkit's are too long for the selector, by choice. */
static const char *const k_pacing[] = { "AUTO", "LOW LAG", "SMOOTH" };
static const struct { const char *label; xs_id id; const char *const *values; int n; } k_rows[] = {
    { "RESOLUTION",        XS_GRAPHICS_RENDER_SCALE, NULL, 0 },
    { "ASPECT RATIO",      XS_DISPLAY_ASPECT, NULL, 0 },
    { "ANTI-ALIASING",     XS_GRAPHICS_AA, NULL, 0 },
    { "TEXTURE FILTER",    XS_GRAPHICS_ANISO, NULL, 0 },
    { "FRAME PACING",      XS_DISPLAY_FRAME_PACING, k_pacing, 3 },
};
#define ROWS ((int)(sizeof k_rows / sizeof k_rows[0]))

static const screen_t *s_scr;       /* the screen that is up and has our row, or NULL */
static char s_parent[64], s_movie[48];
static int s_ticks;
static enum { M_GAME, M_ENTRY, M_PAGE } s_mode;     /* who has the cursor */
static int s_list[ROWS], s_n, s_at;
static float s_bar_off, s_bar_y;    /* the selector: from a row's y to its own; where it is */
static double s_bar_w;
static int s_in;                    /* the input kept from the movie */
static int s_armed;                 /* QUIT GAME was chosen once */
static int s_coming;                /* a test: one of our screens is up, its rows still on their way in */
static uint32_t s_ui;

static const char *path(const char *clip)
{
    static char p[2][112];
    static int k;
    k ^= 1;
    snprintf(p[k], sizeof p[k], "%s.%s", s_parent, clip);
    return p[k];
}

static const char *bar(void)
{
    static char p[80];
    snprintf(p, sizeof p, "%s.Main.ButtonSelector", s_movie);
    return p;
}

static void sound(const char *clip)
{
    char p[80];
    snprintf(p, sizeof p, "%s.%s", s_movie, clip);
    clip_do(p, "play");
}

static void clone(const char *name, int depth, float x, float y)
{
    char d[8];
    uint32_t a[5];

    snprintf(d, sizeof d, "%d", depth);
    a[0] = put(4, "duplicateMovieClip");
    a[1] = 0;
    a[2] = 2;
    a[3] = put(5, name);
    a[4] = put(6, d);
    call(sub_00101420, put(7, path(s_scr->row)), a, 5);
    set(path(name), "_x", x);
    set(path(name), "_y", y);
}

/* A row's highlight is the first half of its clip's frames, putting it out
 * the second, back to the first frame, which stops [verified: the probe's
 * frames]. Lighting plays to the middle and stops there. */
#define LIT 4
static struct { char clip[24]; int wait; } s_lit[LIT];

static void light(const char *clip, int on)
{
    int i, spare = -1;

    for (i = 0; i < LIT; i++) {
        if (!strcmp(s_lit[i].clip, clip))
            s_lit[i].clip[0] = 0;
        if (!s_lit[i].clip[0])
            spare = i;
    }
    if (on && spare >= 0) {
        snprintf(s_lit[spare].clip, sizeof s_lit[spare].clip, "%s", clip);
        s_lit[spare].wait = 1;
    } else if (!on) {
        clip_do(path(clip), "play");
    }
}

static void light_update(void)
{
    int i;

    for (i = 0; i < LIT; i++) {
        if (!s_lit[i].clip[0])
            continue;
        if (s_lit[i].wait) {
            s_lit[i].wait = 0;
            clip_do(path(s_lit[i].clip), "play");
        } else if (num(path(s_lit[i].clip), "_currentframe") >= (int)num(path(s_lit[i].clip), "_totalframes") / 2 + 1) {
            clip_do(path(s_lit[i].clip), "stop");
            s_lit[i].clip[0] = 0;
        }
    }
}

static const char *row_name(int i, int value)
{
    static char n[2][12];
    snprintf(n[value], sizeof n[value], "%s%d", value ? "PortVal" : "PortRow", i);
    return n[value];
}

static float row_y(int i) { return s_scr->y + s_scr->step * (float)i; }

static void show_values(void)
{
    char v[48], t[56];
    int i, any = 0;
    size_t k;

    for (i = 0; i < s_n; i++) {
        const xs_id id = k_rows[s_list[i]].id;
        const int wait = xbox_SettingRowPending(id), at = (int)xbox_SettingValue(id);

        if (at >= 0 && at < k_rows[s_list[i]].n)
            snprintf(v, sizeof v, "%s", k_rows[s_list[i]].values[at]);
        else
            xbox_SettingRowValue(id, v, sizeof v);
        for (k = 0; v[k]; k++)
            v[k] = (char)toupper((unsigned char)v[k]);
        if (!strncmp(v, "MATCH SCREEN", 12))
            v[12] = 0;                      /* its size in brackets doesn't fit */
        snprintf(t, sizeof t, "%s%s", v, wait ? " *" : "");
        any |= wait;
        words(row_name(i, 1), t);
    }
    set(path("PortNote"), "_visible", any);
}

/* The settings in the place of the screen's rows, or the other way round. */
static void show_page(int on)
{
    int i;

    for (i = 0; i < 16 && s_scr->own[i]; i++)
        set(path(s_scr->own[i]), "_visible", !on);
    set(path("PortEntry"), "_visible", !on);
    for (i = 0; i < s_n; i++) {
        set(path(row_name(i, 0)), "_visible", on);
        set(path(row_name(i, 1)), "_visible", on);
    }
    if (on)
        show_values();
    else
        set(path("PortNote"), "_visible", 0);
    set(bar(), "_xscale", on ? s_bar_w * s_scr->bar / 100.0 : s_bar_w);
    words("$FE_OPTIONS", on ? "VIDEO SETTINGS" : NULL);
}

static int is_quit(void) { return !s_scr->own[0]; }

static void arm(int on)
{
    s_armed = on;
    words("PortEntry", on ? "PRESS AGAIN TO QUIT" : "QUIT GAME");
}

/* As the overlay's Quit game (AntBox docs/runtime/overlay.md): the settings
 * written, the host told, then the window's own close event; a run with no
 * window just ends. Not while the game has a menu function waiting (its saves
 * are started by one, and shown on a page of their own). */
void recomp_quit_request(const char *why);

static void quit_game(void)
{
    const char *headless = getenv("RECOMP_HEADLESS");
    SDL_Event q;

    if (MEM32(s_ui + 4u + 0x370u)) {
        sound("SNDError");
        return;
    }
    fprintf(stderr, LOGP "quit\n");
    xbox_SettingsFlush();
    recomp_quit_request("the main menu's QUIT GAME");
    if (headless && *headless && *headless != '0')
        exit(0);
    memset(&q, 0, sizeof q);
    q.type = SDL_QUIT;
    SDL_PushEvent(&q);
}

static void build(void)
{
    int i;

    s_n = 0;
    if (is_quit()) {
        clone("PortEntry", 900, s_scr->x, s_scr->entry_y);
        arm(0);
        fprintf(stderr, LOGP "%s: QUIT GAME, after %d updates\n", s_scr->page, s_ticks);
        return;
    }
    for (i = 0; i < ROWS; i++)
        if (xbox_SettingRowOffered(k_rows[i].id))
            s_list[s_n++] = i;
    for (i = 0; s_scr->up != 0 && i < 16 && s_scr->own[i]; i++)
        set(path(s_scr->own[i]), "_y", num(path(s_scr->own[i]), "_y")
            - (strstr(s_scr->own[i], "Volume") ? s_scr->up_vol : s_scr->up));
    clone("PortEntry", 900, s_scr->x, s_scr->entry_y - s_scr->up);
    words("PortEntry", "VIDEO SETTINGS");
    for (i = 0; i < s_n; i++) {
        clone(row_name(i, 0), 902 + 2 * i, s_scr->x, row_y(i));
        clone(row_name(i, 1), 903 + 2 * i, s_scr->x + s_scr->value_x, row_y(i));
        words(row_name(i, 0), k_rows[s_list[i]].label);
        set(path(row_name(i, 0)), "_visible", 0);
        set(path(row_name(i, 1)), "_visible", 0);
    }
    clone("PortNote", 940, s_scr->x, s_scr->note_y);
    words("PortNote", "* AFTER A RESTART");
    set(path("PortNote"), "_visible", 0);
    s_bar_w = num(bar(), "_xscale");
    fprintf(stderr, LOGP "%s: VIDEO SETTINGS with %d rows, after %d updates\n", s_scr->page, s_n, s_ticks);
}

static int last_is_lit(void)
{
    const char *p = path(s_scr->last);
    const int at = (int)num(p, "_currentframe");
    return at > 1 && at <= (int)num(p, "_totalframes") / 2 + 1;
}

static void log_values(const char *when)
{
    char v[48];
    int i;

    for (i = 0; i < s_n; i++) {
        xbox_SettingRowValue(k_rows[s_list[i]].id, v, sizeof v);
        fprintf(stderr, LOGP "%s: %s = %s%s\n", when, k_rows[s_list[i]].label, v,
                xbox_SettingRowPending(k_rows[s_list[i]].id) ? " (after a restart)" : "");
    }
}

static void bar_from(const char *clip)      /* the selector is where the movie has it, on `clip` */
{
    s_bar_y = (float)num(bar(), "_y");
    s_bar_off = s_bar_y - (float)num(path(clip), "_y");
}

static void act(int in)
{
    if (s_mode == M_GAME) {                 /* down from the last row: ours */
        bar_from(s_scr->last);
        light(s_scr->last, 0);
        light("PortEntry", 1);
        sound("SNDChange");
        s_mode = M_ENTRY;
    } else if (s_mode == M_ENTRY && is_quit() && in == IN_CONFIRM) {
        if (s_armed) {
            quit_game();
            return;
        }
        arm(1);
        sound("SNDSelect");
        fprintf(stderr, LOGP "press again to quit\n");
    } else if (s_mode == M_ENTRY && in == IN_BACK) {
        arm(0);
        sound("SNDBack");
        fprintf(stderr, LOGP "not quitting\n");
    } else if (s_mode == M_ENTRY && in == IN_UP) {
        if (is_quit())
            arm(0);
        light("PortEntry", 0);
        light(s_scr->last, 1);
        sound("SNDChange");
        s_mode = M_GAME;
    } else if (s_mode == M_ENTRY && in == IN_CONFIRM) {
        light("PortEntry", 0);
        s_at = 0;
        show_page(1);
        light(row_name(0, 0), 1);
        light(row_name(0, 1), 1);
        sound("SNDSelect");
        log_values("opened");
        s_mode = M_PAGE;
    } else if (s_mode == M_PAGE && in == IN_BACK) {
        light(row_name(s_at, 0), 0);
        light(row_name(s_at, 1), 0);
        show_page(0);
        light("PortEntry", 1);
        sound("SNDBack");
        log_values("left");
        xbox_SettingsFlush();
        s_mode = M_ENTRY;
    } else if (s_mode == M_PAGE && (in == IN_UP || in == IN_DOWN)) {
        const int to = s_at + (in == IN_DOWN ? 1 : -1);
        if (to < 0 || to >= s_n)
            return;
        light(row_name(s_at, 0), 0);
        light(row_name(s_at, 1), 0);
        s_at = to;
        light(row_name(s_at, 0), 1);
        light(row_name(s_at, 1), 1);
        sound("SNDChange");
    } else if (s_mode == M_PAGE) {          /* left, right, A */
        const xs_id id = k_rows[s_list[s_at]].id;
        if (!xbox_SettingRowInactive(id) && xbox_SettingRowStep(id, in == IN_LEFT ? -1 : 1, in == IN_CONFIRM)) {
            show_values();
            sound("SNDChange");
        } else {
            sound("SNDError");
        }
    }
}

/* BLACK_MENU_KEYS=<ids>, for tests: the menu inputs (1 up, 2 down, 3 left, 4
 * right, 5 confirm, 6 back, 0 none) to give on an options screen, one each
 * 40 updates, in place of the pad's. A run with BLACK_MENU_GOTO means the
 * screen it goes to, so they pass the main menu by. */
static int keys_for(int quit)
{
    const char *k = getenv("BLACK_MENU_KEYS"), *to = getenv("BLACK_MENU_GOTO");
    return k && *k && !(quit && to && *to);
}

static int test_key(void)
{
    static const char *keys;
    static int asked, n;
    int k;

    if (!asked) {
        asked = 1;
        keys = getenv("BLACK_MENU_KEYS");
        if (keys && !*keys)
            keys = NULL;
    }
    if (!keys)
        return -1;
    if (!*keys || ++n % 40)       /* all given: none, whatever the pad does */
        return IN_NONE;
    k = *keys++ - '0';
    return k >= IN_NONE && k <= IN_BACK ? k : IN_NONE;
}

void black_page_input(uint32_t id)
{
    int in, k;

    s_in = IN_NONE;
    if (!s_scr) {
        if (s_coming)
            MEM32(id) = IN_NONE;            /* a test's pad script must not get in first */
        return;
    }
    if (keys_for(is_quit()) && (k = test_key()) >= 0)
        MEM32(id) = (uint32_t)k;
    in = (int)MEM32(id);
    if (in == IN_NONE)
        return;
    if (s_mode == M_GAME && (in != IN_DOWN || !last_is_lit()))
        return;                             /* the screen's own rows */
    if (s_mode == M_ENTRY && in == IN_BACK && !s_armed)
        return;                             /* leaves the screen, as from any row */
    s_in = in;
    MEM32(id) = IN_NONE;
}

/* BLACK_MENU_GOTO=<page>@<from>, for tests: go to <page> once a page whose
 * name starts with <from> has been up for a second. */
static void test_goto(uint32_t ui, const char *page)
{
    static char want[40], from[40];
    static int state = -1;

    if (state < 0) {
        const char *e = getenv("BLACK_MENU_GOTO"), *at = e ? strchr(e, '@') : NULL;
        state = at != NULL;
        if (state) {
            snprintf(want, sizeof want, "%.*s", (int)(at - e), e);
            snprintf(from, sizeof from, "%s", at + 1);
        }
    }
    if (state == 1 && s_ticks == 30 && !strncasecmp(page, from, strlen(from))) {
        snprintf((char *)XBOX_PTR(ui + 0x3820u), 32, "%s", want);
        MEM32(ui + 0x3884u) = 1;
        state = 2;
    }
}

/* Manager offsets [verified: 0x00124330]: the page's name +0x3840, its state
 * +0x381C (2: up), a change asked for +0x3884, leaving +0x388C, the movie's
 * path +0x38E7. */
void black_page_update(uint32_t ui)
{
    static char last[40];
    char page[40];
    int i, up;

    if (!ui || ui != MEM32(0x002D199Cu) || (!s_mem && !(s_mem = xbox_HeapAlloc(1024, 16))))
        return;
    s_ui = ui;
    get(ui + 0x3840u, page, sizeof page);
    up = MEM32(ui + 0x381Cu) == 2 && !MEM32(ui + 0x388Cu) && !MEM32(ui + 0x3884u);
    if (!up || strcmp(page, last)) {
        if (s_mode == M_PAGE)
            xbox_SettingsFlush();
        if (s_scr)
            words("$FE_OPTIONS", NULL);
        snprintf(last, sizeof last, "%s", page);
        s_scr = NULL;
        s_ticks = 0;
        s_mode = M_GAME;
        s_armed = s_coming = 0;
        memset(s_lit, 0, sizeof s_lit);
        return;
    }
    if (s_ticks < 1000)
        s_ticks++;
    test_goto(ui, page);
    if (!s_scr) {
        /* The rows come in with an animation, and a clone made meanwhile keeps
         * the look its row has at that moment (the main menu's: not there yet).
         * So: once the rows' clip has stood still for a while. */
        static int frame, still;
        int at;

        for (i = 0; i < SCREENS && strcasecmp(page, k_screens[i].page); i++)
            ;
        s_coming = i < SCREENS && keys_for(!k_screens[i].own[0]);
        if (i == SCREENS || s_ticks < 20)
            return;
        get(ui + 0x38E7u, s_movie, sizeof s_movie);
        snprintf(s_parent, sizeof s_parent, "%s.%s", s_movie, k_screens[i].parent);
        at = (int)num(s_parent, "_currentframe");
        still = s_ticks > 20 && at == frame ? still + 1 : 0;
        frame = at;
        if (still == 10) {
            s_scr = &k_screens[i];
            build();
        }
        return;
    }
    if (s_in) {
        act(s_in);
        s_in = IN_NONE;
    }
    light_update();
    if (s_mode != M_GAME) {     /* the movie puts the selector on its own row: after it, on ours */
        const float to = s_bar_off + (s_mode == M_PAGE ? row_y(s_at) : s_scr->entry_y - s_scr->up);
        s_bar_y += (to - s_bar_y) * 0.4f;
        set(bar(), "_y", s_bar_y);
    }
}

#endif
