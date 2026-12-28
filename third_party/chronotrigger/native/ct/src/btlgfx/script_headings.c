/*
 * script_headings.c: the animation scripts' commands that turn somebody: the way they look, one of four, and the way
 * they head, one of 256 angles, by which walks and shakes go.
 */
#include "btlgfx/btlgfx_scripts.h"

/*
 * @routine C1:5FDE BattleGfxScriptTurn
 * WHAT IT DOES: Makes a figure or a sprite look some way, such as towards the enemy: the operand names the direction,
 *   and each of all targets works it out from where it stands.
 */
u8 BattleGfxScriptTurn(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    for (unsigned n = 0; n < count; n++) {
        movers[list[n]].facing = BattleGfxScriptFacing(command[1], list[n]);
    }
    return 2;
}

/*
 * WHAT IT DOES: Finds whose heading three of the commands here change. In the part for all targets these are the
 *   helpers, the first target and the others, up to the first place where nobody is: an enemy that acts without helpers
 *   turns nobody. What walks on afterwards goes by that.
 */
static unsigned heading_movers(unsigned part, u8 list[FIGHTERS])
{
    unsigned count = 0;

    if (part != PART_TARGETS) {
        return script_movers(part, list);
    }
    while (count < FIGHTERS && script_actor(PART_HELPER_1 + count) != FIGHTER_NONE) {
        list[count] = script_actor(PART_HELPER_1 + count);
        count++;
    }
    return count;
}

static void set_heading(unsigned part, u8 heading)
{
    u8 list[FIGHTERS];
    unsigned count = heading_movers(part, list);

    for (unsigned n = 0; n < count; n++) {
        movers[list[n]].heading = heading;
    }
}

/*
 * @routine C1:6093 BattleGfxScriptHeadAs
 * WHAT IT DOES: Makes somebody head the same way as another: a figure of the action, or from 10 on a sprite.
 */
u8 BattleGfxScriptHeadAs(unsigned part, const u8 *command)
{
    enum { FIRST_SPRITE_NAMED = 10 };
    const Mover *leader = figure_mover(action_show.actor);

    if (command[1] >= FIRST_SPRITE_NAMED) {
        leader = sprite_mover((command[1] - FIRST_SPRITE_NAMED) % EFFECT_SPRITES);
    } else if (script_actor(command[1]) != FIGHTER_NONE) {
        leader = figure_mover(script_actor(command[1]));
    }
    set_heading(part, leader->heading);
    script.run_on = true;
    return 2;
}

/*
 * @routine C1:60E6 BattleGfxScriptHeadAlong
 * WHAT IT DOES: Makes somebody head the way from one point to another, both named by their numbers.
 */
u8 BattleGfxScriptHeadAlong(unsigned part, const u8 *command)
{
    unsigned mover = script_mover(part);

    set_heading(part, BattleGfxAngleBetween(BattleGfxScriptPoint(command[1], mover),
        BattleGfxScriptPoint(command[2], mover)));
    script.run_on = true;
    return 3;
}

/*
 * @routine C1:6154 BattleGfxScriptHeadAside
 * WHAT IT DOES: Turns somebody's heading by an angle.
 */
u8 BattleGfxScriptHeadAside(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = heading_movers(part, list);

    for (unsigned n = 0; n < count; n++) {
        movers[list[n]].heading += command[1];
    }
    script.run_on = true;
    return 2;
}

/*
 * @routine C1:6258 BattleGfxScriptHead
 * WHAT IT DOES: Sets the heading of a figure, a sprite or all targets.
 */
u8 BattleGfxScriptHead(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    for (unsigned n = 0; n < count; n++) {
        movers[list[n]].heading = command[1];
    }
    return 2;
}
