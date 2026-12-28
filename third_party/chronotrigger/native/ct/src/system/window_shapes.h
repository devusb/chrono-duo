/*
 * window_shapes.h: the shapes of light and darkness that open and close over a picture: the round one, the one with
 * four corners, the ragged wipe. Each is given for every line of the picture, those above and below the screen too, for
 * a window of any width and height. The field, the world, the battle's display and the scenes draw with them.
 *
 * A shape is drawn straight into the picture's window 0 or 1, the round and the slanting ones by edges that lie between
 * the columns (picture_window_edges), the wipe by whole lines. It stays until it is drawn again or WindowShapeOff. What
 * the windows cut is the caller's: picture.window_use, window_main, window_sub. Places are the screen's columns and
 * lines; a shape that hangs over the screen's edge goes on beside it.
 */
#ifndef CT_WINDOW_SHAPES_H
#define CT_WINDOW_SHAPES_H

#include "system/types.h"

/* What a shape covers of a line: first and last column; left past right: nothing. */
typedef struct WindowSpan { s16 left, right; } WindowSpan;
#define WINDOW_NOTHING ((WindowSpan){ 1, 0 })
static inline bool WindowSpanEmpty(WindowSpan span) { return span.left > span.right; }

void WindowShapeOff(unsigned window);   /* the window has no shape of its own any more, and nothing is inside it */

/* ---- round (circle_window.c) ---- */

typedef enum RoundForm {
    ROUND_CIRCLE,
    ROUND_FLAT_BELOW,                   /* the lower half pressed to half its height: a spot of light on the ground */
    ROUND_FLAT,                         /* both halves pressed so */
    ROUND_LONG                          /* pulled apart at the middle: a round top, straight sides, a round bottom */
} RoundForm;

/* The middle lies between line y - 1 and line y, `radius` lines above it belong to the shape and as many below. */
typedef struct WindowRound {
    u8 form;                            /* RoundForm */
    s16 x, y;
    u16 radius;                         /* 0: nothing is inside; but ROUND_LONG is then a line one dot wide */
    u16 length;                         /* ROUND_LONG: lines between its two halves */
} WindowRound;

WindowSpan WindowRoundSpan(const WindowRound *shape, int line);         /* what it covers of a line, in whole columns */
void WindowRoundDraw(unsigned window, const WindowRound *shape);
void WindowCircle(unsigned window, s16 middle_x, s16 middle_y, u16 radius);     /* ROUND_CIRCLE */

/* The radius for a circle that grows to `full`, or shrinks from it, and is to hold the whole picture there: `radius` in
   the original's measure, in which `full` was enough for its screen. The same number where the window is no larger. */
u16 WindowRadiusForPicture(s16 middle_x, s16 middle_y, u16 radius, u16 full);

/* ---- four corners (four_corner_window.c) ---- */

/* The corners in turn, whichever way round; the shape has no dent. */
typedef struct WindowCorner { float x, y; } WindowCorner;
void WindowFourCorners(unsigned window, const WindowCorner corners[4]);

/* A shape that the screen's edge cuts off, two corners in turn lying on that edge, goes on to the window's edge, its
   two sides in the direction they have. Call it before the drawing for a beam or a ray, not for a thing that ends
   there. */
void WindowCornersGoOn(WindowCorner corners[4]);

/* ---- the ragged wipe (window_wipe.c) ---- */

/* Each line's edge runs over the picture at a speed of its own until, after 32 steps, all of it is covered or free.
   There is one at a time, whoever has the screen. What is covered goes from the picture's first column to the edge. */
typedef enum WipeWay { WIPE_RESTS, WIPE_COVERS, WIPE_UNCOVERS } WipeWay;

void WindowWipeStart(WipeWay way);
WipeWay WindowWipeGoing(void);
bool WindowWipeStep(void);              /* a frame on; false, and nothing changes, when it has come to its end */
u8 WindowWipeSteps(void);               /* how many it has made */
void WindowWipeDraw(unsigned window);   /* as it stands after the last step */

/* A random number, which goes by the state of the game alone. */
u8 SystemRandom(void);
u16 SystemRandomWord(void);
void SystemRandomFrame(void);           /* once a frame of the game, whatever it shows */

#endif
