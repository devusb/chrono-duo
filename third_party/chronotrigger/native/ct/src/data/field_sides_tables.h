/*
 * field_sides_tables.h: what stands beside a place that is narrower than a wide window: map tiles, for as many columns
 * as a picture of 32:9 has room for. Most are tiles of the place's own sets; where two pieces are cut into each other
 * there are new ones. tools/convert/field_sides.py lays them; field/map_sides.c shows them.
 */
#ifndef CT_FIELD_SIDES_TABLES_H
#define CT_FIELD_SIDES_TABLES_H

#include "data/data.h"
#include "data/field_places_tables.h"

/* What stands beside one layer of a place. Columns and rows are the layer's, in map tiles. */
typedef struct PlaceSide {
    u8 layer;                           /* LAYER_1 to LAYER_3 */
    u8 first, last;                     /* the layer's own columns: those beside them are new */
    u8 columns;                         /* so many on the left, and as many on the right */
    u8 top, rows;
    u16 goes;                           /* 1: it belongs to what stands at the place's edge in layer 1. Once a script has
                                           put something else there, that goes on over the sides in its stead */
    u32 tiles;                          /* the first in side_tiles: row by row, the columns on the left and then those
                                           on the right, each from left to right */
} PlaceSide;
_Static_assert(sizeof(PlaceSide) == 12, "as the converter writes it");

/* A part of a room, in map tiles, on a map that has several rooms, of which a wide picture shows one. */
typedef struct PlaceRoom {
    u8 first, last;                     /* columns */
    u8 top, rows;
    u8 room;                            /* parts with the same number are one room */
    u8 beside;                          /* 1: no part of the room, but what lies beside it: the map's tiles from the
                                           column and row on that follow, that many, again and again */
    u8 from_column, from_row;           /* for a part: the tile of the dark round this room */
    u8 columns, high;
    u16 end;                            /* fills it up */
} PlaceRoom;
_Static_assert(sizeof(PlaceRoom) == 12, "as the converter writes it");

enum { PLACE_HAS_NO_SIDES = 0xFFFF };

extern const u16 *side_set_of_place;    /* by place: many have the same; PLACE_HAS_NO_SIDES */
/* By set: */
extern BlockSet side_sets;              /* PlaceSides, layer 1's first; a layer that is seen at several places of its
                                           own has more than one */
extern BlockSet side_looks;             /* MapTiles: the new ones, whose art is from FIELD_SIDE_TILES on in the ground's
                                           set */
extern BlockSet side_art;               /* and that art: Tiles of 16 colours */
extern BlockSet side_over_art;          /* layer 3's: Tiles of 4, from FIELD_SIDE_TILES on in the set of its own */

extern const u16 *side_tiles;           /* numbers in the place's map_tile_set, for layer 3 in its map_over_set; from
                                           SET_TILES on in side_looks */

extern BlockSet place_rooms;            /* PlaceRooms, by place: most have none */

void data_bind_field_sides(void);

#endif
