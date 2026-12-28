/* field_sides.h: the places as the game has them, and what is laid beside them (field_sides.c). The modules field_side_*.c
 * draw with it, and so do the living pictures of the last battle (btlgfx_scene.c). */
#ifndef CONVERT_FIELD_SIDES_H
#define CONVERT_FIELD_SIDES_H

#include "base.h"

enum { SIDE_DOTS = 16, SIDE_LAYERS = 3, SIDE_COLOURS = 256, SIDE_OWN_DOTS = -1, SIDE_NO_LAYOUT = -1 };

/* ---- pictures: rows of dots, each 16 times its palette and its colour's number there, or 0 for see-through ---- */
typedef struct SidePic { int wide, high; u8 *dots; } SidePic;
SidePic side_pic(int wide, int high, int dot);  /* all of one dot */
static inline u8 *side_dot(const SidePic *p, int x, int y) { return p->dots + y * p->wide + x; }

/* How far two colours are apart, by the dots that have them: apart->of[one][other]. */
typedef struct SideApart { u8 of[128][128]; } SideApart;
int side_colours_apart(int one, int other);
static inline int side_part(int colour, int part) { return colour >> 5 * part & 31; }

/* What a map tile looks like: its dots, and the four cells that it is made of. SIDE_OWN_DOTS as the tile of a cell: it has
 * dots of its own, that no tile of the game has. */
typedef struct SideCell { s16 tile; u8 palette, high, across, down; } SideCell;
typedef struct SideLook { u8 dots[SIDE_DOTS][SIDE_DOTS]; SideCell cells[4]; } SideLook;

/* A place in a layout's map; SIDE_NO_LAYOUT: nothing. `order`: the how manieth it is that was laid in its side. */
typedef struct SideSource { int layout, column, row, order; } SideSource;

/* ---- the places, out of the sections of field_places.c ---- */
typedef struct SidePlace { int layout, set, over, colours, left, right, top, bottom, whole; } SidePlace;
typedef struct SideLayout {
    int start[SIDE_LAYERS], columns[SIDE_LAYERS], rows[SIDE_LAYERS];
    bool there, own_2, own_3, half;             /* layer 3; layers that stand still or go at half the pace */
    int drift[4], main, sub, mixing;
    u64 sets;                                   /* the sets of map tiles that places show it with, */
    int first_set;                              /* and the first of them, or -1 */
} SideLayout;
typedef struct SideGround { u8 *art; bool moves[1024]; } SideGround;    /* 1024 tiles, and which of them move by themselves */
typedef struct SideMaps SideMaps;
struct SideMaps {
    SidePlace places[512];
    SideLayout *layouts;
    int layout_count;
    u16 *tiles;
    Blocks sets[2], sheets[2], moving_sheets;   /* of the ground, and of what is over it */
    const u8 *sheet_sets, *colours, *moving;
    SideGround grounds[64];
    SideLook *looks[2];                         /* room for all of them: by set and number, and which are there */
    bool *known[2];
};
typedef struct SideLimits { int left, right, top, bottom; } SideLimits;
SideMaps *side_maps(const Rom *rom);
SideLimits side_limits(const SideMaps *maps, int place);        /* the first and last column and row that may be seen */
int side_tile(const SideMaps *maps, int layout, int layer, int column, int row);

/* ---- the sides of some layers of a place, that are laid together ---- */
typedef struct Side Side;
struct Side {
    SideMaps *maps;
    int place, layers[SIDE_LAYERS], layer_count;
    int first, last, top, rows, columns;        /* of the place's own; `columns` on each side */
    int layout, set, over;
    int colours[SIDE_COLOURS];
    int left, wide, high;                       /* what the two tables are of; they have a tile more all round */
    SideSource *cells;                          /* where the tile at a place beside is taken from */
    const SideLook **mended[SIDE_LAYERS];       /* a look of its own, or NULL */
    int laid;                                   /* how many cells there are */
    SideLook **foreign[64];                     /* the looks of tiles from other sets, by set and number */
    struct SideDots *dots;                      /* field_side_growth.c: new dots on their way */
};
Side *side_new(SideMaps *maps, int place, const int *layers, int layer_count, int first, int last, int top, int rows,
               int columns);
bool side_has(const Side *side, int layer);
int side_beside(const Side *side, int n);       /* the n-th of its 2 * columns columns, the left ones first */
SideSource *side_cell(const Side *side, int column, int row);   /* NULL if nothing was laid there */
void side_set_cell(Side *side, int column, int row, int layout, int from_column, int from_row);
SideSource side_source(const Side *side, int column, int row);  /* of the side, or of the place itself */
int side_number(const Side *side, int layer, SideSource source);
const SideLook *side_look(Side *side, int layer, int column, int row);
const SideLook *side_look_of(Side *side, int layer, SideSource source);
void side_mend_with(Side *side, int layer, int column, int row, const SideLook *look);  /* NULL: as it was laid */
SideLook *side_new_look(Side *side, int layer, int column, int row);    /* one of its own with nothing in it */
SideCell side_own_dots(int high);
const SideApart *side_apart(const Side *side);
/* The dots of a quarter of a tile in the palette that most of them have, the others in its colours that come nearest. */
void side_one_palette(const Side *side, u8 (*dots)[SIDE_DOTS], int quarter, int colours);
/* For each line of `apart` the place where a cut across them all goes over the least difference; -1 can not be passed. */
void side_least_line(const int *apart, int lines, int wide, int *cuts);
SidePic side_whole_layer(SideMaps *maps, int place, int layer, Side **side);    /* `side`, or NULL: with its colours */

/* A picture beside a layer, worked out dot by dot: the left and the right one out of the layer's own. */
typedef void (*SidePaint)(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *how);
typedef struct SidePainted {
    int places[16], place_count, layer;
    bool all_round;                             /* the layer goes round with its sides as a wider one */
    int first, last, top, rows;
    SidePaint paint;
    const void *how;
} SidePainted;

/* A line of the table of what stands beside places (field_side_patches.h, tools/patches.py). A patch is a rectangle of map
 * tiles: layout, column and row of its upper left corner there; column and row that it comes to here. */
typedef struct SidePatch { s16 layout, from_x, from_y, column, row, wide, high; } SidePatch;
typedef struct SideLine {
    s16 places[14];
    u8 place_count, layer_count, layers[SIDE_LAYERS];
    s16 first, last, top, rows, columns;
    s16 fill[3];                                /* a tile that all of it has at first; layout -1: none */
    int patch_count;
    const SidePatch *patches;
    void (*made)(Side *side);                   /* or NULL: lays the patches that a program thinks out */
} SideLine;

#endif
