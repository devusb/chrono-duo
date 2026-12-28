/* hit_chance.c: whether an attack reaches its target: accuracy against evasion, with the states of both. */
#include "battle/battle_attacks.h"

/* So many twentieths of a figure, and one. */
static u32 twentieths(u32 figure, u32 times)
{
    return figure * times / 20 + 1;
}

/*
 * @routine C1:DE87 BattleEnemyShrugsOff
 * WHAT IT DOES: Tells whether an enemy is of a kind this attack does nothing to. Members are never meant.
 */
bool BattleEnemyShrugsOff(const Attack *attack)
{
    return is_enemy(attack->target) && !attack->step.strikes_every_kind
           && (fighters[attack->target].kind_bits & attack->step.spared_kinds) != 0;
}

/*
 * @routine C1:DE9E BattleAttackerAccuracy
 * WHAT IT DOES: The attacker's accuracy, lowered for the states he is in; only the first that fits counts.
 */
static u32 accuracy_of(const Attack *attack)
{
    Fighter *actor = &fighters[attack->actor];
    u8 ailments = actor->states[ROW_AILMENTS];
    u32 accuracy = *fighter_field(actor, attack->step.accuracy_field);

    if (ailments & (STATE_CONFUSED | STATE_BLIND)) {
        return twentieths(accuracy, 5);
    }
    if (ailments & STATE_POISONED) {
        return twentieths(accuracy, 15);
    }
    return accuracy;
}

/*
 * @routine C1:DEF0 BattleTargetEvasion
 * WHAT IT DOES: The target's evasion, changed for the states he is in.
 * HOW: The state that helps him raises it to two and a half times, and then the harmful ones do not count. The
 * difference of the two levels was to be added when the attacker's is the higher one, but as it was reckoned it comes
 * to nothing; so it is not looked at, and the chances are those that the battles were balanced with.
 */
static u32 evasion_of(const Attack *attack)
{
    enum { MOST = 255 };
    Fighter *target = &fighters[attack->target];
    u8 ailments = target->states[ROW_AILMENTS];
    u32 evasion = *fighter_field(target, attack->step.evasion_field);

    if (states_of(target, ROW_HELP) & STATE_NIMBLE) {
        evasion = evasion * 5 / 2;
        return evasion < MOST ? evasion : MOST;
    }
    if (ailments & (STATE_ASLEEP | STATE_STOPPED)) {
        return twentieths(evasion, 4);
    }
    if (ailments & (STATE_CONFUSED | STATE_BLIND)) {
        return twentieths(evasion, 10);
    }
    if (ailments & STATE_SLOW) {
        evasion = twentieths(evasion, 15);
    }
    if (ailments & STATE_POISONED) {
        evasion = twentieths(evasion, 10);
    }
    return evasion;
}

/*
 * @routine C1:DC64 BattleHitRoll
 * WHAT IT DOES: Decides whether a blow hits.
 * HOW: The accuracy against the evasion in hundredths, against a number drawn from 0 to 99. An accuracy as high as the
 * evasion always hits.
 */
bool BattleHitRoll(const Attack *attack)
{
    u32 accuracy = accuracy_of(attack), evasion = evasion_of(attack);
    u32 chance = accuracy >= evasion ? 99 : accuracy * 100 / evasion;

    return chance >= BattleRandomBetween(100, 0);
}
