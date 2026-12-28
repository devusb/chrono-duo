/* field_side_growth.h: what the edge of a map cuts off comes to its own end beside it (field_side_growth.c). */
#ifndef CONVERT_FIELD_SIDE_GROWTH_H
#define CONVERT_FIELD_SIDE_GROWTH_H

#include "field_sides.h"

enum { SIDE_STAMPS = 3, SIDE_AS_IT_IS = -1 };

void side_growth(Side *side);                   /* all that a place's sides are to have of it */

/* The dots of the leaves alone: the whole crown last, and before it two narrower ones of its tiles. */
void side_growth_crowns(Side *side, SidePic *stamps);
/* The last dot before each place where something may be cut, at the edge and up to `most` tiles past it. */
typedef struct SideEdge { bool on_left; int edge, out; } SideEdge;      /* `out`: which way is out */
int side_growth_edges(const Side *side, int most, SideEdge *edges);     /* two for each; how many */
/* The dot that is in front there, of layers 1 and 2, and the layer it is of. */
int side_growth_seen(Side *side, int x, int y, int *layer);
/* New dots beside the place: they are noted, and `put` lays them over what a layer has there; what they hide in part is all
 * in the other layer. `front`: whether they stand in front, `palette`: the one for all of them; or SIDE_AS_IT_IS. */
void side_growth_note(Side *side, int x, int y, int dot);
void side_growth_put(Side *side, int layer, int front, int palette);

#endif
