/* order_screen.c: the screen for the party's order: taking a member and putting the member in another place. The screen
   for the exchange of members has the same steps but the first (exchange_screen.c). */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

u8 order_places[MARCHERS];
u8 movable_active, movable_reserve;
u8 order_place, order_first = NO_PLACE, order_second = NO_PLACE;
u8 order_list_scroll, order_cursor;

/*
 * @routine C2:C6E7 MenuOrderForget
 * WHAT IT DOES: Forgets which member was taken, puts the second hand away, and lets the figures stand.
 */
static void MenuOrderForget(void)
{
    order_first = NO_PLACE;
    order_second = NO_PLACE;
    MenuTasksStop(SLOT_BIT(SLOT_SECOND_HAND));
    for (unsigned slot = 0; slot < CHARACTERS; slot++) {
        menu_figures[slot].movement = 0;
    }
}

/*
 * @routine C2:C649 MenuOrderFindPlace
 * @routine C2:C648 MenuOrderNextPlace
 * WHAT IT DOES: Puts the hand on the first member, from a place on, who can be moved, and goes on a step. Nobody is
 * taken yet.
 * HOW: Where nobody can be moved from there on it looks from the first place again; where nobody can be moved at all
 * the hand stays at that one. The places are looked at as far as they are in sight.
 */
void MenuOrderFindPlace(u8 place)
{
    enum { IN_SIGHT = 7 };

    menu_cursor = 0;
    for (unsigned n = 0; n < IN_SIGHT; n++) {
        u8 at = (u8)((place + n) % IN_SIGHT);
        u8 of = order_places[at < PARTY ? at : at + order_list_scroll];

        if ((of & (ORDER_EMPTY | ORDER_FIXED)) == 0) {
            menu_cursor = at;
            break;
        }
    }
    order_first = NO_PLACE;
    order_second = NO_PLACE;
    menu_step++;
}

/*
 * @routine C2:C627 MenuOrderStart
 * WHAT IT DOES: Step 0 of the screen for the party's order. With fewer than two members who can change places it goes
 * back to the first screen.
 */
Flow MenuOrderStart(void)
{
    if (movable_active + movable_reserve < 2) {
        menu_screen = SCREEN_MAIN;
        menu_step = 1;
        MenuSoundOne();
        return FLOW_DONE;
    }
    MenuOrderFindPlace(order_cursor);
    MenuCursorSound();
    MenuOrderOpen();
    return FLOW_DONE;
}

/*
 * @routine C2:C674 MenuOrderTake
 * WHAT IT DOES: Takes the member under the hand, to be put in another place. A second hand stays there.
 * HOW: The window of one who waits is kept below the page that is seen, as the list may take its row out of sight
 * before it is put anywhere.
 */
void MenuOrderTake(void)
{
    enum { WAITING_COLUMN = 0x13, KEPT_COLUMN = 2, KEPT_ROW = 32, FIRST_ROW = 2, WIDTH = 10 };

    MenuCursorSound();
    second_hand_list_scroll = order_list_scroll;
    menu_cursor = order_cursor;
    second_hand_row = order_cursor;
    if (order_cursor >= PARTY) {
        int row = FIRST_ROW + (order_cursor - PARTY) * MEMBER_ROWS;

        MenuCopy(menu_at(LAYER_1, KEPT_COLUMN, KEPT_ROW), menu_at(LAYER_1, WAITING_COLUMN, row), WIDTH, MEMBER_ROWS);
    }
    order_first = order_place;
    menu_step++;
    MenuStartOrderHand();
}

/*
 * @routine C2:C65D MenuOrderTakeStep
 * @routine C2:C6B3 MenuOrderLeave
 * WHAT IT DOES: Step 1 of the screen for the party's order: choosing the member to move, or going back to the first
 * screen.
 */
Flow MenuOrderTakeStep(void)
{
    enum { ASK, MOVE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ASK:
        MenuReadButtons();
        if ((menu_buttons & MENU_CONFIRM) != 0) {
            MenuOrderTake();
            break;
        }
        if ((menu_buttons & MENU_CANCEL) != 0) {
            MenuOrderForget();
            MenuBackToMain();
            break;
        }
        step->at = MOVE;
        /* fall through */
    case MOVE:
        if (MenuOrderMoveHand() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C2:C6B9 MenuOrderPutStep
 * WHAT IT DOES: Step 2 of the screen for the party's order and of the exchange of members: choosing where the member
 * who was taken goes.
 * HOW: Confirming exchanges the two, unless the member there has to stay; cancelling gives up. Both lead back to the
 * choice of a member.
 */
Flow MenuOrderPutStep(void)
{
    enum { ASK, MOVE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ASK:
        MenuReadButtons();
        if ((menu_buttons & (MENU_CONFIRM | MENU_CANCEL)) != 0) {
            if ((menu_buttons & MENU_CONFIRM) != 0 && (order_place & ORDER_FIXED) == 0) {
                order_second = order_place;
                MenuOrderExchange();
            }
            MenuCursorSound();
            menu_cursor = order_cursor;
            menu_step--;
            MenuOrderForget();
            break;
        }
        step->at = MOVE;
        /* fall through */
    case MOVE:
        if (MenuOrderMoveHand() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
