/* scene_race_tables.c: the bike race, bound to its sections. */
#include "data/scene_race_tables.h"

const u16 *race_colours, *race_steer_buttons, *race_equal_digits;
const Tile *race_land_tiles, *race_city_tiles;
const u8 *race_land, *race_player_pictures, *race_rival_pictures;
const Tile *race_mountain_tiles, *race_sky_tiles, *race_bike_tiles, *race_sprite_tiles;
u32 race_mountain_tile_count, race_sky_tile_count, race_bike_tile_count, race_sprite_tile_count;
const Cell *race_mountains, *race_sky;
const Tile *race_wide_land_tiles;
u32 race_wide_land_tile_count;
const u16 *race_wide_land;
const Tile *race_wide_city_tiles, *race_wide_mountain_tiles, *race_wide_sky_tiles;
u32 race_wide_mountain_tile_count, race_wide_sky_tile_count;
const Cell *race_wide_mountains, *race_wide_sky;
const ScenePart *race_large_parts, *race_small_parts, *race_boosts, *race_markers;

void data_bind_scene_race(void)
{
    DATA_BIND(race_colours, "race_colours", RACE_COLOURS);
    DATA_BIND(race_land_tiles, "race_land_tiles", RACE_LAND_TILES);
    DATA_BIND(race_land, "race_land", RACE_LAND_CELLS * RACE_LAND_CELLS);
    DATA_BIND(race_city_tiles, "race_city_tiles", RACE_CITY_BLOCKS * RACE_CITY_WIDE * RACE_CITY_HIGH);
    race_mountain_tiles = data_section("race_mountain_tiles", sizeof(Tile), 0, &race_mountain_tile_count);
    race_sky_tiles = data_section("race_sky_tiles", sizeof(Tile), 0, &race_sky_tile_count);
    race_bike_tiles = data_section("race_bike_tiles", sizeof(Tile), 0, &race_bike_tile_count);
    race_sprite_tiles = data_section("race_sprite_tiles", sizeof(Tile), 0, &race_sprite_tile_count);
    DATA_BIND(race_mountains, "race_mountains", RACE_HORIZON_CELLS * RACE_MOUNTAIN_ROWS);
    DATA_BIND(race_sky, "race_sky", RACE_HORIZON_CELLS * RACE_SKY_ROWS);
    race_wide_land_tiles = data_section("race_wide_land_tiles", sizeof(Tile), 0, &race_wide_land_tile_count);
    DATA_BIND(race_wide_land, "race_wide_land", RACE_LAND_CELLS * RACE_LAND_CELLS);
    DATA_BIND(race_wide_city_tiles, "race_wide_city_tiles", RACE_CITY_BLOCKS * RACE_CITY_WIDE * RACE_CITY_HIGH);
    race_wide_mountain_tiles = data_section("race_wide_mountains_tiles", sizeof(Tile), 0,
                                            &race_wide_mountain_tile_count);
    race_wide_sky_tiles = data_section("race_wide_sky_tiles", sizeof(Tile), 0, &race_wide_sky_tile_count);
    DATA_BIND(race_wide_mountains, "race_wide_mountains", RACE_HORIZON_CELLS * RACE_MOUNTAIN_ROWS);
    DATA_BIND(race_wide_sky, "race_wide_sky", RACE_HORIZON_CELLS * RACE_SKY_ROWS);
    DATA_BIND(race_player_pictures, "race_player_pictures", RACE_STEERS * RACE_PHASES * RACE_WAYS);
    DATA_BIND(race_rival_pictures, "race_rival_pictures", RACE_PHASES * RACE_WAYS);
    DATA_BIND(race_large_parts, "race_large_parts", RACE_LARGE_PARTS);
    DATA_BIND(race_small_parts, "race_small_parts", RACE_SMALL_PARTS);
    DATA_BIND(race_boosts, "race_boosts", RACE_BOOST_LOOKS);
    DATA_BIND(race_markers, "race_markers", RACE_MARKS);
    DATA_BIND(race_steer_buttons, "race_steer_buttons", 2 * RACE_WAYS);
    DATA_BIND(race_equal_digits, "race_equal_digits", RACE_EQUAL_DIGITS);
}
