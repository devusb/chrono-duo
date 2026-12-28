/* scene_flight_tables.h: the ending flight: the lands under it, the moon and the clouds, balloons, fireworks, the
   flyer. */
#ifndef CT_SCENE_FLIGHT_TABLES_H
#define CT_SCENE_FLIGHT_TABLES_H

#include "data/scene_core_tables.h"
#include "video/picture.h"

enum {
    FLIGHT_LAND_TILES = 256,            /* of 256 colours; both lands have them */
    FLIGHT_NIGHT_CELLS = 64, FLIGHT_NIGHT_ROWS = 128,   /* the island: across, down */
    FLIGHT_DAY_CELLS = 256,             /* the land by day, each way: made larger than it was */
    FLIGHT_NIGHT_COLOURS = 128, FLIGHT_DAY_COLOURS = 128, FLIGHT_DAY_LIGHTS = 3,
    FLIGHT_SPRITE_COLOURS = 32,         /* from colour 128 on */
    FLIGHT_MORE_COLOURS = 48,           /* from colour 192 on */
    FIREWORK_TILES = 256, FIREWORK_CHOICE = 4,  /* so many motions to choose from; the one after them ends it all */
    FIREWORK_LAST = 5,
    READY_PICTURES = 4,                 /* balloons and what else is drawn whole */
    READY_FIRST_TILE = 0x180,           /* in the lists of each */
    FLYER_TILES = 224, FLYER_LARGE_SIDE = 4, FLYER_WIDE = 4, FLYER_HIGH = 2,    /* tiles: from above; and one of the
                                                                                   turns */
    FLYER_TURNS_FIRST = 64,             /* tile; four of them side by side */
    FLYER_TURNS = 32,                   /* round a circle; those past the half are mirrored */
    FLYER_COLOURS = 16,
    MOON_CELLS = 64,
    CLOUD_COLUMNS = 32, CLOUD_ROWS = 4, CLOUD_FAR_ROWS = 6, CLOUD_COLOURS = 48,
    CLOUD_WIDE_COLUMNS = 128,           /* the clouds for a wide window */
    STAR_DUST_CELLS = 4,                /* each way */
    FALLING_STAR_PARTS = 8
};

typedef struct ReadySize { u16 wide, high; } ReadySize;

extern const Tile *flight_land_tiles;
extern const u8 *flight_night_map, *flight_day_map;
extern const u16 *flight_night_colours, *flight_sprite_colours, *flight_more_colours;
extern const u16 (*flight_day_colours)[FLIGHT_DAY_COLOURS];
extern const Tile *firework_tiles;
extern const u8 (*firework_steps)[2];   /* frames, and which of firework_parts */
extern const u16 *firework_motions;     /* where each begins */
extern const ScenePart *firework_parts;
extern const u16 *firework_parts_starts;
extern const Tile *ready_tiles;
extern const u16 *ready_tile_starts;
extern const ReadySize *ready_sizes;    /* dots */
extern const ScenePart *ready_parts;
extern const u16 *ready_parts_starts;
extern const Tile *flyer_tiles;
extern const u16 *flyer_colours;
extern const Tile *moon_tiles;
extern u32 moon_tile_count;
extern const u8 *moon_map;
extern const Tile *cloud_tiles;
extern u32 cloud_tile_count;
extern const Cell *cloud_map, *cloud_far_map;
extern const u16 *cloud_colours;
/* Both rows of clouds put together anew for a wide window, so that none is there twice; each with tiles of its own. */
extern const Tile *cloud_wide_tiles, *cloud_wide_far_tiles;
extern u32 cloud_wide_tile_count, cloud_wide_far_tile_count;
extern const Cell *cloud_wide_map, *cloud_wide_far_map;
extern const Tile *star_dust_tiles;
extern const u16 *star_dust_colours, *falling_star_colours;
extern const ScenePart *falling_star;
extern const u8 *flight_names;
extern u32 flight_names_size;

#endif
