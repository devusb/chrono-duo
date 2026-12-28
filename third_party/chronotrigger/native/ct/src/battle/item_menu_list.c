/* item_menu_list.c: the battle's own list of items, behind its menu, and the short one of the party's weapons. */
#include <string.h>

#include "battle/battle_party.h"

bool item_for_battle(u8 item)
{
    return item >= FIRST_USED_ITEM && item < ITEMS && (item_facts[item].flags & ITEM_FOR_BATTLE);
}

/*
 * @routine FD:AFD7 BattleListUsableItem
 * @routine FD:B015 BattleListItemCount
 * WHAT IT DOES: Makes the entry of an item that can be used in battle: how it chooses its target, and how many there
 * are.
 */
BattleItem battle_item_of(u8 item, u8 count)
{
    return (BattleItem){ .item = item, .reach = item_uses[item - FIRST_USED_ITEM].reach, .count = count };
}

/*
 * @routine C1:CDFF BattleListItems
 * @routine FD:AF80 BattleListItem
 * @routine FD:B01C BattleListNextPlace
 * @routine FD:B02B BattleListItemNot
 * @routine FD:B02E BattleListItemDone
 * WHAT IT DOES: Makes the battle's list of items out of the bag.
 * HOW: An empty place of the bag is one in the list too; what cannot be used in battle leaves none.
 */
void BattleListItems(void)
{
    unsigned place, entry = 0;

    memset(battle_items, 0, sizeof battle_items);
    for (place = 0; place < BAG_PLACES; place++) {
        u8 item = game.bag_items[place];

        if (item == 0) {
            entry++;
        } else if (item_for_battle(item)) {
            battle_items[entry++] = battle_item_of(item, game.bag_counts[place]);
        }
    }
}

/* The mark, in BattleItem.users, of the member who can use a weapon: the first character of those it is made for. */
static u8 weapon_user(u8 weapon)
{
    unsigned character;

    for (character = 0; character < CHARACTERS; character++) {
        if (item_facts[weapon].wearers & (0x80 >> character)) {
            u8 member = member_place_of[character];

            return member < MEMBERS ? (u8)(0x80 >> member) : 0;
        }
    }
    return 0;
}

/*
 * @routine FD:AEF2 BattleListWeapons
 * WHAT IT DOES: Makes the short list of the weapons that the party holds. None of them can be chosen.
 */
void BattleListWeapons(void)
{
    unsigned member;

    memset(party_weapons, 0, sizeof party_weapons);
    for (member = 0; member < MEMBERS; member++) {
        u8 weapon = fighters[member].weapon;

        if (weapon != 0) {
            party_weapons[member] = (BattleItem){
                .item = weapon, .unusable = true, .count = 1, .users = weapon_user(weapon),
            };
        }
    }
}
