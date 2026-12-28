/* battle_enemies_tables.c: the kinds of enemies, bound to their sections. */
#include "data/battle_enemies_tables.h"

const EnemyRecord *enemy_records;
const EnemyLoot *enemy_loot;
const EnemyScript *enemy_scripts;
const ScriptPart *script_parts;
const ScriptCondition *script_conditions;
const ScriptAction *script_actions;

void data_bind_battle_enemies(void)
{
    DATA_BIND(enemy_records, "enemy_records", ENEMY_KINDS);
    DATA_BIND(enemy_loot, "enemy_loot", ENEMY_KINDS);
    DATA_BIND(enemy_scripts, "enemy_scripts", ENEMY_SCRIPTS);
    DATA_BIND(script_parts, "script_parts", 0);
    DATA_BIND(script_conditions, "script_conditions", 0);
    DATA_BIND(script_actions, "script_actions", 0);
}
