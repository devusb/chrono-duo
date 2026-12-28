/* scene_turning_tables.c: the turning picture and the planet's edge, bound to their sections. */
#include "data/scene_turning_tables.h"

const Tile *turning_tiles;
u32 turning_tile_count;
const Cell *turning_map;
const u16 *turning_colours, *turning_sprite_colours;
const Tile *turning_sprite_tiles;
u32 turning_sprite_tile_count;
const ScenePart *turning_edge;
const ScenePart *turning_edge_beyond;
u32 turning_edge_beyond_count;

void data_bind_scene_turning(void)
{
    turning_tiles = data_section("turning_tiles", sizeof(Tile), 0, &turning_tile_count);
    DATA_BIND(turning_map, "turning_map", TURNING_COLUMNS * TURNING_ROWS);
    DATA_BIND(turning_colours, "turning_colours", TURNING_COLOURS);
    DATA_BIND(turning_sprite_colours, "turning_sprite_colours", TURNING_SPRITE_COLOURS);
    turning_sprite_tiles = data_section("turning_sprite_tiles", sizeof(Tile), 0, &turning_sprite_tile_count);
    DATA_BIND(turning_edge, "turning_edge", TURNING_EDGE_PARTS);
    turning_edge_beyond = data_section("turning_edge_beyond", sizeof(ScenePart), 0, &turning_edge_beyond_count);
}
