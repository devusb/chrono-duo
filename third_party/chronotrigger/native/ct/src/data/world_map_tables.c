/* world_map_tables.c: what the world maps are made of, bound to its sections. */
#include "data/world_map_tables.h"

BlockSet world_tile_blocks;
BlockSet world_sprite_blocks;
BlockSet world_colour_blocks;
const u16 (*world_fixed_colours)[16];
const WorldBigTiles *world_big_tiles;
const WorldMaps *world_maps;
const WorldGroundKinds *world_ground_kinds;
const WorldRegions *world_regions;
BlockSet world_layer_3_maps;
BlockSet world_long_layer_3_maps;
const Tile *world_wide_clouds_tiles;
u32 world_wide_clouds_tile_count;
const Cell *world_wide_clouds;
const WorldRecord *world_records;
const WorldExit *world_exits;
const WorldEvent *world_events;
const WorldMark *world_marks;
BlockSet world_place_names;

void data_bind_world_map(void)
{
    world_tile_blocks = data_blocks("world_tile_blocks", 0);
    world_sprite_blocks = data_blocks("world_sprite_blocks", 0);
    world_colour_blocks = data_blocks("world_colour_blocks", 0);
    world_fixed_colours = data_section("world_fixed_colours", sizeof(u16), FIXED_COLOUR_LINES * 16, NULL);
    DATA_BIND(world_big_tiles, "world_big_tiles", 0);
    DATA_BIND(world_maps, "world_maps", WORLDS);
    DATA_BIND(world_ground_kinds, "world_ground_kinds", 0);
    DATA_BIND(world_regions, "world_regions", 0);
    world_layer_3_maps = data_blocks("world_layer_3_maps", 0);
    world_long_layer_3_maps = data_blocks("world_long_layer_3_maps", 0);
    world_wide_clouds_tiles = data_section("world_wide_clouds_tiles", sizeof(Tile), 0, &world_wide_clouds_tile_count);
    DATA_BIND(world_wide_clouds, "world_wide_clouds", WIDE_CLOUDS_COLUMNS * WIDE_CLOUDS_ROWS);
    DATA_BIND(world_records, "world_records", WORLDS);
    DATA_BIND(world_exits, "world_exits", 0);
    DATA_BIND(world_events, "world_events", 0);
    DATA_BIND(world_marks, "world_marks", 0);
    world_place_names = data_blocks("world_place_names", PLACE_NAMES);
}
