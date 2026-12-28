/*
 * action_show.c: an action as it is seen, from beginning to end: the loop that runs its animation, and the pictures of
 * the fighters in it.
 */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_figures_tables.h"
#include "sound/sound.h"

/* ---- once a frame ---- */

/*
 * @routine C1:4212 BattleGfxFollowPlaces
 * WHAT IT DOES: Keeps the points that the screen's effects go by on the points they are tied to.
 */
static void BattleGfxFollowPlaces(void)
{
    for (unsigned n = 0; n < ACTION_POINTS; n++) {
        if (action_show.point_ties[n] != 0) {
            action_show.points[n] = BattleGfxScriptPoint(action_show.point_ties[n] - 1u, action_show.actor);
        }
    }
}

/* The frames that the present step of a figure's animation stays; 0 behind its last. */
static u8 step_time(const BattleFigure *figure)
{
    const FigureAnimations *animations = &figure_animations[figure->look.animation];

    return figure_animation_times[animations->time_first + figure->play.pose * ANIMATION_STEPS + figure->play.step];
}

/* The next step of one figure's animation. One that plays on begins again behind the last step, any other stops there
   and keeps its picture. With only_step that step is shown and the animation is over. */
static void play_next_step(unsigned number)
{
    BattleFigure *figure = &figures[number];
    const FigureAnimations *animations = &figure_animations[figure->look.animation];
    u8 time;

    figure->play.facing = figure_mover(number)->facing;
    figure->play.step++;
    if (figure->play.only_step != 0) {
        figure->play.step = (u8)(figure->play.only_step - 1);
        figure->play.playing = PLAYS_NOT;
    }
    time = step_time(figure);
    if (time == 0 && figure->play.playing == PLAYS_ON) {
        figure->play.step = 0;
        time = step_time(figure);
    }
    if (time == 0) {
        figure->play.playing = PLAYS_NOT;
        return;
    }
    figure->play.frames = time;
    BattleGfxBuildPicture(number, figure_animation_poses[animations->pose_first
                                                         + figure->play.facing * animations->steps
                                                         + figure->play.pose * ANIMATION_STEPS + figure->play.step]);
}

/*
 * @routine C1:423A BattleGfxPlayFighters
 * WHAT IT DOES: Moves on the animations that an action's script has started for the figures: everybody whose picture's
 *   time is over gets the next one in this frame. While an effect holds the figures only the time goes on.
 */
static void BattleGfxPlayFighters(void)
{
    for (unsigned n = 0; n < FIGHTERS; n++) {
        BattleFigure *figure = &figures[n];

        if (figure->play.frames != 0) {
            figure->play.frames--;
        }
        if (figure->play.playing != PLAYS_NOT && figure->play.frames == 0 && !figure_show.sprites_held) {
            play_next_step(n);
        }
    }
}

/* All that an action's animation does in a frame, behind the menus' and the screen's step. */
static void step_action(void)
{
    BattleGfxStepParts();
    BattleGfxStepColourLoops();
    BattleGfxFollowPlaces();
    BattleGfxMarkTakenSquares();
    BattleGfxFindAllBoxes();
    BattleGfxRunScriptParts();
}

/* ---- its end ---- */

/* The effect sprites are gone, and the enemies that the action has moved about walk on from where they are now. */
static void leave_the_stage(void)
{
    colour_round.on = false;
    for (unsigned sprite = 0; sprite < EFFECT_SPRITES; sprite++) {
        effect_sprites[sprite].play.playing = PLAYS_NOT;
        effect_sprites[sprite].play.frames_left = effect_sprites[sprite].play.step = 0;
        effect_sprites[sprite].play.once_begun = effect_sprites[sprite].play.only_step = false;
    }
    for (unsigned n = PART_ACTOR; script_actor(n) != FIGHTER_NONE; n++) {
        u8 figure = script_actor(n);

        if (is_enemy(figure)) {
            enemy_figures[figure - FIRST_ENEMY].walk_from = (Point){ figure_mover(figure)->x, figure_mover(figure)->y };
        }
    }
}

/* Everybody stands as their state asks for. The enemy whose turn that was between the actions keeps it. */
static void show_all_states(void)
{
    u8 turn = figure_show.state_turn;

    figure_show.state_turn = 0;
    figure_show.states_round_done = false;
    while (!figure_show.states_round_done) {
        BattleGfxCheckStates();
    }
    figure_show.state_turn = turn;
}

static bool member_is_hit(void)
{
    for (unsigned n = 0; action_show.targets[n] != FIGHTER_NONE; n++) {
        if (action_show.targets[n] < MEMBERS) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:41BE BattleGfxFindFallen
 * WHAT IT DOES: Finds which members this action brings down: those who still have hit points, but no more than the
 *   first blow's number over them takes.
 */
static void BattleGfxFindFallen(void)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        const ShownPoints *shown = &shown_points[0][member];

        member_figures[member].falls = shown->kind == POINTS_HP_LOSS && shown->points != 0
                                       && fighters[member].hp != 0 && fighters[member].hp <= shown->points;
    }
}

/* Shows those who have just fallen lying, the way they were facing. */
static void show_fallen(void)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        if (member_figures[member].falls) {
            member_figures[member].falls = false;
            BattleGfxBuildPicture(member,
                fallen_pictures[member_figures[member].character][figure_mover(member)->facing]);
        }
    }
}

/* ---- the whole ---- */

/*
 * @routine C1:4058 BattleGfxShowAction, CC:F102 BattleGfxForgetPicturesSent
 * WHAT IT DOES: Shows one action of the battle: the attack, technique or item is animated until its script says that it
 *   is over, the enemies that were moved about stay where they are, and members who fell are shown falling.
 * HOW: Clears what the last action left, starts this one's scripts, and does all of them a frame at a time. Behind the
 *   end the sounds are ended and the screen's effect is waited for. Then everybody is set back to how they stand.
 */
Flow BattleGfxAct(void)
{
    enum { CLEAR, FORGET, MENUS_FIRST, START, FRAME, MENUS, EFFECT, CLEAN_UP, FALL, LIE, LEAVE };
    struct { bool member_hit; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case CLEAR:
        figure_show.walks_held = true;
        BattleGfxClearAction();
        step->at = FORGET;
        return flow_wait();
    case FORGET:
        for (unsigned figure = 0; figure < FIGHTERS; figure++) {
            forget_picture(figure);
        }
        step->at = MENUS_FIRST;
        return flow_wait();
    case MENUS_FIRST:
        if (BattleGfxMenuAndEffectStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        action_show.playing = true;
        BattleGfxSetActors();
        step->at = START;
        // fall through
    case START:
        if (BattleGfxStartAction() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FRAME;
        return flow_wait();
    case FRAME:
        BattleGfxPlayFighters();
        step->at = MENUS;
        // fall through
    case MENUS:
        if (BattleGfxMenuAndEffectStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step_action();
        if (!action_show.ended) {
            step->at = FRAME;
            return flow_wait();
        }
        BattleGfxPlaySound(SOUND_NO_EFFECT, SOUND_MIDDLE);
        step->at = EFFECT;
        return flow_wait();
    case EFFECT:
        if (BattleGfxMenuAndEffectStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (screen_effect.running) {
            return flow_wait();
        }
        leave_the_stage();
        k->member_hit = member_is_hit();
        step->at = CLEAN_UP;
        return flow_wait();
    case CLEAN_UP:
        BattleGfxClearAction();
        show_all_states();
        if (!k->member_hit) {
            break;
        }
        BattleGfxFindFallen();
        step->at = FALL;
        return flow_wait();
    case FALL:
        show_fallen();
        step->at = LIE;
        return flow_wait();
    case LIE:
        step->at = LEAVE;
        return flow_wait();
    case LEAVE:
        break;
    }
    action_show.playing = false;
    return flow_done();
}
