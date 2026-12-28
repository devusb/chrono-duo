/* picture_lines.h: what changes from line to line, as picture.c keeps it for picture_draw.c. The game has picture.h. */
#ifndef CT_PICTURE_LINES_H
#define CT_PICTURE_LINES_H

#include "video/picture.h"

/* every field a program of the game changes by line but the palette's, which has a place for each colour */
enum { LINE_FIELDS = NSHVC_LINE_PALETTE + 256 };

/* The rows that every field has room for. A field's values are kept from the first of them on; the screen's line 0
   comes MARGIN_ROWS_MOST later. */
enum { LINES_KEPT = LINES_LAST - LINES_FIRST + 1 };

extern s32 *line_values[LINE_FIELDS];
extern bool line_on[LINE_FIELDS];
extern s32 *beside_values[LINE_FIELDS];
extern bool beside_on[LINE_FIELDS];     /* only of a field whose line_on is set */
extern s16 middle_left, middle_right;    /* the first and the last column of a line's middle */
extern bool tall_on[LINE_FIELDS];       /* the rows above and below the screen have values of their own; the same */

extern GroundEdge *ground_edges;        /* LINES_KEPT + 1, the first that of LINES_FIRST; NULL before there was a ground */

/* picture_ground.c: a number that was never given out before in this run, for what a set or a map holds from now on */
u32 picture_version(void);
/* The draw list with the layer's ground and figures; id 0: it has none */
nshvc_draw_list picture_turned(unsigned layer);

typedef struct PictureShift {
    s16 first_line, end_line, first_dot, end_dot, scroll;
    u8 layers;
    bool across;
} PictureShift;
extern PictureShift *picture_shifts;
extern u32 picture_shift_count;

WindowRow picture_window_row(unsigned window, int row);     /* of a window that has edges between the columns */

/* picture_windows.c: what a window with such edges does, where it can be drawn as a shape: then the engine's windows, which
   go by whole columns, are not used for it. Worked out anew for each picture. */
typedef struct ShapesDrawn {
    bool light;                         /* the fixed colour, inside or outside: a shape on the sub screen, all that is there */
    bool black;                         /* what the windows make black: a shape over the picture */
    bool cut;                           /* and that is what the windows cut out of all layers */
} ShapesDrawn;
ShapesDrawn picture_shapes(void);
nshvc_draw_list picture_light(void);    /* for LIGHT_LAYER, when `light` */
void picture_black(ShapesDrawn shapes); /* the black over the picture, or none */
enum { LIGHT_LAYER = LAYER_4, BLACK_OVERLAY = 0 };

s32 line_present_value(nshvc_line_field field);         /* the picture's own, that lines stand in place of */

#endif
