/*
 * script_walks.c: the commands of animation scripts that make a figure or an effect sprite walk on in the direction it
 * is heading: until something is in the way, a number of steps, or whichever comes first.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "btlgfx/btlgfx_ways.h"

enum { NO_END = 0xFF };                 /* a walk of as many steps as there can be */

static void start_walk(Mover *mover, u8 steps)
{
    mover->walk_heading = mover->heading;
    mover->facing = BattleGfxFacingOf(mover->heading);
    mover->from = mover_place(mover);
    mover->walked = 0;
    mover->steps_left = steps;
    mover->step_countdown = 1;
    mover->motion = MOTION_WALK;
    mover->over = false;
    mover->moving = true;
}

/* All set out if nobody is on his way yet. Says whether they did so now. */
static bool set_out(const u8 *list, unsigned count, u8 steps)
{
    if (!ways_begin(list, count)) {
        return false;
    }
    for (unsigned i = 0; i < count; i++) {
        start_walk(&movers[list[i]], steps);
    }
    return true;
}

/* Whether the ground 16 dots in front of a mover is closed. Beside the field there is none that a figure could walk on;
   a sprite flies on. */
static bool is_way_closed(unsigned number)
{
    enum { AHEAD = 16, FIELD_DOTS = 256 };
    const Mover *mover = &movers[number];
    Point place = {
        (s16)(mover->x + BattleGfxSineTimes((u8)(mover->walk_heading + QUARTER_TURN), AHEAD)),
        (s16)(mover->y + BattleGfxSineTimes(mover->walk_heading, AHEAD))
    };

    if (place.x < 0 || place.x >= FIELD_DOTS || place.y < 0 || place.y >= FIELD_DOTS) {
        return number < MOVER_FIGURES;
    }
    return (ground_map[square_of(place)] & (SQUARE_WALL | SQUARE_HOLE)) != 0;
}

/*
 * @routine C1:7C2B BattleGfxFighterMeets
 * WHAT IT DOES: Whether a fighter stands so close to somebody else that they touch.
 */
static bool BattleGfxFighterMeets(unsigned figure)
{
    box_places[figure] = mover_place(figure_mover(figure));
    BattleGfxFindBox(figure);
    return BattleGfxTouchesAnybody(figure) != FIGHTER_NONE;
}

/*
 * @routine C1:6751 BattleGfxScriptWalkOn
 * WHAT IT DOES: Script command: walks on until the ground in front is closed or the picture ends. The script stays at
 *   the command until then, or until the last of all targets has stopped.
 */
u8 BattleGfxScriptWalkOn(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);
    bool walking = false;

    (void)command;
    set_out(list, count, NO_END);
    for (unsigned i = 0; i < count; i++) {
        Mover *mover = &movers[list[i]];

        mover->moving = mover->moving && !mover->over && !is_way_closed(list[i]);
        walking = walking || mover->moving;
    }
    return walking ? 0 : 1;
}

/*
 * @routine C1:69C3 BattleGfxScriptWalkSteps
 * WHAT IT DOES: Script command: walks the number of steps in the operand. The script stays at the command until they
 *   are done, by the last of all targets too.
 */
u8 BattleGfxScriptWalkSteps(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    if (set_out(list, count, command[1])) {
        return 0;
    }
    return ways_are_over(list, count) ? 2 : 0;
}

/* Whether a walk goes on that ends at whatever is in the way. */
static bool walks_free(unsigned number)
{
    Mover *mover = &movers[number];

    if (mover->over || is_way_closed(number) || (number < MOVER_FIGURES && BattleGfxFighterMeets(number))) {
        return false;
    }
    return --mover->steps_left != 0;
}

/*
 * @routine C1:6AF0 BattleGfxScriptWalkStepsFree, C1:6C54 BattleGfxScriptWalkFreeSprite
 * @routine C1:6BE9 BattleGfxScriptWalkFreeTarget, C1:6C46 BattleGfxScriptWalkFreeNext
 * @routine C1:6C4A BattleGfxScriptWalkFreeDone, C1:6CE9 BattleGfxScriptWalkFreeStay
 * @routine C1:6CEE BattleGfxScriptWalkFreeOver
 * WHAT IT DOES: Script command: walks the number of steps in the operand, but stops as soon as the ground in front is
 *   closed or a figure would run into somebody. An effect sprite does not mind others.
 * HOW: The steps are counted down here in every frame as well as when one is made, so that at a step a frame only half
 *   of them are walked.
 */
u8 BattleGfxScriptWalkStepsFree(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);
    bool walking = false;

    set_out(list, count, command[1]);
    for (unsigned i = 0; i < count; i++) {
        Mover *mover = &movers[list[i]];

        mover->moving = mover->moving && walks_free(list[i]);
        walking = walking || mover->moving;
    }
    return walking ? 0 : 2;
}
