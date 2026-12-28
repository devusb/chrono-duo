/*
 * effect_colours_and_parts.c: an action's moving colours and its effect sprites: each frame they go on to the next
 * entry of their lists.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"
#include "field/field_colours.h"
#include "system/game.h"

/* A step of the action's list of colours into the line of its sprites: seven colours or three. */
void BattleGfxShowActionColour(u8 step)
{
    enum { LINE_COLOURS = 16, LARGE_SET = 7, SMALL_SET = 3 };
    const ActionColour *colour = &action_colours[action_look.colour_list + step];
    const u16 *set = colour->large ? effect_large_colours[colour->set] : effect_small_colours[colour->set];
    unsigned count = colour->large ? LARGE_SET : SMALL_SET, first = colour->quarter + 1u;

    for (unsigned n = 0; n < count && first + n < LINE_COLOURS; n++) {
        shown_colours[SPRITE_COLOURS + PALETTE_ACTION * LINE_COLOURS + first + n] = set[n];
    }
}

/*
 * @routine CC:F1E7 BattleGfxStepColourLoops, CC:F365 BattleGfxMultiplyBytes
 * WHAT IT DOES: Runs the up to four colour loops of an action: each goes on to the next step of its part of the
 *   action's list when its time is over, and behind the last begins again.
 */
void BattleGfxStepColourLoops(void)
{
    for (unsigned n = 0; n < COLOUR_LOOPS; n++) {
        ColourLoop *loop = &colour_loops[n];
        u8 step;

        if (!loop->on || --loop->countdown != 0) {
            continue;
        }
        loop->countdown = loop->period;
        loop->step++;                                   /* it begins with the one before the first */
        step = (u8)(loop->first + loop->step);
        if (step > loop->last) {
            loop->step = 0;
            step = loop->first;
        }
        BattleGfxShowActionColour(step);
    }
}

/*
 * @routine CC:F2A9 BattleGfxNextPartPicture
 * WHAT IT DOES: Takes the next frame of an effect sprite's list: its picture, its place beside the sprite's own, and
 *   how long it stays.
 * HOW: A list may have a part for each way the sprite can look. At an end mark a sprite that plays on begins again the
 *   next time, any other stops with this frame's picture.
 */
static void BattleGfxNextPartPicture(unsigned number)
{
    EffectSprite *sprite = &effect_sprites[number];
    const ActionFrame *frame;

    sprite->play.step++;
    if (sprite->play.step == 0 && sprite->play.only_step) {
        sprite->play.playing = PLAYS_NOT;
    }
    frame = &action_frames[sprite->play.frames + sprite_mover(number)->facing * sprite->play.steps_a_facing
                           + sprite->play.step];
    sprite->play.frames_left = frame->frames;
    sprite->shift_x = frame->x;
    sprite->shift_y = frame->y;
    sprite->picture = (u8)(frame->picture + (frame->single ? LAYOUTS_IN_SET : 0));
    if (frame->mark != 0) {
        if (sprite->play.playing == PLAYS_ON) {
            sprite->play.step = 0xFF;
        } else {
            sprite->play.playing = PLAYS_NOT;
        }
    }
}

/*
 * @routine CC:F278 BattleGfxStepParts
 * WHAT IT DOES: Counts the time of the eight effect sprites' pictures down and gives those whose time is over their
 *   next.
 */
void BattleGfxStepParts(void)
{
    for (unsigned number = 0; number < EFFECT_SPRITES; number++) {
        EffectSprite *sprite = &effect_sprites[number];

        if (sprite->play.playing != PLAYS_NOT && sprite->play.frames_left != 0) {
            sprite->play.frames_left--;
        }
        if (sprite->play.playing != PLAYS_NOT && sprite->play.frames_left == 0) {
            BattleGfxNextPartPicture(number);
        }
    }
}
