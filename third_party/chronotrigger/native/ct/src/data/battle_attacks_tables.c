/* battle_attacks_tables.c: what attacks do, bound to their sections. */
#include "data/battle_attacks_tables.h"

const AttackStep *attack_steps;
const EnemyAttack *enemy_techniques;
const EnemyAttack *enemy_blows;
const AddedEffect *added_effects;
const StrikeArea *strike_areas;

void data_bind_battle_attacks(void)
{
    DATA_BIND(attack_steps, "attack_steps", ATTACK_STEPS);
    DATA_BIND(enemy_techniques, "enemy_techniques", ENEMY_TECHNIQUES);
    DATA_BIND(enemy_blows, "enemy_blows", ENEMY_BLOWS);
    DATA_BIND(added_effects, "added_effects", ADDED_EFFECTS);
    DATA_BIND(strike_areas, "strike_areas", STRIKE_AREAS);
}
