/* scene_turning_tables.h: the picture that turns before the stars, and the edge of the planet it falls to. */
#ifndef CT_SCENE_TURNING_TABLES_H
#define CT_SCENE_TURNING_TABLES_H

#include "data/scene_core_tables.h"
#include "video/picture.h"

enum {
    TURNING_COLUMNS = 64, TURNING_ROWS = 7,
    TURNING_COLOURS = 16, TURNING_SPRITE_COLOURS = 32,
    TURNING_EDGE_PARTS = 27
};

extern const Tile *turning_tiles;       /* the plane's */
extern u32 turning_tile_count;
extern const Cell *turning_map;
extern const u16 *turning_colours, *turning_sprite_colours;
extern const Tile *turning_sprite_tiles;        /* the edge's, the stars' from STAR_TILE on, and those of the edge
                                                   beyond */
extern u32 turning_sprite_tile_count;
extern const ScenePart *turning_edge;   /* on the screen */
extern const ScenePart *turning_edge_beyond;    /* and round it: from the same point */
extern u32 turning_edge_beyond_count;

#endif
