/* Whom an enemy's script is about: the plain lists and the single, fixed fighters. */
#include "battle/battle_enemies.h"

/* Those from `first` up to `end` who stand, without `but`. */
static void add_standing(u8 first, u8 end, u8 but)
{
    u8 fighter;

    for (fighter = first; fighter < end; fighter++) {
        if (fighter != but && who_stands[fighter] != WHO_NONE) {
            add_target(fighter);
        }
    }
}

/*
 * @routine C1:A3F6 BattleTargetNobody
 * WHAT IT DOES: Leaves the list as it is, which is empty.
 */
void BattleTargetNobody(void)
{
}

/*
 * @routine C1:A3F7 BattleTargetWholeParty
 * WHAT IT DOES: Every party member who stands.
 */
void BattleTargetWholeParty(void)
{
    add_standing(0, MEMBERS, FIGHTER_NONE);
}

/*
 * @routine C1:A42E BattleTargetSelf
 * WHAT IT DOES: The enemy himself.
 */
void BattleTargetSelf(void)
{
    aim_at(FIRST_ENEMY + script_enemy);
}

/*
 * @routine C1:A43D BattleTargetLastAttacker
 * WHAT IT DOES: The one who struck this enemy last; the first member as long as nobody has.
 */
void BattleTargetLastAttacker(void)
{
    aim_at(last_attack_notes[FIRST_ENEMY + script_enemy].attacker);
}

/*
 * @routine C1:A6C3 BattleTargetOtherEnemies
 * WHAT IT DOES: All enemies who stand but himself.
 */
void BattleTargetOtherEnemies(void)
{
    add_standing(FIRST_ENEMY, FIGHTERS, FIRST_ENEMY + script_enemy);
}

/*
 * @routine C1:A6ED BattleTargetAllEnemies
 * WHAT IT DOES: All enemies who stand, he himself too.
 */
void BattleTargetAllEnemies(void)
{
    add_standing(FIRST_ENEMY, FIGHTERS, FIGHTER_NONE);
}

/*
 * @routine C1:AAAB BattleTargetEnemyPlace1
 * @routine C1:AAB6 BattleTargetEnemyPlace2
 * @routine C1:AAC1 BattleTargetEnemyPlace3
 * @routine C1:AACC BattleTargetEnemyPlace4
 * @routine C1:AAD7 BattleTargetEnemyPlace5
 * @routine C1:AAE2 BattleTargetEnemyPlace6
 * @routine C1:AAED BattleTargetEnemyPlace7
 * @routine C1:AAF8 BattleTargetEnemyPlace8
 * WHAT IT DOES: The enemy in a certain place, whether he stands or not.
 */
void BattleTargetEnemyPlace(u8 enemy)
{
    aim_at(FIRST_ENEMY + enemy);
}
