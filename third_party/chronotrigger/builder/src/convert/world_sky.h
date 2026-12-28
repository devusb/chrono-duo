/* world_sky.h: layer 3 of the worlds for a wide window (world_sky.c). */
#ifndef CONVERT_WORLD_SKY_H
#define CONVERT_WORLD_SKY_H

#include "base.h"

enum { SKY_CELLS = 256 * 32 };                  /* of a long map */

/* `cells`: the console's map of the number, `count` words; `tiles`: the mist's, a byte a dot. The long one row by row,
 * SKY_CELLS of them; NULL where the map's pattern is even. */
u16 *world_sky_long_map(int number, const u16 *cells, int count, const Bytes *tiles);

#endif
