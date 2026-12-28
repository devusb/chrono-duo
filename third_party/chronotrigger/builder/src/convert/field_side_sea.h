/* field_side_sea.h: the coasts beside the capes by the sea (field_side_sea.c). */
#ifndef CONVERT_FIELD_SIDE_SEA_H
#define CONVERT_FIELD_SIDE_SEA_H

#include "field_side_bridge.h"
#include "field_sides.h"

typedef struct SideSky { int places[2]; SideCape cape; int high; } SideSky;     /* `high`: rows of map tiles */

extern const SideLine side_sea_lines[];
extern const int side_sea_line_count;
extern const SideSky side_sea_skies[];
extern const int side_sea_sky_count;
bool side_sea_as_laid(int place);

#endif
