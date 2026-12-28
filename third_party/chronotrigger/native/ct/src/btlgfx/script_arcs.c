/*
 * script_arcs.c: the commands of animation scripts that let a figure or an effect sprite leap to a place in an arc.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"
#include "data/btlgfx_actions_tables.h"

/* The commands for four leaps in a row. */
enum { COMMAND_FOUR_LEAPS_POINT = 0x9C, COMMAND_FOUR_LEAPS_MARK = 0x9D };

static bool is_four_leaps(unsigned part)
{
    u8 command = action_scripts[script.parts[part].place];

    return command == COMMAND_FOUR_LEAPS_POINT || command == COMMAND_FOUR_LEAPS_MARK;
}

/* The speed the leap rises with at first, and what it loses with every step, so that it is at its top after half of
   them. */
static void start_rise(Mover *mover, u8 height, unsigned steps)
{
    enum { FLAT = 2, USUAL_RISE = 0xFFFF, FLAT_RISE = 0x7FFF, AT_ONCE = 0xFFFF };

    mover->leap_height = height;
    mover->first_rise = height == FLAT ? FLAT_RISE : USUAL_RISE;
    mover->rise = mover->first_rise;
    mover->gravity = (u16)(steps / 2 != 0 ? mover->first_rise / (steps / 2) : AT_ONCE);
    mover->height = 0;
    mover->falling = false;
}

static void start_leap(unsigned number, Point goal, u8 height, bool downwards, bool four_leaps)
{
    Mover *mover = &movers[number];
    Point from = mover_place(mover);
    Point end = four_leaps ? BattleGfxWayQuarter(from, goal) : goal;
    WayMeasure way = BattleGfxWaySteps(from, end);
    u8 angle = BattleGfxAngleBetween(from, end);

    start_rise(mover, height, way.longer);
    mover->leap_steps = way_at_speed(&way, mover->speed, four_leaps ? 4 : 1);
    mover->leap_downwards = downwards;
    mover->facing = BattleGfxFacingOf(angle);
    if (number >= MOVER_FIGURES) {
        mover->walk_heading = angle;
    }
    mover->from = from;
    mover->goal = goal;
    mover->step_x = way.step_x;
    mover->step_y = way.step_y;
    mover->moved_x = mover->moved_y = 0;
    mover->step_countdown = 1;
    mover->motion = MOTION_ARC;
    mover->over = false;
    mover->moving = true;
}

/*
 * @routine C1:62AA BattleGfxScriptLeap
 * WHAT IT DOES: The common part of the commands that let a mover leap to a place in an arc. The script stays at the
 *   command until it is there, or the last of all targets.
 * HOW: Two of the commands are for four leaps in a row: the way is measured by its first quarter, and four times as
 *   many steps are made.
 */
u8 BattleGfxScriptLeap(unsigned part, Point goal, u8 height, bool downwards, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    if (ways_begin(list, count)) {
        for (unsigned i = 0; i < count; i++) {
            start_leap(list[i], goal, height, downwards, is_four_leaps(part));
        }
        return 0;
    }
    return ways_are_over(list, count) ? length : 0;
}

/*
 * @routine C1:629B BattleGfxScriptLeapToPoint
 * WHAT IT DOES: Reads the operands of the leaps to a numbered point: how high, and which point.
 */
u8 BattleGfxScriptLeapToPoint(unsigned part, const u8 *command, bool downwards)
{
    return BattleGfxScriptLeap(part, script_goal(part, command[2]), command[1], downwards, 3);
}

/*
 * @routine C1:6299 BattleGfxScriptLeapPoint
 * WHAT IT DOES: Script command: leaps in an arc to a point named by its number, such as another fighter's place.
 */
u8 BattleGfxScriptLeapPoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptLeapToPoint(part, command, false);
}
