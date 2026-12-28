/* circle_window.c: round windows: a circle, or one that is pressed or pulled long. It is drawn as it is, between the
   columns too; what it covers of a line in whole columns can be asked. */
#include <math.h>

#include "system/window_shapes.h"
#include "video/picture.h"

enum { OUTSIDE = -1 };

/* The largest whole number whose square is not over `value`. */
static u32 root(u32 value)
{
    u32 result = 0;

    for (u32 bit = 1u << 15; bit != 0; bit >>= 1) {
        u32 larger = result | bit;

        if (larger * larger <= value) {
            result = larger;
        }
    }
    return result;
}

/* How far a circle reaches to either side, so many lines from its middle: 0 is the line next to it. The original went
   along an eighth of the circle and wrote two lines a step. The lines near the middle come out rounded to the nearest
   column, the steep part of the rim; those near the top have the last column that is still on the rim's own line. */
static int reach_of(u16 radius, int away)
{
    u32 square = (u32)radius * radius;
    int near_middle;

    if (away < 0 || away >= radius) {
        return OUTSIDE;
    }
    /* in half columns, for the rounding */
    near_middle = (int)((root(4 * (square - (u32)away * (u32)away)) + 1) / 2);
    if (away <= near_middle) {
        return near_middle;
    }
    return (int)root(square - (u32)away * (u32)away - (u32)away);
}

static WindowSpan span_about(s16 x, int reach)
{
    if (reach == OUTSIDE) {
        return WINDOW_NOTHING;
    }
    return (WindowSpan){ (s16)(x - reach), (s16)(x + reach) };
}

/*
 * @routine C3:0077 SystemCircleWindow
 * WHAT IT DOES: What a round shape covers of one line.
 * HOW: The upper half is counted in lines up from the middle, the lower one in lines down from it, the same circle read
 * the other way round. A pressed half has every second line of the circle. A long shape has the circle's widest line
 * for as many lines as it is long.
 */
WindowSpan WindowRoundSpan(const WindowRound *shape, int line)
{
    int away = line < shape->y ? shape->y - 1 - line : line - shape->y;
    bool below = line >= shape->y;

    switch ((RoundForm)shape->form) {
    case ROUND_FLAT_BELOW:
        return span_about(shape->x, reach_of(shape->radius, below ? 2 * away + 1 : away));
    case ROUND_FLAT:
        return span_about(shape->x, reach_of(shape->radius, 2 * away + 1));
    case ROUND_LONG:
        if (below && away < shape->length) {
            return span_about(shape->x, shape->radius != 0 ? reach_of(shape->radius, 0) : 0);
        }
        return span_about(shape->x, reach_of(shape->radius, below ? away - shape->length : away));
    default:
        return span_about(shape->x, reach_of(shape->radius, away));
    }
}

/* Half the width of the shape on the edge above a line. */
static float half_width(const WindowRound *shape, int edge)
{
    float radius = shape->radius, away = (float)(edge - shape->y);

    switch ((RoundForm)shape->form) {
    case ROUND_FLAT_BELOW:
        away = away > 0.0f ? 2.0f * away : away;
        break;
    case ROUND_FLAT:
        away *= 2.0f;
        break;
    case ROUND_LONG:
        if (away >= 0.0f && away <= (float)shape->length) {
            return radius > 0.0f ? radius : 0.5f;
        }
        away = away > 0.0f ? away - (float)shape->length : away;
        break;
    default:
        break;
    }
    return radius > fabsf(away) ? sqrtf(radius * radius - away * away) : 0.0f;
}

/*
 * @routine C3:0008 SystemCircleWindowEntry
 * WHAT IT DOES: Draws a round shape into a window, for all of the picture's lines.
 */
void WindowRoundDraw(unsigned window, const WindowRound *shape)
{
    WindowEdge *edges = picture_window_edges(window);
    float middle = (float)shape->x + 0.5f;

    for (int edge = LINES_FIRST; edge <= LINES_LAST + 1; edge++) {
        float half = half_width(shape, edge);

        edges[edge] = (WindowEdge){ middle - half, middle + half };
    }
}

void WindowCircle(unsigned window, s16 middle_x, s16 middle_y, u16 radius)
{
    WindowRoundDraw(window, &(WindowRound){ .form = ROUND_CIRCLE, .x = middle_x, .y = middle_y, .radius = radius });
}

/* The distance from the middle to the corner that is farthest off, of a picture with so much beside and above the
   screen. */
static u32 farthest_corner(s16 middle_x, s16 middle_y, int left, int right, int top, int bottom)
{
    int across = middle_x - left > right - middle_x ? middle_x - left : right - middle_x;
    int down = middle_y - top > bottom - middle_y ? middle_y - top : bottom - middle_y;

    return root((u32)(across * across) + (u32)(down * down)) + 1;
}

u16 WindowRadiusForPicture(s16 middle_x, s16 middle_y, u16 radius, u16 full)
{
    u32 screen = farthest_corner(middle_x, middle_y, 0, SCREEN_WIDTH - 1, 0, SCREEN_LINES - 1);
    u32 whole = farthest_corner(middle_x, middle_y, picture_first_column(), picture_last_column(), picture_first_line(),
                                picture_last_line());

    /* Where the circle never held the original's screen it is a spot of a size of its own. */
    if (full < screen || whole <= full) {
        return radius;
    }
    return (u16)((radius * whole + full - 1) / full);
}

void WindowShapeOff(unsigned window)
{
    picture_window_edges_off(window);
    picture_lines_off(window == 0 ? NSHVC_LINE_WIN1_LEFT : NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(window == 0 ? NSHVC_LINE_WIN1_RIGHT : NSHVC_LINE_WIN2_RIGHT);
    picture.window[window] = (nshvc_window){ 1, 0 };
}
