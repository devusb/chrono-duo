/* scene_future_tables.h: the planet of the future that was refused, its lights and its words. */
#ifndef CT_SCENE_FUTURE_TABLES_H
#define CT_SCENE_FUTURE_TABLES_H

#include "data/scene_core_tables.h"
#include "video/picture.h"

enum {
    LETTER_PICTURES = 128,              /* the letters made of sprites; the ending flight has them too */
    FUTURE_MAP_CELLS = 32,              /* each way */
    FUTURE_COLOURS = 224,               /* from colour 16 on */
    FUTURE_GOAL_COLOURS = 240, FUTURE_GOALS = 2,
    FUTURE_LETTER_COLOURS = 16          /* from colour 224 on */
};

extern const Tile *scene_letter_pictures;
extern const Tile *future_light_tiles;
extern u32 future_light_tile_count;
extern const Tile *future_tiles;        /* of 256 colours */
extern u32 future_tile_count;
extern const Cell *future_map;
extern const u16 *future_colours, *future_letter_colours;
extern const u16 (*future_goals)[FUTURE_GOAL_COLOURS];  /* by a colour's number: the planet as it grows dark, and burnt
                                                           */
extern const ScenePart *future_light;
extern const u8 *future_text;

#endif
