/* equipment_effects.c: what gear does for a member as the battle begins, beyond its power: figures raised, states,
   guards, more hit points. */
#include "battle/battle_party.h"

/*
 * @routine FD:AE99 BattleNoteAccessories
 * WHAT IT DOES: Notes whether somebody wears the accessory that turns experience into money.
 */
void BattleNoteAccessories(void)
{
    unsigned member;

    money_for_experience = false;
    for (member = 0; member < MEMBERS; member++) {
        if (fighters[member].accessory == ACCESSORY_MONEY) {
            money_for_experience = true;
        }
    }
}

/*
 * @routine FD:AEC4 BattleAccessoryGivesState
 * WHAT IT DOES: Guards each member who wears one kind of accessory against confusion.
 */
void BattleAccessoryGivesState(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        if (fighters[member].accessory == ACCESSORY_CLEAR_MIND) {
            fighters[member].guards[ROW_AILMENTS] |= STATE_CONFUSED;
        }
    }
}

/*
 * @routine FD:B14D BattleRaiseFigures
 * WHAT IT DOES: Raises those of a member's figures that a row of the table names, all by the same amount.
 */
void BattleRaiseFigures(Abilities *figures, u8 raise)
{
    const FigureRaise *row = &figure_raises[raise];
    const struct { u8 named; u8 *figure; u8 most; } raised[] = {
        { RAISE_POWER, &figures->power, MOST_FIGURE },
        { RAISE_SPEED, &figures->speed, MOST_SPEED },
        { RAISE_STAMINA, &figures->stamina, MOST_FIGURE },
        { RAISE_ACCURACY, &figures->accuracy, MOST_FIGURE },
        { RAISE_EVASION, &figures->evasion, MOST_EVASION },
        { RAISE_MAGIC, &figures->magic, MOST_FIGURE },
        { RAISE_MAGIC_DEFENCE, &figures->magic_defence, MOST_FIGURE },
    };
    unsigned i;

    for (i = 0; i < COUNT(raised); i++) {
        if (row->figures & raised[i].named) {
            unsigned sum = *raised[i].figure + row->amount;

            *raised[i].figure = sum < raised[i].most ? (u8)sum : raised[i].most;
        }
    }
}

/* Sets bits at a place of a member's record that the data of a piece names. */
static void set_bits(Fighter *fighter, u8 field, u8 bits)
{
    u8 *place = fighter_field(fighter, field);

    if (place != NULL) {
        *place |= bits;
    }
}

/*
 * @routine FD:B363 BattleAccessoryAtStart
 * WHAT IT DOES: Gives a member the states his accessory brings, and more hit points if it is one of two kinds.
 */
void BattleAccessoryAtStart(u8 member)
{
    Fighter *fighter = &fighters[member];
    const AccessoryRecord *accessory;
    unsigned most;

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    accessory = &accessory_records[fighter->accessory - FIRST_ACCESSORY];
    set_bits(fighter, accessory->field, accessory->bits);

    most = fighter->hp_most;
    if (fighter->accessory == ACCESSORY_QUARTER_MORE_LIFE) {
        most += most / 4;
    } else if (fighter->accessory == ACCESSORY_HALF_MORE_LIFE) {
        most += most / 2;
    } else {
        return;
    }
    fighter->hp_most = most < MOST_HIT_POINTS ? (u16)most : MOST_HIT_POINTS;
}

/*
 * @routine FD:B3EB BattleWeaponSurerCritical
 * WHAT IT DOES: Makes every other blow a critical one for a member with one of two weapons and the accessory that
 * belongs to them.
 */
static void surer_critical(Fighter *fighter)
{
    enum { WEAPON_FIRST = 0x3D, WEAPON_SECOND = 0x42, EVERY_OTHER = 50 };

    if (fighter->accessory == ACCESSORY_SURER_CRITICAL
        && (fighter->weapon == WEAPON_FIRST || fighter->weapon == WEAPON_SECOND)) {
        fighter->gear.critical_chance = EVERY_OTHER;
    }
}

/*
 * @routine FD:B3FE BattleMemberElements
 * WHAT IT DOES: Sets how a member takes the four elements: as usual, and his own a little better.
 */
void BattleMemberElements(u8 member)
{
    enum { OWN = ELEMENT_USUAL + 1 };
    Fighter *fighter = &fighters[member];
    unsigned element;
    u8 own;

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    own = character_elements[fighter->number];
    for (element = 0; element < ELEMENTS; element++) {
        fighter->elements[element] = own & (0x80 >> element) ? OWN : ELEMENT_USUAL;
    }
}

/*
 * @routine FD:B555 BattleEquipmentEffects
 * WHAT IT DOES: Lets what gear does through the whole battle begin: surer critical blows, and the bits that armour and
 * helmet set in the wearer's record.
 */
void BattleEquipmentEffects(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        Fighter *fighter = &fighters[member];
        const ArmourRecord *armour, *helmet;

        if (who_stands[member] == WHO_NONE) {
            continue;
        }
        surer_critical(fighter);
        armour = &armour_records[fighter->armour - FIRST_ARMOUR];
        helmet = &armour_records[fighter->helmet - FIRST_ARMOUR];
        set_bits(fighter, armour->field, armour->bits);
        set_bits(fighter, helmet->field, helmet->bits);
    }
}
