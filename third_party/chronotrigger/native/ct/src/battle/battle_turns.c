/* The timer of the turns: whose turn it is, his action, and how the enemies who were hit answer it. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

static bool is_show(void)
{
    return (battle_request.setup & SETUP_SHOW) != 0;
}

static bool any_member_ready(void)
{
    return member_ready[0] || member_ready[1] || member_ready[2];
}

/* An enemy may act when nothing keeps him busy: where he walks up to somebody he has to have come there. The ways of
   going about by himself keep him from nothing. */
static bool enemy_is_free(u8 fighter)
{
    u8 move = fighter_wanted_moves[fighter];

    return move == MOVE_NONE || move == MOVE_STANDS || move == MOVE_TO_DISTANCE
           || (move >= MOVE_PACE_SMALL && move <= MOVE_KEEPS_AWAY) || stands_watching[fighter];
}

/* Whether an enemy can act now: he stands, his wait is over, and his script has something for him to do. */
static bool enemy_can_act(u8 fighter)
{
    if (who_stands[fighter] == WHO_NONE || clocks[TIMER_TURN][fighter].left != 0 || !enemy_is_free(fighter)) {
        return false;
    }
    stands_watching[fighter] = false;
    return enemy_turns[fighter - FIRST_ENEMY].result == SCRIPT_HOLDS;
}

/* Whoever has the display's menu open may act as soon as his order is there. */
static void note_open_menus(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        if (member_orders[member].menu == MENU_OPEN) {
            member_ready[member] = true;
        }
    }
}

/* The first in the line of those who gave an order, who leaves it; FIGHTER_NONE. */
static u8 next_in_queue(void)
{
    u8 member = command_queue.members[0];

    if (member == FIGHTER_NONE) {
        return FIGHTER_NONE;
    }
    memmove(&command_queue.members[0], &command_queue.members[1], MEMBERS);
    command_queue.members[MEMBERS] = FIGHTER_NONE;
    command_queue.length--;
    return member;
}

/* The turn of the fighter the timer has found. *over: nobody else acts now. Otherwise a member who has given an order
   may, and *waits says that the fighter is an enemy who could not act. A member whose wait is over gets his menu,
   unless a state makes him act by himself or the battle plays by itself. */
static Flow own_turn(u8 fighter, bool *over, bool *waits)
{
    enum { LOOK, ENEMY_ACTS, BY_HIMSELF };
    struct { bool acted; } *k;
    FlowStep *step = FLOW_ENTER(k);

    *over = true;
    *waits = false;
    if (step->at == LOOK) {
        if (is_enemy(fighter)) {
            if (!enemy_can_act(fighter)) {
                *over = false;
                *waits = true;
                return flow_done();
            }
            script_enemy = fighter - FIRST_ENEMY;
            step->at = ENEMY_ACTS;
        } else {
            if (!clocks[TIMER_TURN][fighter].ran_out) {
                return flow_done();
            }
            step->at = BY_HIMSELF;
        }
    }

    if (step->at == ENEMY_ACTS) {
        if (BattleScriptRunAction() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        clock_start(TIMER_TURN, fighter);
        BattleSpeedStatesOnWait(fighter);
        return flow_done();
    }

    if (BattleActOnItsOwn(fighter, &k->acted) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    if (k->acted) {
        BattleDropOrdersWithoutPartner();
        BattleEndMemberTurn(fighter);
        return flow_done();
    }
    if (member_orders[fighter].menu == MENU_NONE) {
        if (is_show()) {
            BattleGiveAllMenus();
        } else {
            member_orders[fighter].menu = MENU_WAITS;
            BattleGfxMayChoose(fighter);
        }
    }
    *over = false;
    return flow_done();
}

/* The first in the line of those who gave an order carries it out. */
static Flow next_order(void)
{
    enum { TAKE, RUNS };
    struct { u8 member; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case TAKE:
        note_open_menus();
        if (is_show()) {
            BattleSetUpFixedOrders();
        }
        k->member = next_in_queue();
        if (k->member == FIGHTER_NONE || !member_ready[k->member] || member_orders[k->member].menu == MENU_OPEN) {
            return flow_done();
        }
        step->at = RUNS;
        // fall through
    case RUNS:
        if (BattleMemberTurn(k->member) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        member_ready[k->member] = false;
        member_orders[k->member].menu = MENU_NONE;
    }
    return flow_done();
}

/* The enemy at `fighter` was struck: the first part of his answers that holds is carried out. One who fell answers only
   when that is what his answers begin with, and stands again until it is done. */
static Flow answer_hit(u8 fighter)
{
    enum { LOOK, NEXT_PART, ANSWERS, SETTLES };
    enum { UNABLE = AILMENTS_CANNOT_ACT | STATE_LOCKED | STATE_BLIND };
    struct { u16 part, parts_end; u8 move, target; } *k;
    FlowStep *step = FLOW_ENTER(k);
    u8 enemy = fighter - FIRST_ENEMY;

    if (step->at == LOOK) {
        const EnemyScript *script;

        if (!is_enemy(fighter) || who_takes_part[fighter] == WHO_NONE) {
            return flow_done();
        }
        script = BattleScriptOf(enemy);
        if (script->answer_parts == 0) {
            return flow_done();
        }
        k->part = script->first_part + script->turn_parts;
        k->parts_end = k->part + script->answer_parts;
        if (who_stands[fighter] == WHO_NONE) {
            if (script_conditions[script_parts[k->part].first_condition].kind != CONDITION_STRUCK_DOWN) {
                return flow_done();
            }
            who_stands[fighter] = who_takes_part[fighter];
        }
        if (fighters[fighter].states[ROW_AILMENTS] & UNABLE) {
            return flow_done();
        }
        k->move = fighter_wanted_moves[fighter];
        k->target = enemy_turns[enemy].target;
        step->at = NEXT_PART;
    }

    for (;;) {
        if (step->at == NEXT_PART) {
            for (; k->part < k->parts_end; k->part++) {
                script_enemy = enemy;
                enemy_turns[enemy].target = turn_attacker;
                if (BattleScriptTryPart(k->part) == SCRIPT_HOLDS) {
                    break;
                }
                enemy_turns[enemy].target = k->target;
            }
            if (k->part == k->parts_end) {
                break;
            }
            enemy_turns[enemy].target = turn_attacker;  /* a technique always goes back to him who struck */
            step->at = ANSWERS;
        }
        if (step->at == ANSWERS) {
            if (BattleScriptRunAction() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            enemy_turns[enemy].target = k->target;
            step->at = SETTLES;
        }
        if (BattleUpdateWhoStands() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (script_result != SCRIPT_NOTHING_TO_DO) {
            break;
        }
        enemy_turns[enemy].ready = false;
        k->part++;
        step->at = NEXT_PART;
    }
    fighter_wanted_moves[fighter] = k->move;
    return flow_done();
}

/* Everybody who was hit gets the chance to answer; but nobody answers a confused enemy. */
static Flow answer_attack(void)
{
    enum { LOOK, ENEMIES_ANSWER, PARTY_ANSWERS };
    struct { u8 place; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == LOOK) {
        if (answers_due && is_enemy(turn_attacker)
            && (fighters[turn_attacker].states[ROW_AILMENTS] & STATE_CONFUSED)) {
            return flow_done();
        }
        step->at = answers_due ? ENEMIES_ANSWER : PARTY_ANSWERS;
    }
    if (step->at == PARTY_ANSWERS) {
        if (BattleAnswerAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        return flow_done();
    }
    for (; k->place < fighters_struck.count; k->place++) {
        if (answer_hit(fighters_struck.fighters[k->place]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleDropOrdersWithoutPartner();
        BattleForgetWhoStruck();
    }
    return flow_done();
}

/*
 * @routine C1:8461 BattleTimerTurn
 * WHAT IT DOES: The last timer: gives the next fighter his turn and lets those he hit answer it.
 * HOW: An enemy whose wait is over and who is not busy runs his script. A member whose wait is over gets his menu, or
 * acts by himself when a state makes him. Members who have chosen act in the order of their choices. The timer stays
 * found until no member is ready any more. Then every enemy among those who were struck has the parts of his script for
 * it tested; the first that holds is carried out. If no enemy was struck, the party's answers follow. In a battle that
 * plays by itself nobody answers.
 */
Flow BattleTimerTurn(void)
{
    enum { START, OWN_TURN, ORDER, STANDS, FALLEN, ANSWERS, FALL };
    struct { u8 fighter; bool over, waits; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        answers_due = false;
        party_may_answer = false;
        any_enemy_falls = false;
        memset(enemy_falls, 0, sizeof enemy_falls);
        k->fighter = clock_fighter(TIMER_TURN);
        step->at = OWN_TURN;
        // fall through
    case OWN_TURN:
        if (own_turn(k->fighter, &k->over, &k->waits) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ORDER;
        // fall through
    case ORDER:
        if (k->waits && !any_member_ready()) {
            step->at = FALL;            /* nothing was done; the timer looks at him again */
        } else {
            if (!k->over && next_order() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleCloseMenusOfUnable();
            if (!any_member_ready()) {
                clock_is_served(TIMER_TURN);
            }
            step->at = STANDS;
        }
        break;
    default:
        break;
    }

    if (step->at == STANDS) {
        if (BattleUpdateWhoStands() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        fighters_struck = turn_targets;
        turn_attacker = turn_actor;
        step->at = FALLEN;
    }
    if (step->at == FALLEN) {
        if (BattleClearFallenEnemies() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = is_show() ? FALL : ANSWERS;
    }
    if (step->at == ANSWERS) {
        if (answer_attack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FALL;
    }
    if (BattleShowEnemiesFall() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    answers_due = false;
    if (!party_all_down) {
        BattleScriptPrepareAll();
    }
    turn_actor = turn_attacker;
    BattleForgetWhoStruck();
    BattleTargetClearLists();
    BattleClearShownResults();
    return flow_done();
}

/*
 * @routine C1:883D BattleCloseMenusOfUnable
 * WHAT IT DOES: Goes through the party members after a turn and closes the menu of each who can no longer act.
 */
void BattleCloseMenusOfUnable(void)
{
    u8 member;

    BattleDropOrdersWithoutPartner();
    for (member = 0; member < MEMBERS; member++) {
        if (who_takes_part[member] != WHO_NONE) {
            BattleTakeMenuFromMember(member);
        }
    }
}

/*
 * @routine C1:8862 BattleForgetWhoStruck
 * WHAT IT DOES: Wipes the note of who last struck the fighter now acting, and with what.
 */
void BattleForgetWhoStruck(void)
{
    last_attack_notes[turn_actor] = (AttackNote){ 0 };
}
