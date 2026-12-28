/* field_side_quilt.h: more of a picture, laid of its own pieces (field_side_quilt.c). */
#ifndef CONVERT_FIELD_SIDE_QUILT_H
#define CONVERT_FIELD_SIDE_QUILT_H

#include "field_sides.h"

enum { SIDE_QUILT_AT_WILL = -1 };

/* Another picture that pieces may come from: the first column and the one past the last, and how much lower it is than the
 * picture. */
typedef struct SideQuiltFrom { SidePic rows; int first, end, lower; } SideQuiltFrom;

typedef struct SideTaken { const u8 *rows; int x, y, at_x; } SideTaken;         /* where a piece is from and where it went */

typedef struct SideQuilt {
    const SidePic *picture;                     /* it goes round across and down */
    const SideApart *apart;
    int piece_wide, piece_high, least_cut;      /* usually 48, 48, 16 */
    int moved;                                  /* how much a piece may go up or down, or SIDE_QUILT_AT_WILL */
    int tries, again;                           /* usually 70 and 9000 */
    int chance;
    const SideQuiltFrom *sources;               /* none: pieces are from the picture itself */
    int source_count;
    bool goes_round;                            /* down */
    int level;                                  /* a piece from above that row stays in its rows, as the sky and what stands
                                                   before it do; from below it none comes from above it */
    bool soft;                                  /* the pieces go over into each other dot by dot all through the cut, for a
                                                   picture that is itself made of such dots, and has no lines to break */
    bool ragged;                                /* the cuts are never upright for long (field_side_valley.c), */
    int ragged_shape;                           /* in this shape */

    double cost;                                /* of all that is laid: how badly it fits */
    /* its own */
    Random random;
    int first, columns, cut[2], cuts_made;
    u8 *rows;
    struct { SideTaken *p; int n, room; } taken;
} SideQuilt;

void side_quilt_start(SideQuilt *q);
/* Rows of the columns from `first` on, as the picture would have them if it did not go round. Towards an edge that joins
 * the picture itself goes on for a few dots, and is cut into. */
SidePic side_quilt_lay(SideQuilt *q, int first, int wide, bool joins_left, bool joins_right);
/* The line of a cut, never upright for long: among crags an even one is seen, a ragged one is not. `count`: the how
 * manieth cut it is, from 1 on. */
void side_valley_ragged(int shape, int count, int wide, int lines, int *cuts);

#endif
