/* attack_effects.c: the effects that an attack or a weapon adds to its damage. */
#include "battle/battle_attacks.h"

/* A draw in hundredths that an effect works by; it works at its own number too. */
static bool works_by_chance(const AddedEffect *effect)
{
    return BattleRandomBetween(100, 0) <= effect->chance;
}

/*
 * @routine C1:ED89 BattleEffectCritical
 * WHAT IT DOES: Makes a blow a critical one, by the attacker's chance: the damage is multiplied, and the display told.
 */
static void critical(Attack *attack, const AddedEffect *effect)
{
    if (BattleRandomBetweenAside(100, 0) <= fighters[attack->actor].gear.critical_chance) {
        attack->points *= effect->times;
        battle_action.critical = critical_struck = true;
    }
}

/*
 * @routine C1:EDFD BattleEffectForTheFallen
 * WHAT IT DOES: Multiplies the damage by one more than the number of members who are missing or have fallen.
 */
static void for_the_fallen(Attack *attack)
{
    unsigned member, times = 1;

    for (member = 0; member < MEMBERS; member++) {
        times += who_stands[member] == WHO_NONE;
    }
    attack->points *= times;
}

/*
 * @routine C1:EE27 BattleEffectByClock
 * WHAT IT DOES: Makes the damage anything from a tenth of itself to three times as much, by the last figure of the
 * seconds of the playing time.
 * HOW: At 3 to 6 it stays as it is. For 5 and 6 something seems to have been meant that adds to it, but it never added
 * anything; that is kept as part of the balance.
 */
static void by_clock(Attack *attack)
{
    u32 points = attack->points;

    switch (game.time.seconds % 10) {
    case 0:
        attack->points = tenth_of(points);
        break;
    case 1:
    case 2:
        attack->points = points / 2;
        break;
    case 7:
    case 8:
        attack->points = points * 2;
        break;
    case 9:
        attack->points = points * 3;
        break;
    default:
        break;                          /* 3 to 6: as it is */
    }
}

/*
 * @routine C1:EE9F BattleEffectRandomState
 * WHAT IT DOES: Gives the target one of four states: confusion, stopped, asleep or poisoned.
 * HOW: By a number from 0 to 100. The last one is taken for the states themselves: poison, slowness and confusion at
 * once. That is kept as part of the balance.
 */
static void random_state(const Attack *attack)
{
    enum { LAST = 100 };
    u8 drawn = BattleRandomBetween(LAST + 1, 0);
    u8 state = STATE_POISONED;

    if (drawn < 40) {
        state = STATE_CONFUSED;
    } else if (drawn < 65) {
        state = STATE_STOPPED;
    } else if (drawn < 90) {
        state = STATE_ASLEEP;
    } else if (drawn == LAST) {
        state = STATE_POISONED | STATE_SLOW | STATE_CONFUSED;
    }
    BattleGiveState(attack->target, ROW_AILMENTS, state);
}

/*
 * @routine C1:EED0 BattleEffectStateForKind
 * @routine C1:EEF7 BattleEffectState
 * WHAT IT DOES: Gives the target a state, by chance; in the first form only enemies of a kind.
 */
static void give_state(const Attack *attack, const AddedEffect *effect, bool to_all)
{
    if (works_by_chance(effect) && (to_all || (fighters[attack->target].enemy_kind & effect->kinds))) {
        BattleGiveState(attack->target, ROW_AILMENTS, effect->bits);
    }
}

/*
 * @routine C1:EF39 BattleEffectElement
 * WHAT IT DOES: Changes the damage by what the target is to the attack's element.
 * HOW: The first of the elements picks one of the target's four figures: 4 times the damage is divided by it. A mark at
 * the figure says that the element does him good; the damage then becomes a gain. With the other mark the figure counts
 * 2 less, as a byte: from 0 it goes to 254, and then next to nothing is left of the damage, which guards some enemies.
 */
static void by_element(Attack *attack)
{
    enum { COUNTS_LESS = 2 };
    const u8 *figures = fighters[attack->target].elements;
    unsigned element;

    for (element = 0; element < ELEMENTS; element++) {
        if (attack->note.elements & (0x80 >> element)) {
            u8 figure = figures[element] & ELEMENT_FIGURE;

            if (figures[element] & ELEMENT_DOES_GOOD) {
                attack->does_good = true;
            }
            if (figures[element] & ELEMENT_WEAKER) {
                figure -= COUNTS_LESS;
            }
            attack->points = figure == 0 ? 0 : attack->points * ELEMENT_USUAL / figure;
            return;
        }
    }
}

/*
 * @routine C1:F10D BattleEffectNoHitPoints
 * WHAT IT DOES: Takes all hit points of the target at once. An enemy is marked as struck down.
 */
static void fell_target(const Attack *attack)
{
    fighters[attack->target].hp = 0;
    if (is_enemy(attack->target)) {
        any_enemy_falls = true;
        enemy_falls[attack->target - FIRST_ENEMY] = true;
    }
}

/* Takes one to whom the attack did nothing off those it is shown on. The first who is left becomes the main target; if
   there is nobody, the display plays its other pictures. */
static void take_off_the_picture(u8 fighter)
{
    u8 other;

    battle_action.other_targets[fighter] = false;
    if (battle_action.main_target != fighter) {
        return;
    }
    battle_action.main_target = FIGHTER_NONE;
    for (other = 0; other < FIGHTERS; other++) {
        if (battle_action.other_targets[other]) {
            battle_action.other_targets[other] = false;
            battle_action.main_target = other;
            return;
        }
    }
    battle_action.second_look = true;
}

/*
 * @routine C1:F132 BattleEffectFell
 * WHAT IT DOES: Fells the target at once, by chance, if he can be felled so. Otherwise there is no damage at all.
 */
static void fell_by_chance(Attack *attack, const AddedEffect *effect)
{
    Fighter *target = &fighters[attack->target];

    if (!(target->kind_bits & KIND_HARD_TO_FELL) && works_by_chance(effect)) {
        target->hp = 0;
        return;
    }
    attack->points = 0;
    take_off_the_picture(attack->target);
}

/*
 * @routine C1:EB1C BattleRunEffect
 * @routine C1:EDB9 BattleEffectNone
 * @routine C1:EDBA BattleEffectScale
 * @routine C1:EDDA BattleEffectAgainstKind
 * @routine C1:EF14 BattleEffectAllButOne
 * @routine C1:EFBC BattleEffectScaleAndElement
 * @routine C1:F095 BattleEffectHalveLife
 * @routine C1:F0BD BattleEffectClearBits
 * @routine C1:F0D9 BattleEffectLastFigure
 * @routine C1:F1C7 BattleEffectStrongerCritical
 * WHAT IT DOES: Runs one added effect, by its kind.
 */
static void run_effect(Attack *attack, u8 number)
{
    const AddedEffect *effect = &added_effects[number];
    Fighter *actor = &fighters[attack->actor], *target = &fighters[attack->target];

    switch (effect->kind) {
    case EFFECT_CRITICAL:
        critical(attack, effect);
        break;
    case EFFECT_AGAINST_KIND:
        if (!(target->enemy_kind & effect->kinds)) {
            break;
        }
        // fall through
    case EFFECT_SCALE:
        attack->points = attack->points * effect->times / effect->over;
        break;
    case EFFECT_FOR_THE_FALLEN:
        for_the_fallen(attack);
        break;
    case EFFECT_BY_CLOCK:
        by_clock(attack);
        break;
    case EFFECT_RANDOM_STATE:
        random_state(attack);
        break;
    case EFFECT_STATE_FOR_KIND:
        give_state(attack, effect, false);
        break;
    case EFFECT_STATE:
        give_state(attack, effect, true);
        break;
    case EFFECT_ALL_BUT_ONE:
        if (works_by_chance(effect)) {
            attack->points = target->hp == 0 ? 0 : target->hp - 1;
            barriers_passed = true;
        }
        break;
    case EFFECT_SCALE_AND_ELEMENT:
        attack->points = attack->points * effect->times / effect->over;
        // fall through
    case EFFECT_ELEMENT:
        by_element(attack);
        break;
    case EFFECT_HALVE_LIFE:
        if (!(target->kind_bits & KIND_HARD_TO_FELL) && works_by_chance(effect)) {
            attack->points = target->hp / 2;    /* a barrier still lessens it */
        }
        break;
    case EFFECT_CLEAR_BITS:
        *fighter_field(target, effect->field) &= (u8)~effect->bits;
        break;
    case EFFECT_LAST_FIGURE:
        attack->points = attack->points * (actor->hp % 10) / effect->over;
        break;
    case EFFECT_FELLS_ATTACKER:
        actor->hp = 0;
        break;
    case EFFECT_FELLS_TARGET:
        fell_target(attack);
        break;
    case EFFECT_FELL:
        fell_by_chance(attack, effect);
        break;
    case EFFECT_CRITICAL_DOUBLED:
        if (critical_struck) {
            attack->points *= 2;
        }
        break;
    case EFFECT_CRITICAL_MOST:
        if (critical_struck) {
            attack->points = MOST_DAMAGE;
        }
        break;
    default:
        break;                          /* EFFECT_NONE; EFFECT_BETTER_LOOT is asked for by the theft */
    }
}

/*
 * @routine C1:EA6F BattleAddedEffects
 * WHAT IT DOES: Lets the attack's added effect act on the damage, and then the one of the attacker's weapon if the
 * attack uses it.
 */
void BattleAddedEffects(Attack *attack)
{
    run_effect(attack, attack->effect);
    if (attack->step.weapon_effect_too) {
        run_effect(attack, fighters[attack->actor].gear.weapon_effect);
    }
}

/*
 * @routine C1:EFC3 BattleEffectChance
 * WHAT IT DOES: Decides by the effect's chance whether a theft goes for the better thing. Unlike the other effects it
 * does not work at the very number of the chance.
 */
bool BattleEffectChance(const Attack *attack)
{
    const AddedEffect *effect = &added_effects[attack->effect];

    return effect->kind == EFFECT_BETTER_LOOT && BattleRandomBetween(100, 0) < effect->chance;
}
