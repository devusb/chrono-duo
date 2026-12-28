/* epoch_needle.c: the needle of the dial. */
#include <math.h>

#include "world/world_craft.h"

typedef struct NeedlePoint { float x, y; } NeedlePoint;

static float turn_of(s16 angle)
{
    return (float)angle * (2.0f * (float)M_PI / FINE_TURN);
}

/* Widens an edge up to a place where the outline crosses it. */
static void take_in(WindowEdge *edge, float x)
{
    if (edge->left > edge->right) {
        edge->left = edge->right = x;
    } else if (x < edge->left) {
        edge->left = x;
    } else if (x > edge->right) {
        edge->right = x;
    }
}

/* Where a side of the triangle crosses the upper edge of a row; false: nowhere. */
static bool crosses(NeedlePoint from, NeedlePoint to, float height, float *x)
{
    if ((from.y < height) == (to.y < height)) {
        return false;
    }
    *x = from.x + (to.x - from.x) * (height - from.y) / (to.y - from.y);
    return true;
}

/*
 * @routine C2:6CC1 WorldDrawNeedle
 *
 * WHAT IT DOES: Lays the first window over the needle: a slender triangle, turned about the dial's middle. What is
 * seen in it is lighter.
 *
 * HOW: For the edge between every two rows it is worked out where the triangle's outline crosses it, in fractions of a
 * dot. The window begins and ends in a point, on the edges just above and below the triangle's own first and last
 * corner.
 */
void WorldDrawNeedle(s16 angle)
{
    const float half = 0.5f;            /* the corners are the middles of dots, and those are covered whole */
    const float hair = 1.0f / 256;
    float across = cosf(turn_of(angle)), aside = sinf(turn_of(angle));
    WindowEdge *edges = picture_window_edges(0);
    NeedlePoint corners[NEEDLE_CORNERS];
    const NeedlePoint *top = &corners[0], *foot = &corners[0];
    int first, end;

    for (unsigned n = 0; n < NEEDLE_CORNERS; n++) {
        float x = dial_needle[n].x, y = dial_needle[n].y;

        corners[n].x = DIAL_MIDDLE_X + 0.5f + x * across + y * aside;
        corners[n].y = DIAL_MIDDLE_Y + 0.5f + y * across - x * aside;
        top = corners[n].y < top->y ? &corners[n] : top;
        foot = corners[n].y > foot->y ? &corners[n] : foot;
    }
    first = (int)floorf(top->y);
    end = (int)ceilf(foot->y);
    for (int row = LINES_FIRST; row <= LINES_LAST + 1; row++) {
        edges[row] = (WindowEdge){ 1, 0 };
        if (row <= first || row >= end) {
            continue;
        }
        for (unsigned n = 0; n < NEEDLE_CORNERS; n++) {
            float x;

            if (crosses(corners[n], corners[(n + 1) % NEEDLE_CORNERS], (float)row, &x)) {
                take_in(&edges[row], x);
            }
        }
        if (edges[row].left <= edges[row].right) {
            edges[row].left -= half;
            edges[row].right += half;
        }
    }
    edges[first] = (WindowEdge){ top->x - hair, top->x + hair };
    edges[end] = (WindowEdge){ foot->x - hair, foot->x + hair };
}
