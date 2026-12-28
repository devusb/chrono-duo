/*
 * script_animations.c: the animation scripts' commands that start a figure's or a sprite's own animation, wait for it,
 * or show a single picture of it, and those that set how fast somebody moves. The animations go on in action_show.c
 * (figures) and effect_colours_and_parts.c (sprites).
 */
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"
#include "data/btlgfx_figures_tables.h"

/*
 * @routine C1:4D08 BattleGfxScriptStartAnimation
 * WHAT IT DOES: Starts an animation, by its number, for whoever this part of the script is for. The step before the
 *   first is set, so the first picture comes with the next frame.
 */
static void start_animation(unsigned part, u8 number, Playing playing)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    if (part_is_sprite(part)) {
        const ActionFrameSet *set = &action_frame_sets[action_look.frames];
        EffectSprite *sprite = &effect_sprites[part_sprite(part)];

        sprite->play.frames = set->first[number];
        sprite->play.steps_a_facing = set->steps_a_facing[number];
        sprite->play.playing = playing;
        sprite->play.frames_left = 0;
        sprite->play.step = 0xFF;
        sprite->play.facing_before = (Facing)FACING_NONE;
        return;
    }
    for (unsigned n = 0; n < count; n++) {
        BattleFigure *figure = &figures[list[n]];

        figure->play.pose = number;
        figure->play.playing = playing;
        figure->play.frames = 0;
        figure->play.step = 0xFF;
        figure->play.facing = (Facing)FACING_NONE;
    }
}

static bool any_plays(const u8 *list, unsigned count)
{
    for (unsigned n = 0; n < count; n++) {
        if (figures[list[n]].play.playing != PLAYS_NOT) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:4D04 BattleGfxScriptPlay
 * WHAT IT DOES: Starts an animation that goes on over and over. The operand is the animation.
 */
u8 BattleGfxScriptPlay(unsigned part, const u8 *command)
{
    start_animation(part, command[1], PLAYS_ON);
    script.run_on = true;
    return 2;
}

/* A sprite is seen for as long as its animation runs. */
static u8 play_sprite_once(unsigned part, u8 number)
{
    EffectSprite *sprite = &effect_sprites[part_sprite(part)];

    if (!sprite->play.once_begun) {
        sprite->play.once_begun = true;
        start_animation(part, number, PLAYS_ONCE);
        sprite->shown = true;
        return 0;
    }
    if (sprite->play.playing != PLAYS_NOT) {
        return 0;
    }
    sprite->play.once_begun = false;
    sprite->shown = false;
    return 2;
}

/*
 * @routine C1:4E22 BattleGfxScriptPlayOnce
 * WHAT IT DOES: Plays an animation once and goes on when it is over.
 * HOW: A mark tells whether it has been started. For all targets it is the first one's, and it stays when they are
 *   through: a second such command in the same action goes on at once, and the actions were made with that.
 */
u8 BattleGfxScriptPlayOnce(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    if (part_is_sprite(part)) {
        return play_sprite_once(part, command[1]);
    }
    if (count == 0) {
        return 2;
    }
    if (!figures[list[0]].play.once_begun) {
        figures[list[0]].play.once_begun = true;
        start_animation(part, command[1], PLAYS_ONCE);
        return 0;
    }
    if (any_plays(list, count)) {
        return 0;
    }
    if (part != PART_TARGETS) {
        figures[list[0]].play.once_begun = false;
    }
    return 2;
}

/* The first picture of an animation, for a sprite. */
static u8 show_first_of_sprite(unsigned part, u8 number)
{
    EffectSprite *sprite = &effect_sprites[part_sprite(part)];

    if (!sprite->play.only_step) {
        sprite->play.only_step = true;
        start_animation(part, number, PLAYS_ONCE);
        return 0;
    }
    if (sprite->play.playing != PLAYS_NOT) {
        return 0;
    }
    sprite->play.only_step = false;
    return 2;
}

/*
 * @routine C1:4EA2 BattleGfxScriptShowFirst, C1:4EF7 BattleGfxScriptShowFirstSprite
 * WHAT IT DOES: Shows the first picture of an animation and stays with it. Of all targets only the first does so; the
 *   others play the animation once.
 */
u8 BattleGfxScriptShowFirst(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    BattleFigure *first;

    if (part_is_sprite(part)) {
        return show_first_of_sprite(part, command[1]);
    }
    if (script_figures(part, list) == 0) {
        return 2;
    }
    first = &figures[list[0]];
    if (first->play.only_step == 0) {
        first->play.only_step = 1;
        start_animation(part, command[1], PLAYS_ONCE);
        return 0;
    }
    if (first->play.playing != PLAYS_NOT) {
        return 0;
    }
    first->play.only_step = 0;
    return 2;
}

/*
 * @routine C1:577D BattleGfxScriptShowStep
 * WHAT IT DOES: Shows one step of an animation and stays with it: the first operand is the animation, the second one
 *   more than the step.
 * HOW: Of all targets the first has the step's mark, and keeps it, so that the command works once in an action. A
 *   sprite plays the animation on and on, and the command's third byte is the next command: the scripts are read as
 *   they have always been.
 */
u8 BattleGfxScriptShowStep(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    if (part_is_sprite(part)) {
        EffectSprite *sprite = &effect_sprites[part_sprite(part)];

        if (!sprite->play.only_step) {
            sprite->play.only_step = command[2] != 0;
            return BattleGfxScriptPlay(part, command);
        }
        if (sprite->play.playing != PLAYS_NOT) {
            return 0;
        }
        sprite->play.only_step = false;
        return 3;
    }
    if (count == 0) {
        return 3;
    }
    if (figures[list[0]].play.only_step == 0) {
        figures[list[0]].play.only_step = command[2];
        start_animation(part, command[1], PLAYS_ONCE);
        return 0;
    }
    if (any_plays(list, count)) {
        return 0;
    }
    if (part != PART_TARGETS) {
        figures[list[0]].play.only_step = 0;
    }
    return 3;
}

/* ---- speeds ---- */

/*
 * @routine C1:4F1A BattleGfxScriptOwnSpeed
 * WHAT IT DOES: A figure, or all targets, move at their own speed again. A sprite has none.
 */
u8 BattleGfxScriptOwnSpeed(unsigned part, const u8 *command)
{
    u8 list[FIGHTERS];
    unsigned count = script_figures(part, list);

    (void)command;
    for (unsigned n = 0; n < count; n++) {
        figure_mover(list[n])->speed = figures[list[n]].usual_speed;
        figure_mover(list[n])->step_delay = figures[list[n]].usual_delay;
    }
    return 1;
}

/*
 * @routine C1:4F54 BattleGfxScriptSpeed
 * WHAT IT DOES: Eight commands, one for each of the eight speeds, slow to fast.
 */
u8 BattleGfxScriptSpeed(unsigned part, const u8 *command)
{
    enum { FIRST_SPEED = 0x08 };
    const SpeedStep *speed = &speed_steps[command[0] - FIRST_SPEED];
    u8 list[FIGHTERS];
    unsigned count = script_movers(part, list);

    for (unsigned n = 0; n < count; n++) {
        movers[list[n]].speed = speed->dots;
        movers[list[n]].step_delay = speed->delay;
    }
    return 1;
}
