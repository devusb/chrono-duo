/* attack_steps.c: a member's attack or technique, step by step: up to three, one for each of those who take part. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"

static bool any_enemy_stands(void)
{
    unsigned fighter;

    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        if (who_stands[fighter] != WHO_NONE) {
            return true;
        }
    }
    return false;
}

/* Makes sure that a plain attack has a target who stands: the one chosen, the one who stands in for him, or one by
   chance. False if no enemy is left. */
static bool settle_target(void)
{
    u8 target = BattleStandInForTarget(chosen_targets.fighters[0]);

    if (!any_enemy_stands()) {
        return false;
    }
    if (target == FIGHTER_NONE || who_stands[target] == WHO_NONE) {
        target = draw_who_stands(FIGHTERS, FIRST_ENEMY);
    }
    chosen_targets = turn_targets = target_alone(target);
    BattleOrderMainTarget();
    return true;
}

/*
 * @routine C1:D74F BattleCannotUseTech
 * WHAT IT DOES: Tells whether somebody who takes part in a technique has too few magic points for it, or his techniques
 * locked.
 */
static bool cannot_use(const TechniqueRecord *technique)
{
    unsigned part;

    for (part = 0; part < STEPS; part++) {
        const Fighter *who;
        u8 member;

        if (technique->characters[part] == CHARACTER_NONE) {
            continue;
        }
        member = member_place_of[technique->characters[part]];
        if (member == FIGHTER_NONE) {
            return true;
        }
        who = &fighters[member];
        if (member_techs_locked[member] || (who->states[ROW_AILMENTS] & STATE_LOCKED)
            || BattleSaveMp(who->accessory, technique->costs[part]) > who->mp) {
            return true;
        }
    }
    return false;
}

/* The place in the party of one who takes part; FIGHTER_NONE. */
static u8 place_of_part(const TechniqueRecord *technique, unsigned part)
{
    u8 character = technique->characters[part];

    return character == CHARACTER_NONE ? FIGHTER_NONE : member_place_of[character];
}

/* A step of the technique, with what the technique says for all its steps. */
static Attack attack_of_step(const TechniqueRecord *technique, u8 part, u8 page)
{
    Attack attack = {
        .actor = place_of_part(technique, part),
        .target = FIGHTER_NONE,
        .step = attack_steps[technique->steps[part]],
        .effect = technique->effects[part],
        .part = part,
        .page = page,
    };

    attack.step.always_hits |= technique->cannot_miss;
    attack.step.strikes_every_kind |= technique->strikes_every_kind;
    attack.note = (AttackNote){
        .attacker = attack.actor,
        .kind = technique->plain ? ACTION_ATTACK : ACTION_TECHNIQUE,
        .number = technique->plain ? 0 : turn_action,
        .elements = technique->elements,
    };
    return attack;
}

/* Carries out the steps, one after the other. */
static void run_steps(const TechniqueRecord *technique)
{
    u8 part, page = 0;

    for (part = 0; part < STEPS; part++) {
        Attack attack;

        if (technique->steps[part] == STEP_NONE) {
            continue;
        }
        attack = attack_of_step(technique, part, page);
        if (attack.actor == FIGHTER_NONE) {
            break;
        }
        BattleStepKind(&attack);
        page++;
        if (technique->miss_ends && attack.misses) {
            break;
        }
    }
}

/*
 * @routine C1:D523 BattleMemberTechnique
 * WHAT IT DOES: Carries out a member's attack or technique: what each step does to each target goes into the lists of
 * results.
 * HOW: The record names the characters and up to three steps, one after the other, with the figures of each. A plain
 * attack whose target is gone takes the stand-in or another enemy; it goes on where a lock would keep back a technique.
 * At the end the steps' numbers are added up if the record asks for it. The mark of a critical blow is taken away for a
 * plain attack alone.
 */
bool BattleMemberTechnique(void)
{
    const TechniqueRecord *technique = &technique_records[turn_action];

    BattleClearResults();
    theft_outcome = THEFT_NONE;
    battle_action.second_look = false;
    if (technique->plain) {
        critical_struck = false;
    }
    if (!technique->plain && cannot_use(technique)) {
        return false;
    }
    if (technique->plain) {
        if (!settle_target()) {
            action_failed = true;
            return false;
        }
        battle_action.number = attack_steps[technique->steps[0]].strength_kind - 1;
    }
    any_enemy_falls = false;
    memset(enemy_falls, 0, sizeof enemy_falls);
    battle_action.partners[0] = place_of_part(technique, 1);
    battle_action.partners[1] = place_of_part(technique, 2);
    run_steps(technique);
    if (technique->steps_added != 0) {
        BattleAddUpResults(technique->steps_added);
    }
    return true;
}
