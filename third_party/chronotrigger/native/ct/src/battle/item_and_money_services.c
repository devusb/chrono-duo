/* item_and_money_services.c: the party's bag and money, for the whole game. */
#include "battle/battle.h"

unsigned bag_place_of(u8 item)
{
    unsigned place;

    for (place = 0; place < BAG_PLACES && game.bag_items[place] != item; place++) {
    }
    return place;
}

/*
 * @routine C1:CFE9 BattleHasItem
 * WHAT IT DOES: Says whether an item is in the bag.
 */
bool BattleHasItem(u8 item)
{
    return item != 0 && bag_place_of(item) < BAG_PLACES;
}

/*
 * @routine C1:D005 BattleAddItem
 * WHAT IT DOES: Puts one of an item into the bag: one more where it is already, else into the first empty place.
 */
u8 BattleAddItem(u8 item)
{
    unsigned place;

    if (item == 0) {
        return 0;
    }
    place = bag_place_of(item);
    if (place < BAG_PLACES) {
        if (game.bag_counts[place] >= MOST_OF_ITEM) {
            return 0;
        }
        return ++game.bag_counts[place];
    }
    place = bag_place_of(0);
    if (place == BAG_PLACES) {
        return 0;
    }
    game.bag_items[place] = item;
    game.bag_counts[place] = 1;
    return 1;
}

/*
 * @routine C1:D056 BattleTakeItem
 * WHAT IT DOES: Takes one of an item out of the bag, and with the last one its place.
 */
bool BattleTakeItem(u8 item)
{
    unsigned place;

    if (item == 0) {
        return false;
    }
    place = bag_place_of(item);
    if (place == BAG_PLACES || game.bag_counts[place] == 0) {
        return false;
    }
    if (--game.bag_counts[place] == 0) {
        game.bag_items[place] = 0;
    }
    return true;
}

/*
 * @routine C1:D086 BattleCanPay
 * WHAT IT DOES: Says whether the party has so much money.
 */
bool BattleCanPay(u32 amount)
{
    return game.money >= amount;
}

/*
 * @routine C1:D0A2 BattleAddMoney
 * WHAT IT DOES: Adds an amount to the party's money, up to the most there can be.
 */
bool BattleAddMoney(u32 amount)
{
    if (amount > MOST_MONEY || game.money + amount > MOST_MONEY) {
        game.money = MOST_MONEY;
        return false;
    }
    game.money += amount;
    return true;
}

/*
 * @routine C1:D0ED BattlePay
 * WHAT IT DOES: Takes an amount from the party's money if there is enough.
 */
bool BattlePay(u32 amount)
{
    if (!BattleCanPay(amount)) {
        return false;
    }
    game.money -= amount;
    return true;
}
