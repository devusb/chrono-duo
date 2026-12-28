/*
 * script_figure_looks.c: the animation scripts' commands that change how fighters look while they stand or move: the
 * copies that trail behind them, the shift up or down, the shaking, and before or behind which layers they are drawn.
 */
#include "btlgfx/btlgfx_scripts.h"

/* ---- the trail ---- */

/*
 * @routine C1:691B BattleGfxScriptAfterImages, C1:692B BattleGfxScriptSetAfterImages
 * WHAT IT DOES: A figure, or all targets, leave a trail of four copies: the first operand is the frames between two
 *   places that are remembered. The second one is read by nothing.
 */
u8 BattleGfxScriptAfterImages(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    for (unsigned n = 0; n < count; n++) {
        const Mover *mover = figure_mover(list[n]);
        BattleFigure *figure = &figures[list[n]];

        figure->trail.on = true;
        figure->trail.delay = command[1];
        figure->trail.countdown = 1;
        for (unsigned copy = 0; copy < TRAIL_COPIES; copy++) {
            figure->trail.places[copy] = (Point){ mover->x, mover->y };
        }
    }
    return 3;
}

/*
 * @routine C1:69BA BattleGfxScriptAfterImagesEnd
 * WHAT IT DOES: Ends the trail.
 */
u8 BattleGfxScriptAfterImagesEnd(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    (void)command;
    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].trail.on = false;
    }
    return 1;
}

/* ---- the shift ---- */

/*
 * @routine C1:6FA8 BattleGfxScriptShiftTo
 * WHAT IT DOES: Moves the shift up or down of the part's figures a frame further, and lets the script go on when the
 *   goal is reached. In the part of a sprite it is passed over.
 * HOW: The sum has to meet the goal exactly. All targets are gone through until one is there: from then on the script
 *   goes on.
 */
static u8 shift_to(unsigned part, s8 goal, s8 step, u8 length)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    if (count == 0) {
        return length;
    }
    for (unsigned n = 0; n < count; n++) {
        BattleFigure *figure = &figures[list[n]];

        if (figure->shift_y == goal) {
            return length;
        }
        figure->shift_y = (s8)(figure->shift_y + step);
    }
    return 0;
}

/*
 * @routine C1:6F9A BattleGfxScriptShiftDown
 * WHAT IT DOES: A figure is drawn further and further up or down until it is so many dots from its place: the operands
 *   are that distance and what is added a frame.
 */
u8 BattleGfxScriptShiftDown(unsigned part, const u8 *command)
{
    return shift_to(part, (s8)command[1], (s8)command[2], 3);
}

/*
 * @routine C1:6FEF BattleGfxScriptShiftBack
 * WHAT IT DOES: The shift goes back to nothing; the operand is what is added a frame.
 */
u8 BattleGfxScriptShiftBack(unsigned part, const u8 *command)
{
    return shift_to(part, 0, (s8)command[1], 2);
}

/* ---- without effect ---- */

/*
 * @routine C1:6FFC BattleGfxScriptFigureMarkAdd
 * WHAT IT DOES: Passes a frame. The mark that it counted up was read by nothing.
 */
u8 BattleGfxScriptFigureMarkAdd(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return 1;
}

/*
 * @routine C1:702B BattleGfxScriptFigureMarkClear
 * WHAT IT DOES: Passes a frame, as the command that counted the same mark up.
 */
u8 BattleGfxScriptFigureMarkClear(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return 1;
}

/* ---- shaking ---- */

/*
 * @routine C1:74B4 BattleGfxScriptShake
 * WHAT IT DOES: A figure, or all targets, shake to and fro along the way they head: the operands are how far, the
 *   frames between two changes, and the frames in all. The script goes on meanwhile; the frame work ends it.
 */
u8 BattleGfxScriptShake(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    for (unsigned n = 0; n < count; n++) {
        BattleFigure *figure = &figures[list[n]];
        Mover *mover = figure_mover(list[n]);

        figure->shake.width = command[1];
        figure->shake.delay = command[2];
        figure->shake.frames = (u8)(command[3] + 1);
        figure->shake.countdown = 1;
        figure->shake.other_side = true;
        mover->step_delay = mover->step_countdown = 1;
        mover->motion = MOTION_SHAKE;
        mover->moving = true;
    }
    return 4;
}

/* ---- before or behind the layers ---- */

/*
 * @routine C1:753A BattleGfxScriptSetPriority
 * WHAT IT DOES: Sets before which layers a figure, all targets, or a sprite are drawn. A beaten enemy whose priority is
 *   0 goes without dissolving.
 */
u8 BattleGfxScriptSetPriority(unsigned part, const u8 *command)
{
    enum { PRIORITY_BIT = 4, PRIORITY_MOST = 3 };
    u8 priority = command[1] >> PRIORITY_BIT & PRIORITY_MOST;
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].priority = priority;
    }
    if (part_is_sprite(part)) {
        effect_sprites[part_sprite(part)].priority = priority;
    }
    return 2;
}

/*
 * @routine C1:7579 BattleGfxScriptResetPriority
 * WHAT IT DOES: Sets the priority back to what it was when the battle began.
 */
u8 BattleGfxScriptResetPriority(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    (void)command;
    for (unsigned n = 0; n < count; n++) {
        figures[list[n]].priority = figures[list[n]].usual_priority;
    }
    if (part_is_sprite(part)) {
        effect_sprites[part_sprite(part)].priority = effect_sprites[part_sprite(part)].usual_priority;
    }
    return 1;
}
