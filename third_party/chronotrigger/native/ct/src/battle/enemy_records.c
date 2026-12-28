/* The records of the enemies: made from their tables, brought back into the battle, and what is kept of them. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"

/*
 * @routine FD:B22E BattleListFighters
 * WHAT IT DOES: Empties all fighters' records and lists who is in the battle.
 * HOW: The three places of the party and the eight of the enemies. An enemy who is kept back stands only in the list of
 * those who belong to the battle. For each character the place he stands at is noted as well.
 */
void BattleListFighters(void)
{
    u8 member, enemy;

    memset(fighters, 0, sizeof fighters);
    memset(gauge_wait_shown, 0xFF, sizeof gauge_wait_shown);
    memset(gauge_length_shown, 0xFF, sizeof gauge_length_shown);
    memset(who_stands, WHO_NONE, sizeof who_stands);
    memset(who_takes_part, WHO_NONE, sizeof who_takes_part);
    memset(member_place_of, FIGHTER_NONE, sizeof member_place_of);
    party_all_down = false;

    for (member = 0; member < MEMBERS; member++) {
        u8 character = game.march[member];

        if (!(character & NOBODY)) {
            who_stands[member] = who_takes_part[member] = character;
            member_place_of[character] = member;
        }
    }
    for (enemy = 0; enemy < ENEMIES; enemy++) {
        const BattleEnemyPlace *place = &battle_request.enemies[enemy];

        enemy_kept_back[enemy] = place->there && place->kept_back;
        if (place->there) {
            who_takes_part[FIRST_ENEMY + enemy] = place->kind;
            who_stands[FIRST_ENEMY + enemy] = place->kept_back ? WHO_NONE : place->kind;
        }
    }
}

/*
 * @routine FD:B438 BattleMakeEnemyRecord
 * @routine FD:B4D6 BattleClearEnemyRecord
 * WHAT IT DOES: Makes the record of one enemy from the table of enemies.
 * HOW: He begins with the most hit points he can have, and in the states he has for good. What the table does not give
 * is 0.
 */
void BattleMakeEnemyRecord(u8 enemy)
{
    u8 kind = who_takes_part[FIRST_ENEMY + enemy];
    const EnemyRecord *from = &enemy_records[kind];
    Fighter *fighter = &fighters[FIRST_ENEMY + enemy];

    *fighter = (Fighter){
        .number = kind,
        .hp = from->hp,
        .hp_most = from->hp,
        .level = from->level,
        .kind_bits = from->kind_bits,
        .enemy_kind = from->enemy_kind,
        .own_attack = from->own_attack,
        .now = {
            .stamina = from->stamina, .speed = from->speed, .magic = from->magic, .accuracy = from->accuracy,
            .evasion = from->evasion, .magic_defence = from->magic_defence,
        },
        .attack = from->attack,
        .defence = from->defence,
    };
    memcpy(fighter->guards, from->guards, sizeof fighter->guards);
    memcpy(fighter->gear_states, from->gear_states, sizeof fighter->gear_states);
    memcpy(&fighter->states[ROW_HELP], from->gear_states, sizeof fighter->gear_states);
    memcpy(fighter->elements, from->elements, sizeof fighter->elements);
}

bool enemy_can_come_back(u8 enemy)
{
    u8 fighter = FIRST_ENEMY + enemy;

    return who_takes_part[fighter] != WHO_NONE && who_stands[fighter] == WHO_NONE && !enemy_kept_back[enemy];
}

/*
 * @routine FD:A990 BattleEnemyBringsBack
 * WHAT IT DOES: Brings back into the battle all enemies who are out of it.
 * HOW: Every enemy who belongs to the battle but is not in it, unless he is kept back, gets a new record and a full
 * wait, begins his script anew, and is put in the list of those the action is shown on.
 */
void BattleEnemyBringsBack(u8 comes_with)
{
    u8 enemy;

    for (enemy = 0; enemy < ENEMIES; enemy++) {
        u8 fighter = FIRST_ENEMY + enemy;

        if (!enemy_can_come_back(enemy)) {
            continue;
        }
        add_target(fighter);
        who_stands[fighter] = who_takes_part[fighter];
        clocks[TIMER_TURN][fighter].left = clocks[TIMER_TURN][fighter].length;
        enemy_turns[enemy].part_begun = PART_NONE;
        fighter_stand_in[fighter] = fighter;
        enemy_gone[enemy] = false;
        BattleMakeEnemyRecord(enemy);
        if (comes_with == COMES_WITH_HALF) {
            fighters[fighter].hp = fighters[fighter].hp_most / 2;
        }
    }
}

/*
 * @routine FD:AA98 BattleFellAllEnemies
 * WHAT IT DOES: Marks all enemies as fallen, when the party has run away.
 */
void BattleFellAllEnemies(void)
{
    unsigned fighter;

    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        fighters[fighter].states[ROW_FALLEN] = STATE_FALLEN;
    }
}

/*
 * @routine FD:AAB0 BattleNoteEnemyMarks
 * WHAT IT DOES: Tells the field which enemies are gone, a bit for each, the lowest for the first.
 */
void BattleNoteEnemyMarks(void)
{
    unsigned enemy;

    game.story[STORY_ENEMIES_FALLEN] = 0;
    for (enemy = 0; enemy < ENEMIES; enemy++) {
        bit_put(&game.story[STORY_ENEMIES_FALLEN], enemy, enemy_gone[enemy]);
    }
}
