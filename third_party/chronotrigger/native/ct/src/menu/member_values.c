/* member_values.c: what a character is worth with what he wears: attack, defence, hit points and the seven abilities;
   who can wear a thing; and the hidden bag. */
#include <string.h>

#include "menu/menu_gear.h"

Abilities new_abilities;
u8 new_attack, new_defence;
u16 new_most_hit_points;

/* ---- the hidden bag ---- */

static u8 items_put_by[BAG_PLACES], counts_put_by[BAG_PLACES];
static bool bag_put_by;                 /* the real bag is in there */

/*
 * @routine C2:90FC MenuHideBag
 * WHAT IT DOES: Shows an empty bag for as long as the story keeps the party's things from them.
 */
void MenuHideBag(void)
{
    if (!bag_hidden || bag_put_by) {
        return;
    }
    memcpy(items_put_by, game.bag_items, sizeof items_put_by);
    memcpy(counts_put_by, game.bag_counts, sizeof counts_put_by);
    memset(game.bag_items, 0, sizeof game.bag_items);
    memset(game.bag_counts, 0, sizeof game.bag_counts);
    bag_put_by = true;
}

/*
 * @routine C2:9121 MenuShowBagAgain
 * WHAT IT DOES: Puts the real bag back after an empty one was shown.
 */
void MenuShowBagAgain(void)
{
    if (!bag_put_by) {
        return;
    }
    memcpy(game.bag_items, items_put_by, sizeof items_put_by);
    memcpy(game.bag_counts, counts_put_by, sizeof counts_put_by);
    bag_put_by = false;
}

/* ---- the values ---- */

static unsigned at_most(unsigned value, unsigned most)
{
    return value < most ? value : most;
}

/* What the four things that are worn add up to. */
typedef struct Worn {
    unsigned attack, defence;
    struct { unsigned power, stamina, speed, magic, accuracy, evasion, magic_defence; } more;
} Worn;

/*
 * @routine C2:92C1 MenuAddToAbilities
 * WHAT IT DOES: Counts in what a thing worn adds to the abilities.
 */
static void MenuAddToAbilities(Worn *worn, u8 item)
{
    const FigureRaise *raise = &figure_raises[item_facts[item].extras];

    if (item_facts[item].extras == 0) {
        return;
    }
    worn->more.power += (raise->figures & RAISE_POWER) != 0 ? raise->amount : 0;
    worn->more.stamina += (raise->figures & RAISE_STAMINA) != 0 ? raise->amount : 0;
    worn->more.speed += (raise->figures & RAISE_SPEED) != 0 ? raise->amount : 0;
    worn->more.magic += (raise->figures & RAISE_MAGIC) != 0 ? raise->amount : 0;
    worn->more.accuracy += (raise->figures & RAISE_ACCURACY) != 0 ? raise->amount : 0;
    worn->more.evasion += (raise->figures & RAISE_EVASION) != 0 ? raise->amount : 0;
    worn->more.magic_defence += (raise->figures & RAISE_MAGIC_DEFENCE) != 0 ? raise->amount : 0;
}

/*
 * @routine C2:9276 MenuAddWeapon
 * WHAT IT DOES: Counts in the weapon.
 */
static void MenuAddWeapon(Worn *worn)
{
    worn->attack = item_facts[member_copy.weapon].strength;
    MenuAddToAbilities(worn, member_copy.weapon);
}

/*
 * @routine C2:9281 MenuAddArmour
 * @routine C2:9286 MenuAddHelmet
 * @routine C2:9289 MenuAddProtection
 * WHAT IT DOES: Counts in the armour, or the helmet.
 */
static void MenuAddProtection(Worn *worn, u8 item)
{
    worn->defence += item_facts[item].strength;
    MenuAddToAbilities(worn, item);
}

/*
 * @routine C2:9295 MenuAddAccessory
 * WHAT IT DOES: Counts in the accessory: two of them give a quarter or a half more hit points, at most 999. Whoever has
 * more than the most now loses what is over.
 */
static void MenuAddAccessory(Worn *worn)
{
    enum { MOST_HIT_POINTS = 999 };
    unsigned most = member_copy.hp_most;

    if (member_copy.accessory == ACCESSORY_HALF_MORE_LIFE) {
        most += member_copy.hp_most / 2;
    } else if (member_copy.accessory == ACCESSORY_QUARTER_MORE_LIFE) {
        most += member_copy.hp_most / 4;
    }
    new_most_hit_points = (u16)at_most(most, MOST_HIT_POINTS);
    member_copy.hp = (u16)at_most(member_copy.hp, new_most_hit_points);
    MenuAddToAbilities(worn, member_copy.accessory);
}

/*
 * @routine C2:91EB MenuAttackByPower
 * @routine C2:9223 MenuAttackByAim
 * @routine C2:923C MenuAttackByLevel
 * WHAT IT DOES: Works out the attack. Most strike with a weapon in the hand, by their power; two shoot, by their
 * accuracy; and one fights with bare hands, by the level.
 */
static unsigned attack_of(unsigned weapon)
{
    unsigned level = member_copy.level < LEVELS ? member_copy.level : LEVELS - 1;

    switch (member_copy.number) {
    case MARLE: case LUCCA:
        return (weapon + new_abilities.accuracy) * 2 / 3;
    case AYLA:
        return (new_abilities.power * 16u + menu_bare_hand_attack[level]) / 9;
    default:
        return (weapon * 5 + new_abilities.power * 12u) / 9;
    }
}

/*
 * @routine C2:916E MenuWorkOutValues
 * @routine C2:9261 MenuAddWornThing
 * WHAT IT DOES: Works out what the character in the copy is worth with what he wears.
 * HOW: Each ability is his own and what the four things add to it, up to its most. The defence is his stamina and the
 * strength of armour and helmet. Attack and defence end at 255.
 */
void MenuWorkOutValues(void)
{
    enum { MOST = 99, MOST_SPEED = 16, MOST_VALUE = 255 };
    const Abilities *own = &member_copy.abilities;
    Worn worn = { 0 };

    MenuAddAccessory(&worn);
    MenuAddProtection(&worn, member_copy.helmet);
    MenuAddProtection(&worn, member_copy.armour);
    MenuAddWeapon(&worn);

    new_abilities = (Abilities){
        .power = (u8)at_most(own->power + worn.more.power, MOST),
        .stamina = (u8)at_most(own->stamina + worn.more.stamina, MOST),
        .speed = (u8)at_most(own->speed + worn.more.speed, MOST_SPEED),
        .magic = (u8)at_most(own->magic + worn.more.magic, MOST),
        .accuracy = (u8)at_most(own->accuracy + worn.more.accuracy, MOST),
        .evasion = (u8)at_most(own->evasion + worn.more.evasion, MOST),
        .magic_defence = (u8)at_most(own->magic_defence + worn.more.magic_defence, MOST)
    };
    new_attack = (u8)at_most(attack_of(worn.attack), MOST_VALUE);
    new_defence = (u8)at_most(new_abilities.stamina + worn.defence, MOST_VALUE);
}

/* One accessory doubles the evasion, whatever its most is. */
void MenuDoubleEvasion(void)
{
    enum { DOUBLES_EVASION = 0xA8 };

    if (member_copy.accessory == DOUBLES_EVASION) {
        new_abilities.evasion *= 2;
    }
}

/*
 * @routine C2:9137 MenuUpdateMemberValues
 * WHAT IT DOES: Works a character's values out again and writes them into his record and into the copy; the hit points
 * too, which may have come down to a lower most.
 */
void MenuUpdateMemberValues(void)
{
    Character *record = &game.characters[member_shown];

    MenuWorkOutValues();
    MenuDoubleEvasion();
    member_copy.with_gear = new_abilities;
    member_copy.attack = new_attack;
    member_copy.defence = new_defence;
    member_copy.hp_most_with_gear = new_most_hit_points;

    record->hp = member_copy.hp;
    record->with_gear = member_copy.with_gear;
    record->attack = member_copy.attack;
    record->defence = member_copy.defence;
    record->hp_most_with_gear = member_copy.hp_most_with_gear;
}

/*
 * @routine C2:93A8 MenuCanWear
 * WHAT IT DOES: Tells whether the character in the copy can wear an item.
 */
bool MenuCanWear(u8 item)
{
    enum { FIRST_CHARACTER = 0x80 };

    return item < ITEMS && (item_facts[item].wearers & FIRST_CHARACTER >> member_copy.number) != 0;
}
