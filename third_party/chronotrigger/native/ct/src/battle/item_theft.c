/* item_theft.c: taking an item from an enemy in the middle of a battle. */
#include "battle/battle_attacks.h"
#include "battle/battle_party.h"
#include "data/battle_enemies_tables.h"

/* What the target has on him, the better thing or the other, if it is still there; 0 for nothing. */
static u8 take_from(u8 enemy, u8 kind, bool better)
{
    if (better && robbed_item_left[enemy]) {
        robbed_item_left[enemy] = false;
        return enemy_loot[kind].robbed_item;
    }
    if (dropped_item_left[enemy]) {
        dropped_item_left[enemy] = false;
        return enemy_loot[kind].dropped_item;
    }
    return 0;
}

/*
 * @routine C1:E9D5 BattleStealItem
 * WHAT IT DOES: Tries to take an item from an enemy, as charming does.
 * HOW: The chance, three times as high with one accessory, against a number in hundredths. When it comes, the attack's
 * added effect decides between the two things an enemy may have on him. Each can be taken once.
 */
void BattleStealItem(const Attack *attack)
{
    enum { TIMES_FOR_THIEF = 3 };
    unsigned chance = attack->step.chance;
    bool better;
    u8 item;

    if (fighters[attack->actor].accessory == ACCESSORY_THIEF) {
        chance *= TIMES_FOR_THIEF;
    }
    if (BattleRandomBetween(100, 0) > chance) {
        theft_outcome = THEFT_MISSED;
        return;
    }
    better = BattleEffectChance(attack);
    item = is_enemy(attack->target)
               ? take_from(attack->target - FIRST_ENEMY, who_takes_part[attack->target], better) : 0;
    if (item == 0) {
        theft_outcome = THEFT_NOTHING_LEFT;
        return;
    }
    stolen_item = item;
    theft_outcome = THEFT_ITEM;
    BattleWinItem(item);
}
