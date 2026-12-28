/*
 * window_shapes.c: a window cut to a shape with straight sides.
 *
 * For each row of dots the shape's two edges are taken where the row begins and where it ends, between the dots, so
 * that a slanting side is drawn without steps. All shapes of the scripts bulge outwards on all sides, so on any
 * height the edges are the outermost places of the lines between two of its corners; which corner comes first does
 * not matter.
 */
#include <math.h>

#include "btlgfx/btlgfx_screen.h"

/* How far the shape reaches at a height, which is not above its highest corner or below its lowest one. */
static WindowEdge edges_at(const FinePoint *corners, unsigned count, float height)
{
    float left = PICTURE_RIGHT, right = PICTURE_LEFT;

    for (unsigned one = 0; one < count; one++) {
        for (unsigned other = 0; other < count; other++) {
            const FinePoint *from = &corners[one], *to = &corners[other];
            float x;

            if (from->y > height || to->y < height) {
                continue;
            }
            x = from->x + (height - from->y) * BattleGfxSlope(to->x - from->x, to->y - from->y);
            left = fminf(left, x);
            right = fmaxf(right, x);
        }
    }
    return (WindowEdge){ left, right + 1 };
}

/*
 * @routine D1:F9E7 BattleGfxFillShape, D1:F91D BattleGfxFourSlopes, D1:F972 BattleGfxSideSlope,
 *   D1:F8EB BattleGfxSortCorners
 * WHAT IT DOES: Fills the shape between some corners with one of the windows, on the rows from its highest corner to
 *   its lowest one. The rows above and below stay as they are.
 * HOW: A corner may lie between two rows. The shape begins with the nearest one, and there with all that it has at its
 *   end.
 */
void window_hull(unsigned window, const FinePoint *corners, unsigned count)
{
    float top = corners[0].y, foot = corners[0].y;
    int first, end;

    for (unsigned n = 1; n < count; n++) {
        top = fminf(top, corners[n].y);
        foot = fmaxf(foot, corners[n].y);
    }
    first = (int)roundf(fmaxf(top, (float)battle_first_line()));
    end = (int)roundf(fminf(foot, (float)(battle_last_line() + 1)));
    for (int line = first; line < end; line++) {
        *window_row(window, line) = (WindowRow){
            edges_at(corners, count, fmaxf((float)line, top)), edges_at(corners, count, fminf((float)(line + 1), foot))
        };
    }
}

/*
 * @routine D1:F9AF BattleGfxDrawShape
 * WHAT IT DOES: Draws the four-sided shape of a window, whose corners are in beam_corners.
 */
void BattleGfxDrawShape(unsigned window)
{
    window_hull(window, beam_corners[window], COUNT(beam_corners[window]));
}
