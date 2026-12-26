/* options_page.h - VIDEO SETTINGS on the game's two options screens (options_page.c). */
#ifndef BLACK_OPTIONS_PAGE_H
#define BLACK_OPTIONS_PAGE_H

#include <stdint.h>

/* 0x00118B70, after the game's own: `id` holds this frame's menu input. */
void black_page_input(uint32_t id);
/* 0x00124330, after the game's own: the front end's manager. */
void black_page_update(uint32_t ui);
/* 0x00102D90, before the game's own: the text field about to be updated. Returns the
 * guest string to use as its variable's name while its text is made, 0 for the game's own. */
uint32_t black_page_words(uint32_t field);

#endif
