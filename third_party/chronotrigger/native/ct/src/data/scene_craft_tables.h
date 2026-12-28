/* scene_craft_tables.h: the flight under the ground: the glowing rock, the craft from the inside and from the
   outside. */
#ifndef CT_SCENE_CRAFT_TABLES_H
#define CT_SCENE_CRAFT_TABLES_H

#include "data/scene_core_tables.h"
#include "video/picture.h"

enum {
    CRAFT_ROCK_FIRST = 128, CRAFT_ROCK_TILES = 128, CRAFT_ROCK_CELLS = 128,     /* the rock's first tile; its map, each
                                                                                   way */
    CRAFT_COLOURS = 0xD0,
    CRAFT_CABIN_FIRST = 0x40,           /* tile: of the cabin's own map and of its sprites */
    CRAFT_CABIN_COLUMNS = 32, CRAFT_CABIN_ROWS = 7,
    CRAFT_SIDE_WIDE = 8, CRAFT_SIDE_HIGH = 2,   /* tiles: the craft from the side */
    CRAFT_TURNS_FIRST = 0x100,          /* tile */
    CRAFT_GLOWS = 4, CRAFT_SPARKS = 8,  /* the second: four pairs */
    CRAFT_MOTION_STEP = 2               /* numbers: frames, and which of craft_turns */
};
/* craft_parts */
enum { CRAFT_PART_SPARKS, CRAFT_PART_ABOVE, CRAFT_PART_BELOW, CRAFT_PARTS };

extern const Tile *craft_rock_tiles;
extern const u8 *craft_rock_map;
extern const u16 *craft_colours;
extern const Tile *craft_cabin_tiles, *craft_side_tiles, *craft_turn_tiles;
extern u32 craft_cabin_tile_count, craft_turn_tile_count;
extern const Cell *craft_cabin_map;
extern const ScenePart *craft_glows;    /* tiles and looks alone */
extern const ScenePart *craft_sparks;
extern const ScenePart *craft_parts;    /* the cabin's sprites, by CRAFT_PART_ */
extern const u16 *craft_parts_starts;
extern const u8 *craft_motion;
extern u32 craft_motion_steps;
extern const ScenePart *craft_turns;    /* the craft as it banks */
extern const u16 *craft_turns_starts;

#endif
