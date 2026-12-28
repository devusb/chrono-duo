/* scene_craft_tables.c: the flight under the ground, bound to its sections. */
#include "data/scene_craft_tables.h"

const Tile *craft_rock_tiles;
const u8 *craft_rock_map;
const u16 *craft_colours;
const Tile *craft_cabin_tiles, *craft_side_tiles, *craft_turn_tiles;
u32 craft_cabin_tile_count, craft_turn_tile_count;
const Cell *craft_cabin_map;
const ScenePart *craft_glows, *craft_sparks, *craft_parts, *craft_turns;
const u16 *craft_parts_starts, *craft_turns_starts;
const u8 *craft_motion;
u32 craft_motion_steps;

void data_bind_scene_craft(void)
{
    DATA_BIND(craft_rock_tiles, "craft_rock_tiles", CRAFT_ROCK_TILES);
    DATA_BIND(craft_rock_map, "craft_rock_map", CRAFT_ROCK_CELLS * CRAFT_ROCK_CELLS);
    DATA_BIND(craft_colours, "craft_colours", CRAFT_COLOURS);
    craft_cabin_tiles = data_section("craft_cabin_tiles", sizeof(Tile), 0, &craft_cabin_tile_count);
    DATA_BIND(craft_cabin_map, "craft_cabin_map", CRAFT_CABIN_COLUMNS * CRAFT_CABIN_ROWS);
    DATA_BIND(craft_side_tiles, "craft_side_tiles", CRAFT_SIDE_WIDE * CRAFT_SIDE_HIGH);
    craft_turn_tiles = data_section("craft_turn_tiles", sizeof(Tile), 0, &craft_turn_tile_count);
    DATA_BIND(craft_glows, "craft_glows", CRAFT_GLOWS);
    DATA_BIND(craft_sparks, "craft_sparks", CRAFT_SPARKS);
    craft_parts = data_section("craft_parts", sizeof(ScenePart), 0, NULL);
    DATA_BIND(craft_parts_starts, "craft_parts_starts", CRAFT_PARTS + 1);
    craft_motion = data_section("craft_motion", 1, 0, &craft_motion_steps);
    craft_motion_steps /= CRAFT_MOTION_STEP;
    craft_turns = data_section("craft_turns", sizeof(ScenePart), 0, NULL);
    craft_turns_starts = data_section("craft_turns_starts", sizeof(u16), 0, NULL);
}
