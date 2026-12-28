/* states_given.c: giving a target a state, sleep, poison, haste and the like, and starting the clock that ends it. */
#include "battle/battle_attacks.h"

enum { ROW_COMES_BACK = 5 };            /* StateRow in the data for GUARD_COMES_BACK, which is no state but a guard */

/*
 * @routine C1:E006 BattleStartStateCountdown
 * @routine C1:E09E BattleStartHelpCountdown
 * WHAT IT DOES: Starts the clock of a state just given; the first that fits of those that end by themselves or act from
 * time to time. The one of poison is the longer, the more stamina the target has. The barrier against magic gets its
 * clock only from the round's look at the states, which does not wind it up anew.
 */
static void start_state_clock(u8 target, u8 row, u8 bits)
{
    static const struct { u8 row, state, timer; } of_states[] = {
        { ROW_AILMENTS, STATE_STOPPED, TIMER_STOP },
        { ROW_AILMENTS, STATE_POISONED, TIMER_POISON },
        { ROW_AILMENTS, STATE_SLOW, TIMER_SLOW },
        { ROW_AILMENTS, STATE_BLEEDS, TIMER_BLEEDS },
        { ROW_HELP, STATE_HASTE, TIMER_HASTE },
        { ROW_HELP, STATE_NIMBLE, TIMER_NIMBLE },
        { ROW_BARRIERS, STATE_SHIELD, TIMER_SHIELD },
        { ROW_BARRIERS, STATE_GAINS_MP, TIMER_GAINS_MP },
    };
    unsigned i;

    for (i = 0; i < COUNT(of_states); i++) {
        if (of_states[i].row == row && (of_states[i].state & bits)) {
            FighterClock *clock = &clocks[of_states[i].timer][target];

            clock_start((Timer)of_states[i].timer, target);
            if (of_states[i].timer == TIMER_POISON) {
                unsigned length = clock->length + fighters[target].now.stamina;

                clock->left = (u8)(length < LONGEST_WAIT ? length : LONGEST_WAIT);
            }
            return;
        }
    }
}

/*
 * @routine C1:DBAA BattleGiveState
 * WHAT IT DOES: Gives the target the state an attack brings, unless he is guarded against it.
 * HOW: Only the first three rows have guards, and a guard against any one of several states keeps all of them off.
 * Haste and slowness end each other, but against the haste that gear gives for good the slowness goes again at once.
 */
void BattleGiveState(u8 target, u8 row, u8 bits)
{
    Fighter *who = &fighters[target];

    if (row == STATE_ROW_NONE) {
        return;
    }
    if (row == ROW_COMES_BACK) {
        who->guards[ROW_FALLEN] |= bits;
        return;
    }
    if (row < GUARD_ROWS && (who->guards[row] & bits)) {
        return;
    }
    who->states[row] |= bits;
    start_state_clock(target, row, bits);
    if (row == ROW_AILMENTS && (bits & STATE_SLOW)) {
        if (who->gear_states[0] & STATE_HASTE) {
            who->states[ROW_AILMENTS] &= (u8)~STATE_SLOW;
        } else {
            who->states[ROW_HELP] &= (u8)~STATE_HASTE;
        }
    }
    if (row == ROW_HELP && (bits & STATE_HASTE)) {
        who->states[ROW_AILMENTS] &= (u8)~STATE_SLOW;
    }
}

/*
 * @routine C1:E976 BattleWeaponState
 * WHAT IT DOES: Lets a blow that hit give the state it may bring, by its chance.
 */
void BattleWeaponState(const Attack *attack)
{
    if (attack->step.state_row != STATE_ROW_NONE && BattleRandomBetween(100, 0) <= attack->step.chance) {
        BattleGiveState(attack->target, attack->step.state_row, attack->step.state_bits);
    }
}
