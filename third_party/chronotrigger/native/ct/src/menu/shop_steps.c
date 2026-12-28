/* shop_steps.c: the shop from step to step: choosing between buying and selling, the two lists and how they move, how
   many, and putting on what was bought. */
#include "menu/menu_shops.h"

enum {
    STEP_COMMAND = 1, STEP_BUY, STEP_SELL, STEP_SELL_COUNT, STEP_BUY_COUNT, STEP_MEMBER, STEP_WORN, STEP_PUT_ON
};
enum { SOUND_MONEY = 0x55, SOUND_PUT_ON = 0xB5 };

u8 shop_ware, shop_ware_owned, shop_row_shown;

/* One of the two lists. */
typedef struct ShopList {
    u8 *cursor, *scroll;                /* the hand's row, and the first row in sight */
    const u8 *length, *items, *owned;
    void (*write)(void);
    void (*write_row)(MenuPlace at, u8 row);
} ShopList;
static const ShopList buying = {
    &buy_cursor, &buy_scroll, &ware_count, shop_wares, shop_wares_owned, ShopBuyWrite, ShopBuyWriteRow
};
static const ShopList selling = {
    &sell_cursor, &sell_scroll, &sell_count, sell_items, sell_item_counts, ShopSellWrite, ShopSellWriteRow
};

static bool goes_up_or_down(void)
{
    return (pressed_directions & (PRESSED_UP | PRESSED_DOWN)) != 0;
}

/* The hand's sound if it has moved. */
static void moved_sound(void)
{
    if (cursor_before != menu_cursor) {
        MenuCursorSound();
    }
}

/* The arrow at the choice between buying and selling is there while the hand is at one of the two. */
static void choice_has_arrow(bool shown)
{
    MenuTaskHold(SLOT_SECOND_HAND, !shown);
}

/* ---- the choice ---- */

/*
 * @routine C2:D52B ShopStart
 * WHAT IT DOES: The shop opens: it is drawn, an arrow blinks at the choice, and the screen lights up.
 */
Flow ShopStart(void)
{
    enum { BLINK_FRAMES = 7 };

    ShopOpen();
    second_hand_row = SHOP_ARROW;
    MenuStartShopHand();
    second_hand_speed = BLINK_FRAMES;
    menu_step++;
    MenuStartFadeIn();
    return FLOW_DONE;
}

static void open_list(void)
{
    choice_has_arrow(false);
    shop_row_shown = NO_ROW;
    MenuCursorSound();
    if (menu_cursor == SHOP_BUY) {
        menu_step = STEP_BUY;
        ShopBuyOpen();
    } else {
        menu_step = STEP_SELL;
        ShopSellOpen();
    }
}

/*
 * @routine C2:D546 ShopCommandStep
 * WHAT IT DOES: The choice between buying and selling. Up and down go to the party's members, and cancel leaves the
 * shop.
 */
Flow ShopCommandStep(void)
{
    enum { CHOOSING, LEAVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        MenuReadButtons();
        if ((menu_buttons & MENU_CONFIRM) != 0) {
            open_list();
            return flow_done();
        }
        if ((menu_buttons & MENU_CANCEL) == 0) {
            if (goes_up_or_down()) {
                choice_has_arrow(false);
                ShopMembersOpen();
            }
            moved_sound();
            return flow_done();
        }
        step->at = LEAVING;
    }
    if (MenuLeave() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C2:D5DD ShopBackToCommands
 * @routine C2:D605 ShopFiguresPlain
 * WHAT IT DOES: Goes back from one of the lists to the choice, `place` of it. With no ware the members are shown as
 * they are, and their figures stand still.
 */
static void ShopBackToCommands(u8 place)
{
    menu_cursor = place;
    shop_ware = 0;
    ShopShowMembers();
    MenuCursorSound();
    MenuCommandsRun(LIST_SHOP_COMMANDS);
    MenuShow(SHOW_LAYER_1_TEXT);
    MenuTasksStop(SLOT_BIT(SLOT_BAR));
    choice_has_arrow(true);
    menu_step = STEP_COMMAND;
    ShopNoExplanation();
}

/* ---- the lists ---- */

/* The page buttons move a list by a page and its edges by a row. True: the row slides in, unless the list goes on
   without its movement. */
static bool move_rows(const ShopList *list)
{
    enum { SLIDING_LINES = 1, FIRST_RUN = 1 };
    unsigned chosen = (unsigned)*list->scroll + menu_cursor;

    list_top = *list->scroll;
    if (MenuPageList()) {
        *list->scroll = list_top;
        list->write();
        return false;
    }
    if (!MenuListEdge() || chosen == 0 || chosen + 1 >= *list->length) {
        return false;
    }
    if ((pressed_directions & PRESSED_DOWN) != 0) {
        ++*list->scroll;
    } else {
        --*list->scroll;
    }
    list_top = *list->scroll;
    scroll_bar_position = *list->scroll;
    MenuCursorSound();
    if (repeat_afresh) {
        list->write();
        return false;
    }
    list->write_row(shop_row_at(SHOP_ROWS_IN_SIGHT), menu_cursor);
    MenuShow(SHOW_LAYER_1_TEXT);
    list_slide.lines = SLIDING_LINES;
    list_slide.first_run = FIRST_RUN;
    list_slide.rows = SHOP_ROWS_IN_SIGHT;
    return true;
}

/* Shows the ware under the hand: what it is, how many there are, and who could use it. */
static void show_ware(const ShopList *list)
{
    u8 row = *list->scroll + menu_cursor;

    *list->cursor = menu_cursor;
    shop_ware = list->items[row];
    shop_ware_owned = list->owned[row];
    MenuHelpShow(shop_ware);
    if (row != shop_row_shown) {
        shop_row_shown = row;
        ShopShowMembers();
    }
    moved_sound();
    MenuShow(SHOW_LAYER_1_TEXT);
}

/*
 * @routine C2:D7CF ShopBuyMove
 * @routine C2:D8B2 ShopSellMove
 * @routine C2:D995 ShopListMoveRows
 * WHAT IT DOES: Moves through a list and shows the ware under the hand.
 * HOW: Before the list slides only the row that comes in is written, behind the last one; when it stands again all of
 * its rows are, each in its place.
 */
static Flow move_in_list(const ShopList *list)
{
    enum { MOVING, SLIDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == MOVING) {
        if (!move_rows(list)) {
            show_ware(list);
            return flow_done();
        }
        step->at = SLIDING;
    }
    if (MenuListSlide() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    list->write();
    show_ware(list);
    return flow_done();
}

/* It is asked how many, if there can be one at all. */
static void ask_how_many(u8 step)
{
    if (pieces_most == 0) {
        MenuSoundOne();
        return;
    }
    MenuCursorSound();
    scroll_bar_off = true;
    menu_step = step;
    ShopCountOpen();
}

/*
 * @routine C2:D58B ShopBuyStep
 * WHAT IT DOES: A ware is chosen to buy: no more of it than make 99 with those that are owned and worn, and no more
 * than the money is enough for. With none it is the sound for no. Cancel goes back to the choice.
 */
Flow ShopBuyStep(void)
{
    enum { CHOOSING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        MenuReadButtons();
        if ((menu_buttons & MENU_CONFIRM) != 0) {
            unsigned have = (unsigned)shop_ware_owned + MenuCountWearers(shop_ware);
            unsigned room = shop_ware != 0 && have < MOST_OF_ONE ? MOST_OF_ONE - have : 0;

            menu_cursor = buy_cursor;
            ShopBuyMost(shop_ware);
            if (pieces_most > room) {
                pieces_most = (u8)room;
            }
            ask_how_many(STEP_BUY_COUNT);
            return flow_done();
        }
        if ((menu_buttons & MENU_CANCEL) != 0) {
            ShopBackToCommands(SHOP_BUY);
            return flow_done();
        }
        step->at = MOVING;
    }
    if (move_in_list(&buying) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C2:D645 ShopSellStep
 * WHAT IT DOES: Something in the bag is chosen to sell: no more than there are, and no more than the purse can take
 * money for. Cancel goes back to the choice.
 */
Flow ShopSellStep(void)
{
    enum { CHOOSING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        MenuReadButtons();
        if ((menu_buttons & MENU_CONFIRM) != 0) {
            menu_cursor = sell_cursor;
            ShopSellMost(shop_ware);
            if (pieces_most > shop_ware_owned) {
                pieces_most = shop_ware_owned;
            }
            ask_how_many(STEP_SELL_COUNT);
            return flow_done();
        }
        if ((menu_buttons & MENU_CANCEL) != 0) {
            ShopBackToCommands(SHOP_SELL);
            return flow_done();
        }
        step->at = MOVING;
    }
    if (move_in_list(&selling) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* ---- how many ---- */

/* While it is asked how many the hand stays, and directions change the number. False: that goes on. */
static bool count_is_answered(void)
{
    cursor_stays = true;
    MenuReadButtons();
    menu_cursor = SHOP_COUNT;
    if ((menu_buttons & (MENU_CONFIRM | MENU_CANCEL)) != 0) {
        return true;
    }
    ShopCountMove();
    return false;
}

static void back_to_list(const ShopList *list, u8 step)
{
    MenuCursorSound();
    scroll_bar_off = false;
    menu_step = step;
    menu_cursor = *list->cursor;
    ShopCountClose();
}

/*
 * @routine C2:D618 ShopBuyCountStep
 * WHAT IT DOES: It is chosen how many of a ware to buy. Confirm puts them into the bag and takes the money; it and
 * cancel go back to the list.
 */
Flow ShopBuyCountStep(void)
{
    if (!count_is_answered()) {
        return FLOW_WAITS;
    }
    if ((menu_buttons & MENU_CONFIRM) != 0) {
        MenuBagAdd(shop_ware, text_pieces);
        ShopMoneyTake();
        ShopCountOwned();
        MenuSoundPlay(SOUND_MONEY);
    }
    back_to_list(&buying, STEP_BUY);
    return FLOW_DONE;
}

/*
 * @routine C2:D690 ShopSellCountStep
 * WHAT IT DOES: It is chosen how many to sell. Confirm takes them out of the bag and pays for them; it and cancel go
 * back to the list, which is made again.
 */
Flow ShopSellCountStep(void)
{
    if (!count_is_answered()) {
        return FLOW_WAITS;
    }
    if ((menu_buttons & MENU_CONFIRM) != 0) {
        MenuBagTake(shop_ware, text_pieces);
        ShopMoneyAdd();
        MenuSoundPlay(SOUND_MONEY);
    }
    back_to_list(&selling, STEP_SELL);
    ShopMakeSellList();
    ShopSellWrite();
    return FLOW_DONE;
}

/* ---- the members ---- */

/*
 * @routine C2:D6C3 ShopMemberStep
 * WHAT IT DOES: The hand is on the party's members, to change what one of them wears. Up, down and cancel go back to
 * the choice between buying and selling.
 */
Flow ShopMemberStep(void)
{
    MenuReadButtons();
    if ((menu_buttons & MENU_CONFIRM) != 0) {
        MenuCursorSound();
        ShopEquipmentOpen();
        menu_step++;
        return FLOW_DONE;
    }
    if ((menu_buttons & MENU_CANCEL) == 0 && !goes_up_or_down()) {
        moved_sound();
        return FLOW_WAITS;
    }
    MenuCursorSound();
    choice_has_arrow(true);
    ShopMembersClose();
    return FLOW_DONE;
}

/*
 * @routine C2:D715 ShopWornStep
 * WHAT IT DOES: One of the four things that a member wears is chosen. Confirm goes to the list of what fits there, if
 * there is anything; the page buttons change the member; cancel takes the window away.
 */
Flow ShopWornStep(void)
{
    MenuReadButtons();
    if ((menu_buttons & MENU_CONFIRM) != 0) {
        menu_cursor = cursor_before;
        if (wearable_count == 0) {
            MenuSoundOne();
            return FLOW_DONE;
        }
        MenuCursorSound();
        menu_cursor = SHOP_FIRST_TO_WEAR;
        menu_step++;
        return FLOW_DONE;
    }
    if ((menu_buttons & MENU_CANCEL) != 0) {
        MenuCursorSound();
        ShopEquipmentClose();
        menu_step--;
        return FLOW_DONE;
    }
    if (ShopEquipmentTurn() || menu_cursor != cursor_before) {
        ShopEquipmentList();
    }
    moved_sound();
    return FLOW_WAITS;
}

/* What was tried on goes on, and what was worn into the bag. */
static void put_on(void)
{
    u8 item = *worn_item(&member_copy, (ItemClass)equipment_place);

    MenuPutOn(&game.characters[member_shown], (ItemClass)equipment_place, item);
    MenuSoundPlay(SOUND_PUT_ON);
    MenuUpdateMemberValues();
    ShopDrawWorn();
}

/*
 * @routine C2:D778 ShopPutOnStep
 * WHAT IT DOES: Something in the bag is chosen for a member to wear. While the hand moves the member's numbers are
 * shown as they would be. Confirm puts it on; it and cancel go back to the four places.
 */
Flow ShopPutOnStep(void)
{
    enum { CHOOSING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        MenuReadButtons();
        if ((menu_buttons & (MENU_CONFIRM | MENU_CANCEL)) != 0) {
            if ((menu_buttons & MENU_CONFIRM) != 0) {
                put_on();
            }
            MenuCursorSound();
            (void)MenuCopyChosenMember();
            ShopShowChange(0);
            menu_step--;
            menu_cursor = class_in_row(equipment_place);
            ShopEquipmentList();
            return flow_done();
        }
        step->at = MOVING;
    }
    if (MenuEquipScrollItems() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    ShopTryOn();
    moved_sound();
    return flow_done();
}
