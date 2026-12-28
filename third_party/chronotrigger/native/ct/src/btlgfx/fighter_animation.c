/* fighter_animation.c: the fighters' animation between actions: whose turn it is, how far each one's animation has run,
   and which picture it needs now. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_figures_tables.h"

enum { PACE = 5 };                      /* a picture's time is counted in rounds, a fifth of the table's */

/* One member of the party. */
static void animate_member(unsigned member)
{
    enum { POSE_WAITS = 3, POSE_RUNS = 0x2B, STEP_ANEW = 0xFF };
    MemberFigure *own = &member_figures[member];
    const FigureAnimations *animation = &figure_animations[figures[member].look.animation];
    const u8 *poses, *times;
    u8 pose, time;
    bool turned;

    if (!figures[member].present || --own->frame_wait != 0) {
        return;
    }
    pose = BattleGfxFindPose(member);
    turned = BattleGfxFaceEnemy(member);
    BattleGfxShowState(member);
    if (pose == POSE_WAITS && escape_held_frames != 0) {
        pose = POSE_RUNS;
        own->pose_step = STEP_ANEW;
    }
    poses = &figure_animation_poses[animation->pose_first + figure_mover(member)->facing * animation->steps
                                    + pose * ANIMATION_STEPS];
    times = &figure_animation_times[animation->time_first + pose * ANIMATION_STEPS];
    own->pose_step++;
    if (times[own->pose_step] == 0) {   /* the end: the first picture follows */
        own->pose_step = 0;
    }
    time = times[own->pose_step] / PACE;
    own->frame_wait = time == 0 ? 1 : time;
    if (pose == own->pose_before && pose == POSE_WAITS && !turned && battle_menu.active != member) {
        return;                         /* he stands and waits: his picture stays */
    }
    own->pose_before = pose;
    BattleGfxBuildPicture(member, poses[own->pose_step]);
}

/* An enemy moves in another way or looks to another side: his pictures for that, and their times. */
static void take_enemy_pictures(unsigned enemy)
{
    enum { MOVES = 26, FRAMES_STAND = 0, FRAMES_WALK = 1 };
    EnemyFigure *own = &enemy_figures[enemy];
    const FigureAnimations *animation = &figure_animations[enemy_figure(enemy)->look.animation];
    unsigned at, frames;

    own->move = fighter_wanted_moves[FIRST_ENEMY + enemy];
    own->facing_before = figure_mover(FIRST_ENEMY + enemy)->facing;
    frames = own->move < MOVES ? enemy_moves[own->move].frames : FRAMES_STAND;
    if (frames == FRAMES_STAND) {
        at = 3 * ANIMATION_STEPS;
    } else if (frames == FRAMES_WALK) {
        at = 1 * ANIMATION_STEPS;
        stands_watching[FIRST_ENEMY + enemy] = false;
    } else {
        at = 6 * ANIMATION_STEPS;
    }
    for (unsigned n = 0; n < ANIMATION_STEPS; n++) {
        own->frames[n] = figure_animation_poses[animation->pose_first + own->facing_before * animation->steps + at + n];
        own->times[n] = figure_animation_times[animation->time_first + at + n] / PACE;
    }
}

/* One enemy. A time of 0 ends his animation before its fourth picture. */
static void animate_enemy(unsigned enemy)
{
    EnemyFigure *own = &enemy_figures[enemy];

    if (!enemy_figure(enemy)->present) {
        return;
    }
    if (own->move != fighter_wanted_moves[FIRST_ENEMY + enemy]
        || own->facing_before != figure_mover(FIRST_ENEMY + enemy)->facing) {
        take_enemy_pictures(enemy);
    }
    if (--own->frame_wait != 0) {
        return;
    }
    if (own->times[own->frame] == 0) {
        own->frame = 0;
    }
    BattleGfxBuildPicture(FIRST_ENEMY + enemy, own->frames[own->frame]);
    own->frame = (u8)((own->frame + 1) % ANIMATION_STEPS);
    if (own->times[own->frame] == 0) {
        own->frame = 0;
    }
    own->frame_wait = own->times[own->frame];
}

/*
 * @routine C1:2D9F BattleGfxAnimate, C1:3234 BattleGfxAnimateEnemies
 * WHAT IT DOES: Moves the animation of one group of fighters on: the party, or the enemies by three.
 * HOW: The four groups have their turns one after the other, which is the pace that all poses go at. A member's pose is
 *   found anew from his state each time a picture's time is over, and he is turned towards an enemy. Who waits takes
 *   the pose for running while L and R are held. Who only stands and waits keeps his picture, unless he is the one who
 *   chooses, has been turned, or his pose is new.
 */
void BattleGfxAnimate(void)
{
    enum { GROUPS = 4, GROUP = 3 };

    if (figure_show.turn == 0) {
        for (unsigned member = 0; member < MEMBERS; member++) {
            animate_member(member);
        }
    } else {
        unsigned first = (figure_show.turn - 1u) * GROUP;

        for (unsigned enemy = first; enemy < first + GROUP && enemy < ENEMIES; enemy++) {
            animate_enemy(enemy);
        }
    }
    figure_show.turn = (u8)((figure_show.turn + 1) % GROUPS);
}
