/* action_targets.c: whom a technique, attack or item strikes: from the target chosen to the full list, by the action's
   reach. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"

/* What the search came to. */
typedef enum Outcome {
    TARGETS_FOUND,
    CANNOT_BE_DONE,
    STRIKES_NOBODY                      /* a member's technique whose area holds nobody: it is still shown */
} Outcome;

u8 draw_who_stands(u8 end, u8 low)
{
    unsigned fighter;
    u8 drawn;

    for (fighter = low; fighter < end && who_stands[fighter] == WHO_NONE;) {
        fighter++;
    }
    if (fighter == end) {
        return FIGHTER_NONE;
    }
    if (battle_request.setup & SETUP_SHOW) {
        return (u8)fighter;
    }
    do {
        drawn = BattleRandomBetween(end, low);
    } while (who_stands[drawn] == WHO_NONE);
    return drawn;
}

/*
 * @routine C1:C8F7 BattleStandInForTarget
 * WHAT IT DOES: Gives the fighter who takes the place of a target that no longer stands; one who stands, or none, comes
 * back as he is.
 */
u8 BattleStandInForTarget(u8 target)
{
    if (target == FIGHTER_NONE || who_stands[target] != WHO_NONE) {
        return target;
    }
    return fighter_stand_in[target];
}

/* A state keeps him from acting as he is told. */
static bool held_by_state(const Fighter *who)
{
    return (who->states[ROW_AILMENTS] & AILMENTS_CANNOT_ACT) || (states_of(who, ROW_BARRIERS) & STATE_BERSERK);
}

static bool cannot_act(u8 fighter)
{
    const Fighter *who = &fighters[fighter];

    return (who->states[ROW_FALLEN] & STATE_FALLEN) || held_by_state(who);
}

/* The one who begins the action. An enemy who is marked for his fall may still do it. */
static bool actor_cannot_act(void)
{
    if (is_enemy(turn_actor) && enemy_falls[turn_actor - FIRST_ENEMY]) {
        return held_by_state(&fighters[turn_actor]);
    }
    return cannot_act(turn_actor);
}

/* Somebody who is to take part besides cannot. An item needs only the one who uses it. Of an enemy's two partners only
   the first one counts, which is kept as part of the balance: with the second down or held, the two others strike
   nevertheless. */
static bool partner_cannot_act(void)
{
    unsigned i;

    if (turn_kind == ACTION_ITEM) {
        return false;
    }
    if (is_enemy(turn_actor)) {
        return battle_action.partners[0] != FIGHTER_NONE && cannot_act(battle_action.partners[0]);
    }
    for (i = 0; i < COUNT(battle_action.partners); i++) {
        u8 character = technique_records[turn_action].characters[i + 1];
        u8 partner = character == CHARACTER_NONE ? FIGHTER_NONE : member_place_of[character];

        if (partner != FIGHTER_NONE && cannot_act(partner)) {
            return true;
        }
    }
    return false;
}

static void no_targets(void)
{
    memset(turn_targets.fighters, FIGHTER_NONE, sizeof turn_targets.fighters);
    turn_targets.count = 0;
}

static void strike_too(u8 fighter)
{
    turn_targets.fighters[turn_targets.count++] = fighter;
}

/* The chosen target, or the one who stands in for him, as the only one of the list. */
static bool take_chosen(void)
{
    u8 target = BattleStandInForTarget(chosen_target);

    if (target == FIGHTER_NONE) {
        return false;
    }
    strike_too(target);
    return true;
}

/* Everybody of one side who stands. */
static bool take_side(bool members)
{
    unsigned fighter = members ? 0 : FIRST_ENEMY, end = members ? MEMBERS : FIGHTERS;

    for (; fighter < end; fighter++) {
        if (who_stands[fighter] != WHO_NONE) {
            strike_too((u8)fighter);
        }
    }
    return turn_targets.count != 0;
}

/* One friend who stands, or who is down. An enemy who is kept back is not brought up. */
static bool take_friend(bool fallen)
{
    u8 target;

    if (!take_chosen()) {
        return false;
    }
    target = turn_targets.fighters[0];
    if (((fighters[target].states[ROW_FALLEN] & STATE_FALLEN) != 0) != fallen) {
        return false;
    }
    return !fallen || !is_enemy(target) || !enemy_kept_back[target - FIRST_ENEMY];
}

/* The three of the party, fallen or not. */
static bool take_whole_party(void)
{
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        if (who_takes_part[member] != WHO_NONE) {
            strike_too(member);
        }
    }
    return turn_targets.count != 0;
}

/*
 * @routine C1:C82D BattleReplaceFallenTarget
 * WHAT IT DOES: If the chosen target no longer stands, draws another: a member's action takes an enemy, an enemy's a
 * member. False if nobody stands there.
 */
static bool replace_fallen_target(void)
{
    bool wants_members = is_enemy(turn_actor);
    u8 other = chosen_target;

    if (chosen_target == FIGHTER_NONE || who_stands[chosen_target] == WHO_NONE) {
        other = wants_members ? draw_who_stands(MEMBERS, 0) : draw_who_stands(FIGHTERS, FIRST_ENEMY);
    }
    if (other == FIGHTER_NONE) {
        return false;
    }
    chosen_target = other;
    return true;
}

/* The list by the reach of an action that strikes no area. */
static bool take_by_reach(u8 reach)
{
    switch (reach) {
    case REACH_SELF:
        return take_chosen();
    case REACH_OWN_SIDE:
        return take_side(!is_enemy(turn_actor));
    case REACH_FALLEN_FRIEND:
        return take_friend(true);
    case REACH_WHOLE_PARTY:
        return take_whole_party();
    case REACH_ONE_ENEMY:
        return replace_fallen_target() && take_chosen();
    case REACH_OTHER_SIDE:
        return take_side(is_enemy(turn_actor));
    default:
        return take_friend(false);
    }
}

/* The reach of an action that strikes an area: the chosen target is struck besides. */
enum { REACH_AND_CHOSEN = 0x32 };

/* Whether the area is only laid when there is somebody to aim at. The others lie round those who act, or along a way
   that was chosen before, and strike whom they find there. */
static bool area_needs_target(u8 reach)
{
    switch (reach) {
    case 0x10:
    case 0x11:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x1B:
    case REACH_AND_CHOSEN:
        return false;
    default:
        return true;
    }
}

/* Those whom the area holds, but for enemies who have not come into the battle yet, and for those who no longer
   stand. */
static Outcome take_by_area(u8 reach, u8 area)
{
    unsigned i;
    bool chosen_too = reach == REACH_AND_CHOSEN && chosen_target != FIGHTER_NONE
                      && who_stands[chosen_target] != WHO_NONE;

    if (area_needs_target(reach) && !replace_fallen_target()) {
        return CANNOT_BE_DONE;
    }
    BattleFindInStrikeArea(area);
    for (i = 0; i < FIGHTERS && area_found[i] != FIGHTER_NONE; i++) {
        u8 fighter = area_found[i];

        if (who_stands[fighter] == WHO_NONE || (is_enemy(fighter) && enemy_kept_back[fighter - FIRST_ENEMY])) {
            continue;
        }
        strike_too(fighter);
        chosen_too = chosen_too && fighter != chosen_target;
    }
    if (chosen_too) {
        strike_too(chosen_target);
    }
    if (turn_targets.count != 0) {
        return TARGETS_FOUND;
    }
    return is_enemy(turn_actor) ? CANNOT_BE_DONE : STRIKES_NOBODY;
}

/* Makes turn_targets. */
static Outcome find_targets(void)
{
    u8 reach, area = 0;

    if (actor_cannot_act() || partner_cannot_act()) {
        return CANNOT_BE_DONE;
    }
    no_targets();
    if (turn_kind == ACTION_ITEM) {
        reach = item_uses[turn_action].reach;
    } else if (is_enemy(turn_actor)) {
        reach = enemy_techniques[turn_action].reach;
        area = enemy_techniques[turn_action].area;
    } else {
        reach = technique_records[turn_action].reach;
        area = technique_records[turn_action].area;
    }
    reach &= REACH_KIND;
    if (area != 0) {
        return take_by_area(reach, area);
    }
    return take_by_reach(reach) ? TARGETS_FOUND : CANNOT_BE_DONE;
}

/* The picture of a technique that strikes nobody, by how many take part. */
static void order_miss(void)
{
    const u8 *characters = technique_records[turn_action].characters;

    battle_action = (BattleAction){
        .actor = turn_actor,
        .kind = ACTION_TECHNIQUE,
        .number = characters[2] != CHARACTER_NONE ? TECHNIQUE_MISS_THREE
                  : characters[1] != CHARACTER_NONE ? TECHNIQUE_MISS_TWO : TECHNIQUE_MISS_ONE,
        .partners = { battle_action.partners[0], battle_action.partners[1] },
        .main_target = FIRST_ENEMY,
    };
}

/*
 * @routine C1:C1DD BattleChooseActionTargets
 * WHAT IT DOES: Makes the list of all whom an action strikes, and says so if it cannot be done.
 * HOW: It fails if the actor or a partner is down or held by a state; an enemy's second partner is not asked. Then the
 * action's reach makes the list: the one chosen, one side, a fallen friend; or those whom its area on the ground holds.
 * A member's technique whose area holds nobody is shown with a picture of its own.
 */
Flow BattleChooseActionTargets(void)
{
    enum { FINDS, MISSES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == FINDS) {
        Outcome outcome = find_targets();

        action_failed = outcome != TARGETS_FOUND;
        if (outcome != STRIKES_NOBODY) {
            return flow_done();
        }
        order_miss();
        step->at = MISSES;
    }
    if (BattleShowActionAndSettle() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}
