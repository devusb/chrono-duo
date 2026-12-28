/* scene_planes.h: larger grounds and longer horizons from the small ones of the cartridge (scene_planes.c). */
#ifndef CONVERT_SCENE_PLANES_H
#define CONVERT_SCENE_PLANES_H

#include "base.h"

enum { GROUND_TRIES = 600 };                    /* for each square of the result, where nothing else is said */

/* A ground in the making. */
typedef struct Ground {
    const u8 *art;                              /* its tiles row by row, wide * high */
    int wide, high;
    u8 *out;                                    /* the art laid out over full_wide * full_high tiles, to be changed */
    int full_wide, full_high;
    int kept_wide, kept_high;                   /* so many of the first ones stay as they are */
} Ground;

/* Lays patches on `out`: for each square `plain` tries with the pattern alone, pattern_side tiles each way, the others up
 * to `tries` with the art. In the first `level` rows, where there is a thing that must not leave its place, the art is
 * moved sideways alone (0: nowhere). */
void ground_change(const Ground *g, int pattern_side, int plain, int tries, int level);

/* `square`: side times side tiles, whose plain pattern has pattern_side tiles each way. The same art, `copies` times as
 * large each way; `plain`: how many tries for each square are for the pattern alone. */
u8 *planes_wider(const u8 *square, int side, int copies, int pattern_side, int plain);

/* The same for `art` of any shape that has a thing in it that is there once, as a road: under the art come its rows from
 * `rest` on, over and over. */
u8 *planes_world(const u8 *art, int wide, int high, int rest, int full_wide, int full_high, int pattern_side, int plain);

/* How different two columns of n dots are, each dot a 15-bit colour or below 0 where nothing is. */
int planes_apart(const int *one, const int *other, int n);

/* Which of a strip's `count` columns of tiles come one after the other in a strip of `length` (not below `count`): the
 * strip itself first, then in another order each time, only with neighbours whose edges fit to `most`. `first`, `last`:
 * of each column of tiles one after the other its first and its last column of dots, `high` dots each. */
int *planes_panorama(const int *first, const int *last, int high, int count, int length, int most);

#endif
