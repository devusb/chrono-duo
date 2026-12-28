/* world_dial_tables.c: the dial and the map of the era, bound to their sections. */
#include "data/world_dial_tables.h"

const Tile *dial_sprite_tiles;
u32 dial_sprite_tile_count;
const u16 *dial_colours;
const u8 (*dial_ground)[DIAL_GROUND_SIDE];
const Tile *dial_ground_tiles;
const u16 (*dial_places)[ERAS];
const s16 *dial_angles;
const DialCorner *dial_needle;
const DialSign *dial_signs;
const Tile *era_map_sprite_tiles;
const u16 *era_map_colours;
const EraMapSize *era_map_sizes;
const u16 *era_map_name_places;
const u8 *era_map_names;

void data_bind_world_dial(void)
{
    dial_sprite_tiles = data_section("dial_sprite_tiles", sizeof(Tile), 0, &dial_sprite_tile_count);
    DATA_BIND(dial_colours, "dial_colours", 256);
    DATA_BIND(dial_ground, "dial_ground", DIAL_GROUND_SIDE);
    DATA_BIND(dial_ground_tiles, "dial_ground_tiles", DIAL_GROUND_TILES);
    dial_places = data_section("dial_places", sizeof(u16), 2 * ERAS, NULL);
    DATA_BIND(dial_angles, "dial_angles", ERAS);
    DATA_BIND(dial_needle, "dial_needle", NEEDLE_CORNERS);
    DATA_BIND(dial_signs, "dial_signs", ERAS);
    DATA_BIND(era_map_sprite_tiles, "era_map_sprite_tiles", 2);
    DATA_BIND(era_map_colours, "era_map_colours", 16);
    DATA_BIND(era_map_sizes, "era_map_sizes", ERA_MAP_TURN_STEPS);
    DATA_BIND(era_map_name_places, "era_map_name_places", WORLDS);
    DATA_BIND(era_map_names, "era_map_names", WORLDS);
}
