/* item_won.c: an item that is taken from an enemy in the middle of a battle. */
#include "battle/battle.h"
#include "battle/battle_party.h"

/*
 * @routine FD:B655 BattleWinItem
 * @routine FD:B6CB BattleWinUsableItem
 * @routine FD:B709 BattleWinOneItem
 * @routine FD:B710 BattleWinItemForMenu
 * @routine FD:B71A BattleWinItemForStore
 * @routine FD:B71F BattleWinItemNotForStore
 * @routine FD:B722 BattleWinItemDone
 * WHAT IT DOES: Gives the party an item in the middle of a battle.
 * HOW: One that can be used in battle is kept for the member who took it: when that has been told, item_won_waits is
 * set, and the display puts it into the battle's list (member_turn.c). Any other goes into the bag at once.
 */
void BattleWinItem(u8 item)
{
    if (!item_for_battle(item)) {
        BattleAddItem(item);
        return;
    }
    BattleListWonItem(turn_actor);      /* what he took before, if a list was open all the time since then */
    items_won[turn_actor] = battle_item_of(item, 1);
}

void BattleListWonItem(u8 member)
{
    BattleItem *won = &items_won[member];
    BattleItem *place = NULL;
    unsigned entry;

    if (!item_won_waits[member] || won->item == 0) {
        return;
    }
    for (entry = 0; entry < BATTLE_ITEMS; entry++) {
        if (battle_items[entry].item == won->item) {
            place = &battle_items[entry];
            break;
        }
        if (place == NULL && battle_items[entry].item == 0) {
            place = &battle_items[entry];
        }
    }
    if (place != NULL) {
        if (place->item == 0) {
            *place = *won;
        } else if (place->count < MOST_OF_ITEM) {
            place->count++;
        }
    }
    item_won_waits[member] = false;
    *won = (BattleItem){ 0 };
}
