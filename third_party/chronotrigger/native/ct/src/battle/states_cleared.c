/* states_cleared.c: ending the states of fighters: by an item or a technique, and for the whole party when the battle
   is over. */
#include <string.h>

#include "battle/battle_attacks.h"

/*
 * @routine C1:DB5E BattleClearStates
 * WHAT IT DOES: Ends the harmful states of a target, and brings him up again if the item or technique does that. The
 * clocks of a member's states stop too.
 */
void BattleClearStates(u8 target, bool lifts_fallen)
{
    static const u8 ended[] = { TIMER_STOP, TIMER_POISON, TIMER_SLOW, TIMER_BLEEDS };
    u8 *states = fighters[target].states;
    unsigned i;

    if (lifts_fallen) {
        states[ROW_FALLEN] &= (u8)~STATE_FALLEN;
    }
    states[ROW_AILMENTS] = 0;
    if (is_member(target)) {
        for (i = 0; i < COUNT(ended); i++) {
            clocks[ended[i]][target].runs = clocks[ended[i]][target].ran_out = false;
        }
    }
}

/*
 * @routine C1:EA9D BattleEndPartyStates
 * WHAT IT DOES: Ends all states of the three party members at the end of a battle, all but having fallen, and what gear
 * gave them or guarded them against.
 */
void BattleEndPartyStates(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        Fighter *who = &fighters[member];
        u8 fallen = who->states[ROW_FALLEN] & STATE_FALLEN;

        memset(who->states, 0, sizeof who->states);
        memset(who->guards, 0, sizeof who->guards);
        memset(who->gear_states, 0, sizeof who->gear_states);
        who->states[ROW_FALLEN] = fallen;
        who->marks &= (u8)~MARK_NEAR_DEATH;
    }
}

/*
 * @routine C1:EAE8 BattleLiftTheFallen
 * WHAT IT DOES: Takes the last mark, that of having fallen, from the three party members after a battle.
 */
void BattleLiftTheFallen(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        fighters[member].states[ROW_FALLEN] = 0;
    }
}
