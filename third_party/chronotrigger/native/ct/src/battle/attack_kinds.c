/* attack_kinds.c: what a step of an attack can do: heal, take states away, give one, strike, drain, steal and so on.
   Each goes through the targets from the last to the first and enters the outcome for each. */
#include "battle/battle_attacks.h"

/* On to the next target; `left` counts those still to come. False when all are done. */
static bool next_target(Attack *attack, u8 *left)
{
    if (*left == 0) {
        return false;
    }
    attack->target = turn_targets.fighters[--*left];
    return true;
}

/*
 * @routine C1:D508 BattleNoteLastAttack
 * WHAT IT DOES: Notes for the target what was done to him and by whom, so that his script can ask for it.
 */
static void note_last_attack(const Attack *attack)
{
    last_attack_notes[attack->target] = attack->note;
}

/* Points back to the target, by the step's figures and the attacker's magic. */
static void heal_target(const Attack *attack)
{
    BattleGiveBackPoints(attack, attack->step.heals, fighters[attack->actor].now.magic, attack->step.strength);
}

/*
 * @routine C1:D221 BattleKindHeal
 * WHAT IT DOES: Gives points back to each target.
 */
static void kind_heal(Attack *attack)
{
    u8 left = turn_targets.count;

    while (next_target(attack, &left)) {
        heal_target(attack);
        note_last_attack(attack);
    }
    attack->misses = false;
}

/*
 * @routine C1:D23E BattleKindCure
 * WHAT IT DOES: Takes harmful states away, and gives points back if the step says so.
 */
static void kind_cure(Attack *attack)
{
    u8 left = turn_targets.count;

    while (next_target(attack, &left)) {
        BattleClearStates(attack->target, attack->step.lifts_fallen);
        if (attack->step.cures_and_heals) {
            heal_target(attack);
        }
        note_last_attack(attack);
    }
    attack->misses = false;
}

/* Whether a step that gives a state fails by chance: the attacker's magic over one number of the step, and another. */
static bool state_fails(const Attack *attack)
{
    const AttackStep *step = &attack->step;
    unsigned chance = step->chance;

    if (step->always_hits) {
        return false;
    }
    if (step->magic_divisor != 0) {
        chance += fighters[attack->actor].now.magic / step->magic_divisor;
    }
    return BattleRandomBetween(100, 0) > chance;
}

/*
 * @routine C1:D267 BattleKindGiveState
 * WHAT IT DOES: Gives each target a state, by chance.
 * HOW: Only a draw that fails is a miss. Nothing is shown over one who is guarded against the state: that is kept, for
 * a miss would also take back what other steps do to him.
 */
static void kind_give_state(Attack *attack)
{
    u8 left = turn_targets.count;

    while (next_target(attack, &left)) {
        attack->misses = false;
        if (state_fails(attack)) {
            BattleEnterMiss(attack, false);
        } else {
            BattleGiveState(attack->target, attack->step.state_row, attack->step.state_bits);
        }
        note_last_attack(attack);
    }
}

/* The strike at one target, until it is known to miss or has done its damage. */
static void strike(Attack *attack)
{
    u32 strength, spread;

    attack->misses = false;
    if (BattleEnemyShrugsOff(attack)) {
        BattleEnterMiss(attack, true);
        return;
    }
    if (!attack->step.always_hits && !BattleHitRoll(attack)) {
        BattleEnterMiss(attack, false);
        return;
    }
    strength = BattleAttackStrength(attack, &spread);
    BattleDamageTarget(attack, strength, spread, BattleTargetDefence(attack));
    BattleWeaponState(attack);
}

/*
 * @routine C1:D2DE BattleKindStrike
 * WHAT IT DOES: Strikes each target for damage.
 * HOW: The step can skip the look whether this kind of enemy shrugs it off, and the draw whether it hits; and a state
 * can come with it.
 */
static void kind_strike(Attack *attack)
{
    u8 left = turn_targets.count;

    while (next_target(attack, &left)) {
        strike(attack);
        note_last_attack(attack);
    }
}

/*
 * @routine C1:D371 BattleKindDrain
 * WHAT IT DOES: Takes hit points, magic points or both from each target for the attacker; what comes second has the
 * next page.
 */
static void kind_drain(Attack *attack)
{
    u8 left = turn_targets.count;

    while (next_target(attack, &left)) {
        u8 page = attack->page;

        if (attack->step.heals & HEALS_HP) {
            BattleDrain(attack, false, page++);
        }
        if (attack->step.heals & HEALS_MP) {
            BattleDrain(attack, true, page);
        }
        note_last_attack(attack);
    }
    attack->misses = false;
}

/*
 * @routine C1:D3BF BattleKindSteal
 * WHAT IT DOES: Tries to take an item from the target, the last of them. A theft that fails is shown as a miss; that
 * there was nothing left is said in a message.
 */
static void kind_steal(Attack *attack)
{
    u8 left = turn_targets.count;

    if (next_target(attack, &left)) {
        BattleStealItem(attack);
        if (theft_outcome == THEFT_MISSED) {
            BattleEnterMiss(attack, false);
        }
        note_last_attack(attack);
    }
    attack->misses = false;
}

/*
 * @routine C1:D3F4 BattleKindHealForLife
 * WHAT IT DOES: Gives points back to each target, and costs the attacker all the hit points he has.
 */
static void kind_heal_for_life(Attack *attack)
{
    u16 life = fighters[attack->actor].hp;

    kind_heal(attack);
    BattleEnterResult(attack->part, attack->actor, life, false);
    BattleShowPoints(attack->page, attack->actor, life, POINTS_HP_LOSS);
}

/*
 * @routine C1:D431 BattleKindStrikeAgain
 * WHAT IT DOES: Strikes all targets again and again, as many times as the step says.
 * HOW: Each round has a page of its own in the list shown. Behind one that hit, the next ones cannot miss; but from
 * then on they no longer go past the target's barriers, nor strike those whom the attack is not for, although the step
 * may say so: that is how these techniques have always reckoned. At the end the whole damage is entered for the last
 * target.
 */
static void kind_strike_again(Attack *attack)
{
    AttackStep *step = &attack->step;
    unsigned round;

    attack->whole = 0;
    attack->misses = true;
    for (round = 0; round < step->times; round++, attack->page++) {
        if (!attack->misses) {
            step->always_hits = true;
            step->past_shield = step->past_barrier = step->strikes_every_kind = false;
        }
        kind_strike(attack);
    }
    BattleEnterResult(attack->part, attack->target, (s32)attack->whole, false);
}

void BattleStepKind(Attack *attack)
{
    static void (*const kinds[STEP_KINDS])(Attack *attack) = {
        [STEP_HEAL] = kind_heal, [STEP_CURE] = kind_cure, [STEP_GIVE_STATE] = kind_give_state,
        [STEP_STRIKE] = kind_strike, [STEP_DRAIN] = kind_drain, [STEP_STEAL] = kind_steal,
        [STEP_HEAL_FOR_LIFE] = kind_heal_for_life, [STEP_STRIKE_AGAIN] = kind_strike_again,
    };

    if (turn_targets.count != 0) {
        kinds[attack->step.kind](attack);
    }
}

/* What an item does goes by the same routines; nobody is noted as the one who did it. */
static Attack attack_of_item(void)
{
    return (Attack){ .actor = turn_actor };
}

/* Points back to the target, by the item's figures. */
static void heal_by_item(const Attack *attack, const ItemUse *item)
{
    BattleGiveBackPoints(attack, item->heals, item->strength, item->amount);
}

/*
 * @routine C1:D490 BattleItemHeal
 * WHAT IT DOES: An item that gives points back to each target.
 */
void BattleItemHeal(void)
{
    Attack attack = attack_of_item();
    u8 left = turn_targets.count;

    while (next_target(&attack, &left)) {
        heal_by_item(&attack, &item_uses[turn_action]);
        note_last_attack(&attack);
    }
}

/*
 * @routine C1:D4AD BattleItemCure
 * WHAT IT DOES: An item that takes harmful states away, and gives points back if its record says so.
 */
void BattleItemCure(void)
{
    const ItemUse *item = &item_uses[turn_action];
    Attack attack = attack_of_item();
    u8 left = turn_targets.count;

    while (next_target(&attack, &left)) {
        BattleClearStates(attack.target, item->lifts_fallen);
        if (item->cures_and_heals) {
            heal_by_item(&attack, item);
        }
        note_last_attack(&attack);
    }
}

/*
 * @routine C1:D4D6 BattleItemState
 * WHAT IT DOES: An item that gives each target a state. There is no draw.
 */
void BattleItemState(void)
{
    const ItemUse *item = &item_uses[turn_action];
    Attack attack = attack_of_item();
    u8 left = turn_targets.count;

    while (next_target(&attack, &left)) {
        BattleGiveState(attack.target, item->state_row, item->state_bits);
        note_last_attack(&attack);
    }
}
