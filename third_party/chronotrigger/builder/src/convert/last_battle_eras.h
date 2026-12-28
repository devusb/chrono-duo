/* last_battle_eras.h: what stands beside the pictures of other times in the last battle (last_battle_eras.c). */
#ifndef CONVERT_LAST_BATTLE_ERAS_H
#define CONVERT_LAST_BATTLE_ERAS_H

#include "field_sides.h"

enum {
    ERA_COUNT = 5, ERA_PALETTES = 3, ERA_CELL_BYTES = 6,        /* tile, palette, priority, flipped across, flipped down */
    ERA_CELLS = 32, ERA_AROUND = 28,            /* cells across and down, and how many are added on each side */
    ERA_WIDE = ERA_CELLS + 2 * ERA_AROUND
};

/* The map of a picture with its sides: ERA_CELLS rows of ERA_WIDE cells; its new tiles are added to `tiles`. `cells`, `art`
 * (1024 tiles) and `colours` are the picture's own. */
Bytes last_battle_eras_wide(SideMaps *maps, int era, const u8 *cells, const u8 *art, int (*colours)[16], Blocks *tiles);

#endif
