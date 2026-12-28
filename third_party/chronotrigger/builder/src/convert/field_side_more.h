/* field_side_more.h: the sides of some more places (field_side_more.c). */
#ifndef CONVERT_FIELD_SIDE_MORE_H
#define CONVERT_FIELD_SIDE_MORE_H

#include "field_sides.h"

extern const SideLine side_more_lines[];
extern const int side_more_line_count;
bool side_more_as_laid(int place);
void side_more_finish(Side *side);              /* what is done to some of them when they are laid */

#endif
