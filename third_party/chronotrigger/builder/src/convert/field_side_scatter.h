/* field_side_scatter.h: more of a sky that has things on it apart from each other (field_side_scatter.c). `bright`: how
 * strong each dot is, for things that lie over each other. */
#ifndef CONVERT_FIELD_SIDE_SCATTER_H
#define CONVERT_FIELD_SIDE_SCATTER_H

#include "field_sides.h"

typedef struct SideScatter {
    int room;                                   /* dots between two things */
    double joined;                              /* what part of them lies partly over another one */
    int small;                                  /* things of fewer dots fill what is left */
    int chance;
} SideScatter;

/* `wide` columns of sky that follow on the picture and lead to it again. */
SidePic side_scatter(const SidePic *picture, int wide, const int *bright, const SideScatter *how);
/* `wide` columns more of a pattern of discs that stand in each other in clusters, as the shade of leaves does: the disc
 * that stands alone is taken, and other clusters are made of it, until as much is covered as in the picture. */
SidePic side_scatter_clusters(const SidePic *picture, int wide, const int *bright);

#endif
