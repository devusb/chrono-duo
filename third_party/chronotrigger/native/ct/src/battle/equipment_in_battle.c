/* equipment_in_battle.c: what weapon, armour and helmet do to a member's figures, and what he has of his gear through
   the whole battle. */
#include "battle/battle_party.h"

/*
 * @routine FD:B141 BattleWeaponRaisesFigures
 * @routine C1:CF69 BattleAddPieceBonus
 * WHAT IT DOES: Lets one piece of gear act on its wearer: it raises some of his figures, and he takes some elements
 * better.
 */
static void apply_piece(Fighter *fighter, u8 item)
{
    const ItemFacts *facts = &item_facts[item];
    unsigned element;

    if (facts->extras != 0) {
        BattleRaiseFigures(&fighter->now, facts->extras);
    }
    for (element = 0; element < ELEMENTS; element++) {
        if (facts->elements & (0x80 >> element)) {
            fighter->elements[element] += facts->element_bonus;
        }
    }
}

/*
 * @routine C1:CE3A BattleSetUpMemberFigures
 * WHAT IT DOES: Works out a member's figures for the battle: his own, then what weapon, armour and helmet change.
 */
void BattleSetUpMemberFigures(u8 member)
{
    Fighter *fighter = &fighters[member];

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    fighter->now = fighter->plain;
    apply_piece(fighter, fighter->weapon);
    apply_piece(fighter, fighter->armour);
    apply_piece(fighter, fighter->helmet);
}

/*
 * @routine C1:CF15 BattleCopyPieceData
 * @routine FD:B033 BattleItemRecord
 * WHAT IT DOES: Notes in a member's record what his weapon and his accessory do.
 */
void BattleCopyPieceData(u8 member)
{
    Fighter *fighter = &fighters[member];
    const WeaponRecord *weapon;

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    weapon = &weapon_records[fighter->weapon];
    fighter->gear = (FighterGear){
        .weapon_power = weapon->power,
        .critical_chance = weapon->critical_chance,
        .weapon_effect = weapon->effect,
        .answer_chance = accessory_records[fighter->accessory - FIRST_ACCESSORY].answer_chance,
    };
}
