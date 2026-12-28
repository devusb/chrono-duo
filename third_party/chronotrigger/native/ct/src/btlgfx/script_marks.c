/*
 * script_marks.c: the animation scripts' commands that show and hide figures and sprites, say what is drawn in front of
 * what, and stop the colours of the scenery.
 */
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/* ---- figures ---- */

/*
 * @routine C1:580A BattleGfxScriptSetInFront
 * WHAT IT DOES: Draws the figures in front of everybody, or by where they stand. Who is in nobody's way stays so.
 */
static u8 set_front(unsigned part, FigureFront front)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    for (unsigned n = 0; n < count; n++) {
        if (figures[list[n]].front != FRONT_FREE) {
            figures[list[n]].front = front;
        }
    }
    return 1;
}

/*
 * @routine C1:5806 BattleGfxScriptInFront
 * WHAT IT DOES: Draws a figure, or all targets, in front of everybody else.
 */
u8 BattleGfxScriptInFront(unsigned part, const u8 *command)
{
    (void)command;
    return set_front(part, FRONT_FIRST);
}

/*
 * @routine C1:5840 BattleGfxScriptInRow
 * WHAT IT DOES: Draws a figure, or all targets, by their place again: who stands further down is in front.
 */
u8 BattleGfxScriptInRow(unsigned part, const u8 *command)
{
    (void)command;
    return set_front(part, FRONT_USUAL);
}

/*
 * @routine C1:5848 BattleGfxScriptSetHidden
 * WHAT IT DOES: Takes figures off the picture or shows them again. Among all targets those who are kept back stay so; a
 *   single one does not.
 */
static u8 set_hiding(unsigned part, FigureHiding hiding)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    for (unsigned n = 0; n < count; n++) {
        if (part != PART_TARGETS || figures[list[n]].hiding != FIGURE_KEPT_BACK) {
            figures[list[n]].hiding = hiding;
        }
    }
    return 1;
}

/*
 * @routine C1:5844 BattleGfxScriptHide
 * WHAT IT DOES: Makes a figure, or all targets, vanish from the picture.
 */
u8 BattleGfxScriptHide(unsigned part, const u8 *command)
{
    (void)command;
    return set_hiding(part, FIGURE_HIDDEN);
}

/*
 * @routine C1:5879 BattleGfxScriptUnhide
 * WHAT IT DOES: Shows a figure, or all targets, again.
 */
u8 BattleGfxScriptUnhide(unsigned part, const u8 *command)
{
    (void)command;
    return set_hiding(part, FIGURE_SEEN);
}

/*
 * @routine C1:587D BattleGfxScriptClearShift
 * WHAT IT DOES: Draws a figure, or all targets, exactly at their place again.
 */
u8 BattleGfxScriptClearShift(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    (void)command;
    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].shift_x = figures[list[n]].shift_y = 0;
    }
    return 1;
}

/*
 * @routine C1:58AB BattleGfxScriptAppear
 * WHAT IT DOES: Brings a fighter, or all targets, into the battle.
 */
u8 BattleGfxScriptAppear(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    (void)command;
    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].present = true;
        figures[list[n]].is_out = false;
    }
    script.run_on = true;
    return 1;
}

/*
 * @routine C1:5CF1 BattleGfxScriptComeBack, C1:5CF3 BattleGfxScriptSetAway
 * WHAT IT DOES: Puts a single fighter back into the picture, so that he can be aimed at. Whom a script has hidden stays
 *   hidden.
 */
u8 BattleGfxScriptComeBack(unsigned part, const u8 *command)
{
    u8 figure = part < PART_TARGETS ? script_actor(part) : FIGHTER_NONE;

    (void)command;
    if (figure != FIGHTER_NONE && figures[figure].hiding == FIGURE_KEPT_BACK) {
        figures[figure].hiding = FIGURE_SEEN;
    }
    return 1;
}

/*
 * @routine C1:5D12 BattleGfxScriptGoAway
 * WHAT IT DOES: Takes a single fighter out of the picture, so that he cannot be aimed at.
 */
u8 BattleGfxScriptGoAway(unsigned part, const u8 *command)
{
    u8 figure = part < PART_TARGETS ? script_actor(part) : FIGHTER_NONE;

    (void)command;
    if (figure != FIGHTER_NONE) {
        figures[figure].hiding = FIGURE_KEPT_BACK;
    }
    return 1;
}

/* ---- the scenery ---- */

/*
 * @routine C1:58DC BattleGfxScriptStopSceneryColours
 * WHAT IT DOES: Stops the scenery's own moving colours.
 */
u8 BattleGfxScriptStopSceneryColours(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    battle_screen.holds_place_colours = true;
    return 1;
}

/*
 * @routine C1:58E4 BattleGfxScriptStartSceneryColours
 * WHAT IT DOES: Lets the scenery's colours go on.
 */
u8 BattleGfxScriptStartSceneryColours(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    battle_screen.holds_place_colours = false;
    return 1;
}

/* ---- sprites ---- */

static u8 show_all_sprites(bool shown)
{
    for (unsigned sprite = 0; sprite < EFFECT_SPRITES; sprite++) {
        effect_sprites[sprite].shown = shown;
    }
    return 1;
}

/*
 * @routine C1:5FA5 BattleGfxScriptShowAllSprites
 * WHAT IT DOES: Shows all eight sprites of the effect.
 */
u8 BattleGfxScriptShowAllSprites(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return show_all_sprites(true);
}

/*
 * @routine C1:5FB3 BattleGfxScriptHideAllSprites
 * WHAT IT DOES: Hides all eight sprites of the effect.
 */
u8 BattleGfxScriptHideAllSprites(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return show_all_sprites(false);
}

/*
 * @routine C1:5FC1 BattleGfxScriptShowSprite, C1:5FC3 BattleGfxScriptCountSpriteShown
 * WHAT IT DOES: Shows the sprite that this part of the script is for.
 */
u8 BattleGfxScriptShowSprite(unsigned part, const u8 *command)
{
    (void)command;
    if (part_is_sprite(part)) {
        effect_sprites[part_sprite(part)].shown = true;
    }
    return 1;
}

/*
 * @routine C1:5FD3 BattleGfxScriptHideSprite
 * WHAT IT DOES: Hides the sprite that this part of the script is for.
 */
u8 BattleGfxScriptHideSprite(unsigned part, const u8 *command)
{
    (void)command;
    if (part_is_sprite(part)) {
        effect_sprites[part_sprite(part)].shown = false;
    }
    return 1;
}

/*
 * @routine C1:6063 BattleGfxScriptSpriteWith
 * WHAT IT DOES: Ties a sprite to a figure of the action, the operand, for the order in which things are drawn. What it
 *   was tied to before stays as well.
 */
static u8 order_sprite(unsigned part, const u8 *command, u8 order)
{
    u8 figure = script_actor(command[1]);

    if (part_is_sprite(part) && figure != FIGHTER_NONE) {
        effect_sprites[part_sprite(part)].order_figure = figure;
        effect_sprites[part_sprite(part)].order[figure] = order;
    }
    return 2;
}

/*
 * @routine C1:6059 BattleGfxScriptSpriteBefore
 * WHAT IT DOES: Draws the sprite in front of a certain figure.
 */
u8 BattleGfxScriptSpriteBefore(unsigned part, const u8 *command)
{
    return order_sprite(part, command, ORDER_BEFORE);
}

/*
 * @routine C1:605F BattleGfxScriptSpriteBehind
 * WHAT IT DOES: Draws the sprite behind a certain figure.
 */
u8 BattleGfxScriptSpriteBehind(unsigned part, const u8 *command)
{
    return order_sprite(part, command, ORDER_BEHIND);
}
