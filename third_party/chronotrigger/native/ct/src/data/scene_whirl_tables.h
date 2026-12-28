/* scene_whirl_tables.h: how the figures of the whirl move. */
#ifndef CT_SCENE_WHIRL_TABLES_H
#define CT_SCENE_WHIRL_TABLES_H

#include "data/data.h"

enum { WHIRL_CHARACTERS = 7, WHIRL_QUARTERS = 4 };

extern const u8 *whirl_motions;         /* by the character: the number of its animation (data/field_figures_tables.h)
                                           */
extern const u8 *whirl_looks;           /* by the quarter of the circle: up, down, left, right */

#endif
