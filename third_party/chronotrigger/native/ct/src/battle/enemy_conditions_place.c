/* Conditions of the enemies' scripts about where the fighters stand: the battle's display answers them. */
#include "battle/battle_enemies.h"
#include "btlgfx/btlgfx.h"

/* Asks one question about the enemy whose script runs, and somebody else. */
static bool ask(PlaceQuestion question, u8 other)
{
    place_asked = (PlaceAsked){
        .question = question, .asker = FIRST_ENEMY + script_enemy, .other = other, .found = FIGHTER_NONE,
    };
    BattleGfxAskPlaces();
    return place_asked.answer;
}

/* Whether the first of those the condition is about stands further off than the question says, or does not. */
static bool ask_about_first(const ScriptCondition *condition, PlaceQuestion further)
{
    BattleTargetByNumber(condition->who);
    if (chosen_targets.count == 0) {
        return false;
    }
    return ask(further, chosen_targets.fighters[0]) == condition->otherwise;
}

/*
 * @routine C1:925D BattleConditionWithin32
 * WHAT IT DOES: The enemy and the other one are no more than 32 dots apart, or are further apart.
 */
bool BattleConditionWithin32(const ScriptCondition *condition)
{
    return ask_about_first(condition, PLACE_FURTHER_THAN_32);
}

/*
 * @routine C1:9765 BattleConditionWithin48
 * WHAT IT DOES: The enemy and the other one are no more than 48 dots apart, or are further apart.
 */
bool BattleConditionWithin48(const ScriptCondition *condition)
{
    return ask_about_first(condition, PLACE_FURTHER_THAN_48);
}

/*
 * @routine C1:93E6 BattleConditionOwnPlace
 * WHAT IT DOES: The enemy himself does not stand in the left part of the ground: the only place that a script asks for.
 */
bool BattleConditionOwnPlace(const ScriptCondition *condition)
{
    (void)condition;
    return !ask(PLACE_LEFT_PART, FIRST_ENEMY + script_enemy);
}
