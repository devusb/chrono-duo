/* window_triangles.c: triangles cut out of the picture with a window, and beams that come down from above. */
#include "btlgfx/btlgfx_screen.h"

/*
 * @routine CD:3657 BattleGfxDrawTriangle, CD:367C BattleGfxDrawTriangleCorners, CD:3685 BattleGfxTriangleLines
 * WHAT IT DOES: Cuts a window to a triangle. The rows above and below it stay as they are.
 */
void BattleGfxDrawTriangle(unsigned window, const FinePoint corners[3])
{
    window_hull(window, corners, 3);
}

/*
 * @routine CD:38E5 BattleGfxSlope
 * WHAT IT DOES: How far a side goes across on each row, to the left below 0. A side without height has no slope.
 */
float BattleGfxSlope(float across, float down)
{
    return down == 0 ? 0 : across / down;
}

/*
 * @routine CD:3924 BattleGfxDrawFallingBeam, CD:3952 BattleGfxFallingBeamLines, CD:3B10 BattleGfxBeamAbove
 * WHAT IT DOES: Cuts a window to a beam that comes from the picture's upper edge: straight down to the higher of two
 *   points, and from there narrowing to the lower one.
 * HOW: It takes the corners of a triangle, of which the first two count.
 */
void BattleGfxDrawFallingBeam(unsigned window, const FinePoint corners[3])
{
    float above = (float)battle_first_line();
    const FinePoint beam[] = { { corners[0].x, above }, { corners[1].x, above }, corners[0], corners[1] };

    window_hull(window, beam, COUNT(beam));
}
