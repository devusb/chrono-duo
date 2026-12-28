/* field_side_shapes.h: things that the edge of the original's screen cut through, drawn to their end
 * (field_side_shapes.c). `out` is the picture beside the original's edge, nothing in it yet. */
#ifndef CONVERT_FIELD_SIDE_SHAPES_H
#define CONVERT_FIELD_SIDE_SHAPES_H

#include "field_sides.h"

typedef struct SideRun { int from, end; } SideRun;      /* the first row, and the one after the last */
/* The runs of what is not 0 in `marks`, `step` bytes apart, over gaps of less than `joined`; NEW ones: how many. */
int side_runs(const u8 *marks, int step, int count, int joined, SideRun **runs);

/* What is cut off at the edge, from row `first` on, goes on as it did in the last `inside` dots and comes to a point, not
 * further out than `longest` times as high as it is. */
void side_shapes_tips(const SidePic *picture, bool on_left, int first, double longest, int inside, SidePic *out);
/* The Earth's bow, down to row `last`: the edge's column again and again, lower as the bow goes down. */
void side_shapes_earth_rim(const SidePic *picture, bool on_left, int last, SidePic *out);
/* The side of a tower that is away from the light: all `dark`, with a little of the sky's light on some stones. */
void side_shapes_tower_shade(bool on_left, int top, int storey, int dark, const int *rims, SidePic *out);

#endif
