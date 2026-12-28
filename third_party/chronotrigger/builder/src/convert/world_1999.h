/* world_1999.h: the land around the map of the year 1999 (world_1999.c). */
#ifndef CONVERT_WORLD_1999_H
#define CONVERT_WORLD_1999_H

#include "base.h"

enum {
    MAP_WIDE = 96, MAP_HIGH = 64, MAP_BYTES = 2 * MAP_WIDE * MAP_HIGH,  /* big tiles: a map, of two layers */
    BIG_TILES = 256, BIG_WORDS = 2 * BIG_TILES * 4,                     /* a set of them for one layer; the cells of both */
    BIG_DOTS = 256,                             /* of a big tile */
    OLD_WORLD = 0, NEW_WORLD = 7,               /* the worlds of 1000 and 1999 */
    OLD_MAP = 0, NEW_MAP = 2                    /* and which of the maps they have */
};

/* The 1024 tiles that the seven blocks of a world's record are for its layers 1 and 2, a byte a dot. */
u8 *world_tiles_of(const u8 *record, const Blocks *blocks);
/* The picture of each big tile of a world, for both layers: its dots, each a colour, or -1 where nothing is. */
int *world_1999_big_tiles(const u8 *record, const Blocks *blocks, const u8 *big, const u8 *colours, int colour_count);
/* Puts its land around the map of 1999. `old_look`, `new_look`: the big tiles of the worlds of 1000 and of 1999. */
void world_1999_whole_map(u8 *new_map, const u8 *old_map, const int *old_look, const int *new_look);

#endif
