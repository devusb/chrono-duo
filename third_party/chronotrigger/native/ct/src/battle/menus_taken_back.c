/* menus_taken_back.c: taking the turn away from members who took part in another's technique that is off. */
#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

/*
 * @routine FD:A8A5 BattleCanTakePart
 * WHAT IT DOES: Tells whether a member can act as he is told: he has not fallen, and is not berserk, stopped, asleep or
 * confused.
 */
bool BattleCanTakePart(u8 member)
{
    const Fighter *fighter = &fighters[member];

    return !(fighter->states[ROW_FALLEN] & STATE_FALLEN) && !(states_of(fighter, ROW_BARRIERS) & STATE_BERSERK)
           && !(fighter->states[ROW_AILMENTS] & AILMENTS_CANNOT_ACT);
}

/*
 * @routine FD:A8CE BattlePartnerActed
 * WHAT IT DOES: Takes his order back from a member: an item he had picked is given back, and he waits again from the
 * full length.
 */
static void take_order_back(u8 member)
{
    MemberOrder *order = &member_orders[member];
    FighterClock *wait = &clocks[TIMER_TURN][member];

    BattleGiveBackChosenItem(member);
    order->menu = MENU_NONE;
    order->kind = ORDER_NONE;
    order->partners[0] = order->partners[1] = FIGHTER_NONE;

    member_ready[member] = false;
    wait->left = gauge_wait_shown[member] = gauge_length_shown[member] = wait->length;
    wait->runs = wait->ran_out = false;         /* until the next round looks who stands */
}

/*
 * @routine FD:A93C BattlePartnersActed
 * @routine FD:A95F BattlePartnersActedClose
 * @routine FD:A8FE BattlePartnerActedClose
 * WHAT IT DOES: Takes the order and the turn from every member who is marked.
 */
void BattlePartnersActed(const bool marked[MEMBERS], bool closes)
{
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        if (!marked[member] || (closes && !member_ready[member])) {
            continue;
        }
        take_order_back(member);
        if (closes) {
            BattleGfxMayNotChoose(member);
        }
    }
}
