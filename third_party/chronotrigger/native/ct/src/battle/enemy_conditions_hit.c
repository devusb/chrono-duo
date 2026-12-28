/* Conditions of the enemies' scripts about the last hit an enemy took: by what sort of action, of what element. */
#include "battle/battle_enemies.h"

/* The last hit on the enemy whose script runs; all 0 when there was none. */
static const AttackNote *last_hit(void)
{
    return &last_attack_notes[FIRST_ENEMY + script_enemy];
}

/*
 * @routine C1:942A BattleConditionHitByTechnique
 * WHAT IT DOES: The enemy was last hit by a technique: by a common one, or by one that is special.
 */
bool BattleConditionHitByTechnique(const ScriptCondition *condition)
{
    return last_hit()->kind == ACTION_TECHNIQUE && last_hit()->special == condition->special;
}

/*
 * @routine C1:9474 BattleConditionHitByNumber
 * WHAT IT DOES: The enemy was last hit by a certain technique.
 */
bool BattleConditionHitByNumber(const ScriptCondition *condition)
{
    return BattleConditionHitByTechnique(condition) && last_hit()->number == condition->number;
}

/*
 * @routine C1:94D2 BattleConditionHitBySort
 * WHAT IT DOES: The action that last hit the enemy was a special one, or was not. It was not when nobody has hit him.
 */
bool BattleConditionHitBySort(const ScriptCondition *condition)
{
    return last_hit()->special == condition->special;
}

/*
 * @routine C1:959A BattleConditionHitByElement
 * WHAT IT DOES: The last hit was of all the elements and sorts asked for.
 */
bool BattleConditionHitByElement(const ScriptCondition *condition)
{
    return (last_hit()->elements & condition->number) == condition->number;
}
