/* scene_flight_tables.c: the ending flight, bound to its sections. */
#include "data/scene_flight_tables.h"

const Tile *flight_land_tiles;
const u8 *flight_night_map, *flight_day_map;
const u16 *flight_night_colours, *flight_sprite_colours, *flight_more_colours;
const u16 (*flight_day_colours)[FLIGHT_DAY_COLOURS];
const Tile *firework_tiles;
const u8 (*firework_steps)[2];
const u16 *firework_motions;
const ScenePart *firework_parts;
const u16 *firework_parts_starts;
const Tile *ready_tiles;
const u16 *ready_tile_starts;
const ReadySize *ready_sizes;
const ScenePart *ready_parts;
const u16 *ready_parts_starts;
const Tile *flyer_tiles;
const u16 *flyer_colours;
const Tile *moon_tiles;
u32 moon_tile_count;
const u8 *moon_map;
const Tile *cloud_tiles;
u32 cloud_tile_count;
const Cell *cloud_map, *cloud_far_map;
const u16 *cloud_colours;
const Tile *cloud_wide_tiles, *cloud_wide_far_tiles;
u32 cloud_wide_tile_count, cloud_wide_far_tile_count;
const Cell *cloud_wide_map, *cloud_wide_far_map;
const Tile *star_dust_tiles;
const u16 *star_dust_colours, *falling_star_colours;
const ScenePart *falling_star;
const u8 *flight_names;
u32 flight_names_size;

void data_bind_scene_flight(void)
{
    enum { NIGHT = FLIGHT_NIGHT_CELLS * FLIGHT_NIGHT_ROWS, DAY = FLIGHT_DAY_CELLS * FLIGHT_DAY_CELLS };

    DATA_BIND(flight_land_tiles, "flight_land_tiles", FLIGHT_LAND_TILES);
    DATA_BIND(flight_night_map, "flight_night_map", NIGHT);
    DATA_BIND(flight_day_map, "flight_day_map", DAY);
    DATA_BIND(flight_night_colours, "flight_night_colours", FLIGHT_NIGHT_COLOURS);
    flight_day_colours = data_section("flight_day_colours", sizeof(u16), FLIGHT_DAY_LIGHTS * FLIGHT_DAY_COLOURS, NULL);
    DATA_BIND(flight_sprite_colours, "flight_sprite_colours", FLIGHT_SPRITE_COLOURS);
    DATA_BIND(flight_more_colours, "flight_more_colours", FLIGHT_MORE_COLOURS);
    DATA_BIND(firework_tiles, "firework_tiles", FIREWORK_TILES);
    firework_steps = data_section("firework_steps", 1, 0, NULL);
    DATA_BIND(firework_motions, "firework_motions", FIREWORK_LAST + 2);
    firework_parts = data_section("firework_parts", sizeof(ScenePart), 0, NULL);
    firework_parts_starts = data_section("firework_parts_starts", sizeof(u16), 0, NULL);
    ready_tiles = data_section("ready_tiles", sizeof(Tile), 0, NULL);
    DATA_BIND(ready_tile_starts, "ready_tile_starts", READY_PICTURES + 1);
    ready_sizes = data_section("ready_sizes", sizeof(u16), 2 * READY_PICTURES, NULL);
    ready_parts = data_section("ready_parts", sizeof(ScenePart), 0, NULL);
    DATA_BIND(ready_parts_starts, "ready_parts_starts", READY_PICTURES + 1);
    DATA_BIND(flyer_tiles, "flyer_tiles", FLYER_TILES);
    DATA_BIND(flyer_colours, "flyer_colours", FLYER_COLOURS);
    moon_tiles = data_section("moon_tiles", sizeof(Tile), 0, &moon_tile_count);
    DATA_BIND(moon_map, "moon_map", MOON_CELLS * MOON_CELLS);
    cloud_tiles = data_section("cloud_tiles", sizeof(Tile), 0, &cloud_tile_count);
    DATA_BIND(cloud_map, "cloud_map", CLOUD_COLUMNS * CLOUD_ROWS);
    DATA_BIND(cloud_far_map, "cloud_far_map", CLOUD_COLUMNS * CLOUD_FAR_ROWS);
    cloud_wide_tiles = data_section("cloud_wide_map_tiles", sizeof(Tile), 0, &cloud_wide_tile_count);
    cloud_wide_far_tiles = data_section("cloud_wide_far_map_tiles", sizeof(Tile), 0, &cloud_wide_far_tile_count);
    DATA_BIND(cloud_wide_map, "cloud_wide_map", CLOUD_WIDE_COLUMNS * CLOUD_ROWS);
    DATA_BIND(cloud_wide_far_map, "cloud_wide_far_map", CLOUD_WIDE_COLUMNS * CLOUD_FAR_ROWS);
    DATA_BIND(cloud_colours, "cloud_colours", CLOUD_COLOURS);
    DATA_BIND(star_dust_tiles, "star_dust_tiles", STAR_DUST_CELLS * STAR_DUST_CELLS);
    DATA_BIND(star_dust_colours, "star_dust_colours", 16);
    DATA_BIND(falling_star_colours, "falling_star_colours", 16);
    DATA_BIND(falling_star, "falling_star", FALLING_STAR_PARTS);
    flight_names = data_section("flight_names", 1, 0, &flight_names_size);
}
