/* member_turn.c: a member's turn: the order given in the menu is carried out, and forgotten again. */
#include <string.h>

#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"
#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

TargetList target_alone(u8 fighter)
{
    TargetList list;

    memset(list.fighters, FIGHTER_NONE, sizeof list.fighters);
    list.fighters[0] = fighter;
    list.count = 1;
    return list;
}

/* Marks the member and the partners of his order. */
static void mark_who_takes_part(u8 member, bool marked[MEMBERS])
{
    unsigned i;

    memset(marked, 0, MEMBERS * sizeof *marked);
    marked[member] = true;
    for (i = 0; i < 2; i++) {
        u8 partner = member_orders[member].partners[i];

        if (partner < MEMBERS) {
            marked[partner] = true;
        }
    }
}

/* What the display is told of an action: who does it, what it is, and on whom of turn_targets. */
static void order_picture(u8 actor, ActionKind kind, u8 number)
{
    battle_action = (BattleAction){
        .actor = actor, .kind = kind, .number = number, .partners = { FIGHTER_NONE, FIGHTER_NONE },
    };
    chosen_targets = turn_targets;
    BattleOrderMainTarget();
    BattleOrderOtherTargets();
}

/* What is left to do when an action was shown: the first whom it was played on may answer it. */
static void end_action(void)
{
    if (is_enemy(chosen_targets.fighters[0])) {
        answers_due = true;
    }
    BattleClearShownResults();
}

/*
 * @routine C1:BF46 BattleItemEffect
 * WHAT IT DOES: Works out what a used item does: it heals, takes states away, or gives one.
 */
static void item_effect(void)
{
    u8 kind = item_uses[turn_action].kind;

    if (kind & USE_HEALS) {
        BattleItemHeal();
    } else if (kind & USE_CURES) {
        BattleItemCure();
    } else if (kind & USE_GIVES_STATE) {
        BattleItemState();
    }
}

/* The use of an item. */
static Flow use_item(u8 member)
{
    enum { START, AIMS, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();
    const MemberOrder *order = &member_orders[member];

    switch (step->at) {
    case START:
        turn_kind = ACTION_ITEM;
        turn_action = order->number - FIRST_USED_ITEM;
        turn_targets = target_alone(order->target);
        chosen_target = order->target;
        action_failed = false;
        step->at = AIMS;
        // fall through
    case AIMS:
        if (BattleChooseActionTargets() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (action_failed) {
            break;
        }
        order_picture(turn_actor, ACTION_ITEM, turn_action + FIRST_USED_ITEM);
        item_effect();
        step->at = SHOWS;
        // fall through
    case SHOWS:
        if (BattleShowActionAndSettle() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        end_action();
    }
    return flow_done();
}

/* Everybody who takes part pays his share of the magic points. */
static void pay_for_technique(const TechniqueRecord *record)
{
    unsigned part;

    for (part = 0; part < STEPS && record->characters[part] != CHARACTER_NONE; part++) {
        BattlePayMp(record->characters[part], record->costs[part]);
    }
}

/* Whether there is something to say of a theft, and what. */
static bool theft_message(u8 *message)
{
    if (theft_outcome == THEFT_NOTHING_LEFT) {
        *message = MESSAGE_NOTHING_TO_STEAL;
        return true;
    }
    if (theft_outcome == THEFT_ITEM) {
        *message = MESSAGE_ITEM;
        message_values.item = stolen_item;
        return true;
    }
    return false;
}

/* From now on the display may put into the list of items what was won, whoever of those who took part has it. */
static void show_won_items(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        if (items_won[member].item != 0) {
            item_won_waits[member] = true;
        }
    }
}

/* The use of a technique, alone or shared. When it comes to nothing the turn is over all the same. */
static Flow use_technique(u8 member)
{
    enum { START, AIMS, SHOWS, SAYS, SAID };
    struct { u8 message; } *k;
    FlowStep *step = FLOW_ENTER(k);
    const MemberOrder *order = &member_orders[member];
    const TechniqueRecord *record;

    switch (step->at) {
    case START:
        turn_kind = ACTION_TECHNIQUE;
        turn_action = order->number;
        turn_targets = target_alone(order->target);
        chosen_target = order->target;
        action_failed = false;
        step->at = AIMS;
        // fall through
    case AIMS:
        if (BattleChooseActionTargets() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (action_failed) {
            break;
        }
        record = &technique_records[turn_action];
        order_picture(member_place_of[record->characters[0]], ACTION_TECHNIQUE, turn_action);
        if (!BattleMemberTechnique()) {
            break;
        }
        pay_for_technique(record);
        step->at = SHOWS;
        // fall through
    case SHOWS:
        if (BattleShowActionAndSettle() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = theft_message(&k->message) ? SAYS : SAID;
        // fall through
    case SAYS:
    case SAID:
        if (step->at == SAYS) {
            if (BattleGfxMessage(k->message) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            show_won_items();
        }
        end_action();
    }
    BattleRestartGaugesAfterTech();
    BattleForgetOrder(member);
    return flow_done();
}

/*
 * @routine C1:B967 BattleMemberTurn
 * WHAT IT DOES: Carries out the order a member was given: attack, item or technique.
 * HOW: When he or a partner cannot act, the orders of all of them are taken back.
 */
Flow BattleMemberTurn(u8 member)
{
    enum { START, ATTACKS, USES_ITEM, USES_TECHNIQUE, ENDS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        static const u8 ways[] = {
            [ORDER_NONE] = ENDS, [ORDER_ATTACK] = ATTACKS, [ORDER_TECHNIQUE] = USES_TECHNIQUE,
            [ORDER_ITEM] = USES_ITEM,
        };
        bool marked[MEMBERS];
        unsigned i;

        turn_actor = member;
        mark_who_takes_part(member, marked);
        for (i = 0; i < MEMBERS; i++) {
            if (marked[i] && !BattleCanTakePart((u8)i)) {
                BattlePartnersActed(marked, false);
                return flow_done();
            }
        }
        if (member_orders[member].kind == ORDER_ATTACK) {
            turn_targets = target_alone(member_orders[member].target);
        }
        step->at = ways[member_orders[member].kind];
    }

    if (step->at == USES_TECHNIQUE) {
        return use_technique(member) == FLOW_WAITS ? FLOW_WAITS : flow_done();
    }
    if ((step->at == ATTACKS && BattleMemberAttack() == FLOW_WAITS)
        || (step->at == USES_ITEM && use_item(member) == FLOW_WAITS)) {
        return FLOW_WAITS;
    }
    BattleEndMemberTurn(member);
    return flow_done();
}

/*
 * @routine C1:BCE1 BattleEndMemberTurn
 * WHAT IT DOES: Ends a member's turn: his wait, changed by the states of speed, begins again, and his order is
 * forgotten.
 */
void BattleEndMemberTurn(u8 member)
{
    FighterClock *wait = &clocks[TIMER_TURN][member];

    wait->left = wait->length;
    wait->ran_out = false;
    BattleSpeedStatesOnWait(member);
    BattleForgetOrder(member);
}

/* An order is taken from a member who was bound to it. */
static void forget_kind(u8 member)
{
    member_orders[member].kind = ORDER_NONE;
    member_orders[member].partners[0] = member_orders[member].partners[1] = FIGHTER_NONE;
}

/*
 * @routine C1:BCF8 BattleForgetOrder
 * WHAT IT DOES: Clears the order that was carried out, and those of the partners bound to it. It is his turn that ends,
 * whoever did the last step.
 */
void BattleForgetOrder(u8 member)
{
    MemberOrder *order = &member_orders[member];
    unsigned i;

    for (i = 0; i < 2; i++) {
        if (order->partners[i] < MEMBERS) {
            forget_kind(order->partners[i]);
        }
    }
    forget_kind(member);
    turn_actor = member;
    order->target = 0;
    order->number = 0;
}

/*
 * @routine C1:BFAA BattleMemberAttack
 * @routine C1:BF79 BattleTechEffect
 * WHAT IT DOES: A member's plain attack: works out the damage and shows it. One who no longer stands does nothing.
 */
Flow BattleMemberAttack(void)
{
    enum { WORKS_OUT, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == WORKS_OUT) {
        turn_kind = ACTION_ATTACK;
        turn_targets = target_alone(turn_targets.fighters[0]);
        action_failed = false;
        order_picture(turn_actor, ACTION_ATTACK, 0);
        if (who_stands[turn_actor] == WHO_NONE) {
            return flow_done();
        }
        turn_action = PLAIN_TECHNIQUES + who_stands[turn_actor];
        if (!BattleMemberTechnique()) {
            return flow_done();
        }
        step->at = SHOWS;
    }
    if (BattleShowActionAndSettle() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    end_action();
    return flow_done();
}
