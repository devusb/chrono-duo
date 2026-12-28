/* field_sides_tables.c: what stands beside narrow places, bound to its sections. */
#include "data/field_sides_tables.h"

const u16 *side_set_of_place;
BlockSet side_sets, side_looks, side_art, side_over_art, place_rooms;
const u16 *side_tiles;

void data_bind_field_sides(void)
{
    DATA_BIND(side_set_of_place, "side_set_of_place", PLACES);
    side_sets = data_blocks("side_sets", 0);
    side_looks = data_blocks("side_looks", 0);
    side_art = data_blocks("side_art", 0);
    side_over_art = data_blocks("side_over_art", 0);
    DATA_BIND(side_tiles, "side_tiles", 0);
    place_rooms = data_blocks("place_rooms", PLACES);
}
