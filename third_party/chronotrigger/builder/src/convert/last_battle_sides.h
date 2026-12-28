/* last_battle_sides.h: what stands beside the last battle's place (last_battle_sides.c). */
#ifndef CONVERT_LAST_BATTLE_SIDES_H
#define CONVERT_LAST_BATTLE_SIDES_H

#include "base.h"

enum { LAST_BATTLE_WIDE = 256, LAST_BATTLE_HIGH = 224 };

/* The dots beside the place's picture, `columns` on each side, in the picture's rows. */
void last_battle_sides_burst(const u8 *dots, int columns, u8 *left, u8 *right);

#endif
