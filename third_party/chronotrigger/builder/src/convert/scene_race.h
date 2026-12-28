/* scene_race.h: what the ending flight takes over from the race's horizon (scene_race.c). */
#ifndef CONVERT_SCENE_RACE_H
#define CONVERT_SCENE_RACE_H

#include "scene_quilt.h"

enum { RACE_STRIP = 32 };                       /* cells: a layer's map */

/* `count` of a layer's rows of cells from `first` on as rows of dots, each the number of its colour, 0 for none. `tiles`: a
 * byte a dot; `palette`: the colours of one. */
Strip race_strip(const Ints *cells, int first, int count, const Bytes *tiles, int palette);

/* For Quilt.colour_of: a dot's colour, none for 0. */
int *race_colour_of(const Ints *colours);

#endif
