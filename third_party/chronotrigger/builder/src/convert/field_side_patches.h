/* field_side_patches.h: the table of the scenery beside narrow places. Its file is no source: tools/patches.py makes it of
 * native/ct/tools/convert/field_side_patches.py when the converter is built. */
#ifndef CONVERT_FIELD_SIDE_PATCHES_H
#define CONVERT_FIELD_SIDE_PATCHES_H

#include "field_sides.h"

/* A rectangle of a layer's dots that comes once more, beside the place. */
typedef struct SideEnd { s16 place, layer, x, y, wide, high, to_x, to_y; } SideEnd;

extern const SideLine side_patch_lines[];
extern const int side_patch_line_count;
extern const SideEnd side_ends[];
extern const int side_end_count;

#endif
