/* scene_race_tables.h: the bike race: the land with the road, the horizon, the bikes from all sides, the gauges. */
#ifndef CT_SCENE_RACE_TABLES_H
#define CT_SCENE_RACE_TABLES_H

#include "data/scene_core_tables.h"
#include "video/picture.h"

enum {
    RACE_COLOURS = 256,
    RACE_LAND_CELLS = 512, RACE_LAND_TILES = 128,       /* the land's map, each way */
    RACE_START_TILE = 0,                /* a piece of the white line across the road */
    RACE_HORIZON_CELLS = 256,           /* how long the layers on the horizon are */
    RACE_CITY_BLOCKS = 16, RACE_CITY_WIDE = 16, RACE_CITY_HIGH = 2,     /* cells: the pieces that the city is drawn in
                                                                           */
    RACE_MOUNTAIN_ROWS = 3, RACE_SKY_ROWS = 12,
    RACE_BIKE_SIDE = 4,                 /* cells: a picture of a bike, four of them beside each other */
    RACE_WAYS = 8,                      /* that a bike is seen from */
    RACE_PHASES = 2,                    /* pictures of its wheels */
    RACE_STEERS = 3,                    /* the player's: straight on, to the right, to the left of the road */
    RACE_EQUAL_DIGITS = 11
};
/* race_large_parts */
enum { RACE_PART_GOAL, RACE_PART_START = 2, RACE_PART_TITLE = 4, RACE_PART_GAUGE, RACE_LARGE_PARTS };
enum { RACE_SMALL_PARTS = 3 };
enum { RACE_BOOST_READY, RACE_BOOST_WAITS, RACE_BOOST_LOOKS };          /* race_boosts */
enum { RACE_MARK_PLAYER, RACE_MARK_RIVAL, RACE_MARKS };                 /* race_markers */

extern const u16 *race_colours;
extern const Tile *race_land_tiles;
extern const u8 *race_land;
/* The land for a large window, in which no large thing is there twice: as large, the tiles above and more. */
extern const Tile *race_wide_land_tiles;
extern u32 race_wide_land_tile_count;
extern const u16 *race_wide_land;
extern const Tile *race_city_tiles;     /* of 256 colours, block after block */
extern const Tile *race_mountain_tiles, *race_sky_tiles, *race_bike_tiles, *race_sprite_tiles;
extern u32 race_mountain_tile_count, race_sky_tile_count, race_bike_tile_count, race_sprite_tile_count;
extern const Cell *race_mountains, *race_sky;   /* rows of RACE_HORIZON_CELLS */
/* The same horizon for a wide window, put together anew so that nothing stands out twice in it. The sky's tiles are of
   256 colours. */
extern const Tile *race_wide_city_tiles, *race_wide_mountain_tiles, *race_wide_sky_tiles;
extern u32 race_wide_mountain_tile_count, race_wide_sky_tile_count;
extern const Cell *race_wide_mountains, *race_wide_sky;
extern const u8 *race_player_pictures;  /* [steers][phase][way], in race_bike_tiles */
extern const u8 *race_rival_pictures;   /* [phase][way] */
extern const ScenePart *race_large_parts, *race_small_parts, *race_boosts, *race_markers;
extern const u16 *race_steer_buttons;   /* [to the left of the road or to the right][way]: toward the lower places first
                                           */
extern const u16 *race_equal_digits;    /* numbers of points that are worth a mark */

#endif
