/*
 * field_places_tables.h: the places: for each a record that says which of the sets below it is made of; the layouts of their
 * maps; the map tiles; the dots; the colours; the exits and the chests. The scripts are in field_scripts_tables.h, what moves
 * by itself in field_moving_tables.h.
 */
#ifndef CT_FIELD_PLACES_TABLES_H
#define CT_FIELD_PLACES_TABLES_H

#include "data/data.h"
#include "video/picture.h"

enum { PLACES = 512, PLACE_HAS_NONE = 0xFF };

typedef struct ScrollLimits { u8 left, right, top, bottom; } ScrollLimits;  /* first and last tile that may be seen */

/* A place's record. A set can be PLACE_HAS_NONE. */
typedef struct PlaceRecord {
    u8 song;                            /* 0xFF: the one that plays goes on; else bit 7: only if it is another (field_sound.c) */
    u8 tile_set;                        /* of place_tile_sets, ground_sheet_sets and place_moving_tiles */
    u8 over_set;                        /* layer 3's: of place_over_sets and over_sheets */
    u8 colours;                         /* of place_colours and place_moving_colours */
    u16 layout;                         /* place_layouts */
    u16 script;                         /* place_scripts */
    ScrollLimits limits;
    bool no_limits;                     /* the whole of layer 1 may be seen */
} PlaceRecord;
_Static_assert(sizeof(PlaceRecord) == 14, "as the converter writes it");

/* ---- the ground: what a tile is to walk on ---- */

/* A tile has two grounds and a shape that says where each is. */
typedef enum GroundShape {
    GROUND_FIRST,                       /* all of it is the first */
    GROUND_SECOND,                      /* or the second */
    GROUND_SLOPE,                       /* 22 slanting lines between the two: ground_slopes[shape - GROUND_SLOPE] */
    GROUND_LEFT_HALF = 24,              /* the second is only in the part named */
    GROUND_UPPER_HALF,
    GROUND_LOWER_LEFT, GROUND_LOWER_RIGHT, GROUND_UPPER_RIGHT, GROUND_UPPER_LEFT,
    GROUND_LADDER                       /* all of it the first; up and down there it goes a dot a frame, never two. The others
                                           up to 63 are the first too */
} GroundShape;
enum { HEIGHT_CLOSED = 0, HEIGHT_ANY = 3 };     /* 1 and 2 are two storeys */
typedef struct GroundLevel {
    u8 height;
    bool apart;                         /* open to a leader on any height but HEIGHT_ANY, who keeps the height he is on */
} GroundLevel;

typedef enum PushWay { PUSH_UP, PUSH_DOWN, PUSH_LEFT, PUSH_RIGHT } PushWay;

typedef struct MapGround {
    u8 shape;                           /* GroundShape */
    u8 push_way;                        /* PushWay */
    u8 push_step;                       /* 0, or how far it moves who stands there: half a dot, one or two, as a step */
    bool door;                          /* a door opens when the leader comes to it */
    bool upper_in_front;                /* the upper part of who stands there is drawn before layer 1 and 2's high tiles */
    bool square_closed;                 /* no square for a battle's ground effects */
    GroundLevel levels[2];              /* of the two grounds */
    bool lower_in_front;                /* as above, the lower part */
    bool closed_to_objects;             /* to all who are not the leader, and to things that are pushed */
} MapGround;
_Static_assert(sizeof(MapGround) == 12, "as the converter writes it");

/* ---- the layouts ---- */

typedef struct PlaceLayout {
    u32 tiles[3];                       /* each layer's first in layout_tiles, row by row */
    u32 ground;                         /* the first in layout_ground, of layer 1's size */
    struct { u8 columns, rows; } sizes[3];      /* tiles: 16, 32, 48 or 64 */
    bool has_layer_3;
    bool own_2, own_3;                  /* the layer does not go along with the view */
    bool half_speed_2;                  /* it goes half as far */
    s8 drift_2_x, drift_2_y, drift_3_x, drift_3_y;      /* steps of their own, in 16ths of a dot; 0 changes nothing */
    u8 main, sub;                       /* SHOW_ bits */
    u8 mixing;                          /* FieldMixingOf */
} PlaceLayout;
_Static_assert(sizeof(PlaceLayout) == 36, "as the converter writes it");

/* ---- exits and chests ---- */

typedef struct PlaceExit {
    u8 column, row;                     /* its first tile, and how many there are, to the right or down */
    u8 length;
    bool down;
    u16 place;                          /* where it leads to, as an Arrival (system/game.h) */
    u8 to_column, to_row, facing;
    u8 end;                             /* fills it up */
} PlaceExit;

typedef enum ChestHolds { CHEST_ITEM, CHEST_MONEY, CHEST_NOTHING } ChestHolds;  /* the last opens and says nothing */
typedef struct PlaceChest {
    u8 column, row;
    u8 holds;                           /* ChestHolds */
    u8 end;                             /* fills it up */
    u16 what;                           /* the item, or how much money */
    u16 number;                         /* of all the game's: its bit in game.story from STORY_CHESTS on */
} PlaceChest;
_Static_assert(sizeof(PlaceExit) == 10 && sizeof(PlaceChest) == 8, "as the converter writes them");

/* ---- the tables ---- */

enum {
    PLACE_LAYOUTS = 201, PLACE_TILE_SETS = 64, PLACE_OVER_SETS = 32, PLACE_SHEETS = 224,
    SHEETS_A_SET = 8,                   /* six for the ground, then two of pictures of moving tiles */
    SET_TILES = 512, OVER_SET_TILES = 256,
    PLACE_PALETTES = 7, PLACE_PALETTE_COLOURS = 15
};

extern const PlaceRecord *place_records;
extern const PlaceLayout *place_layouts;
extern const u16 *layout_tiles;         /* 0 to 511 in layers 1 and 2, 0 to 255 in layer 3 */
extern const u16 *layout_ground;        /* numbers in ground_kinds */
extern const MapGround *ground_kinds;
typedef struct MapTile { Cell cells[4]; } MapTile;      /* upper left, upper right, lower left, lower right */
extern BlockSet place_tile_sets;        /* MapTiles: SET_TILES in each */
extern BlockSet place_over_sets;        /* OVER_SET_TILES in each */
extern const u8 (*ground_sheet_sets)[SHEETS_A_SET];     /* which sheets a tile set is drawn with; PLACE_HAS_NONE */
extern BlockSet ground_sheets, over_sheets;             /* Tiles: of 16 colours, and of 4 */
extern const u16 (*place_colours)[PLACE_PALETTES][PLACE_PALETTE_COLOURS];       /* 1 to 15 of the palettes 1 to 7 */
extern BlockSet place_exits;            /* PlaceExits */
extern BlockSet place_chests;           /* PlaceChests */

static inline const MapTile *map_tile_set(unsigned set) { return (const MapTile *)(const void *)block(&place_tile_sets, set).at; }
static inline const MapTile *map_over_set(unsigned set) { return (const MapTile *)(const void *)block(&place_over_sets, set).at; }
static inline const PlaceExit *exits_of(unsigned place, unsigned *count)
{
    Bytes list = block(&place_exits, place);

    *count = list.size / sizeof(PlaceExit);
    return (const PlaceExit *)(const void *)list.at;
}
static inline const PlaceChest *chests_of(unsigned place, unsigned *count)
{
    Bytes list = block(&place_chests, place);

    *count = list.size / sizeof(PlaceChest);
    return (const PlaceChest *)(const void *)list.at;
}

void data_bind_field_places(void);

#endif
