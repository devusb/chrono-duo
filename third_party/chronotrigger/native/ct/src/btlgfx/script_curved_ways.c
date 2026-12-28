/*
 * script_curved_ways.c: the commands of animation scripts that send a figure or an effect sprite to a place in a curve:
 * it sets out in one direction and turns towards its goal as it flies.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"

/*
 * @routine C1:53B0 BattleGfxShorterTurn
 * WHAT IT DOES: Whether the angle has to get smaller, and not larger, to come from one direction to another the shorter
 *   way round.
 */
static bool BattleGfxShorterTurn(u8 from, u8 to)
{
    switch ((to / QUARTER_TURN - from / QUARTER_TURN) & 3) {
    case 0:
        return from >= to;
    case 1:
        return false;
    case 2:
        return (u8)(from + HALF_TURN) < to;
    default:
        return true;
    }
}

static void start_curve(Mover *mover, u8 angle, Point goal)
{
    enum { OWN_HEADING = 0xFF };

    mover->homing.angle = angle == OWN_HEADING ? mover->heading : angle;
    mover->homing.shrinks = BattleGfxShorterTurn(mover->homing.angle, BattleGfxAngleBetween(mover_place(mover), goal));
    mover->homing.straight = false;
    mover->goal = goal;
    mover->walked = 0;
    mover->step_countdown = 1;
    mover->motion = MOTION_CURVE;
    mover->over = false;
    mover->moving = true;
}

/*
 * @routine C1:522B BattleGfxScriptCurve
 * WHAT IT DOES: The common part of the commands for a curve. The script stays at the command until the mover is there,
 *   or the last of all targets.
 */
static u8 BattleGfxScriptCurve(unsigned part, u8 angle, Point goal, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    if (ways_begin(list, count)) {
        for (unsigned i = 0; i < count; i++) {
            start_curve(&movers[list[i]], angle, goal);
        }
        return 0;
    }
    return ways_are_over(list, count) ? length : 0;
}

/*
 * @routine C1:51EE BattleGfxScriptCurveTo
 * WHAT IT DOES: Script command: in a curve to the place that its operands give, behind the angle to set out in.
 */
u8 BattleGfxScriptCurveTo(unsigned part, const u8 *command)
{
    return BattleGfxScriptCurve(part, command[1], (Point){ command[2], command[3] }, 4);
}

/*
 * @routine C1:5205 BattleGfxScriptCurveToMark
 * WHAT IT DOES: Script command: in a curve to the point that the script has marked.
 */
u8 BattleGfxScriptCurveToMark(unsigned part, const u8 *command)
{
    return BattleGfxScriptCurve(part, command[1], (Point){ script.mark_x, script.mark_y }, 2);
}

/*
 * @routine C1:521C BattleGfxScriptCurveToPoint
 * WHAT IT DOES: Script command: in a curve to a point named by its number.
 */
u8 BattleGfxScriptCurveToPoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptCurve(part, command[1], script_goal(part, command[2]), 3);
}
