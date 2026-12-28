/* scene_quilt.h: long strips of clouds, hills and houses from the short ones of the cartridge, for a wide window
 * (scene_quilt.c). */
#ifndef CONVERT_SCENE_QUILT_H
#define CONVERT_SCENE_QUILT_H

#include "base.h"

/* rows of dots, each its number among all colours */
typedef struct Strip { u8 *dots; int wide, high; } Strip;

/* what lies there in the art comes only `apart` dots after the last time */
typedef struct Seldom { int first, end, apart; } Seldom;

typedef struct Quilt {
    void (*piece)(void *ctx, int x, int height, u8 *column);    /* writes the column of dots at x of the art, which goes
                                                                 * round, when it lies at that height */
    void *ctx;
    int art_wide, high;                         /* of the art; the dots of a column */
    const int *colour_of;                       /* by a dot, 256 of them: its 15-bit colour, below 0 where nothing is */
    int length, overlap;
    int least, end;                             /* a piece shows from `least` to `end` - 1 dots */
    const int *heights;                         /* to choose from */
    int height_count;
    const Seldom *seldom;
    int seldom_count;
    int number;                                 /* that chance begins with: 1, where nothing else is said */
    int plainly;                                /* what a piece costs for each time that its own part of the art has been taken */
} Quilt;

Strip quilt(const Quilt *q);                    /* `length` dots that come round in themselves */
void quilt_lowered(void *strip, int x, int height, u8 *column);     /* a `piece`: a strip over nothing that lies lower by its
                                                                     * height, its foot cut off; ctx is the Strip */

/* A strip as the sections NAME_tiles and NAME: tiles, each once, the first empty, and its map row by row. With 256 `colours`
 * a dot keeps its number, else it is the one in the palette. */
void pack_strip(Pack *pack, const char *name, const Strip *strip, int palette, int colours);
void share_strip(const char *name);             /* it is the same in both versions, and takes a while */

#endif
