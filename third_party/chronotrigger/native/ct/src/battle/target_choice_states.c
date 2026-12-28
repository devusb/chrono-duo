/* Whom an enemy's script is about, by the states the fighters are in. */
#include "battle/battle_enemies.h"

/*
 * @routine C1:A573 BattleTargetMemberAsleep
 * @routine C1:AE70 BattleTargetAddIfInState
 * @routine C1:ADA1 BattleTargetTakeOne
 * @routine C1:AE13 BattleTargetKeepFirst
 * WHAT IT DOES: One of the members who sleep: the first of them in the order that was drawn for the battle, or the
 * first of all when that has none of them.
 */
void BattleTargetMemberAsleep(void)
{
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        const u8 *states = fighters[member].states;

        if (who_stands[member] != WHO_NONE && (states[ROW_AILMENTS] & STATE_ASLEEP)
            && !(states[ROW_FALLEN] & STATE_FALLEN)) {
            add_target(member);
        }
    }
    if (chosen_targets.count >= 2) {
        u8 drawn = first_drawn_target();

        aim_at(drawn != FIGHTER_NONE ? drawn : chosen_targets.fighters[0]);
    }
}
