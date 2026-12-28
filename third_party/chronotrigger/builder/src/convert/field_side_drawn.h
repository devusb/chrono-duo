/* field_side_drawn.h: the pictures that are worked out beside a layer's own, `out` beside its left or its right edge: one
 * file for each, of the function's name. */
#ifndef CONVERT_FIELD_SIDE_DRAWN_H
#define CONVERT_FIELD_SIDE_DRAWN_H

#include "field_sides.h"

void side_earth(const SidePic *picture, bool on_left, const SideApart *apart, SidePic *out);
void side_valley(const SidePic *picture, bool on_left, const SideApart *apart, SidePic *out);
void side_mist(const SidePic *picture, bool on_left, SidePic *out);
void side_moonlight(const SidePic *picture, bool on_left, SidePic *out);
void side_gate(const SidePic *picture, bool on_left, SidePic *out);
void side_sky(const SidePic *picture, const int *colours, const SideApart *apart, bool on_left, int shape, SidePic *out);
void side_water(const SidePic *waves, bool on_left, SidePic *out);      /* how far on the waves are, 0 to 13 */

#endif
