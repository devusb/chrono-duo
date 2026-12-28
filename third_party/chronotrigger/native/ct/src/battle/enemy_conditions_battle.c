/* Conditions of the enemies' scripts about the battle as a whole: who is still there, counters, chance. */
#include "battle/battle_enemies.h"

/*
 * @routine C1:8FDA BattleConditionEnemyPresent
 * WHAT IT DOES: An enemy of a given kind is in the battle, or none is.
 */
static bool enemy_present(const ScriptCondition *condition)
{
    bool found = false;
    unsigned fighter;

    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        found |= who_stands[fighter] == condition->number;
    }
    return found != condition->otherwise;
}

static unsigned standing(unsigned first, unsigned end)
{
    unsigned count = 0;

    for (; first < end; first++) {
        count += who_stands[first] != WHO_NONE;
    }
    return count;
}

/*
 * @routine C1:9013 BattleConditionFewEnemies
 * WHAT IT DOES: No more than a given number of enemies is left. Those who are kept back are not counted.
 */
static bool few_enemies(const ScriptCondition *condition)
{
    return standing(FIRST_ENEMY, FIGHTERS) <= condition->number;
}

/*
 * @routine C1:96A5 BattleConditionFewMembers
 * WHAT IT DOES: No more than a given number of party members still stand.
 */
static bool few_members(const ScriptCondition *condition)
{
    return standing(0, MEMBERS) <= condition->number;
}

/*
 * @routine C1:9082 BattleConditionCounter
 * WHAT IT DOES: The enemy's own counter has reached a number. The script's actions count.
 */
static bool counter_reached(const ScriptCondition *condition)
{
    return enemy_turns[script_enemy].counter >= condition->number;
}

/*
 * @routine C1:95DA BattleConditionChance
 * WHAT IT DOES: True with a given chance in a hundred.
 */
static bool by_chance(const ScriptCondition *condition)
{
    return BattleRandomBetween(100, 0) < condition->number;
}

/*
 * @routine C1:9656 BattleConditionOnlyKindLeft
 * WHAT IT DOES: Only enemies of a given kind are left.
 * HOW: The original has a second form, in which the one whose script asks is not to count. By a slip that one never
 * holds. The Mad Bat alone has it, for the second part of his turns: were it to hold, a flock of them would strike in
 * every other turn, where each now does so with a chance of 32 in 100. It stays as it is, as part of the balance.
 */
static bool only_kind_left(const ScriptCondition *condition)
{
    unsigned fighter;

    if (condition->special) {
        return false;
    }
    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        if (who_stands[fighter] != WHO_NONE && who_stands[fighter] != condition->number) {
            return false;
        }
    }
    return true;
}

/*
 * @routine C1:97AB BattleConditionStruckDown
 * WHAT IT DOES: The enemy himself has just been struck down. It starts the part for his last action.
 */
static bool struck_down(const ScriptCondition *condition)
{
    (void)condition;
    return enemy_falls[script_enemy];
}

/* The routine of each kind. */
bool BattleScriptCondition(const ScriptCondition *condition)
{
    static ConditionRoutine *const routines[SCRIPT_CONDITION_KINDS] = {
        [CONDITION_ALWAYS] = BattleConditionAlways,
        [CONDITION_HALF_LIFE] = BattleConditionHalfLife,
        [CONDITION_IN_STATE] = BattleConditionInState,
        [CONDITION_IS_KIND] = BattleConditionIsKind,
        [CONDITION_ENEMY_PRESENT] = enemy_present,
        [CONDITION_FEW_ENEMIES] = few_enemies,
        [CONDITION_COUNTER] = counter_reached,
        [CONDITION_HP_AT_MOST] = BattleConditionPointsAtMost,
        [CONDITION_FIELD_AT_LEAST] = BattleConditionByteAtLeast,
        [CONDITION_FIELD_AT_MOST] = BattleConditionByteAtMost,
        [CONDITION_FIELD_IS] = BattleConditionByteIs,
        [CONDITION_WITHIN_32] = BattleConditionWithin32,
        [CONDITION_WITHIN_48] = BattleConditionWithin48,
        [CONDITION_NOT_ON_THE_LEFT] = BattleConditionOwnPlace,
        [CONDITION_HIT_BY_TECHNIQUE] = BattleConditionHitByTechnique,
        [CONDITION_HIT_BY_NUMBER] = BattleConditionHitByNumber,
        [CONDITION_HIT_BY_SPECIAL] = BattleConditionHitBySort,
        [CONDITION_HIT_BY_ELEMENT] = BattleConditionHitByElement,
        [CONDITION_CHANCE] = by_chance,
        [CONDITION_ONLY_KIND_LEFT] = only_kind_left,
        [CONDITION_FEW_MEMBERS] = few_members,
        [CONDITION_STRUCK_DOWN] = struck_down,
    };

    return routines[condition->kind](condition);
}
