/*
 * script_leaps.c: the commands of animation scripts for leaps to the marked point, for the high leap over a fighter and
 * the dash to the point in the air above half of its way, for the waits that let the two meet there, and for marking a
 * point part of the way to another.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"

/* ---- leaps to the marked point ---- */

/* These commands have a height among their bytes, as the leaps to a numbered point have, but the original never looked
   at it: all of them are of one height, whatever stands there. */
enum { MARK_LEAP_HEIGHT = 1, MARK_LEAP_LENGTH = 2 };

static Point marked_point(void)
{
    return (Point){ script.mark_x, script.mark_y };
}

/*
 * @routine C1:672E BattleGfxScriptLeapMemory, C1:6730 BattleGfxScriptLeapToMemory
 * WHAT IT DOES: Script command: leaps in an arc to the point that the script has marked.
 */
u8 BattleGfxScriptLeapMemory(unsigned part, const u8 *command)
{
    (void)command;
    return BattleGfxScriptLeap(part, marked_point(), MARK_LEAP_HEIGHT, false, MARK_LEAP_LENGTH);
}

/*
 * @routine C1:6743 BattleGfxScriptDipPoint
 * WHAT IT DOES: Script command: goes to a numbered point in an arc that bends downwards.
 */
u8 BattleGfxScriptDipPoint(unsigned part, const u8 *command)
{
    return BattleGfxScriptLeapToPoint(part, command, true);
}

/*
 * @routine C1:674A BattleGfxScriptDipMemory
 * WHAT IT DOES: Script command: goes to the marked point in an arc that bends downwards.
 */
u8 BattleGfxScriptDipMemory(unsigned part, const u8 *command)
{
    (void)command;
    return BattleGfxScriptLeap(part, marked_point(), MARK_LEAP_HEIGHT, true, MARK_LEAP_LENGTH);
}

/* ---- the high leap ---- */

static void start_high_leap(unsigned number, Point goal)
{
    enum { RISE = 0x7FFF, GRAVITY = RISE / 128 };
    Mover *mover = &movers[number];
    Point from = mover_place(mover);
    WayMeasure way = BattleGfxWayPeak(from, goal);

    if (number >= MOVER_FIGURES) {
        mover->walk_heading = BattleGfxAngleBetween(from, goal);
        mover->facing = BattleGfxFacingOf(mover->walk_heading);
    }
    mover->from = from;
    mover->goal = goal;
    mover->step_x = (s16)(way.step_x * mover->speed);
    mover->step_y = (s16)(way.step_y * mover->speed);
    mover->moved_x = mover->moved_y = 0;
    mover->leap_height = 0;
    mover->leap_downwards = false;
    mover->rise = mover->first_rise = RISE;
    mover->gravity = GRAVITY;
    mover->height = 0;
    mover->falling = false;
    mover->leap_part = LEAP_RISES;
    mover->step_countdown = 1;
    mover->motion = MOTION_HIGH_LEAP;
    mover->over = false;
}

/*
 * @routine C1:705A BattleGfxScriptHighLeap
 * WHAT IT DOES: Script command: makes a high leap to a numbered point ready. The script goes on at once: it is the
 *   waits further on that let the leaper move.
 */
u8 BattleGfxScriptHighLeap(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);
    Point goal = script_goal(part, command[1]);

    for (unsigned i = 0; i < count; i++) {
        start_high_leap(list[i], goal);
    }
    return 2;
}

/* ---- the dash to the point in the air ---- */

/*
 * @routine C1:7313 BattleGfxLeapTiming
 * WHAT IT DOES: Sets the two waits so that the leap and the dash meet at the same time: whoever needs fewer frames
 *   starts later.
 */
static void BattleGfxLeapTiming(unsigned dash_frames)
{
    if (leap_wait >= dash_frames) {
        dash_wait = (u16)(leap_wait - dash_frames);
        leap_wait = 0;
    } else {
        leap_wait = (u16)(dash_frames - leap_wait);
        dash_wait = 0;
    }
}

/*
 * @routine C1:720E BattleGfxScriptDashToPeak
 * WHAT IT DOES: Script command: makes a straight way ready to the point in the air above half of the way of the last
 *   high leap, timed so that both arrive together. The script goes on at once.
 */
u8 BattleGfxScriptDashToPeak(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    (void)command;
    for (unsigned i = 0; i < count; i++) {
        start_line(list[i], leap_peak);
        movers[list[i]].moving = false;
    }
    if (count != 0) {
        BattleGfxLeapTiming(movers[list[0]].line_steps);
    }
    return 1;
}

/* ---- the waits ---- */

/* Lets all who are not there yet move. Says whether everybody is there; then nobody is marked as moving. */
static bool move_all(const u8 *list, unsigned count)
{
    bool over = true;

    for (unsigned i = 0; i < count; i++) {
        Mover *mover = &movers[list[i]];

        mover->moving = !mover->over;
        over = over && mover->over;
    }
    return over;
}

/*
 * @routine C1:7364 BattleGfxScriptMoveUntilDone, C1:73A3 BattleGfxScriptLeapStay, C1:73A8 BattleGfxScriptLeapOver
 * WHAT IT DOES: Script command: lets a mover go the way that was made ready, and stays here until the motion says that
 *   it is over. The mark for it is taken away then, so that the same command can be used for the next part of a leap.
 */
u8 BattleGfxScriptMoveUntilDone(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    (void)command;
    if (!move_all(list, count)) {
        return 0;
    }
    for (unsigned i = 0; i < count; i++) {
        movers[list[i]].over = false;
    }
    return 1;
}

/*
 * @routine C1:7349 BattleGfxScriptLeapWait
 * WHAT IT DOES: Script command: the leaper waits for the right moment and then leaps. The script stays here until the
 *   first part of the leap is over.
 */
u8 BattleGfxScriptLeapWait(unsigned part, const u8 *command)
{
    if (leap_wait != 0) {
        leap_wait--;
        return 0;
    }
    return BattleGfxScriptMoveUntilDone(part, command);
}

/*
 * @routine C1:73AD BattleGfxScriptDashWait
 * WHAT IT DOES: Script command: the one who dashes waits for the right moment and then goes. The script stays here
 *   until he is there.
 */
u8 BattleGfxScriptDashWait(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    (void)command;
    if (dash_wait != 0) {
        dash_wait--;
        return 0;
    }
    return move_all(list, count) ? 1 : 0;
}

/* ---- a point on the way ---- */

/*
 * @routine C1:7468 BattleGfxPointOnWay
 * WHAT IT DOES: The point so many dots along a way, counted on its longer side. If the way is no longer than that it is
 *   0, 0, by which a script sees that somebody is close enough already.
 */
static Point BattleGfxPointOnWay(Point from, Point to, unsigned distance)
{
    WayMeasure way = BattleGfxWaySteps(from, to);

    if (distance >= way.longer) {
        return (Point){ 0, 0 };
    }
    if (distance == 0) {
        distance = 256;
    }
    return (Point){
        (s16)(from.x + ((way.step_x * (int)distance) >> 8)), (s16)(from.y + ((way.step_y * (int)distance) >> 8))
    };
}

/*
 * @routine C1:740B BattleGfxScriptRememberWayPoint
 * WHAT IT DOES: Script command: marks the point that lies so many dots from the mover on the way to a numbered point.
 *   All targets together have no single place, and nothing is marked for them.
 */
u8 BattleGfxScriptRememberWayPoint(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];

    if (part != PART_TARGETS && script_movers(part, list) != 0) {
        Point mark = BattleGfxPointOnWay(mover_place(&movers[list[0]]), script_goal(part, command[2]), command[1]);

        script.mark_x = mark.x;
        script.mark_y = mark.y;
    }
    return 3;
}
