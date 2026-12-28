/* party_poses.c: the party's short poses at the start and at the end of a battle, and everybody's first picture. */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"

/* The first step of each pose in a character's lists; a pose has eight, which is two animations. */
enum {
    POSE_STEPS = 2 * ANIMATION_STEPS,
    POSE_IDLE = 0x00, POSE_ESCAPE = 0x20, POSE_VICTORY = 0x28, POSE_READY = 0x30
};

/*
 * @routine C1:34A7 BattleGfxDrawAllFighters
 * WHAT IT DOES: Makes the picture of everybody on the field that they start with, and has the members' animations begin
 *   one after the other.
 */
void BattleGfxDrawAllFighters(void)
{
    for (unsigned n = 0; n < FIGHTERS; n++) {
        if (figures[n].present) {
            BattleGfxBuildPicture(n, figures[n].first_picture);
        }
    }
    for (unsigned member = 0; member < MEMBERS; member++) {
        member_figures[member].frame_wait = (u8)(member + 1);
    }
}

/* ---- a pose of all three ---- */

typedef struct PartyPose {
    u8 frames;                          /* that have passed */
    u8 waits[MEMBERS];                  /* turns until the next picture */
    u8 steps[MEMBERS];
    u8 times[MEMBERS][POSE_STEPS], pictures[MEMBERS][POSE_STEPS];
} PartyPose;

/* The pictures and their times, by the way each member looks now. */
static void take_pose(PartyPose *all, unsigned member, u8 pose)
{
    enum { BEFORE_THE_FIRST = 0xFF };
    const FigureAnimations *animation = &figure_animations[figures[member].look.animation];
    unsigned first = animation->pose_first + figure_mover(member)->facing * animation->steps + pose;

    all->waits[member] = (u8)(member + 1);
    all->steps[member] = BEFORE_THE_FIRST;
    for (unsigned n = 0; n < POSE_STEPS && figures[member].present; n++) {
        all->times[member][n] = figure_animation_times[animation->time_first + pose + n] / 2;
        all->pictures[member][n] = figure_animation_poses[first + n];
    }
}

/*
 * @routine C1:369A BattleGfxPartyPoseStep
 * WHAT IT DOES: Whoever's picture has been shown long enough gets the next one. A step without a time changes nothing.
 */
static void BattleGfxPartyPoseStep(PartyPose *all, bool fallen_too)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        u8 now;

        if (!figures[member].present
            || (!fallen_too && (fighters[member].states[ROW_FALLEN] & STATE_FALLEN) != 0)
            || --all->waits[member] != 0) {
            continue;
        }
        now = ++all->steps[member];
        if (now >= POSE_STEPS) {
            continue;
        }
        all->waits[member] = all->times[member][now];
        if (all->waits[member] != 0) {
            BattleGfxBuildPicture(member, all->pictures[member][now]);
        }
    }
}

/*
 * @routine C1:35DD BattleGfxPlayPartyPose
 * WHAT IT DOES: Plays a pose of the whole party for 64 frames.
 * HOW: The pictures go on in every second frame. For a pose that all make, those who have fallen and those who take no
 *   part make it too; else the fallen are passed over and the others stand idle.
 */
static Flow BattleGfxPlayPartyPose(u8 pose, bool all_make_it)
{
    enum { BEGINS, FRAME, WORK };
    enum { POSE_FRAMES = 64 };
    PartyPose *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case BEGINS:
            for (unsigned member = 0; member < MEMBERS; member++) {
                take_pose(k, member, member_sits_out[member] && !all_make_it ? POSE_IDLE : pose);
            }
            step->at = FRAME;
            // fall through
        case FRAME:
            if (k->frames == POSE_FRAMES) {
                figure_show.turn = 0;
                return flow_done();
            }
            k->frames++;
            step->at = WORK;
            return flow_wait();
        case WORK:
            if (BattleGfxScreenWork() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (k->frames % 2 == 0) {
                BattleGfxPartyPoseStep(k, all_make_it);
            }
            step->at = FRAME;
        }
    }
}

/* ---- the start ---- */

/*
 * @routine C1:350F BattleGfxPartyFaceEnemies
 * WHAT IT DOES: Turns each member of the party towards the enemy that is nearest.
 */
static void BattleGfxPartyFaceEnemies(void)
{
    for (unsigned member = 0; member < MEMBERS; member++) {
        Mover *mover = figure_mover(member);
        u8 enemy = BattleGfxNearestEnemy(member);

        if (figures[member].present && enemy != FIGHTER_NONE) {
            const Mover *other = figure_mover(enemy);

            mover->facing = BattleGfxFacingOf(BattleGfxAngleBetween((Point){ mover->x, mover->y },
                                                                    (Point){ other->x, other->y }));
        }
    }
}

/*
 * @routine C1:34DB BattleGfxPartyReadyPose
 * WHAT IT DOES: The party makes ready as a battle starts: everybody turns to the nearest enemy and draws the weapon.
 */
Flow BattleGfxPartyReadyPose(void)
{
    enum { TURN, POSE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case TURN:
        BattleGfxPartyFaceEnemies();
        step->at = POSE;
        // fall through
    case POSE:
        if (BattleGfxPlayPartyPose(POSE_READY, false) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* ---- the end ---- */

/*
 * @routine C1:354D BattleGfxPartyEscapePose
 * WHAT IT DOES: Shows the party's pose when a battle ends without the enemies being beaten, the fallen members' too.
 */
Flow BattleGfxLost(void)
{
    enum { WORK, POSE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WORK:
        if (BattleGfxScreenWork() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        figure_show.battle_over = true;
        step->at = POSE;
        return flow_wait();
    case POSE:
        if (BattleGfxPlayPartyPose(POSE_ESCAPE, true) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* The enemies stand still, and nobody shows a state any more. */
static void end_fight(void)
{
    figure_show.battle_over = true;
    for (unsigned enemy = 0; enemy < ENEMIES; enemy++) {
        enemy_figures[enemy].walks = false;
    }
    for (unsigned member = 0; member < MEMBERS; member++) {
        BattleGfxStateShowsNot(member);
    }
}

/*
 * @routine C1:356D BattleGfxPartyVictoryPose
 * WHAT IT DOES: Shows the party's pose after the last enemy has fallen.
 * HOW: The members' command windows are closed first, one a frame, and the menu is drawn without any. The battle's
 *   setup can say that there is no pose.
 */
Flow BattleGfxWon(void)
{
    enum { WORK, WINDOWS_CLOSE, POSE };
    struct { u8 closed; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case WORK:
        if (BattleGfxScreenWork() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        end_fight();
        step->at = WINDOWS_CLOSE;
        // fall through
    case WINDOWS_CLOSE:
        if (k->closed < MEMBERS) {
            BattleGfxMayNotChoose(k->closed);
            k->closed++;
            return flow_wait();
        }
        battle_menu.active = FIGHTER_NONE;
        BattleGfxDrawMenu();
        if ((battle_request.setup & SETUP_NO_VICTORY_POSE) != 0) {
            return flow_done();
        }
        step->at = POSE;
        // fall through
    case POSE:
        if (BattleGfxPlayPartyPose(POSE_VICTORY, false) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
