/* four_corner_window.c: a window with four free corners, a beam or a tilted frame: true straight sides, between the
   columns and the lines too. */
#include <math.h>

#include "system/window_shapes.h"
#include "video/picture.h"

enum { CORNERS = 4 };

/* A shape without a dent that is cut by a level line: from where to where. */
typedef struct Cut { float left, right; bool any; } Cut;

static void cut_take(Cut *cut, float column)
{
    cut->left = cut->any ? fminf(cut->left, column) : column;
    cut->right = cut->any ? fmaxf(cut->right, column) : column;
    cut->any = true;
}

/*
 * @routine C3:1025 SystemWindowSlope
 * @routine C3:1001 SystemWindowFlatSide
 * WHAT IT DOES: Where one side of the shape crosses the edge above a line. A side that lies on it gives both its ends.
 */
static void side_crosses(WindowCorner from, WindowCorner to, float edge, Cut *cut)
{
    WindowCorner upper = from.y <= to.y ? from : to, lower = from.y <= to.y ? to : from;

    if (edge < upper.y || edge > lower.y) {
        return;
    }
    if (upper.y == lower.y) {
        cut_take(cut, from.x);
        cut_take(cut, to.x);
        return;
    }
    cut_take(cut, upper.x + (lower.x - upper.x) * (edge - upper.y) / (lower.y - upper.y));
}

/* From where to where the shape goes at a height that lies in it. */
static WindowEdge edge_at(const WindowCorner corners[4], float height)
{
    Cut cut = { 0 };

    for (unsigned side = 0; side < CORNERS; side++) {
        side_crosses(corners[side], corners[(side + 1) % CORNERS], height, &cut);
    }
    return cut.any && cut.right > cut.left ? (WindowEdge){ cut.left, cut.right + 1.0f } : (WindowEdge){ 0.0f, 0.0f };
}

/*
 * @routine C3:0EFA SystemFourCornerWindow
 * @routine C3:0F35 SystemWindowSideOne
 * @routine C3:0F48 SystemWindowSideTwo
 * @routine C3:0F5B SystemWindowSideThree
 * @routine C3:0F6E SystemWindowSideFour
 * @routine C3:0F83 SystemWindowSide
 * WHAT IT DOES: Draws a window with four corners anywhere, on the screen or beside it.
 * HOW: Each row reaches from the first of the sides that cross it to the last, at its upper edge and at its lower one, so
 * that a level side ends the shape flat and a corner ends it in a point. The columns of the corners belong to the shape,
 * so that it reaches to the right side of the last one. The original closes the lines above the shape and the shape's
 * first line with them, unless that is the screen's first: a beam that is given two lines is one line high.
 */
void WindowFourCorners(unsigned window, const WindowCorner corners[4])
{
    WindowRow *rows = picture_window_rows(window);
    float top = corners[0].y, bottom = corners[0].y;

    for (unsigned n = 1; n < CORNERS; n++) {
        top = fminf(top, corners[n].y);
        bottom = fmaxf(bottom, corners[n].y);
    }
    if (top > 0.0f) {
        top += 1.0f;
    }
    for (int row = LINES_FIRST; row <= LINES_LAST; row++) {
        float upper = fmaxf((float)row, top), lower = fminf((float)(row + 1), bottom);

        rows[row] = lower - upper >= 0.5f
            ? (WindowRow){ edge_at(corners, upper), edge_at(corners, lower) } : (WindowRow){ { 0.0f, 0.0f }, { 0.0f, 0.0f } };
    }
}

/* ---- beyond the screen ---- */

typedef enum Rim { RIM_LEFT, RIM_RIGHT, RIM_TOP, RIM_BOTTOM, RIMS } Rim;

static bool on_rim(WindowCorner corner, Rim rim)
{
    switch (rim) {
    case RIM_LEFT: return corner.x <= 0;
    case RIM_RIGHT: return corner.x >= SCREEN_WIDTH - 1;
    case RIM_TOP: return corner.y <= 0;
    default: return corner.y >= SCREEN_LINES - 1;
    }
}

/* A corner moved outward from the one it is joined to, along the line through both, until it has passed the picture's
   edge on that side. Where the line does not lead outward the corner goes straight out. */
static WindowCorner moved_out(WindowCorner inner, WindowCorner corner, Rim rim)
{
    float across = corner.x - inner.x, down = corner.y - inner.y;
    float to;

    switch (rim) {
    case RIM_LEFT:
    case RIM_RIGHT:
        to = (float)(rim == RIM_LEFT ? picture_first_column() - 1 : picture_last_column() + 1);
        if ((rim == RIM_LEFT && to >= corner.x) || (rim == RIM_RIGHT && to <= corner.x)) {
            return corner;
        }
        if ((rim == RIM_LEFT && across < 0) || (rim == RIM_RIGHT && across > 0)) {
            corner.y = inner.y + down * (to - inner.x) / across;
        }
        corner.x = to;
        return corner;
    default:
        to = (float)(rim == RIM_TOP ? picture_first_line() - 1 : picture_last_line() + 1);
        if ((rim == RIM_TOP && to >= corner.y) || (rim == RIM_BOTTOM && to <= corner.y)) {
            return corner;
        }
        if ((rim == RIM_TOP && down < 0) || (rim == RIM_BOTTOM && down > 0)) {
            corner.x = inner.x + across * (to - inner.y) / down;
        }
        corner.y = to;
        return corner;
    }
}

void WindowCornersGoOn(WindowCorner corners[4])
{
    for (Rim rim = RIM_LEFT; rim < RIMS; rim++) {
        for (unsigned side = 0; side < CORNERS; side++) {
            unsigned one = side, other = (side + 1) % CORNERS;
            WindowCorner before = corners[(side + 3) % CORNERS], after = corners[(side + 2) % CORNERS];

            if (on_rim(corners[one], rim) && on_rim(corners[other], rim)
                && !(on_rim(before, rim) && on_rim(after, rim))) {
                corners[one] = moved_out(before, corners[one], rim);
                corners[other] = moved_out(after, corners[other], rim);
                break;
            }
        }
    }
}
