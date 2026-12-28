/* menu_screens.h: the menus' own texts (menu_screens.c), for the menus' lists. */
#ifndef CONVERT_MENU_SCREENS_H
#define CONVERT_MENU_SCREENS_H

#include "base.h"

/* One text. What a value is comes in place of where it is, and a text within a text (inside: this one is) is written out. */
void menu_screens_text(const Rom *rom, u32 bank, u32 at, Bytes *out, bool inside);

#endif
