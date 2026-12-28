/* Conditions of the enemies' scripts that look for a fighter: low hit points, a state, a kind, a figure of his. Each
   holds when it is so for one of those it is about, and never when there is nobody. */
#include "battle/battle_enemies.h"

/* What is asked of a single fighter. */
typedef bool FighterQuestion(u8 fighter, const ScriptCondition *condition);

static bool so_for_one(const ScriptCondition *condition, FighterQuestion *question)
{
    unsigned n;

    BattleTargetByNumber(condition->who);
    for (n = 0; n < chosen_targets.count; n++) {
        if (question(chosen_targets.fighters[n], condition)) {
            return true;
        }
    }
    return false;
}

/* The figure of his record that is asked for; -1 when there is none of that name. */
static int figure_of(u8 fighter, const ScriptCondition *condition)
{
    const u8 *figure = fighter_field(&fighters[fighter], condition->field);

    return figure == NULL ? -1 : *figure;
}

/*
 * @routine C1:8EA7 BattleConditionAlways
 * WHAT IT DOES: Always true.
 */
bool BattleConditionAlways(const ScriptCondition *condition)
{
    (void)condition;
    return true;
}

static bool has_half_life(u8 fighter, const ScriptCondition *condition)
{
    const Fighter *who = &fighters[fighter];

    (void)condition;
    return !(who->states[ROW_AILMENTS] & STATE_STOPPED) && who->hp <= who->hp_most / 2;
}

/*
 * @routine C1:8EAB BattleConditionHalfLife
 * WHAT IT DOES: One of them has half of his most hit points left, or less. Those who are stopped are passed over.
 * HOW: The fallen were meant, and the original looks at the wrong state. It stays, as part of the balance: an enemy who
 * is stopped does not go over to what his script has for the second half of his life.
 */
bool BattleConditionHalfLife(const ScriptCondition *condition)
{
    return so_for_one(condition, has_half_life);
}

static bool is_in_states(u8 fighter, const ScriptCondition *condition)
{
    int states = figure_of(fighter, condition);

    return states >= 0 && ((unsigned)states & condition->number) == condition->number;
}

/*
 * @routine C1:8F11 BattleConditionInState
 * WHAT IT DOES: One of the party's members, or one of the enemies, is in all the states asked for.
 */
bool BattleConditionInState(const ScriptCondition *condition)
{
    return so_for_one(condition, is_in_states);
}

static bool is_of_kind(u8 fighter, const ScriptCondition *condition)
{
    return who_stands[fighter] == condition->number;
}

/*
 * @routine C1:8F87 BattleConditionIsKind
 * WHAT IT DOES: One of them is a certain character or of a certain kind of enemy.
 */
bool BattleConditionIsKind(const ScriptCondition *condition)
{
    return so_for_one(condition, is_of_kind);
}

static bool has_points_at_most(u8 fighter, const ScriptCondition *condition)
{
    return fighters[fighter].hp <= condition->number;
}

/*
 * @routine C1:90BE BattleConditionPointsAtMost
 * WHAT IT DOES: One of them has no more than a given number of hit points left.
 */
bool BattleConditionPointsAtMost(const ScriptCondition *condition)
{
    return so_for_one(condition, has_points_at_most);
}

static bool figure_at_least(u8 fighter, const ScriptCondition *condition)
{
    int figure = figure_of(fighter, condition);

    return figure >= 0 && figure >= condition->number;
}

/*
 * @routine C1:9130 BattleConditionByteAtLeast
 * WHAT IT DOES: A figure of one of them is not below a number.
 */
bool BattleConditionByteAtLeast(const ScriptCondition *condition)
{
    return so_for_one(condition, figure_at_least);
}

static bool figure_at_most(u8 fighter, const ScriptCondition *condition)
{
    int figure = figure_of(fighter, condition);

    return figure >= 0 && figure <= condition->number;
}

/*
 * @routine C1:91F9 BattleConditionByteAtMost
 * WHAT IT DOES: A figure of one of them is not above a number.
 */
bool BattleConditionByteAtMost(const ScriptCondition *condition)
{
    return so_for_one(condition, figure_at_most);
}

static bool figure_is(u8 fighter, const ScriptCondition *condition)
{
    return figure_of(fighter, condition) == condition->number;
}

/*
 * @routine C1:95FA BattleConditionByteIs
 * WHAT IT DOES: A figure of one of them is a given number.
 */
bool BattleConditionByteIs(const ScriptCondition *condition)
{
    return so_for_one(condition, figure_is);
}
