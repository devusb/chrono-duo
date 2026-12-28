/*
 * script_circles.c: the commands of animation scripts that send a figure or an effect sprite round a point, on a circle
 * or on an ellipse half as high as it is wide.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"

/* The three operands that say how to go round. */
typedef struct Round {
    u8 radius;                          /* with OTHER_WAY */
    u8 angle;                           /* to begin at, or OWN_HEADING */
    u8 quarters;                        /* of a turn to make */
} Round;
enum { OTHER_WAY = 0x80, OWN_HEADING = 0xFF };

static Round read_round(const u8 *operands)
{
    return (Round){ operands[0], operands[1], operands[2] };
}

/* A figure stands in the middle from now on, and how far it is from there is its shift. A step of the angle is taken
   back at first, as one is made before the mover is seen. */
static void start_round(unsigned number, Point middle, Round round, MotionKind motion)
{
    enum { STEPS_MOST = 0xFFFF };
    Mover *mover = &movers[number];
    u8 angle = round.angle == OWN_HEADING ? mover->heading : round.angle;

    if (number < MOVER_FIGURES) {
        mover->x = middle.x;
        mover->y = middle.y;
    }
    mover->circle.middle = middle;
    mover->circle.turn = (s8)((round.radius & OTHER_WAY) != 0 ? -mover->speed : mover->speed);
    mover->circle.angle = (u8)(angle - mover->circle.turn);
    mover->circle.radius = round.radius & ~OTHER_WAY;
    mover->circle.steps = (u16)(mover->speed != 0 ? round.quarters * QUARTER_TURN / mover->speed : STEPS_MOST);
    mover->step_countdown = 1;
    mover->motion = motion;
    mover->over = false;
    mover->moving = true;
}

/*
 * @routine C1:6D14 BattleGfxScriptGoRound, C1:6D10 BattleGfxScriptCircleMotion
 * WHAT IT DOES: The common part of the commands for a circle and for an ellipse. The script stays at the command until
 *   the mover has been round, or the last of all targets.
 */
static u8 BattleGfxScriptGoRound(unsigned part, Point middle, Round round, MotionKind motion, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    if (ways_begin(list, count)) {
        for (unsigned i = 0; i < count; i++) {
            start_round(list[i], middle, round, motion);
        }
        return 0;
    }
    return ways_are_over(list, count) ? length : 0;
}

/*
 * @routine C1:6CF3 BattleGfxScriptCirclePoint
 * WHAT IT DOES: Script command: goes round a numbered point on a circle. Behind the point come the distance with the
 *   way round, the first angle and how many quarter turns.
 */
u8 BattleGfxScriptCirclePoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptGoRound(part, script_goal(part, command[1]), read_round(command + 2), MOTION_CIRCLE, 5);
}

/*
 * @routine C1:6F31 BattleGfxScriptCircleMemory
 * WHAT IT DOES: Script command: goes round the marked point on a circle.
 */
u8 BattleGfxScriptCircleMemory(unsigned part, const u8 *command)
{
    Point middle = { script.mark_x, script.mark_y };

    return BattleGfxScriptGoRound(part, middle, read_round(command + 1), MOTION_CIRCLE, 4);
}

/*
 * @routine C1:6F53 BattleGfxScriptEllipsePoint
 * WHAT IT DOES: Script command: goes round a numbered point on an ellipse.
 */
u8 BattleGfxScriptEllipsePoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptGoRound(part, script_goal(part, command[1]), read_round(command + 2), MOTION_ELLIPSE, 5);
}

/*
 * @routine C1:6F75 BattleGfxScriptEllipseMemory
 * WHAT IT DOES: Script command: goes round the marked point on an ellipse.
 */
u8 BattleGfxScriptEllipseMemory(unsigned part, const u8 *command)
{
    Point middle = { script.mark_x, script.mark_y };

    return BattleGfxScriptGoRound(part, middle, read_round(command + 1), MOTION_ELLIPSE, 4);
}
