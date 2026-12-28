/* unasked_attacks.c: blows that nobody ordered: those of berserk and confused members, and answers to an enemy's
   attack. */
#include "battle/battle_party.h"

/* One of those who stand, by chance, from `first` on and not `but`; FIGHTER_NONE when there is nobody. */
static u8 anybody(u8 first, u8 but)
{
    u8 standing[FIGHTERS];
    u8 fighter, count = 0;

    for (fighter = first; fighter < FIGHTERS; fighter++) {
        if (fighter != but && who_stands[fighter] != WHO_NONE) {
            standing[count++] = fighter;
        }
    }
    return count == 0 ? FIGHTER_NONE : standing[BattleRandomBetween(count, 0)];
}

/*
 * @routine FD:AB30 BattleActOnItsOwn
 * WHAT IT DOES: Lets a member who is berserk or confused act by himself when his turn comes: berserk he strikes an
 * enemy by chance, confused anybody but himself, friend or enemy.
 */
Flow BattleActOnItsOwn(u8 member, bool *acted)
{
    enum { LOOK, STRIKES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == LOOK) {
        const Fighter *fighter = &fighters[member];
        u8 target;

        *acted = false;
        if (states_of(fighter, ROW_BARRIERS) & STATE_BERSERK) {
            target = anybody(FIRST_ENEMY, FIGHTER_NONE);
        } else if (fighter->states[ROW_AILMENTS] & STATE_CONFUSED) {
            target = anybody(0, member);
        } else {
            return flow_done();
        }
        *acted = true;
        if (target == FIGHTER_NONE) {
            return flow_done();
        }
        turn_actor = member;
        turn_targets = target_alone(target);
        step->at = STRIKES;
    }
    if (BattleMemberAttack() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* Whether a member who was struck strikes back: he has to stand and have his senses, and what he wears makes him do it
   by its chance. */
static bool will_answer(u8 member)
{
    enum { UNABLE = AILMENTS_CANNOT_ACT | STATE_LOCKED | STATE_BLIND };
    const Fighter *fighter = &fighters[member];

    if (who_stands[member] == WHO_NONE || (fighter->states[ROW_FALLEN] & STATE_FALLEN)
        || (fighter->states[ROW_AILMENTS] & UNABLE) || fighter->gear.answer_chance == 0) {
        return false;
    }
    return BattleRandomBetween(100, 0) < fighter->gear.answer_chance;
}

/*
 * @routine FD:AC6E BattleAnswerAttack
 * WHAT IT DOES: Lets the members who were just struck strike back, if what they wear makes them, until the attacker has
 * fallen.
 */
Flow BattleAnswerAttack(void)
{
    enum { LOOK, STRIKES };
    struct { u8 place; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (!party_may_answer) {
        return flow_done();
    }
    for (; k->place < fighters_struck.count; k->place++) {
        if (step->at == LOOK) {
            u8 member = fighters_struck.fighters[k->place];

            if (!is_member(member) || !will_answer(member)) {
                continue;
            }
            turn_actor = member;
            turn_targets = target_alone(turn_attacker);
            step->at = STRIKES;
        }
        if (BattleMemberAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LOOK;
        if (fighters[turn_targets.fighters[0]].states[ROW_FALLEN] & STATE_FALLEN) {
            break;
        }
    }
    party_may_answer = false;
    return flow_done();
}
