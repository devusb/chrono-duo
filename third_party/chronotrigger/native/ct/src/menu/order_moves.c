/* order_moves.c: moving about in the party's order: the exchange of two members, the hand among the active ones and
   those who wait, and the gliding of the list of those. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

enum { ROWS_IN_SIGHT = 4 };             /* of those who wait */
/* What a figure does: it stands, walks under the hand, or waits with its arms up when it was taken. */
enum { FIGURE_STANDS = 0, FIGURE_UNDER_HAND = 1, FIGURE_TAKEN = 0x0B };
/* The windows' columns on the page, and their rows. */
enum { COLUMN_ACTIVE = 0x03, COLUMN_WAITING = 0x13, COLUMN_ALONE = 0x09, FIRST_ROW = 2, NAME_WIDTH = 10 };
/* Which of menu_lines cuts the picture at the windows' upper and lower edge while the list glides. */
enum { LINES_WHILE_GLIDING = 2 };

/* ---- the exchange ---- */

/*
 * @routine C2:C784 MenuOrderPanelPlace
 * WHAT IT DOES: Says where on the page the name and the points of a place are.
 */
static MenuPlace MenuOrderPanelPlace(u8 place)
{
    bool waits = place >= PARTY;
    int row = FIRST_ROW + (waits ? place - PARTY : place) * MEMBER_ROWS;

    return menu_at(LAYER_1, active_members_only ? COLUMN_ALONE : waits ? COLUMN_WAITING : COLUMN_ACTIVE, row);
}

/*
 * @routine C2:C70C MenuOrderExchange
 * WHAT IT DOES: Exchanges the member who was taken with the one under the hand, in the marching order and on the
 * screen. When the first one's row has glided out of sight, the copy that was kept of its window goes to the second's
 * place.
 */
void MenuOrderExchange(void)
{
    enum { KEPT_COLUMN = 2, KEPT_ROW = 32, WINDOW_ROWS = 5 };
    u8 first = game.march[order_first];
    int row = second_hand_row;
    bool in_sight = true;
    MenuPlace from;

    game.march[order_first] = game.march[order_second];
    game.march[order_second] = first;
    MenuListMembers();
    if (row >= PARTY) {
        row += second_hand_list_scroll - order_list_scroll;
        in_sight = row >= PARTY && row < PARTY + ROWS_IN_SIGHT;
    }
    from = in_sight ? MenuOrderPanelPlace((u8)row) : menu_at(LAYER_1, KEPT_COLUMN, KEPT_ROW);
    MenuSwap(from, MenuOrderPanelPlace(order_cursor), NAME_WIDTH, WINDOW_ROWS);
    MenuShow(SHOW_LAYER_1_TEXT);
    MenuOrderList();
    MenuOrderPlaceFigures();
}

/* ---- the figures ---- */

/*
 * @routine C2:C997 MenuOrderShowFigure
 * WHAT IT DOES: Says what the figure of a place in the marching order does.
 */
static void MenuOrderShowFigure(u8 place, u8 movement)
{
    if (place < MARCHERS && member_there(place)) {
        menu_figures[game.march[place] % CHARACTERS].movement = movement;
    }
}

/*
 * @routine C2:C973 MenuOrderShowFigures
 * WHAT IT DOES: Shows with the figures who is under the hand and who was taken.
 */
static void MenuOrderShowFigures(void)
{
    for (u8 place = 0; place < MARCHERS; place++) {
        MenuOrderShowFigure(place, FIGURE_STANDS);
    }
    MenuOrderShowFigure(order_place, FIGURE_UNDER_HAND);
    MenuOrderShowFigure(order_first, FIGURE_TAKEN);
}

/*
 * @routine C2:C949 MenuOrderScrollFigures
 * WHAT IT DOES: Moves the figures of those who wait along with their list.
 */
static void MenuOrderScrollFigures(int step)
{
    for (unsigned n = 0; n < movable_reserve; n++) {
        MenuFigure *figure = &menu_figures[game.march[order_places[PARTY + n]] % CHARACTERS];

        figure->y = (s16)(figure->y - step);
        figure->movement = FIGURE_STANDS;
    }
}

/* ---- the list of those who wait ---- */

/*
 * @routine C2:C85B MenuOrderScroll
 * @routine C2:C8BA MenuOrderScrollFrames
 * WHAT IT DOES: Glides the list of those who wait by a window when the hand leaves it at the top or the bottom. At the
 * list's ends only the hand stays.
 * HOW: The window that comes in is drawn first, above or below the others, and all of them are copied aside. In each
 * frame the part of that copy which lies a row further on comes to the screen, and the figures and the arrows go along.
 */
static Flow MenuOrderScroll(void)
{
    enum { BEGIN, GLIDING };
    enum { ABOVE = 7, BELOW = 8 };                      /* for MenuOrderDrawPanel */
    enum { COPY_ROW = 32, WIDTH = 10, HEIGHT = ROWS_IN_SIGHT * MEMBER_ROWS, DOTS = 8, STEPS = MEMBER_ROWS };
    struct { s8 way; u8 copy_row, left; } *k;
    FlowStep *step = FLOW_ENTER(k);
    bool up = (pressed_directions & PRESSED_UP) != 0;

    switch (step->at) {
    case BEGIN:
        menu_cursor = up ? PARTY : PARTY + ROWS_IN_SIGHT - 1;
        if (up ? order_list_scroll == 0 : order_list_scroll + ROWS_IN_SIGHT >= movable_reserve) {
            break;
        }
        k->way = up ? -1 : 1;
        k->copy_row = up ? COPY_ROW + MEMBER_ROWS : COPY_ROW;
        k->left = STEPS;
        order_list_scroll = (u8)(order_list_scroll + k->way);
        second_hand_shift = (s16)(k->way * MEMBER_ROWS * DOTS);
        member_row = (u8)(menu_cursor - PARTY + order_list_scroll + party_count);
        MenuOrderDrawPanel(up ? ABOVE : BELOW);
        menu_lines_on |= 1u << LINES_WHILE_GLIDING;
        MenuCopy(menu_at(LAYER_1, COLUMN_WAITING, k->copy_row), menu_at(LAYER_1, COLUMN_WAITING, FIRST_ROW), WIDTH,
                 HEIGHT);
        step->at = GLIDING;
        /* fall through */
    case GLIDING:
        k->left--;
        k->copy_row = (u8)(k->copy_row + k->way);
        second_hand_shift = (s16)(second_hand_shift - k->way * DOTS);
        scroll_bar_position = (u8)(scroll_bar_position + k->way);
        MenuOrderScrollFigures(k->way * DOTS);
        MenuCopy(menu_at(LAYER_1, COLUMN_WAITING, FIRST_ROW), menu_at(LAYER_1, COLUMN_WAITING, k->copy_row), WIDTH,
                 HEIGHT);
        MenuShow(SHOW_LAYER_1_TEXT);
        if (k->left != 0) {
            return flow_wait();
        }
        second_hand_shift = 0;
        MenuOrderPlaceFigures();
        MenuCursorSound();
    }
    return flow_done();
}

/* ---- the hand ---- */

/* The place in the marching order that the hand is at, or ORDER_EMPTY; with ORDER_FIXED where somebody has to stay. */
static u8 place_under_hand(void)
{
    unsigned at = menu_cursor < PARTY ? menu_cursor : menu_cursor + order_list_scroll;

    return at < MARCHERS ? order_places[at] : ORDER_EMPTY;
}

/*
 * @routine C2:C9AE MenuOrderSkip
 * WHAT IT DOES: Moves the hand on from a place it cannot stay at: to the other column where nobody in this one can be
 * moved, else to the next place up or down.
 */
static void MenuOrderSkip(void)
{
    const HandPlace *place = &hand_places[menu_cursor % MENU_HANDS];
    bool waits = menu_cursor >= PARTY;

    if ((waits ? movable_reserve : movable_active) == 0) {
        menu_cursor = waits ? (menu_cursor - PARTY) % PARTY : menu_cursor + PARTY;
    } else {
        menu_cursor = ((pressed_directions & PRESSED_UP) != 0 ? place->up : place->down) & (u8)~HAND_EDGE;
    }
}

/*
 * @routine C2:C805 MenuOrderMove
 * WHAT IT DOES: Puts the hand on a member who can be moved after the pad was read, and shows with the figures who is
 * under it.
 * HOW: With more than four who wait their list glides at its edge. Places that are empty or whose member has to stay
 * are passed over in the direction pressed. Where nobody can be moved the hand stays at the first place.
 */
Flow MenuOrderMove(void)
{
    (void)FLOW_ENTER_PLAIN();
    if (movable_reserve > ROWS_IN_SIGHT && (pressed_directions & PRESSED_EDGE) != 0
        && MenuOrderScroll() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    MenuOrderSettle();
    return flow_done();
}

void MenuOrderSettle(void)
{
    second_hand_shift = 0;
    if (movable_active + movable_reserve == 0) {
        menu_cursor = 0;
        order_place = ORDER_FIXED;
    } else {
        order_place = place_under_hand();
        while ((order_place & (ORDER_EMPTY | ORDER_FIXED)) != 0) {
            MenuOrderSkip();
            order_place = place_under_hand();
        }
    }
    MenuOrderShowFigures();
    menu_lines_on &= (u8)~(1u << LINES_WHILE_GLIDING);
    cursor_mirrored = menu_cursor >= PARTY;
    order_cursor = menu_cursor;
    MenuShow(SHOW_LAYER_3_TITLE);
}

Flow MenuOrderMoveHand(void)
{
    (void)FLOW_ENTER_PLAIN();
    if (MenuOrderMove() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    if (cursor_before != menu_cursor) {
        MenuCursorSound();
    }
    return flow_done();
}
