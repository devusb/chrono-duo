/* The enemies' scripts: finding the part that holds this turn, and which script an enemy goes by. */
#include "battle/battle_enemies.h"

/* The script of a kind, or one of the two that everybody goes by in the state they are for. Confusion counts only when
   he has no guard against it. */
static const EnemyScript *script_of(u8 enemy, u8 kind)
{
    const Fighter *fighter = &fighters[FIRST_ENEMY + enemy];

    if (states_of(fighter, ROW_BARRIERS) & STATE_BERSERK) {
        return &enemy_scripts[SCRIPT_BERSERK];
    }
    if (fighter->states[ROW_AILMENTS] & ~fighter->guards[ROW_AILMENTS] & STATE_CONFUSED) {
        return &enemy_scripts[SCRIPT_CONFUSED];
    }
    return &enemy_scripts[kind];
}

/*
 * @routine C1:B4AA BattleScriptStart
 * @routine C1:B488 BattleScriptStartOfTurnPart
 * WHAT IT DOES: Finds the script an enemy goes by: his own, or one of two common ones that a state calls for.
 * HOW: Berserk, from a state or for good, comes before confusion.
 */
const EnemyScript *BattleScriptOf(u8 enemy)
{
    return script_of(enemy, who_takes_part[FIRST_ENEMY + enemy]);
}

/* The conditions that look for somebody among several. */
static bool condition_picks_somebody(const ScriptCondition *condition)
{
    switch (condition->kind) {
    case CONDITION_HALF_LIFE:
    case CONDITION_IN_STATE:
    case CONDITION_IS_KIND:
    case CONDITION_HP_AT_MOST:
    case CONDITION_FIELD_AT_LEAST:
    case CONDITION_FIELD_AT_MOST:
    case CONDITION_FIELD_IS:
        return true;
    default:
        return false;
    }
}

/* What the search for a part does with each: its conditions one by one, and its action.
 *
 * Of two conditions the first makes the action ready as soon as it holds, unless it is one that picks somebody. When
 * the second then fails, the enemy has begun this part all the same: another part that holds starts from its first
 * action again, and where none does, he does what was made ready here. That is how enemies with such parts go through
 * their scripts, and it stays so. */
ScriptResult BattleScriptTryPart(u16 part)
{
    const ScriptPart *tried = &script_parts[part];
    bool made_ready = false;
    unsigned n;

    script_result = SCRIPT_HOLDS;
    for (n = 0; n < tried->conditions; n++) {
        const ScriptCondition *condition = &script_conditions[tried->first_condition + n];
        bool last = n + 1u == tried->conditions;

        if (!BattleScriptCondition(condition)) {
            script_result = SCRIPT_FAILS;
            break;
        }
        if (condition_picks_somebody(condition) && (!last || made_ready)) {
            continue;
        }
        if (!BattleScriptMakeReady(part)) {
            script_result = SCRIPT_NOTHING_TO_DO;
            break;
        }
        made_ready = true;
    }
    return (ScriptResult)script_result;
}

/*
 * @routine C1:AFD2 BattleScriptFindPart
 * WHAT IT DOES: Finds the part of an enemy's script whose conditions are true now, and makes its next action ready.
 * HOW: The parts of his turn are tried in order until one holds and has something to do. An enemy who is kept back is
 * of no kind as long as he does not stand, and WHO_NONE has a script like all kinds: what that makes ready is the first
 * thing he does when he has come.
 */
void BattleScriptFindPart(void)
{
    const EnemyScript *script = script_of(script_enemy, who_stands[FIRST_ENEMY + script_enemy]);
    EnemyTurn *turn = &enemy_turns[script_enemy];
    unsigned n;

    for (n = 0; n < script->turn_parts; n++) {
        turn->result = BattleScriptTryPart((u16)(script->first_part + n));
        if (turn->result == SCRIPT_HOLDS) {
            break;
        }
        if (turn->result == SCRIPT_NOTHING_TO_DO) {
            turn->ready = false;
        }
    }
}
