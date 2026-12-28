/* field_jobs.c: the small jobs the field has done by the menus' program: who is in the party, healing, equipment, the
   bag. Each is a routine that the field calls by its name. */
#include "menu/menu_gear.h"
#include "menu/menu_saves.h"


/*
 * @routine C2:8CD1 MenuFindInOrder
 * WHAT IT DOES: Looks for a character in the first places of the marching order. Gives back the place, or the number of
 * places when he is not there.
 */
static unsigned MenuFindInOrder(u8 character, unsigned places)
{
    unsigned place = 0;

    while (place < places && game.march[place] != character) {
        place++;
    }
    return place;
}

/*
 * @routine C2:8C75 MenuIsInParty
 * WHAT IT DOES: Tells whether a character is one of the active three.
 */
bool MenuIsInParty(u8 character)
{
    return MenuFindInOrder(character, PARTY) < PARTY;
}

/*
 * @routine C2:8CCF MenuIsWithUs
 * WHAT IT DOES: Tells whether a character is with the party, active or waiting.
 */
bool MenuIsWithUs(u8 character)
{
    return MenuFindInOrder(character, MARCHERS) < MARCHERS;
}

/*
 * @routine C2:8C93 MenuTakePlace
 * WHAT IT DOES: Gives a character a place in the marching order; he has joined, if he had not before.
 */
static void MenuTakePlace(u8 character, unsigned place)
{
    enum { FIRST_BIT = 0x80 };

    game.joined |= (u8)(FIRST_BIT >> character);
    game.march[place] = character;
}

/* His place in the marching order is empty from now on. */
static void leave_place(u8 character)
{
    unsigned place = MenuFindInOrder(character, MARCHERS);

    if (place < MARCHERS) {
        game.march[place] |= NOBODY;
    }
}

/* He takes the fourth place, who stood there the fifth, and so on, until one takes an empty place. */
static void put_with_waiting(u8 character)
{
    for (unsigned place = PARTY; place < MARCHERS && (character & NOBODY) == 0; place++) {
        u8 before = game.march[place];

        game.march[place] = character;
        character = before;
    }
}

/*
 * @routine C2:8C79 MenuPutInParty
 * WHAT IT DOES: Puts a character among the active three.
 * HOW: He gets the first free place of the three; if there is none he takes the third, and who stood there goes to
 * those who wait.
 */
void MenuPutInParty(u8 character)
{
    unsigned place = 0;

    leave_place(character);
    while (place < PARTY && member_there(place)) {
        place++;
    }
    if (place < PARTY) {
        MenuTakePlace(character, place);
    } else {
        u8 replaced = game.march[PARTY - 1];

        game.march[PARTY - 1] = character;
        put_with_waiting(replaced);
    }
    MenuUpdateParty();
}

/*
 * @routine C2:8CA2 MenuTakeFromParty
 * WHAT IT DOES: Takes a character out of the active three, to those who wait. Those behind him move up.
 */
void MenuTakeFromParty(u8 character)
{
    unsigned place = MenuFindInOrder(character, PARTY);

    if (place < PARTY) {
        for (; place < PARTY - 1; place++) {
            game.march[place] = game.march[place + 1];
        }
        game.march[place] |= NOBODY;
        put_with_waiting(character);
    }
    MenuUpdateParty();
}

/*
 * @routine C2:8CBE MenuPutWithWaiting
 * WHAT IT DOES: Puts a character before all who wait.
 */
void MenuPutWithWaiting(u8 character)
{
    put_with_waiting(character);
    MenuUpdateParty();
}

/*
 * @routine C2:8CE5 MenuJoin
 * WHAT IT DOES: Lets a character join, on the first free place among those who wait.
 */
void MenuJoin(u8 character)
{
    if (!MenuIsWithUs(character)) {
        unsigned place = PARTY;

        while (place < MARCHERS && member_there(place)) {
            place++;
        }
        if (place < MARCHERS) {
            MenuTakePlace(character, place);
        }
    }
    MenuUpdateParty();
}

/*
 * @routine C2:8CF7 MenuGoAway
 * WHAT IT DOES: Has a character go away.
 */
void MenuGoAway(u8 character)
{
    leave_place(character);
    MenuUpdateParty();
}

/*
 * @routine C2:8D1C MenuFillHitPointsOne
 * WHAT IT DOES: Fills one character's hit points: his own most, with a half or a quarter more by his accessory, and
 * never above 999.
 */
static void MenuFillHitPointsOne(Character *of)
{
    enum { MOST = 999 };
    unsigned points = of->hp_most;

    if (of->accessory == ACCESSORY_HALF_MORE_LIFE) {
        points += of->hp_most / 2;
    } else if (of->accessory == ACCESSORY_QUARTER_MORE_LIFE) {
        points += of->hp_most / 4;
    }
    of->hp = (u16)(points < MOST ? points : MOST);
}

/*
 * @routine C2:8D05 MenuFillHitPoints
 * WHAT IT DOES: Fills everybody's hit points.
 */
void MenuFillHitPoints(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        MenuFillHitPointsOne(&game.characters[n]);
    }
    MenuUpdateParty();
}

/*
 * @routine C2:8D45 MenuFillMagicPoints
 * WHAT IT DOES: Fills everybody's magic points.
 */
void MenuFillMagicPoints(void)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        game.characters[n].mp = game.characters[n].mp_most;
    }
    MenuUpdateParty();
}

/*
 * @routine C2:8D63 MenuSetSavedMark
 * WHAT IT DOES: Notes beside the saved games that a game was finished: from now on a new one can begin with its things.
 */
void MenuSetSavedMark(void)
{
    saved_new_game_plus = true;
    saved_common_write();
}

/*
 * @routine C2:8D6A MenuLookForSavedGames
 * WHAT IT DOES: Finds out at the start whether there is a saved game, and makes the game's memory ready for the choice,
 * or for a new game when there is none.
 */
void MenuLookForSavedGames(void)
{
    enum { NO_GAME, SAVED_GAMES = 2 };
    bool any = false;

    for (unsigned place = 0; place < SAVED_PLACES; place++) {
        any = MenuSaveCheck(place) == SAVED_GOOD || any;
    }
    last_saved_place = saved_last_place;
    if (any) {
        MenuClearEventMemory();
    } else {
        MenuNewGameMemory();
    }
    game.story[STORY_GAME] = any ? SAVED_GAMES : NO_GAME;
}

/*
 * @routine C2:8D8F MenuEquipForField
 * WHAT IT DOES: Puts an item on a character and what he wore there into the bag; or, for item 0, takes everything off
 * him, which is lost. Then his hit points are filled. Ayla keeps what stands for her bare hands.
 */
void MenuEquipForField(u8 item, u8 character)
{
    Character *who = &game.characters[character];

    if (item == 0) {
        for (ItemClass place = character == AYLA ? CLASS_ARMOUR : CLASS_WEAPON; place < WORN_PLACES; place++) {
            *worn_item(who, place) = nothing_worn(place);
        }
        MenuFillHitPointsOne(who);
    } else if (MenuItemClass(item) < WORN_PLACES) {
        MenuPutOn(who, MenuItemClass(item), item);
        MenuFillHitPointsOne(who);
    }
    MenuUpdateParty();
}

/*
 * @routine C2:8E1E MenuCountItem
 * WHAT IT DOES: Tells how many of an item are in the bag.
 */
u8 MenuCountItem(u8 item)
{
    int place = MenuBagFind(item);

    return place == NOT_IN_BAG ? 0 : game.bag_counts[place];
}
