/*
 * window_effects.c: shapes of light that the scripts have a command of their own for: a beam that sways, a cross that
 * opens, a band across the middle; and windows that are opened or closed as a whole.
 */
#include <math.h>

#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/*
 * @routine D1:EBFF BattleGfxScreenSwingBeam
 * WHAT IT DOES: Draws a beam from above that swings from side to side and ends on the target, the action's first point.
 * HOW: Its upper end swings by up to 40 dots about column 176, by the sine of the frame's number. It is 32 wide. In a
 *   picture that is higher than the screen it goes on upwards the way it leans.
 */
void BattleGfxScreenSwingBeam(unsigned window)
{
    enum { SWING = 40, MIDDLE = 176, WIDE = 32 };
    const Point target = action_show.points[0];
    float above = (float)battle_first_line();
    float foot = (float)(target.x - WIDE / 2), top = MIDDLE + SWING * shape_sine(battle_screen.frames);
    FinePoint *corners = beam_corners[window];

    if (target.y > 0) {
        top += above * BattleGfxSlope(foot - top, target.y);
    }
    corners[0] = (FinePoint){ top, above };
    corners[1] = (FinePoint){ top + WIDE, above };
    corners[2] = (FinePoint){ foot, target.y };
    corners[3] = (FinePoint){ foot + WIDE, target.y };
    BattleGfxDrawShape(window);
}

/*
 * @routine D1:EDCD BattleGfxScreenCrossBar
 * WHAT IT DOES: Draws one of the two bars of a cross that opens over the action's first point: the upright one with the
 *   first window, or the one across with the second.
 * HOW: Each frame the bar is a dot wider to both sides, up to 8 or 9. Either goes from edge to edge of the picture.
 */
void BattleGfxScreenCrossBar(bool across)
{
    enum { UPRIGHT_FULL = 8, ACROSS_FULL = 9 };
    const Point target = action_show.points[0];

    if (across) {
        int end = target.y + bar_across;

        window_rows_fill(1, target.y - bar_across, end < shapes_end() ? end : shapes_end(), EDGE_WHOLE);
        if (bar_across < ACROSS_FULL) {
            bar_across++;
        }
    } else {
        window_rows_fill(0, battle_first_line(), shapes_end(),
                         (WindowEdge){ (float)(target.x - bar_upright), (float)(target.x + bar_upright + 1) });
        if (bar_upright < UPRIGHT_FULL) {
            bar_upright++;
        }
    }
}

/*
 * @routine D1:F5CD BattleGfxScreenKeepPoints
 * WHAT IT DOES: Puts a triangle's corners on the action's first three points.
 */
void BattleGfxScreenKeepPoints(unsigned triangle)
{
    FinePoint *corners = screen_triangles[triangle].corners;

    for (unsigned corner = 0; corner < COUNT(screen_triangles[triangle].corners); corner++) {
        corners[corner] = (FinePoint){ action_show.points[corner].x, action_show.points[corner].y };
    }
}

/*
 * @routine D1:FB68 BattleGfxScreenNarrowBand
 * WHAT IT DOES: Makes the band in the middle of the picture narrower: changes its distance from both sides.
 */
void BattleGfxScreenNarrowBand(s8 by)
{
    band_side = (u8)(band_side + by);
}

/*
 * @routine D1:FB72 BattleGfxScreenMiddleBand
 * WHAT IT DOES: Changes how high the band across the middle of the picture is, and draws it with the first window.
 * HOW: It opens up and down from line 106. Scripts count its half height up to 106 and its distance from the sides up
 *   to 128; in a picture that is larger than the screen both go as much further as it has room, so that it reaches the
 *   picture's edges when it would have reached the screen's.
 */
void BattleGfxScreenMiddleBand(s8 by)
{
    enum { MIDDLE = SHAPES_FOOT / 2, MIDDLE_ACROSS = SCREEN_WIDTH / 2 };
    int half = band_half_height + by;
    float open, away = (float)band_side / MIDDLE_ACROSS;
    float left = (float)battle_first_column(), right = (float)(battle_last_column() + 1);

    band_half_height = (u8)(half < 0 ? 0 : half > MIDDLE ? MIDDLE : half);
    open = (float)band_half_height / MIDDLE;
    window_rows_fill(0, (int)roundf(MIDDLE - open * (float)(MIDDLE - battle_first_line())),
                     (int)roundf(MIDDLE + open * (float)(shapes_end() - MIDDLE)),
                     (WindowEdge){ left + away * (MIDDLE_ACROSS - left), right - away * (right - MIDDLE_ACROSS) });
}

/*
 * @routine D1:FBCE BattleGfxFillWindows, D1:FCF4 BattleGfxCloseBothWindows, D1:FC38 BattleGfxCloseFirstWindow,
 *   D1:FC96 BattleGfxCloseSecondWindow, D1:FBDA BattleGfxOpenFirstWindow
 * WHAT IT DOES: Closes or opens the windows on the whole picture, one of four ways.
 */
void BattleGfxFillWindows(unsigned way)
{
    enum { CLOSES_BOTH, CLOSES_FIRST, CLOSES_SECOND, OPENS_FIRST };
    int first = battle_first_line(), end = battle_last_line() + 1;

    switch (way) {
    case CLOSES_BOTH:
        window_rows_fill(0, first, end, EDGE_NOTHING);
        window_rows_fill(1, first, end, EDGE_NOTHING);
        break;
    case CLOSES_FIRST:
        window_rows_fill(0, first, end, EDGE_NOTHING);
        break;
    case CLOSES_SECOND:
        window_rows_fill(1, first, end, EDGE_NOTHING);
        break;
    case OPENS_FIRST:
        window_rows_fill(0, first, end, EDGE_WHOLE);
        break;
    }
}
