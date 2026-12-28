/* items_and_records_back.c: what a battle hands back to the game: the party's records, and the items that are left. */
#include <string.h>

#include "battle/battle.h"
#include "battle/battle_party.h"

/*
 * @routine C1:B442 BattleKeepPartyRecords
 * WHAT IT DOES: Writes the members' records back to their characters after the battle.
 */
void BattleKeepPartyRecords(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        const Fighter *fighter = &fighters[member];
        Character *character;

        if (!member_there(member)) {
            continue;
        }
        character = member_of(member);
        character->marks = fighter->marks;
        character->hp = fighter->hp;
        character->hp_most = fighter->hp_most;
        character->mp = fighter->mp;
        character->mp_most = fighter->mp_most;
        character->abilities = fighter->plain;
        character->level = fighter->level;
        character->experience = fighter->experience;
        character->technique_points = fighter->technique_points;
        character->kind_bits = fighter->kind_bits;
        character->enemy_kind = fighter->enemy_kind;
        character->own_attack = fighter->own_attack;
        memcpy(character->states, fighter->states, sizeof character->states);
        memcpy(character->guards, fighter->guards, sizeof character->guards);
        memcpy(character->gear_states, fighter->gear_states, sizeof character->gear_states);
        character->helmet = fighter->helmet;
        character->armour = fighter->armour;
        character->weapon = fighter->weapon;
        character->accessory = fighter->accessory;
        character->experience_wanted = fighter->experience_wanted;
        character->points_wanted = fighter->points_wanted;
        character->raised = fighter->first;
        character->with_gear = fighter->now;
        character->attack = fighter->attack;
        character->defence = fighter->defence;
    }
}

/*
 * @routine C1:B4E9 BattleKeepItems
 * WHAT IT DOES: Puts the battle's list of items back into the bag, with the numbers that are left.
 * HOW: What was chosen in a menu but not used goes back first, and what was won and still waited for its place in the
 * list goes there. An item that the bag has gets its new number there, and its place is emptied when that is 0; another
 * one goes into the first empty place.
 */
void BattleKeepItems(void)
{
    unsigned entry;
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        BattleGiveBackChosenItem(member);
        BattleListWonItem(member);
    }
    for (entry = 0; entry < BATTLE_ITEMS; entry++) {
        const BattleItem *left = &battle_items[entry];
        unsigned place;

        if (left->item == 0) {
            continue;
        }
        place = bag_place_of(left->item);
        if (place == BAG_PLACES) {
            place = bag_place_of(0);
        }
        if (place < BAG_PLACES) {
            game.bag_items[place] = left->count == 0 ? 0 : left->item;
            game.bag_counts[place] = left->count;
        }
    }
}

/*
 * @routine C1:B6D1 BattleGiveBackChosenItem
 * WHAT IT DOES: Counts an item again that a member had chosen in the menu but will not use.
 */
void BattleGiveBackChosenItem(u8 member)
{
    MemberOrder *order = &member_orders[member];
    unsigned entry;

    if (order->kind != ORDER_ITEM) {
        return;
    }
    order->kind = ORDER_NONE;
    for (entry = 0; entry < BATTLE_ITEMS; entry++) {
        if (battle_items[entry].item == order->number) {
            battle_items[entry].count++;
            return;
        }
    }
}
