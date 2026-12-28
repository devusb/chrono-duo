/* field_side_leaves.h: leaves that the original's screen cuts off, beside some places, the meadows beside the way up the
 * mountain, and the forest of Guardia (field_side_leaves.c). */
#ifndef CONVERT_FIELD_SIDE_LEAVES_H
#define CONVERT_FIELD_SIDE_LEAVES_H

#include "field_sides.h"

void side_leaves_thicket(Side *side);           /* 1B4 */
void side_leaves_hedge(Side *side);             /* 008 */
bool side_leaves_has_meadows(int place);        /* 125, 126 */
void side_leaves_meadows(Side *side);
bool side_leaves_has_boughs(int place);         /* 02A, 02B with 08C */
void side_leaves_boughs(Side *side);

#endif
