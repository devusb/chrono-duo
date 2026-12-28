/* field_side_rooms.h: the maps that have many rooms, and the rooms whose walls run on past the place's edge
 * (field_side_rooms.c). */
#ifndef CONVERT_FIELD_SIDE_ROOMS_H
#define CONVERT_FIELD_SIDE_ROOMS_H

#include "field_sides.h"

extern const SideLine side_rooms_lines[];
extern const int side_rooms_line_count;
bool side_rooms_as_laid(int place);
bool side_rooms_without_sides(int place);
void side_rooms_put(Side *side);                /* tiles of the place's own map, laid when all else is done */
Blocks side_rooms_records(const SideMaps *maps, int places);   /* the parts of each place's rooms, as the game reads them */

#endif
