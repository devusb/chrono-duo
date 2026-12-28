/* target_areas.c: the areas on the ground that an action strikes. */
#include "battle/battle_attacks.h"
#include "btlgfx/btlgfx.h"

/*
 * @routine C1:C74C BattleNoteAreaFighters
 * WHAT IT DOES: Tells the display who takes part besides in a member's technique. An enemy's partners are known.
 */
static void note_partners(void)
{
    const u8 *characters = technique_records[turn_action].characters;
    unsigned i;

    if (is_enemy(turn_actor)) {
        return;
    }
    for (i = 0; i < COUNT(battle_action.partners); i++) {
        u8 character = characters[i + 1];

        battle_action.partners[i] = character == CHARACTER_NONE ? FIGHTER_NONE : member_place_of[character];
    }
}

/* The fighter an area is laid from. */
static u8 middle_of(const StrikeArea *area)
{
    switch (area->middle) {
    case MIDDLE_FIRST:
        return is_enemy(turn_actor) ? turn_actor : member_place_of[technique_records[turn_action].characters[0]];
    case MIDDLE_SECOND:
        return battle_action.partners[0];
    case MIDDLE_TARGET:
        return chosen_target;
    default:
        return turn_actor;
    }
}

/*
 * @routine C1:C732 BattleSetAreaFigures
 * @routine C1:C741 BattleSearchArea
 * @routine C1:C78D BattleAreaActorToTarget
 * @routine C1:C7A7 BattleAreaAroundTarget
 * @routine C1:C7BD BattleAreaBySizeOnly
 * @routine C1:C7D1 BattleAreaBetweenPartners
 * @routine C1:C7E7 BattleAreaAroundPartner
 * @routine C1:C7FD BattleAreaAroundActor
 * @routine C1:C813 BattleAreaActorNumberToTarget
 * WHAT IT DOES: Lets the display list the fighters of the other side who stand in an area.
 * HOW: The area is laid from one of those who take part, the target or the one who acts; a line goes from there to the
 * target.
 */
void BattleFindInStrikeArea(u8 area)
{
    const StrikeArea *laid = &strike_areas[area];

    note_partners();
    search_area = (SearchArea){
        .shape = laid->shape,
        .of_members = is_enemy(turn_actor),
        .fighters = { middle_of(laid), chosen_target },
        .size = laid->size,
        .ends_at_second = laid->ends_at_target,
    };
    BattleGfxFindGroup();
}
