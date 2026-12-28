/* field_moving_tables.c: what moves in a place, bound to its sections. */
#include "data/field_moving_tables.h"

BlockSet moving_tile_sheets;
const MovingTile (*place_moving_tiles)[MOVING_TILES];
const PlaceColourMove (*place_moving_colours)[PLACE_COLOUR_MOVES];
const u16 *moving_colour_pictures;
const u8 *moving_colour_lists;

void data_bind_field_moving(void)
{
    moving_tile_sheets = data_blocks("moving_tile_sheets", 0);
    DATA_BIND(place_moving_tiles, "place_moving_tiles", 0);
    DATA_BIND(place_moving_colours, "place_moving_colours", 0);
    DATA_BIND(moving_colour_pictures, "moving_colour_pictures", 0);
    DATA_BIND(moving_colour_lists, "moving_colour_lists", 0);
}
