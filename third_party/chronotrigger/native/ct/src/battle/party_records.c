/* party_records.c: the party's records in the battle: from the characters' own, or from those of a battle that plays by
   itself. */
#include <string.h>

#include "battle/battle_party.h"

/*
 * @routine FD:AE52 BattleCopyMemberRecord
 * WHAT IT DOES: Makes a member's record for the battle from his character's.
 */
void BattleCopyMemberRecord(u8 member)
{
    const Character *character;
    Fighter *fighter = &fighters[member];

    if (who_stands[member] == WHO_NONE) {
        return;
    }
    character = &game.characters[who_stands[member]];
    *fighter = (Fighter){
        .number = character->number,
        .marks = character->marks,
        .hp = character->hp,
        .hp_most = character->hp_most,
        .mp = character->mp,
        .mp_most = character->mp_most,
        .plain = character->abilities,
        .level = character->level,
        .experience = character->experience,
        .technique_points = character->technique_points,
        .kind_bits = character->kind_bits,
        .enemy_kind = character->enemy_kind,
        .own_attack = character->own_attack,
        .helmet = character->helmet,
        .armour = character->armour,
        .weapon = character->weapon,
        .accessory = character->accessory,
        .experience_wanted = character->experience_wanted,
        .points_wanted = character->points_wanted,
        .first = character->raised,
        .now = character->with_gear,
        .attack = character->attack,
        .defence = character->defence,
    };
    _Static_assert(sizeof fighter->states == sizeof character->states, "the same rows");
    _Static_assert(sizeof fighter->guards == sizeof character->guards, "the same rows");
    _Static_assert(sizeof fighter->gear_states == sizeof character->gear_states, "the same rows");
    memcpy(fighter->states, character->states, sizeof fighter->states);
    memcpy(fighter->guards, character->guards, sizeof fighter->guards);
    memcpy(fighter->gear_states, character->gear_states, sizeof fighter->gear_states);
}

/*
 * @routine FD:B33F BattleShowRecordsAndItems
 * WHAT IT DOES: Sets the characters and the bag to what a battle that plays by itself begins with: everybody as in a
 * new game, and of each item as many as its number.
 */
static void show_records_and_items(void)
{
    unsigned i;

    for (i = 0; i < CHARACTERS; i++) {
        game.characters[i] = start_characters[i];
    }
    for (i = 0; i < BAG_PLACES; i++) {
        game.bag_items[i] = game.bag_counts[i] = i < ITEMS ? (u8)i : 0;
    }
}

/*
 * @routine FD:B2DE BattleMakeShowParty
 * WHAT IT DOES: Makes the party of a battle that plays by itself, and of no other.
 * HOW: Beside what a new game has, all are as strong as each other, and each has the points that this show gives him.
 */
void BattleMakeShowParty(void)
{
    enum { POWER = 35, ACCURACY = 35, STAMINA = 128 };
    unsigned i;

    if (!(battle_request.setup & SETUP_SHOW)) {
        return;
    }
    show_records_and_items();
    for (i = 0; i < CHARACTERS; i++) {
        const ShowPoints *points = &show_points[battle_request.fixed_orders][i];
        Character *character = &game.characters[i];

        character->abilities.power = POWER;
        character->abilities.accuracy = ACCURACY;
        character->abilities.stamina = STAMINA;
        character->hp = points->hp;
        character->hp_most = points->hp_most;
        character->mp = points->mp;
        character->mp_most = points->mp_most;
    }
}
