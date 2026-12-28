/* field_side_bridge.h: the sky over Zenan Bridge and its capes (field_side_bridge.c). */
#ifndef CONVERT_FIELD_SIDE_BRIDGE_H
#define CONVERT_FIELD_SIDE_BRIDGE_H

#include "field_sides.h"

enum {
    SIDE_BRIDGE_PATTERN = 0x020, SIDE_BRIDGE_PATTERN_LAYER = 1,         /* the place and layer that has the whole sky */
    SIDE_BRIDGE_SEA = 476,                      /* the map tile of the open sea */
    SIDE_BRIDGE_KEPT = 28,                      /* columns of map tiles that stay as they are */
    SIDE_BRIDGE_PLAIN = 40,                     /* a column of the sea without another light on it */
    SIDE_BRIDGE_BROKEN = 46, SIDE_BRIDGE_BROKEN_LAST = 55,              /* of the broken one: the columns that stay */
    SIDE_BRIDGE_SHORE = 64, SIDE_BRIDGE_SHORE_END = 66  /* the land's own end past the map, that is laid of pieces */
};
typedef enum SideCape { SIDE_CAPE, SIDE_CAPE_DUSK } SideCape;

/* `sky`: the layer's whole picture. The rows of the columns beside the kept ones, to the left and to the right. */
void side_bridge(const SidePic *sky, SidePic *left, SidePic *right);
/* The bridge when it is broken. `sea`: a map tile of it, `shore`: the rows of its columns. */
void side_bridge_broken(const SidePic *sky, const SidePic *sea, const SidePic *shore, SidePic *left, SidePic *right);
/* The left and the right side of a cape, `rows` of dots. */
void side_bridge_cape(const SidePic *sky, SideCape cape, int rows, SidePic *left, SidePic *right);

#endif
