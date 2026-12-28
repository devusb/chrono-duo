/* bag_items.c: the bag and the items in it: putting things in and taking them out, their classes, who wears them, the
   list of what somebody could wear, and the character that the screens work on. */
#include <string.h>

#include "menu/menu_gear.h"
#include "menu/menu_shops.h"

Character member_copy;
u8 member_shown, member_row;
u8 member_name[NAME_LETTERS];
bool member_is_waiting;
u8 wearable_items[BAG_PLACES], wearable_counts[BAG_PLACES];
u8 wearable_count, wearable_scroll;

/* ---- the bag ---- */

static bool stands_for_nothing(u8 item)
{
    for (ItemClass class = CLASS_WEAPON; class < WORN_PLACES; class++) {
        if (item == nothing_worn(class)) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:87FA MenuBagFind
 * WHAT IT DOES: Finds an item in the bag. A place without a count does not count.
 */
int MenuBagFind(u8 item)
{
    for (int place = 0; place < BAG_PLACES; place++) {
        if (game.bag_items[place] == item && game.bag_counts[place] != 0) {
            return place;
        }
    }
    return NOT_IN_BAG;
}

/*
 * @routine C2:8791 MenuBagAdd
 * @routine C2:87CD MenuBagSetCount
 * WHAT IT DOES: Puts things of one kind into the bag. The numbers that stand for nothing worn are passed over.
 * HOW: A kind that is there already gets the count added, never above 99; a new one takes the first free place. The bag
 * has more places than there are kinds of things.
 */
void MenuBagAdd(u8 item, u8 pieces)
{
    int place = MenuBagFind(item);
    unsigned count;

    if (stands_for_nothing(item) || pieces == 0) {
        return;
    }
    if (place == NOT_IN_BAG) {
        for (place = 0; game.bag_items[place] != 0; place++) {
            if (place == BAG_PLACES - 1) {
                return;
            }
        }
        game.bag_items[place] = item;
        game.bag_counts[place] = 0;
    }
    count = (unsigned)game.bag_counts[place] + pieces;
    game.bag_counts[place] = (u8)(count < MOST_OF_ONE ? count : MOST_OF_ONE);
}

/*
 * @routine C2:87D5 MenuBagTake
 * WHAT IT DOES: Takes things of one kind out of the bag. The last one leaves its place free. When there are not so many
 * nothing changes.
 */
void MenuBagTake(u8 item, u8 pieces)
{
    int place = item != 0 ? MenuBagFind(item) : NOT_IN_BAG;

    if (place == NOT_IN_BAG || game.bag_counts[place] < pieces) {
        return;
    }
    game.bag_counts[place] -= pieces;
    if (game.bag_counts[place] == 0) {
        game.bag_items[place] = 0;
    }
}

/*
 * Something worn goes on, and what was there goes back into the bag: the equipment screen (put_on in C2:9CA5
 * MenuEquipChooseItem), the shops and the field (C2:8D8F MenuEquipForField) all do it so.
 */
void MenuPutOn(Character *who, ItemClass place, u8 item)
{
    u8 *worn = worn_item(who, place);

    MenuBagAdd(*worn, 1);
    *worn = item;
    MenuBagTake(item, 1);
}

/* ---- classes ---- */

/*
 * @routine C2:8881 MenuItemClass
 * WHAT IT DOES: Tells what class an item belongs to: weapons, armour, helmets, accessories, and the rest.
 */
ItemClass MenuItemClass(u8 item)
{
    return item < FIRST_ARMOUR ? CLASS_WEAPON : item < FIRST_HELMET ? CLASS_ARMOUR
         : item < FIRST_ACCESSORY ? CLASS_HELMET : item < FIRST_USED_ITEM ? CLASS_ACCESSORY : CLASS_OTHER;
}

/*
 * @routine C2:8900 MenuCountWearers
 * WHAT IT DOES: Counts for the shop how many of the characters that it shows wear an item, and marks them in
 * shop_member_wears.
 */
u8 MenuCountWearers(u8 item)
{
    ItemClass class = MenuItemClass(item);
    u8 wearers = 0;

    for (unsigned n = 0; n < CHARACTERS; n++) {
        shop_member_wears[n] = n < shop_member_count && item != 0 && class < WORN_PLACES
                            && *worn_item(&game.characters[shop_members[n]], class) == item;
        wearers += shop_member_wears[n];
    }
    return wearers;
}

/* ---- the list of what can be worn ---- */

static void swap(u8 *one, u8 *other)
{
    u8 kept = *one;

    *one = *other;
    *other = kept;
}

/*
 * The strongest first. HOW: Each place in turn gets the strongest of what is left; of two alike the one that stands
 * further back. Things without a strength, as all accessories are, stay behind the others as the bag has them.
 */
static void sort_by_strength(void)
{
    for (unsigned first = 0; first < wearable_count; first++) {
        for (unsigned n = first + 1; n < wearable_count; n++) {
            u8 strength = item_facts[wearable_items[n]].strength;

            if (strength != 0 && strength >= item_facts[wearable_items[first]].strength) {
                swap(&wearable_items[first], &wearable_items[n]);
                swap(&wearable_counts[first], &wearable_counts[n]);
            }
        }
    }
}

/*
 * @routine C2:8953 MenuListEquipment
 * WHAT IT DOES: Lists what of the bag the character in the copy could wear in the chosen place, the strongest first.
 */
void MenuListEquipment(void)
{
    memset(wearable_items, 0, sizeof wearable_items);
    memset(wearable_counts, 0, sizeof wearable_counts);
    wearable_count = 0;
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        u8 item = game.bag_items[place];

        if (item != 0 && MenuItemClass(item) == equipment_place && MenuCanWear(item)) {
            wearable_items[wearable_count] = item;
            wearable_counts[wearable_count] = game.bag_counts[place];
            wearable_count++;
        }
    }
    sort_by_strength();
}

/* ---- the character that is worked on ---- */

/*
 * @routine C2:8816 MenuCopyMember
 * @routine C2:8839 MenuCopyRecord
 * WHAT IT DOES: Copies a character's record and name to where the menus work on them.
 */
void MenuCopyMember(u8 character)
{
    if (character >= CHARACTERS) {
        return;
    }
    member_shown = character;
    member_copy = game.characters[character];
    memcpy(member_name, game.names[member_copy.number % NAMES], sizeof member_name);
}

/*
 * @routine C2:8820 MenuCopyChosenMember
 * WHAT IT DOES: Copies the record of the one in row member_row of the list of members, and notes whether that is one of
 * those who wait. False: there is nobody.
 */
bool MenuCopyChosenMember(void)
{
    u8 character = member_row < MARCHERS ? member_list[member_row] : LIST_END_OF_MEMBERS;

    member_is_waiting = member_row >= party_count;
    if (character >= CHARACTERS) {
        return false;
    }
    MenuCopyMember(character);
    return true;
}
