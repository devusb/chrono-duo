/* The lists of an action's targets: made from a script's choice, and handed to the display with the action. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "btlgfx/btlgfx.h"

/*
 * @routine C1:AC46 BattleTargetClearLists
 * WHAT IT DOES: Empties the list of targets and that for the turn.
 */
void BattleTargetClearLists(void)
{
    memset(chosen_targets.fighters, FIGHTER_NONE, sizeof chosen_targets.fighters);
    chosen_targets.count = 0;
    turn_targets = chosen_targets;
}

void add_target(u8 fighter)
{
    chosen_targets.fighters[chosen_targets.count++] = fighter;
}

void aim_at(u8 fighter)
{
    memset(chosen_targets.fighters, FIGHTER_NONE, sizeof chosen_targets.fighters);
    chosen_targets.count = 0;
    if (fighter != FIGHTER_NONE) {
        add_target(fighter);
    }
}

/* The order has the places 0 to 7 of the enemies, but it is compared with the fighters' numbers, where the party comes
 * first: 0 to 2 there are the members, and 3 to 7 the first five enemies. So of several members only those can be taken
 * whose number an enemy's place has, there may be nobody to take, and the last three enemies never are. That is a slip
 * of the original's. It stays, as part of the balance: it says whom the strikes at one of the whole party are for, as
 * those of the Guardian and of Lavos, and whom the flames beside the Son of Sun answer. */
u8 first_drawn_target(void)
{
    unsigned order, n;

    for (order = 0; order < ENEMIES; order++) {
        for (n = 0; n < chosen_targets.count; n++) {
            if (chosen_targets.fighters[n] == enemy_order_drawn[order]) {
                return chosen_targets.fighters[n];
            }
        }
    }
    return FIGHTER_NONE;
}

/*
 * @routine C1:AC2C BattleTargetByNumber
 * @routine C1:AC14 BattleTargetFromScript
 * @routine C1:AC3F BattleTargetRememberFirst
 * WHAT IT DOES: Carries out one target choice and keeps the list for the turn; the first of it is the one a
 * technique's own choice starts from.
 */
void BattleTargetByNumber(u8 choice)
{
    static TargetRoutine *const routines[TARGET_FIRST_ENEMY_PLACE] = {
        [TARGET_NOBODY] = BattleTargetNobody,
        [TARGET_WHOLE_PARTY] = BattleTargetWholeParty,
        [TARGET_SELF] = BattleTargetSelf,
        [TARGET_LAST_ATTACKER] = BattleTargetLastAttacker,
        [TARGET_MEMBER_BY_CHANCE] = BattleTargetMemberByChance,
        [TARGET_NEAREST_MEMBER] = BattleTargetNearestMember,
        [TARGET_FARTHEST_MEMBER] = BattleTargetFarthestMember,
        [TARGET_WEAKEST_MEMBER] = BattleTargetWeakestMember,
        [TARGET_STRONGEST_MEMBER] = BattleTargetStrongestMember,
        [TARGET_SLEEPING_MEMBER] = BattleTargetMemberAsleep,
        [TARGET_OTHER_ENEMIES] = BattleTargetOtherEnemies,
        [TARGET_ALL_ENEMIES] = BattleTargetAllEnemies,
        [TARGET_NEAREST_OTHER_ENEMY] = BattleTargetNearestOtherEnemy,
        [TARGET_FARTHEST_OTHER_ENEMY] = BattleTargetFarthestOtherEnemy,
        [TARGET_OTHER_ENEMY_BY_CHANCE] = BattleTargetOtherEnemyByChance,
        [TARGET_WEAKEST_ENEMY] = BattleTargetWeakestEnemy,
    };

    BattleTargetClearLists();
    if (choice >= TARGET_FIRST_ENEMY_PLACE) {
        BattleTargetEnemyPlace(choice - TARGET_FIRST_ENEMY_PLACE);
    } else {
        routines[choice]();
    }
    turn_targets = chosen_targets;
    chosen_target = chosen_targets.fighters[0];
}

/*
 * @routine C1:AD09 BattleOrderMainTarget
 * WHAT IT DOES: Puts the first target into the order for the battle's display; FIGHTER_NONE without one.
 */
void BattleOrderMainTarget(void)
{
    battle_action.main_target = chosen_targets.count != 0 ? chosen_targets.fighters[0] : FIGHTER_NONE;
}

/*
 * @routine C1:AD35 BattleOrderOtherTargets
 * WHAT IT DOES: Puts all targets but the first into the order for the battle's display.
 */
void BattleOrderOtherTargets(void)
{
    unsigned n;

    memset(battle_action.other_targets, 0, sizeof battle_action.other_targets);
    for (n = 1; n < chosen_targets.count; n++) {
        if (chosen_targets.fighters[n] != FIGHTER_NONE) {
            battle_action.other_targets[chosen_targets.fighters[n]] = true;
        }
    }
}

/*
 * @routine C1:AC57 BattleShowActionAndSettle
 * WHAT IT DOES: Plays an action on the screen, then takes the damage it did from everybody's hit and magic points.
 */
Flow BattleShowActionAndSettle(void)
{
    FLOW_ENTER_PLAIN();
    if (BattleGfxAct() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleEnterPoints();
    return flow_done();
}

/*
 * @routine C1:AC5E BattleShowEnemiesFall
 * WHAT IT DOES: Shows those enemies fall who were marked for it, and notes that they are gone. In a battle that plays
 * by itself nothing is shown.
 */
Flow BattleShowEnemiesFall(void)
{
    enum { NOTE, FALL };
    FlowStep *step = FLOW_ENTER_PLAIN();
    unsigned enemy;

    if (step->at == NOTE) {
        if (!any_enemy_falls) {
            return flow_done();
        }
        for (enemy = 0; enemy < ENEMIES; enemy++) {
            enemy_gone[enemy] |= enemy_falls[enemy];
        }
        step->at = FALL;
    }
    if (!(battle_request.setup & SETUP_SHOW) && BattleGfxClearFallen() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    any_enemy_falls = false;
    return flow_done();
}
