/*
 * world_map_tables.h: what the eight world maps are made of. A world is 96 by 64 big tiles on each of two layers and
 * goes round at its edges; a big tile is four small ones.
 */
#ifndef CT_WORLD_MAP_TABLES_H
#define CT_WORLD_MAP_TABLES_H

#include "data/data.h"
#include "data/world_script_tables.h"
#include "video/picture.h"

enum {
    WORLD_BIG_COLUMNS = 96, WORLD_BIG_ROWS = 64, BIG_TILES = 256,
    WORLD_TILE_PARTS = 7, WORLD_PART_TILES = 128,       /* a world's own tiles come in seven parts */
    WORLD_SPRITE_PARTS = 4,
    NO_BLOCK = 0x80
};

/* Numbers in the lists below; NO_BLOCK: what was there stays. */
typedef struct WorldRecord {
    u8 tiles[WORLD_TILE_PARTS];         /* world_tile_blocks */
    u8 layer_3_tiles;                   /* world_tile_blocks */
    u8 colours, second_colours;         /* world_colour_blocks */
    u8 sprites[WORLD_SPRITE_PARTS];     /* world_sprite_blocks */
    u8 big_tiles, maps, ground_kinds, regions;
    u8 layer_3_map;                     /* world_layer_3_maps */
    u8 exits, events, marks;            /* how many */
    u16 first_exit, first_event, first_mark;
} WorldRecord;

/* Tiles of 16 colours, but for the blocks 20, 21 and from 34 on, which have 4 and are for layer 3. */
extern BlockSet world_tile_blocks;
/* Tiles. Block 0 has the walking characters. */
enum { BLOCK_CHARACTERS = 0, BLOCK_MOVING_SPRITES = 1, BLOCK_LATE_SPRITES = 3 };
extern BlockSet world_sprite_blocks;
extern BlockSet world_colour_blocks;    /* u16; block 0: 16 for each character */
enum { COLOURS_OF_CHARACTERS = 0, COLOURS_LATE = 3, COLOURS_SHARED = 18, FIXED_COLOUR_LINES = 3 };
extern const u16 (*world_fixed_colours)[16];    /* all white, all black, and what the sprites' last line has */

/* Each: the upper left, upper right, lower left and lower right small tile of a big one, for layer 1 and layer 2. */
typedef Cell WorldBigTiles[2][BIG_TILES][4];
extern const WorldBigTiles *world_big_tiles;
typedef u8 WorldMaps[2][WORLD_BIG_ROWS][WORLD_BIG_COLUMNS];     /* the big tiles of the two layers */
extern const WorldMaps *world_maps;
typedef u8 WorldGroundKinds[BIG_TILES][4];      /* for each quarter of a big tile of layer 2, in the same order */
extern const WorldGroundKinds *world_ground_kinds;
typedef u8 WorldRegions[WORLD_BIG_ROWS][WORLD_BIG_COLUMNS];     /* 0 to 15 */
extern const WorldRegions *world_regions;
/* Cells, in squares of 32 by 32: the left one, and the right one if there is one. */
extern BlockSet world_layer_3_maps;
/* The same clouds, mist and snow laid out over 256 cells by 32, row by row, for windows that would show the short ones
   twice; empty where there is none. */
enum { LONG_LAYER_3_COLUMNS = 256, LAYER_3_ROWS = 32 };
extern BlockSet world_long_layer_3_maps;
/* Layer 1 of the world over the clouds for a wide window (tools/convert/cloud_field.py), by rows. */
enum { WIDE_CLOUDS_COLUMNS = 96, WIDE_CLOUDS_ROWS = 128 };
extern const Tile *world_wide_clouds_tiles;
extern u32 world_wide_clouds_tile_count;
extern const Cell *world_wide_clouds;

/* The places on a world where something is, by the small tile the leader stands on. */
enum { WORLD_MOST_EXITS = 80, WORLD_MOST_EVENTS = 1, WORLD_MOST_MARKS = 1 };
typedef struct WorldExit {
    bool on;
    u8 x, y;                            /* big tiles */
    u8 name;                            /* world_place_names */
    u16 place;                          /* EXIT_STARTS_SCRIPT: no place, but event script `to_x` */
    u8 facing, to_x, to_y;
} WorldExit;
enum { EXIT_STARTS_SCRIPT = 0x1FF };
typedef struct WorldEvent { bool on; u8 x, y; u8 script; } WorldEvent;          /* world_event_scripts */
typedef struct WorldMark { bool on; u8 x, y; u8 value; } WorldMark;

extern const WorldRecord *world_records;
extern const WorldExit *world_exits;
extern const WorldEvent *world_events;
extern const WorldMark *world_marks;

enum { PLACE_NAMES = 112 };
extern BlockSet world_place_names;      /* texts (world/text.h); 0 is none. The eras' are among them */

#endif
