/*
 * screen_script_beams.c: opcodes of the screen's scripts for beams that go from one point of the action to another, and
 * for lines that turn about the middle of the screen.
 *
 * The action's points are kept by pairs: where a beam starts, and where it ends. The animation scripts of the attack
 * fill them.
 */
#include <math.h>

#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

enum { PAIR = 2, SECOND_PAIR = 1, PAIRS = ACTION_POINTS / PAIR };

static Point *pair_points(unsigned pair)
{
    return &action_show.points[(pair < PAIRS ? pair : 0) * PAIR];
}

/* ---- on the screen ---- */

static s16 within(int place, int least, int most)
{
    return (s16)(place < least ? least : place > most ? most : place);
}

/* The same across, in a wide picture: what comes close to one of its sides goes on beyond it, so that no beam is seen to
   end just before the edge. Close is never where the original's screen is, on which the fighters stand. */
static s16 within_or_beyond(int place)
{
    enum { CLOSE = 40, BEYOND = 8 };
    int left = battle_first_column(), right = battle_last_column();
    int close = view.margin < CLOSE ? view.margin : CLOSE;

    return (s16)(place < left + close ? left - BEYOND : place > right - close ? right + BEYOND : place);
}

/*
 * @routine CD:243A BattleGfxKeepPointsOnScreen, CD:2433 BattleGfxKeepPairOnScreen, CD:1B42 BattleGfxKeepAcross,
 *   CD:1B50 BattleGfxKeepDown
 * WHAT IT DOES: Moves the two points of a pair that lie too near an edge of the picture, or beyond it, onto the nearest
 *   place allowed: 8 dots from either side and from the upper edge, and above the lowest lines.
 */
static void keep_pair(Point *points)
{
    enum { FROM_EDGE = 8, LOWEST_LINES = SCREEN_LINES - SHAPES_FOOT };

    for (unsigned n = 0; n < PAIR; n++) {
        points[n].x = view.margin > 0 ? within_or_beyond(points[n].x)
            : within(points[n].x, battle_first_column() + FROM_EDGE, battle_last_column() + 1 - FROM_EDGE);
        points[n].y = within(points[n].y, battle_first_line() + FROM_EDGE, battle_last_line() + 1 - LOWEST_LINES);
    }
}

/*
 * @routine CD:2436 BattleGfxKeepFirstPairOnScreen
 * WHAT IT DOES: Keeps the first two points of the action in the picture.
 */
void BattleGfxKeepFirstPairOnScreen(void)
{
    keep_pair(pair_points(0));
}

/* ---- beams ---- */

/*
 * @routine CD:1B22 BattleGfxPairDirection, CE:E7CF BattleGfxScreenDirection
 * WHAT IT DOES: Half of a beam's width as a way across and down, at right angles to the direction from the first to the
 *   second point of a pair. The half width is one of the shared variables.
 * HOW: The direction is that of the two points themselves. Where they are the same it is to the left.
 */
static FinePoint half_width_across(const Point *points)
{
    enum { HALF_WIDTH = 14 };
    float across = (float)(points[1].x - points[0].x), down = (float)(points[1].y - points[0].y);
    float length = sqrtf(across * across + down * down), half = script.variables[HALF_WIDTH];

    if (length == 0) {
        return (FinePoint){ 0, half };
    }
    return (FinePoint){ half * down / length, -half * across / length };
}

static FinePoint beside(Point point, FinePoint way, float times)
{
    return (FinePoint){ point.x + times * way.x, point.y + times * way.y };
}

/*
 * @routine CD:1937 BattleGfxScreenConeToTarget
 * WHAT IT DOES: Draws a cone with the first window, from the first point of a pair, that widens towards the second.
 *   Operands: a number that nothing goes by, the pair.
 * HOW: The width at its end lies across the direction of the second pair, whichever pair is drawn.
 */
void BattleGfxScreenConeToTarget(ScreenScript *own, const u8 *operands)
{
    const Point *points = pair_points(operands[1]);
    FinePoint width, corners[3];

    (void)own;
    BattleGfxKeepFirstPairOnScreen();
    width = half_width_across(pair_points(SECOND_PAIR));
    corners[0] = beside(points[1], width, 1);
    corners[1] = beside(points[1], width, -1);
    corners[2] = (FinePoint){ points[0].x, points[0].y };
    BattleGfxDrawTriangle(0, corners);
}

/*
 * @routine CD:2466 BattleGfxDrawBeam
 * WHAT IT DOES: Draws a beam of even width between the two points of a pair.
 */
static void BattleGfxDrawBeam(unsigned window, const Point *points, FinePoint width)
{
    for (unsigned end = 0; end < PAIR; end++) {
        beam_corners[window][2 * end] = beside(points[end], width, 1);
        beam_corners[window][2 * end + 1] = beside(points[end], width, -1);
    }
    BattleGfxDrawShape(window);
}

/*
 * @routine CD:19B1 BattleGfxScreenBeamBetweenPoints
 * WHAT IT DOES: Draws a beam of even width between a pair of points, which are kept in the picture. Operands: the
 *   window, the pair.
 */
void BattleGfxScreenBeamBetweenPoints(ScreenScript *own, const u8 *operands)
{
    Point *points = pair_points(operands[1]);

    (void)own;
    keep_pair(points);
    BattleGfxDrawBeam(operands[0] & 1, points, half_width_across(points));
}

/*
 * @routine CD:2460 BattleGfxScreenBeamAlongSecondPair
 * WHAT IT DOES: Draws a beam between a pair of points whose width lies across the direction of the second pair.
 *   Operands: the window, the pair.
 */
void BattleGfxScreenBeamAlongSecondPair(ScreenScript *own, const u8 *operands)
{
    (void)own;
    BattleGfxKeepFirstPairOnScreen();
    BattleGfxDrawBeam(operands[0] & 1, pair_points(operands[1]), half_width_across(pair_points(SECOND_PAIR)));
}

/* ---- the turning line ---- */

/*
 * @routine CD:30BE BattleGfxScreenTurningLine, CD:3134 BattleGfxLineDirections
 * WHAT IT DOES: Turns a line about the middle of the screen like the hand of a clock, and cuts a window along it; or
 *   sets where it stands. Operands: the position to set, the number to add, and flags: bit 7 only sets, bit 1 is the
 *   second line, which has the second window.
 * HOW: A table has the point on the screen's border for each of the 256 positions.
 */
void BattleGfxScreenTurningLine(ScreenScript *own, const u8 *operands)
{
    enum { SECOND_LINE = 0x02, ONLY_SETS = 0x80 };
    unsigned line = (operands[2] & SECOND_LINE) != 0 ? 1 : 0;
    u8 position;

    if ((operands[2] & ONLY_SETS) != 0) {
        own->line_ends[line] = operands[0];
        return;
    }
    position = (u8)(own->line_ends[line] + operands[1]);
    own->line_ends[line] = position;
    slanting_line.border = (Point){ screen_edge_points[position][0], screen_edge_points[position][1] };
    BattleGfxDrawLineWindow(line);
}
