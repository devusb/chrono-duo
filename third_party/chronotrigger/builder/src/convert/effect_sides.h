/* effect_sides.h: what the pictures of a screen effect have beside the original's screen (effect_sides.c). */
#ifndef CONVERT_EFFECT_SIDES_H
#define CONVERT_EFFECT_SIDES_H

#include "base.h"

/* `maps`: of each effect its pictures, one after the other, as map cells. For each effect the pictures beside those: the
 * ones of one picture after those of another, from the left; none for most. */
Blocks effect_side_blocks(const Blocks *maps);

#endif
