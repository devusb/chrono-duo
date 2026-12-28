/* field_side_huts.h: the rims of the huts under the thatch (field_side_huts.c). */
#ifndef CONVERT_FIELD_SIDE_HUTS_H
#define CONVERT_FIELD_SIDE_HUTS_H

#include "field_sides.h"

extern const SideLine side_huts_lines[];
extern const int side_huts_line_count;
bool side_huts_has(int place);
/* the new tiles of a hut's sides, the thatch on layer 1 and the earth on layer 2 */
void side_huts_lay(Side *side);

#endif
