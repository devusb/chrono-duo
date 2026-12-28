/* member_gauges.c: the party's waits and menus: beginning them, taking them back, and how long the next wait is. */
#include <string.h>

#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"

/*
 * @routine C1:B3F9 BattleTakeMenuFromMember
 * WHAT IT DOES: Closes the menu of a member who can no longer act as he is told, and gives back an item he chose.
 */
void BattleTakeMenuFromMember(u8 member)
{
    if (BattleCanTakePart(member) || !member_ready[member]) {
        return;
    }
    member_ready[member] = false;
    clocks[TIMER_TURN][member].runs = clocks[TIMER_TURN][member].ran_out = false;
    member_orders[member].menu = MENU_NONE;
    BattleGfxMayNotChoose(member);
    BattleGiveBackChosenItem(member);
}

/*
 * @routine C1:B70E BattleGiveAllMenus
 * WHAT IT DOES: Lets all three members act at once.
 */
void BattleGiveAllMenus(void)
{
    unsigned member;

    for (member = 0; member < MEMBERS; member++) {
        member_ready[member] = true;
        member_orders[member].menu = MENU_ANSWERED;
    }
}

/*
 * @routine C1:B725 BattleSetUpFixedOrders
 * WHAT IT DOES: Gives the members the orders of a battle that plays by itself, and puts the one who has one first in
 * the line. The gauges are full.
 */
void BattleSetUpFixedOrders(void)
{
    enum { LENGTH_SHOWN = 48 };
    unsigned member;

    memcpy(member_orders, show_orders[battle_request.fixed_orders], sizeof member_orders);
    memset(command_queue.members, FIGHTER_NONE, sizeof command_queue.members);
    command_queue.length = 0;
    for (member = 0; member < MEMBERS; member++) {
        gauge_wait_shown[member] = 0;
        gauge_length_shown[member] = LENGTH_SHOWN;
        if (member_orders[member].menu == MENU_ANSWERED) {
            command_queue.members[command_queue.length++] = (u8)member;
        }
    }
}

/*
 * @routine C1:B7F2 BattleCloseAllMenus
 * WHAT IT DOES: Closes the command windows of all members.
 */
void BattleCloseAllMenus(void)
{
    u8 member;

    for (member = 0; member < MEMBERS; member++) {
        BattleGfxMayNotChoose(member);
    }
}

/*
 * @routine C1:BD6F BattleSpeedStatesOnWait
 * WHAT IT DOES: Shortens or lengthens a fighter's wait for the next turn by the states that change speed.
 */
void BattleSpeedStatesOnWait(u8 fighter)
{
    const Fighter *who = &fighters[fighter];
    unsigned wait = clocks[TIMER_TURN][fighter].left;

    if (states_of(who, ROW_HELP) & STATE_HASTE) {
        wait /= 2;
    }
    if (who->states[ROW_AILMENTS] & STATE_SLOW) {
        wait *= 2;
    }
    if (wait > LONGEST_WAIT) {
        wait = LONGEST_WAIT;
    } else if (wait == 0) {
        wait = 1;
    }
    clocks[TIMER_TURN][fighter].left = (u8)wait;
    if (is_member(fighter)) {
        gauge_wait_shown[fighter] = gauge_length_shown[fighter] = (u8)wait;
    }
}

/* A member's next wait after a technique: the usual one, and some tenths of it more. */
static void wait_after_technique(u8 member, u8 tenths_more)
{
    FighterClock *wait = &clocks[TIMER_TURN][member];
    unsigned longer;

    wait->left = wait->length;
    wait->ran_out = false;
    BattleSpeedStatesOnWait(member);
    longer = wait->left + wait->left * tenths_more / 10;
    wait->left = longer < LONGEST_WAIT ? (u8)longer : LONGEST_WAIT;
    gauge_wait_shown[member] = gauge_length_shown[member] = wait->left;
}

/*
 * @routine C1:BDB3 BattleRestartGaugesAfterTech
 * WHAT IT DOES: Ends the turn of everybody who took part in a technique: their menus are shut, and they wait anew, the
 * second and the third as many tenths longer as the technique says for their parts in it.
 * HOW: The table has a number for the first one too, and it is passed over: he waits no longer than usual, also after a
 * technique that he does alone. That is the pace the game was made with.
 */
void BattleRestartGaugesAfterTech(void)
{
    const TechniqueRecord *record = &technique_records[turn_action];
    unsigned part;

    for (part = 0; part < STEPS && record->characters[part] != CHARACTER_NONE; part++) {
        u8 member = member_place_of[record->characters[part]];

        member_ready[member] = false;
        member_orders[member].menu = MENU_NONE;
        wait_after_technique(member, part == 0 ? 0 : record->waits[part]);
    }
}
