/* field_side_leaves.h: leaves that the original's screen cuts off, beside two places, and the meadows beside the way up the
 * mountain (field_side_leaves.c). */
#ifndef CONVERT_FIELD_SIDE_LEAVES_H
#define CONVERT_FIELD_SIDE_LEAVES_H

#include "field_sides.h"

void side_leaves_thicket(Side *side);           /* 1B4 */
void side_leaves_hedge(Side *side);             /* 008 */
bool side_leaves_has_meadows(int place);        /* 125, 126 */
void side_leaves_meadows(Side *side);

#endif
