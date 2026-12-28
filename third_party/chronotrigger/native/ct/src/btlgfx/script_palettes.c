/*
 * script_palettes.c: the animation scripts' commands that change colours: those of the action's own sprites, at once or
 * in loops, and those of fighters who take on an effect's colours, flicker in them, or have them run over their bodies.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"
#include "field/field_colours.h"
#include "system/game.h"

enum { ROW_COLOURS = 16 };

/*
 * @routine C1:5D1D BattleGfxScriptColours
 * WHAT IT DOES: Puts new colours into the line of the action's sprites: the operand picks a step of the action's list
 *   of colours. It has a set of seven colours or of three and says at which quarter of the line they begin.
 */
u8 BattleGfxScriptColours(unsigned part, const u8 *command)
{
    (void)part;
    BattleGfxShowActionColour(command[1]);
    script.run_on = true;
    return 2;
}

/* ---- loops ---- */

/*
 * @routine C1:5D93 BattleGfxScriptStartColourLoop
 * WHAT IT DOES: Four commands that start one of the four colour loops: the operands are the frames of a step, and the
 *   first and the last step in the action's list that it goes through (BattleGfxStepColourLoops).
 */
u8 BattleGfxScriptStartColourLoop(unsigned part, const u8 *command)
{
    enum { FIRST_START = 0x61 };

    (void)part;
    colour_loops[command[0] - FIRST_START] = (ColourLoop){
        .on = true, .step = 0xFF, .countdown = 1, .period = command[1], .first = command[2], .last = command[3]
    };
    script.run_on = true;
    return 4;
}

/*
 * @routine C1:5DC1 BattleGfxScriptStopColourLoop
 * WHAT IT DOES: Four commands that stop one of the loops; the colours stay as they are.
 */
u8 BattleGfxScriptStopColourLoop(unsigned part, const u8 *command)
{
    enum { FIRST_STOP = 0x65 };

    (void)part;
    colour_loops[command[0] - FIRST_STOP].on = false;
    script.run_on = true;
    return 1;
}

/* ---- fighters ---- */

/* Whose colours these commands change. The part of a sprite does it to all targets, as theirs does. */
static unsigned coloured_figures(unsigned part, u8 list[FIGHTERS])
{
    return script_figures(part < PART_TARGETS ? part : (unsigned)PART_TARGETS, list);
}

/* The colours of the place that a special enemy, which is drawn as part of it, has for itself: the set over and over.
   */
static void colour_special_enemy(const u16 *set)
{
    for (unsigned at = special_enemy.first_colour, n = 0; at < SPRITE_COLOURS; at++, n++) {
        shown_colours[at] = set[n % COUNT(fighter_effect_colours[0])];
    }
}

/*
 * @routine C1:5DDC BattleGfxScriptSetFighterColours
 * WHAT IT DOES: Fills the line of colours that is kept for this with a set of the effect's and white, and has the
 *   figures drawn in it. A special enemy gets the set in its part of the place's colours as well.
 */
static void take_effect_colours(unsigned part, u8 set)
{
    enum { WHITE = 0x7FFF, FIRST = SPRITE_COLOURS + PALETTE_ROUND * ROW_COLOURS + 1 };
    u8 list[FIGHTERS];
    unsigned count = coloured_figures(part, list);
    bool special = false;

    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].palette = PALETTE_ROUND;
        special |= special_enemy.kind != 0 && figures[list[n]].part_of_special_enemy;
    }
    for (unsigned n = 0; n < ROW_COLOURS - 1; n++) {
        shown_colours[FIRST + n] = n < COUNT(fighter_effect_colours[0]) ? fighter_effect_colours[set][n] : WHITE;
    }
    if (special) {
        colour_special_enemy(fighter_effect_colours[set]);
    }
}

/*
 * @routine C1:5E8B BattleGfxScriptGiveColoursBack
 * WHAT IT DOES: Gives the figures their own lines of colours back, and to a single enemy the special enemy's part of
 *   the place's colours too.
 */
static void give_colours_back(unsigned part)
{
    u8 list[FIGHTERS];
    unsigned count = coloured_figures(part, list);

    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].palette = figures[list[n]].usual_palette;
    }
    if (part < PART_TARGETS && count != 0 && is_enemy(list[0]) && special_enemy.kind != 0) {
        for (unsigned at = special_enemy.first_colour; at < SPRITE_COLOURS; at++) {
            shown_colours[at] = screen_colours[at];
        }
    }
}

/*
 * @routine C1:5DD3 BattleGfxScriptColourFighters
 * WHAT IT DOES: Draws a fighter, or all targets, in a set of colours of the effect: the operand is its number.
 */
u8 BattleGfxScriptColourFighters(unsigned part, const u8 *command)
{
    take_effect_colours(part, command[1]);
    script.run_on = true;
    return 2;
}

/*
 * @routine C1:5E87 BattleGfxScriptOwnColours
 * WHAT IT DOES: Draws a fighter, or all targets, in their own colours again.
 */
u8 BattleGfxScriptOwnColours(unsigned part, const u8 *command)
{
    (void)command;
    give_colours_back(part);
    return 1;
}

/*
 * @routine C1:5EDF BattleGfxScriptStartColourRound
 * WHAT IT DOES: Lets the effect's colours go round, so that they run over the figures: the operand is the frames of a
 *   step. If one of those who are hit is part of the special enemy and in these colours, the place's go round too.
 */
u8 BattleGfxScriptStartColourRound(unsigned part, const u8 *command)
{
    (void)part;
    colour_round.on = true;
    colour_round.period = command[1];
    colour_round.countdown = 1;
    for (unsigned n = 0; special_enemy.kind != 0 && n < FIGHTERS && action_show.targets[n] != FIGHTER_NONE; n++) {
        const BattleFigure *target = &figures[action_show.targets[n]];

        if (target->part_of_special_enemy && target->palette == PALETTE_ROUND) {
            colour_round.background_too = true;
        }
    }
    return 2;
}

/*
 * @routine C1:5F13 BattleGfxScriptFlicker, C1:5F59 BattleGfxFlickerOwn, C1:5F5C BattleGfxFlickerWait,
 *   C1:5F5E BattleGfxFlickerTargets, C1:5F62 BattleGfxFlickerTarget, C1:5F8A BattleGfxFlickerTargetsOwn,
 *   C1:5F8D BattleGfxFlickerNextTarget, C1:5F91 BattleGfxFlickerStay, C1:5F95 BattleGfxFlickerPassOver
 * WHAT IT DOES: Lets a fighter, or all targets, change to and fro between their own colours and a set of the effect's,
 *   until the script's first variable is 0. The operands are the set and the frames between two changes. In the part of
 *   a sprite it is passed over.
 * HOW: Each fighter counts for himself, but the first whose time is over changes the colours of all targets together,
 *   and those behind him do not count in that frame. When they take on the effect's colours the command is done once
 *   more in the same frame, so the first of the frames that they stay is counted at once.
 */
u8 BattleGfxScriptFlicker(unsigned part, const u8 *command)
{
    enum { LENGTH = 3 };
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    if (script.variables[0] == 0) {
        give_colours_back(part);
        return LENGTH;
    }
    if (part_is_sprite(part)) {
        return LENGTH;
    }
    for (unsigned n = 0; n < count; n++) {
        BattleFigure *figure = &figures[list[n]];

        if (figure->flicker_countdown != 0) {
            figure->flicker_countdown--;
            continue;
        }
        figure->flicker_countdown = command[2];
        figure->flicker_other = !figure->flicker_other;
        if (figure->flicker_other) {
            take_effect_colours(part, command[1]);
            script.run_on = true;
        } else {
            give_colours_back(part);
        }
        break;
    }
    return 0;
}

/*
 * @routine C1:5F9A BattleGfxScriptStopColourRound
 * WHAT IT DOES: Stops the going round of the effect's colours.
 */
u8 BattleGfxScriptStopColourRound(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    colour_round.on = colour_round.background_too = false;
    return 1;
}
