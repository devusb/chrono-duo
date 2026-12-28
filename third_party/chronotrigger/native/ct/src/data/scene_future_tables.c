/* scene_future_tables.c: the refused future's picture and words, bound to their sections. */
#include "data/scene_future_tables.h"

const Tile *scene_letter_pictures;
const Tile *future_light_tiles;
u32 future_light_tile_count;
const Tile *future_tiles;
u32 future_tile_count;
const Cell *future_map;
const u16 *future_colours, *future_letter_colours;
const u16 (*future_goals)[FUTURE_GOAL_COLOURS];
const ScenePart *future_light;
const u8 *future_text;

void data_bind_scene_future(void)
{
    DATA_BIND(scene_letter_pictures, "scene_letter_pictures", LETTER_PICTURES);
    future_light_tiles = data_section("future_light_tiles", sizeof(Tile), 0, &future_light_tile_count);
    future_tiles = data_section("future_tiles", sizeof(Tile), 0, &future_tile_count);
    DATA_BIND(future_map, "future_map", FUTURE_MAP_CELLS * FUTURE_MAP_CELLS);
    DATA_BIND(future_colours, "future_colours", FUTURE_COLOURS);
    future_goals = data_section("future_goals", sizeof(u16), FUTURE_GOALS * FUTURE_GOAL_COLOURS, NULL);
    DATA_BIND(future_letter_colours, "future_letter_colours", FUTURE_LETTER_COLOURS);
    DATA_BIND(future_light, "future_light", 1);
    future_text = data_section("future_text", 1, 0, NULL);
}
