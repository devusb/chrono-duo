/*
 * action_actors.c: the start of an action in battle: clears what the last one left, marks the squares that are taken,
 * and notes who acts on whom.
 */
#include <string.h>

#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

static void clear_figure(BattleFigure *figure)
{
    figure->play.playing = PLAYS_NOT;
    figure->play.frames = figure->play.step = figure->play.only_step = 0;
    figure->play.once_begun = false;
    figure->path.on = false;
    figure->path.begun = 0;
    figure->flicker_countdown = 0;
    figure->flicker_other = false;
    figure->trail.on = false;
    figure->number.on = false;
    figure->number_bounces_low = false;
    figure->shift_x = figure->shift_y = 0;
}

static void clear_sprite(EffectSprite *sprite)
{
    sprite->play.playing = PLAYS_NOT;
    sprite->play.frames_left = sprite->play.step = 0;
    sprite->play.once_begun = sprite->play.only_step = false;
    sprite->shown = false;
    sprite->shift_x = sprite->shift_y = 0;
    sprite->leader = LEADER_NONE;
    memset(sprite->order, 0, sizeof sprite->order);
}

static void clear_mover(Mover *mover)
{
    mover->moving = mover->over = false;
    mover->walk_heading = 0;
    mover->from = mover->goal = (Point){ 0, 0 };
}

/*
 * @routine CC:F06B BattleGfxClearAction
 * WHAT IT DOES: Clears what belongs to one action before the next one starts: its script, whose turn it was, what the
 *   figures were playing, the effect sprites, the colour loops and the numbers. Ways that figures look, headings and
 *   speeds stay.
 */
void BattleGfxClearAction(void)
{
    memset(&script, 0, sizeof script);
    screen_effect.running = false;
    for (unsigned figure = 0; figure < FIGHTERS; figure++) {
        clear_figure(&figures[figure]);
    }
    for (unsigned sprite = 0; sprite < EFFECT_SPRITES; sprite++) {
        clear_sprite(&effect_sprites[sprite]);
        sprite_mover(sprite)->x = sprite_mover(sprite)->y = 0;
    }
    for (unsigned mover = 0; mover < MOVERS; mover++) {
        clear_mover(&movers[mover]);
    }
    for (unsigned loop = 0; loop < COLOUR_LOOPS; loop++) {
        colour_loops[loop].on = false;
        colour_loops[loop].step = 0;
    }
    action_show.actor = action_show.helpers[0] = action_show.helpers[1] = FIGHTER_NONE;
    memset(action_show.targets, FIGHTER_NONE, sizeof action_show.targets);
    memset(action_show.points, 0, sizeof action_show.points);
    memset(action_show.point_ties, 0, sizeof action_show.point_ties);
    action_show.numbers_shown = action_show.numbers_bounce = false;
    action_show.frames = 0;
    action_show.ended = false;
    leap_wait = 0;
}

/*
 * @routine CC:F110 BattleGfxMarkTakenSquares
 * WHAT IT DOES: Makes a fresh map of the field's 16 by 16 squares, with those marked that fighters stand on. In some
 *   battles the party's are left free.
 */
void BattleGfxMarkTakenSquares(void)
{
    unsigned first = battle_request.setup & SETUP_PARTY_SQUARES_FREE ? FIRST_ENEMY : 0;

    memcpy(taken_squares, ground_map, sizeof taken_squares);
    for (unsigned figure = first; figure < FIGHTERS; figure++) {
        if (figures[figure].present) {
            taken_squares[square_of((Point){ figure_mover(figure)->x, figure_mover(figure)->y })] = SQUARE_WALL;
        }
    }
}

/*
 * @routine CC:F156 BattleGfxSetActors
 * WHAT IT DOES: Notes who acts and who is aimed at, and where the first three of them stand.
 * HOW: If a member acts, a helper left open is one of the other two. The first target stands before the others, who
 *   follow by their numbers. An action without a target is played on the first member.
 */
void BattleGfxSetActors(void)
{
    static const u8 other_members[MEMBERS][2] = { { 1, 2 }, { 2, 0 }, { 0, 1 } };
    unsigned count = 0;

    action_show.actor = battle_action.actor;
    for (unsigned n = 0; n < COUNT(action_show.helpers); n++) {
        action_show.helpers[n] = battle_action.partners[n];
        if (action_show.helpers[n] == FIGHTER_NONE && !is_enemy(action_show.actor)) {
            action_show.helpers[n] = other_members[action_show.actor][n];
        }
    }

    memset(action_show.targets, FIGHTER_NONE, sizeof action_show.targets);
    action_show.targets[count++] = battle_action.main_target == FIGHTER_NONE ? 0 : battle_action.main_target;
    for (unsigned fighter = 0; fighter < FIGHTERS && count < FIGHTERS; fighter++) {
        if (battle_action.other_targets[fighter]) {
            action_show.targets[count++] = (u8)fighter;
        }
    }

    for (unsigned n = PART_ACTOR; n <= PART_HELPER_2 && script_actor(n) != FIGHTER_NONE; n++) {
        const Mover *mover = figure_mover(script_actor(n));

        action_show.start_places[n] = (Point){ mover->x, mover->y };
    }
}
