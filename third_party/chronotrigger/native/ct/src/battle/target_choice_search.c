/* Whom an enemy's script is about: by chance, by distance, and by how many hit points are left. */
#include "battle/battle_enemies.h"
#include "btlgfx/btlgfx.h"

/* The nearest or farthest one as seen from the enemy; FIGHTER_NONE. */
static u8 find_by_distance(PlaceQuestion question)
{
    place_asked = (PlaceAsked){
        .question = question, .asker = FIRST_ENEMY + script_enemy, .other = FIRST_ENEMY + script_enemy,
        .found = FIGHTER_NONE,
    };
    BattleGfxAskPlaces();
    return place_asked.found;
}

/*
 * @routine C1:A452 BattleTargetMemberByChance
 * WHAT IT DOES: A party member drawn by chance.
 * HOW: Draws a number below 99 and cuts it at 33 and 66, again and again until a member who stands comes out. With the
 * whole party down there is nobody.
 */
void BattleTargetMemberByChance(void)
{
    enum { DRAWS_TO = 99, DRAWS_EACH = 33 };
    u8 member;

    if (who_stands[0] == WHO_NONE && who_stands[1] == WHO_NONE && who_stands[2] == WHO_NONE) {
        return;
    }
    do {
        member = BattleRandomBetween(DRAWS_TO, 0) / DRAWS_EACH;
    } while (who_stands[member] == WHO_NONE);
    aim_at(member);
}

/*
 * @routine C1:A4AF BattleTargetNearestMember
 * WHAT IT DOES: The party member nearest to the enemy, if he still stands.
 */
void BattleTargetNearestMember(void)
{
    u8 found = find_by_distance(PLACE_NEAREST_MEMBER);

    if (found != FIGHTER_NONE && who_stands[found] != WHO_NONE) {
        aim_at(found);
    }
}

/*
 * @routine C1:A4E0 BattleTargetFarthestMember
 * WHAT IT DOES: The party member farthest from the enemy.
 */
void BattleTargetFarthestMember(void)
{
    aim_at(find_by_distance(PLACE_FARTHEST_MEMBER));
}

/*
 * @routine C1:A508 BattleTargetWeakestMember
 * WHAT IT DOES: The one of the second and third member who has fewer hit points, but not none; of two with as many the
 * second. The first member only when neither has any.
 * HOW: The first was meant to be compared too, and by a slip of the original's never is. It stays, as part of the
 * balance: many enemies look for the weakest, and whoever goes first in the party is safe from them.
 */
void BattleTargetWeakestMember(void)
{
    u8 member, weakest = 0;

    for (member = 1; member < MEMBERS; member++) {
        if (fighters[member].hp != 0 && (weakest == 0 || fighters[member].hp < fighters[weakest].hp)) {
            weakest = member;
        }
    }
    aim_at(weakest);
}

/*
 * @routine C1:AB9B BattleTargetStrongestMember
 * WHAT IT DOES: The party member with the most hit points; of two with as many the later one.
 */
void BattleTargetStrongestMember(void)
{
    u8 member, strongest = 0;

    for (member = 1; member < MEMBERS; member++) {
        if (fighters[member].hp >= fighters[strongest].hp) {
            strongest = member;
        }
    }
    aim_at(strongest);
}

/* The nearest or farthest other enemy; he himself as the answer means there is none. */
static void other_enemy_by_distance(PlaceQuestion question)
{
    u8 found = find_by_distance(question);

    if (found != FIRST_ENEMY + script_enemy) {
        aim_at(found);
    }
}

/*
 * @routine C1:A709 BattleTargetNearestOtherEnemy
 * WHAT IT DOES: The other enemy nearest to him.
 */
void BattleTargetNearestOtherEnemy(void)
{
    other_enemy_by_distance(PLACE_NEAREST_ENEMY);
}

/*
 * @routine C1:A737 BattleTargetFarthestOtherEnemy
 * WHAT IT DOES: The other enemy farthest from him.
 */
void BattleTargetFarthestOtherEnemy(void)
{
    other_enemy_by_distance(PLACE_FARTHEST_ENEMY);
}

/*
 * @routine C1:A765 BattleTargetWeakestEnemy
 * WHAT IT DOES: The enemy with the fewest hit points, but not none; he may be it himself. Of two with as many the
 * first.
 */
void BattleTargetWeakestEnemy(void)
{
    u8 fighter, weakest = FIGHTER_NONE;

    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        if (who_stands[fighter] != WHO_NONE && fighters[fighter].hp != 0
            && (weakest == FIGHTER_NONE || fighters[fighter].hp < fighters[weakest].hp)) {
            weakest = fighter;
        }
    }
    aim_at(weakest);
}

/*
 * @routine C1:ABC9 BattleTargetOtherEnemyByChance
 * WHAT IT DOES: One of the other enemies, drawn by chance. Nothing is drawn when there is only one.
 */
void BattleTargetOtherEnemyByChance(void)
{
    BattleTargetOtherEnemies();
    if (chosen_targets.count >= 2) {
        aim_at(chosen_targets.fighters[BattleRandomBetween(chosen_targets.count, 0)]);
    }
}
