/* field_moving_tables.h: the tiles and the colours of a place that move by themselves. */
#ifndef CT_FIELD_MOVING_TABLES_H
#define CT_FIELD_MOVING_TABLES_H

#include "data/data.h"
#include "video/picture.h"

enum { MOVING_TILES = 12, MOVING_TILE_STEPS = 8, MOVING_TILE_GROUP = 4, NO_MOVING_TILE = 0xFFFF };

/* Four tiles of the ground that go through eight pictures of as many tiles each. */
typedef struct MovingTile {
    u16 tile;                           /* the first of the four in field_ground_tiles; NO_MOVING_TILE */
    u16 speeds[MOVING_TILE_STEPS];      /* what the clock goes on by in each step; a step is 512 of it */
    u16 pictures[MOVING_TILE_STEPS];    /* the first tile of each, in moving_tile_sheets */
} MovingTile;
_Static_assert(sizeof(MovingTile) == 34, "as the converter writes it");

/* What a run of colours does (field/field_colours.h). */
typedef enum ColourMove {
    COLOURS_REST,
    COLOURS_IN_ORDER,                   /* go through pictures of themselves, one after the other */
    COLOURS_TURN_LEFT, COLOURS_TURN_RIGHT,      /* change places, one on at each step */
    COLOURS_LIGHTEN, COLOURS_DARKEN,    /* fade to a level of white or black, or back from it */
    COLOURS_LIGHT_WAVE, COLOURS_DARK_WAVE,      /* the same, up and down without end */
    COLOURS_BY_LIST                     /* and above: through pictures in the order of a list */
} ColourMove;

typedef struct PlaceColourMove {
    u8 kind;                            /* ColourMove */
    u8 steps;                           /* before it begins again */
    u8 first, count;                    /* of the 256 colours */
    u8 frames;                          /* a step */
    u8 end;                             /* fills it up */
    u16 pictures;                       /* the first colour of the first picture, in moving_colour_pictures */
    u16 list;                           /* in moving_colour_lists: the number of the picture for each step */
} PlaceColourMove;
_Static_assert(sizeof(PlaceColourMove) == 10, "as the converter writes it");

enum { PLACE_COLOUR_MOVES = 6, PLACE_COLOUR_MOVE_SETS = 88 };

extern BlockSet moving_tile_sheets;                             /* Tiles, by the place's tile set */
extern const MovingTile (*place_moving_tiles)[MOVING_TILES];    /* by the lower six bits of the tile set */
extern const PlaceColourMove (*place_moving_colours)[PLACE_COLOUR_MOVES];       /* by the place's colours */
extern const u16 *moving_colour_pictures;
extern const u8 *moving_colour_lists;

void data_bind_field_moving(void);

#endif
