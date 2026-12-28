/* fighter_state_marks.c: what the battle's timers and the menu have to know of each fighter's states. */
#include "battle/battle_enemies.h"

/*
 * @routine C1:B093 BattleMarkNearDeath
 * WHAT IT DOES: Marks a fighter who has an eighth of his full hit points left or less.
 */
void BattleMarkNearDeath(u8 fighter)
{
    Fighter *who = &fighters[fighter];

    if (who->hp <= who->hp_most / 8) {
        who->marks |= MARK_NEAR_DEATH;
    } else {
        who->marks &= (u8)~MARK_NEAR_DEATH;
    }
}

/* Says which of the clocks run, by the states that hold. One who sleeps does not come nearer to his turn. */
static void mark_clocks(u8 fighter)
{
    /* The clocks of the states, but for the one of the turns. */
    static const struct { u8 timer, row, state; } of_states[] = {
        { TIMER_STOP, ROW_AILMENTS, STATE_STOPPED },
        { TIMER_POISON, ROW_AILMENTS, STATE_POISONED },
        { TIMER_SLOW, ROW_AILMENTS, STATE_SLOW },
        { TIMER_HASTE, ROW_HELP, STATE_HASTE },
        { TIMER_NIMBLE, ROW_HELP, STATE_NIMBLE },
        { TIMER_SHIELD, ROW_BARRIERS, STATE_SHIELD },
        { TIMER_BLEEDS, ROW_AILMENTS, STATE_BLEEDS },
        { TIMER_GAINS_MP, ROW_BARRIERS, STATE_GAINS_MP },
        { TIMER_BARRIER, ROW_BARRIERS, STATE_BARRIER },
    };
    const Fighter *who = &fighters[fighter];
    unsigned i;

    if (who->states[ROW_AILMENTS] & STATE_ASLEEP) {
        clocks[TIMER_TURN][fighter].runs = false;
        clocks[TIMER_TURN][fighter].ran_out = false;
        if (is_enemy(fighter)) {
            fighter_wanted_moves[fighter] = MOVE_NONE;
        }
    }
    for (i = 0; i < COUNT(of_states); i++) {
        clocks[of_states[i].timer][fighter].runs =
            (states_of(who, (StateRow)of_states[i].row) & of_states[i].state) != 0;
    }
}

/*
 * @routine C1:B0B6 BattleMarkStates
 * WHAT IT DOES: Tells the battle's timers and the menu which states a fighter has now, and what they do to an enemy's
 * script.
 * HOW: Of one who is down nothing changes. A member's lock on techniques is noted for the menu. When confusion begins
 * or ends an enemy begins his script anew; one who is stopped stands still.
 */
void BattleMarkStates(u8 fighter)
{
    const Fighter *who = &fighters[fighter];
    bool down = (who->states[ROW_FALLEN] & STATE_FALLEN) != 0;
    bool confused = (who->states[ROW_AILMENTS] & STATE_CONFUSED) != 0;

    if (!down) {
        mark_clocks(fighter);
    }
    if (is_member(fighter)) {
        member_techs_locked[fighter] = !down && (who->states[ROW_AILMENTS] & STATE_LOCKED);
        return;
    }
    if (confused != confusion_seen[fighter]) {
        confusion_seen[fighter] = confused;
        enemy_turns[fighter - FIRST_ENEMY].part_begun = PART_NONE;
    }
    if (who->states[ROW_AILMENTS] & STATE_STOPPED) {
        fighter_wanted_moves[fighter] = MOVE_STANDS;
    }
}
