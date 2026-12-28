/*
 * script_straight_ways.c: the commands of animation scripts that send a figure or an effect sprite to a place in a
 * straight line, and what all commands that last have in common.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"

/* ---- commands that last ---- */

bool ways_begin(const u8 *list, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        if (movers[list[i]].moving) {
            return false;
        }
    }
    return count != 0;
}

bool ways_are_over(const u8 *list, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        if (movers[list[i]].moving && !movers[list[i]].over) {
            return false;
        }
    }
    for (unsigned i = 0; i < count; i++) {
        movers[list[i]].moving = false;
    }
    return true;
}

/* ---- setting out ---- */

Point script_goal(unsigned part, u8 number)
{
    u8 list[FIGHTERS];

    return BattleGfxScriptPoint(number, script_movers(part, list) != 0 ? list[0] : PART_ACTOR);
}

u8 way_at_speed(WayMeasure *way, unsigned speed, unsigned times)
{
    enum { STEPS_MOST = 255 };
    unsigned steps;

    if (speed == 0) {                   /* it stays where it is for as long as a way can take */
        way->step_x = way->step_y = 0;
        return STEPS_MOST;
    }
    steps = way->longer / speed * times;
    if (steps > STEPS_MOST) {
        way->step_x = (s16)(way->step_x * (int)(way->longer * times) / STEPS_MOST);
        way->step_y = (s16)(way->step_y * (int)(way->longer * times) / STEPS_MOST);
        return STEPS_MOST;
    }
    way->step_x = (s16)(way->step_x * (int)speed);
    way->step_y = (s16)(way->step_y * (int)speed);
    return (u8)steps;
}

/* A step across, for a way that begins or ends at the side of a wide picture: as many steps as on the original's
   screen, and longer ones. */
static s16 longer_step(s16 step, int across, int across_on_screen)
{
    return across_on_screen == 0 ? step : (s16)(step * across / across_on_screen);
}

void start_line(unsigned number, Point goal)
{
    Mover *mover = &movers[number];
    Point from = mover_place(mover);
    Point first = script_place_on_screen(from), last = script_place_on_screen(goal);
    WayMeasure way = BattleGfxWaySteps(first, last);
    u8 angle = BattleGfxAngleBetween(first, last);

    mover->line_steps = way_at_speed(&way, mover->speed, 1);
    way.step_x = longer_step(way.step_x, goal.x - from.x, last.x - first.x);
    mover->facing = BattleGfxFacingOf(angle);
    if (number >= MOVER_FIGURES) {      /* a figure keeps the direction that a script gave it */
        mover->heading = mover->walk_heading = angle;
        mover->walked = 0;
    }
    mover->from = from;
    mover->goal = goal;
    mover->step_x = way.step_x;
    mover->step_y = way.step_y;
    mover->moved_x = mover->moved_y = 0;
    mover->step_countdown = 1;
    mover->motion = MOTION_LINE;
    mover->over = false;
    mover->moving = true;
}

/*
 * @routine C1:5135 BattleGfxStartFighterLine
 * WHAT IT DOES: Sends a figure to a place in a straight line, and turns it that way.
 */
void BattleGfxStartFighterLine(unsigned figure, Point goal)
{
    start_line(figure, goal);
}

/* ---- the commands ---- */

/*
 * @routine C1:4FED BattleGfxScriptGo
 * WHAT IT DOES: The common part of the commands for a straight way. The script stays at the command until the mover is
 *   there; for all targets it sends them on their way and goes on at once.
 */
static u8 BattleGfxScriptGo(unsigned part, Point goal, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    if (part == PART_TARGETS || ways_begin(list, count)) {
        for (unsigned i = 0; i < count; i++) {
            start_line(list[i], goal);
        }
        return part == PART_TARGETS ? length : 0;
    }
    return ways_are_over(list, count) ? length : 0;
}

/*
 * @routine C1:4FBF BattleGfxScriptGoTo
 * WHAT IT DOES: Script command: in a straight line to the place that its two operands give.
 */
u8 BattleGfxScriptGoTo(unsigned part, const u8 *command)
{
    return BattleGfxScriptGo(part, script_place_in_picture(command[1], command[2]), 3);
}

/*
 * @routine C1:4FD1 BattleGfxScriptGoToMark
 * WHAT IT DOES: Script command: in a straight line to the point that the script has marked.
 */
u8 BattleGfxScriptGoToMark(unsigned part, const u8 *command)
{
    (void)command;
    return BattleGfxScriptGo(part, (Point){ script.mark_x, script.mark_y }, 1);
}

/*
 * @routine C1:4FE3 BattleGfxScriptGoToPoint
 * WHAT IT DOES: Script command: in a straight line to a point named by its number, such as another fighter's place.
 */
u8 BattleGfxScriptGoToPoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptGo(part, script_goal(part, command[1]), 2);
}
