/* fighters.c: what the battle's rules and its display share (fighters.h). */
#include "battle/fighters.h"

#include "data/items_tables.h"

Fighter fighters[FIGHTERS];
u8 who_takes_part[FIGHTERS];
u8 who_stands[FIGHTERS];
u8 member_place_of[CHARACTERS];
bool member_sits_out[MEMBERS];

u8 fighter_wanted_moves[FIGHTERS];
u8 enemy_aims[ENEMIES];
bool stands_watching[FIGHTERS];

MemberOrder member_orders[MEMBERS];
CommandQueue command_queue;
u8 gauge_wait_shown[MEMBERS];
u8 gauge_length_shown[MEMBERS];
bool battle_waits;
bool member_techs_locked[MEMBERS];

TechniqueEntry technique_menu[MEMBERS][TECHNIQUE_ENTRIES];
BattleItem battle_items[BATTLE_ITEMS];
BattleItem party_weapons[MEMBERS];
bool item_won_waits[MEMBERS];
BattleItem items_won[MEMBERS];

PlaceAsked place_asked;
SearchArea search_area;
u8 area_found[FIGHTERS + 1];

BattleAction battle_action;
ShownPoints shown_points[SHOWN_PAGES][FIGHTERS];
bool any_enemy_falls;
bool enemy_falls[ENEMIES];

MessageValues message_values;

u32 battle_frames;
bool enemy_life_known[ENEMIES];
bool enemy_life_shown;
u16 escape_effort;
bool defeat_shown;

u8 *fighter_field(Fighter *fighter, u8 field)
{
    if (field < FIELD_GUARDS) {
        return &fighter->states[field - FIELD_STATES];
    }
    if (field < FIELD_GEAR_STATES) {
        return &fighter->guards[field - FIELD_GUARDS];
    }
    if (field < FIELD_WEAPON) {
        return &fighter->gear_states[field - FIELD_GEAR_STATES];
    }
    if (field >= FIELD_ELEMENTS && field < FIELD_ELEMENTS + ELEMENTS) {
        return &fighter->elements[field - FIELD_ELEMENTS];
    }
    switch (field) {
    case FIELD_WEAPON:
        return &fighter->weapon;
    case FIELD_POWER:
        return &fighter->now.power;
    case FIELD_STAMINA:
        return &fighter->now.stamina;
    case FIELD_SPEED:
        return &fighter->now.speed;
    case FIELD_MAGIC:
        return &fighter->now.magic;
    case FIELD_ACCURACY:
        return &fighter->now.accuracy;
    case FIELD_EVASION:
        return &fighter->now.evasion;
    case FIELD_MAGIC_DEFENCE:
        return &fighter->now.magic_defence;
    case FIELD_ATTACK:
        return &fighter->attack;
    case FIELD_DEFENCE:
        return &fighter->defence;
    case FIELD_LEVEL:
        return &fighter->level;
    default:
        return NULL;
    }
}
