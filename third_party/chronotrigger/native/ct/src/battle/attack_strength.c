/* attack_strength.c: how hard a blow is before the target's side is looked at: the strength from the attacker's
   figures; and the target's defence. */
#include "battle/battle_attacks.h"
#include "battle/battle_party.h"

/* The range of what chance adds, from the figure that the strength comes from: about three tenths of it, and 1. */
static u16 spread_from(u8 figure)
{
    return (u16)((77u * figure >> 8) + 1);
}

/* The strength by its kind, and in `range` one more than chance can add. Only magic leaves the target asleep up to the
   damage, and his wait as it is. */
static u32 strength_by_kind(const Attack *attack, u16 *range)
{
    const Fighter *actor = &fighters[attack->actor];
    u32 power = attack->step.power, lost;

    switch (attack->step.strength_kind) {
    case STRENGTH_NONE:
        /* Zero-power enemy steps still roll the power-based spread at C1:E0F5. */
        *range = spread_from(actor->now.power);
        return 0;
    case STRENGTH_FROM_POWER:
        *range = actor->now.power / 3 + 1;
        return (actor->now.power * 12u + actor->gear.weapon_power * 5u) * power / 18;
    case STRENGTH_FROM_ACCURACY:
        *range = spread_from(actor->now.accuracy);
        return (actor->now.accuracy * 8u + actor->gear.weapon_power * 8u) * power / 18;
    case STRENGTH_FROM_MAGIC:
        *range = spread_from(actor->now.magic);
        return (actor->level * 12u + actor->now.magic * 12u) * power / 15;
    case STRENGTH_FROM_ATTACK:
        *range = actor->attack / 5 + 2;
        return actor->attack * 2u * power / 18;
    case STRENGTH_FROM_FISTS:
        *range = actor->level / 3 + 1;
        return (actor->now.power * 16u + actor->level * actor->level / 5u) * power / 20;
    case STRENGTH_FROM_LOST_LIFE:
        lost = actor->hp < actor->hp_most ? (u32)(actor->hp_most - actor->hp) : 0;
        *range = (u16)(tenth_of(lost) + 1);
        return actor->now.stamina * power * lost / 140;
    default:
        *range = 1;
        return 0;
    }
}

/* What the attacker's states make of it. One who is berserk hits half as hard again, and nothing else counts. */
static u32 strength_in_state(const Fighter *actor, u32 strength)
{
    u8 raised = states_of(actor, ROW_BARRIERS);
    u8 ailments = actor->states[ROW_AILMENTS];

    if (raised & STATE_BERSERK) {
        return strength + strength / 2;
    }
    if (raised & STATE_STRONGER_HALF) {
        strength = strength / 2 * 3;
    } else if (raised & STATE_STRONGER_QUARTER) {
        strength = strength / 4 * 5;
    }
    if (ailments & STATE_POISONED) {
        strength = strength * 8 / 10;
    }
    if (ailments & STATE_SLOW) {
        strength = strength * 8 / 10;
    }
    if (ailments & STATE_CONFUSED) {
        strength /= 4;
    }
    return strength;
}

/*
 * @routine C1:E0F5 BattleAttackStrength
 * WHAT IT DOES: Works out how hard an attack is from the attacker's figures, before the target's defence, and draws
 * what is added to the damage behind it.
 * HOW: Each kind has figures of its own, times the step's power, over a divisor.
 */
u32 BattleAttackStrength(const Attack *attack, u32 *spread)
{
    u16 range;
    u32 strength;

    if (attack->step.strength_kind != STRENGTH_FROM_MAGIC) {
        BattleWakeTarget(attack->target);
    }
    strength = strength_by_kind(attack, &range);
    *spread = BattleRandomBetween(range, 0);
    return strength_in_state(&fighters[attack->actor], strength);
}

/*
 * @routine C1:E63B BattleWakeTarget
 * WHAT IT DOES: Ends the target's sleep and confusion when he is struck; if he had one of them, his wait for his turn
 * begins anew.
 */
void BattleWakeTarget(u8 target)
{
    u8 *ailments = &fighters[target].states[ROW_AILMENTS];

    if (!(*ailments & (STATE_ASLEEP | STATE_CONFUSED))) {
        return;
    }
    *ailments &= (u8)~(STATE_ASLEEP | STATE_CONFUSED);
    clock_start(TIMER_TURN, target);
    BattleSpeedStatesOnWait(target);
}

/*
 * @routine C1:E65F BattleTargetDefence
 * WHAT IT DOES: The target's defence for this attack, lowered for the states he is in.
 * HOW: The one against magic counts two and a half times. Asleep or stopped he keeps 16 twentieths; otherwise poison,
 * then blindness or confusion, then slowness leave 18 twentieths each. The attack may take a number of quarters of it.
 */
u32 BattleTargetDefence(const Attack *attack)
{
    enum { MOST_DEFENCE = 255 };
    Fighter *target = &fighters[attack->target];
    u8 ailments = target->states[ROW_AILMENTS];
    u32 defence = 0;

    if (attack->step.defence_field != FIELD_NONE) {
        defence = *fighter_field(target, attack->step.defence_field);
    }
    if (attack->step.defence_field == FIELD_MAGIC_DEFENCE) {
        defence = defence * 5 / 2;
    }
    if (ailments & (STATE_ASLEEP | STATE_STOPPED)) {
        defence = defence * 16 / 20;
    } else {
        if (ailments & STATE_POISONED) {
            defence = defence * 18 / 20;
        }
        if (ailments & (STATE_BLIND | STATE_CONFUSED)) {
            defence = defence * 18 / 20;
        }
        if (ailments & STATE_SLOW) {
            defence = defence * 18 / 20;
        }
    }
    if (attack->step.defence_quarters != 0) {
        defence = defence * attack->step.defence_quarters / 4;
    }
    return defence < MOST_DEFENCE ? defence : MOST_DEFENCE;
}
