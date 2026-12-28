/* What an enemy's technique or attack does: its record is looked up, and its step is carried out. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"

/* The one step of it, on all of turn_targets. The number of an attack is not noted: the scripts ask only for that of a
   technique. */
static void carry_out(const EnemyAttack *what, u8 kind, u8 number)
{
    Attack attack = {
        .actor = turn_actor,
        .target = FIGHTER_NONE,
        .step = what->step,
        .effect = what->effect,
        .note = {
            .attacker = turn_actor, .kind = kind, .number = number,
            .elements = what->elements, .special = what->special,
        },
    };

    BattleClearResults();
    BattleStepKind(&attack);
}

/*
 * @routine C1:D7C4 BattleEnemyTechnique
 * @routine FD:AAD2 BattleNoteEnemyTechnique
 * WHAT IT DOES: Carries out the technique an enemy has chosen: who it hits, for how much and with what added effect
 * goes into the lists of results. Whoever it strikes remembers of which kind and element it was.
 */
void BattleEnemyTechnique(void)
{
    carry_out(&enemy_techniques[turn_action], ACTION_TECHNIQUE, turn_action);
}

/*
 * @routine C1:D8D1 BattleEnemyAttack
 * @routine FD:AB01 BattleNoteEnemyAttack
 * WHAT IT DOES: Carries out an enemy's plain attack, as the techniques are carried out but from the table of plain
 * attacks.
 */
void BattleEnemyAttack(void)
{
    carry_out(&enemy_blows[turn_action], ACTION_ATTACK, 0);
}
