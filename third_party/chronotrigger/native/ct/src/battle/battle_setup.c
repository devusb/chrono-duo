/* The beginning of a battle: everybody's record, clock and list, and the party's figures with what they wear. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"

enum { MOST_STRENGTH = 0xFF };

static u16 usual_most_points[MEMBERS];

void keep_usual_most_points(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        usual_most_points[member] = fighters[member].hp_most;
    }
}

void restore_most_points(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        fighters[member].hp_most = usual_most_points[member];
    }
}

/*
 * @routine C1:FDAE BattleBareHandsWeapon
 * WHAT IT DOES: Finds the weapon number that stands for bare hands at a level: one step for every 24 levels.
 */
static u8 bare_hands_weapon(u8 level)
{
    return (u8)(WEAPON_BARE_HANDS + level / 24);
}

/* Those whom the field keeps out of the battle go from the lists. */
static void leave_out_who_sits_out(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        if (member_sits_out[member]) {
            who_stands[member] = who_takes_part[member] = WHO_NONE;
        }
    }
}

/* A member's defence and the strength of his blow, from his figures and what he wears; what his accessory raises does
   not come into his defence. */
static void set_member_strength(u8 member)
{
    Fighter *fighter = &fighters[member];
    const AccessoryRecord *accessory;
    unsigned defence, attack;

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    defence = fighter->now.stamina + armour_records[fighter->armour - FIRST_ARMOUR].defence
              + armour_records[fighter->helmet - FIRST_ARMOUR].defence;
    fighter->defence = (u8)(defence < MOST_STRENGTH ? defence : MOST_STRENGTH);

    accessory = &accessory_records[fighter->accessory - FIRST_ACCESSORY];
    if (accessory->extras != 0) {
        BattleRaiseFigures(&fighter->now, accessory->extras);
    }

    /* The two who shoot go by how well they aim. */
    attack = fighter->number == MARLE || fighter->number == LUCCA ? fighter->now.accuracy : fighter->now.power;
    attack += fighter->gear.weapon_power;
    fighter->attack = (u8)(attack < MOST_STRENGTH ? attack : MOST_STRENGTH);
}

/* Which of the two things he can be robbed of each enemy has on him. One who is kept back has nothing, also when he
   comes later. */
static void mark_loot(void)
{
    unsigned enemy;

    for (enemy = 0; enemy < ENEMIES; enemy++) {
        u8 kind = who_stands[FIRST_ENEMY + enemy];

        robbed_item_left[enemy] = kind != WHO_NONE && enemy_loot[kind].robbed_item != 0;
        dropped_item_left[enemy] = kind != WHO_NONE && enemy_loot[kind].dropped_item != 0;
    }
}

/*
 * @routine C1:FA8B BattleSetUp
 * WHAT IT DOES: Prepares a battle: the enemies' and the party's records, who stands where, the lists of commands and
 * items, the clocks, and everything the battle counts.
 */
void BattleSetUp(void)
{
    u8 member, enemy;

    BattleMakeShowParty();
    BattleListFighters();
    for (enemy = 0; enemy < ENEMIES; enemy++) {
        if (who_takes_part[FIRST_ENEMY + enemy] != WHO_NONE) {
            BattleMakeEnemyRecord(enemy);
        }
    }
    for (member = 0; member < MEMBERS; member++) {
        if (who_stands[member] != WHO_NONE) {
            BattleCopyMemberRecord(member);
            if (fighters[member].number == AYLA) {
                fighters[member].weapon = bare_hands_weapon(fighters[member].level);
            }
        }
    }
    leave_out_who_sits_out();

    BattleNoteAccessories();
    BattleClearCommandLists();
    for (member = 0; member < MEMBERS; member++) {
        BattleMemberElements(member);
        BattleListSingleTechs(member);
        BattleListDoubleTechs(member);
        BattleListTripleTechs(member);
    }
    BattleListItems();
    BattleListWeapons();
    for (member = 0; member < MEMBERS; member++) {
        BattleSetUpMemberFigures(member);
        BattleCopyPieceData(member);
        set_member_strength(member);
    }

    BattleClearClocks();
    BattleSetClockLengths();
    BattleStartWaits();
    BattleEquipmentEffects();
    for (member = 0; member < MEMBERS; member++) {
        BattleMarkNearDeath(member);
    }
    keep_usual_most_points();
    for (member = 0; member < MEMBERS; member++) {
        BattleAccessoryAtStart(member);
    }
    mark_loot();
    BattleNumberFighters();
    BattleAccessoryGivesState();
}
