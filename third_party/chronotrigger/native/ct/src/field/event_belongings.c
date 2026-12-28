/*
 * event_belongings.c: event commands for what the party has: items, money, hit points and magic points, and the menu's
 * screens that a script opens.
 */
#include "battle/battle.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "menu/menu.h"

/*
 * @routine C0:3757 EventOpenMenu
 * WHAT IT DOES: Command $C8: opens one of the menu's screens, such as a shop or the naming of somebody, and waits until
 *   it is left again.
 */
EventNext EventOpenMenu(u16 at)
{
    if (field_requests.menu) {
        return event_stop(at);
    }
    if (field_requests.menu_done) {
        field_requests.menu_done = false;
        return event_go_on((u16)(at + 2));
    }
    field_requests.menu_asked = EventByte((u16)(at + 1));
    field_requests.menu = true;
    return event_stop(at);
}

/* ---- items ---- */

/*
 * @routine C0:3780 EventIfItem
 * WHAT IT DOES: Command $C9: goes on if the party has an item, and jumps ahead if not.
 */
EventNext EventIfItem(u16 at)
{
    return event_if(BattleHasItem(EventByte((u16)(at + 1))), (u16)(at + 2));
}

/*
 * @routine C0:37B1 EventAddItem, C0:37BC EventGiveItem
 * WHAT IT DOES: Command $CA: gives the party an item.
 */
EventNext EventAddItem(u16 at)
{
    (void)BattleAddItem(EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:37C7 EventAddItemByVariable
 * WHAT IT DOES: Command $C7: gives the party the item whose number is in one of the script's variables.
 */
EventNext EventAddItemByVariable(u16 at)
{
    (void)BattleAddItem((u8)*EventVariableAt((u16)(at + 1)));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:37E3 EventRemoveItem
 * WHAT IT DOES: Command $CB: takes an item from the party.
 */
EventNext EventRemoveItem(u16 at)
{
    (void)BattleTakeItem(EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:37F9 EventCountItem
 * WHAT IT DOES: Command $D7: writes how many of an item the party has into one of the script's variables.
 */
EventNext EventCountItem(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 2)), MenuCountItem(EventByte((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/* ---- money ---- */

/*
 * @routine C0:3827 EventIfMoney
 * WHAT IT DOES: Command $CC: goes on if the party has at least so much money, and jumps ahead if not.
 */
EventNext EventIfMoney(u16 at)
{
    return event_if(BattleCanPay(EventWord((u16)(at + 1))), (u16)(at + 3));
}

/*
 * @routine C0:385B EventAddMoney
 * WHAT IT DOES: Command $CD: gives the party money.
 */
EventNext EventAddMoney(u16 at)
{
    (void)BattleAddMoney(EventWord((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:3874 EventRemoveMoney
 * WHAT IT DOES: Command $CE: takes money from the party, or nothing when it has less.
 */
EventNext EventRemoveMoney(u16 at)
{
    (void)BattlePay(EventWord((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/* ---- health, and the mark of a finished game: the object is done for this frame after each ---- */

/*
 * @routine C0:3E5C EventRestoreAll, C0:3E67 EventCallMenuService
 * WHAT IT DOES: Command $F8: fills up everybody's hit points and magic points.
 */
EventNext EventRestoreAll(u16 at)
{
    MenuFillHitPoints();
    MenuFillMagicPoints();
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3E6E EventRestoreHitPoints
 * WHAT IT DOES: Command $F9: fills up everybody's hit points.
 */
EventNext EventRestoreHitPoints(u16 at)
{
    MenuFillHitPoints();
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3E75 EventRestoreMagicPoints
 * WHAT IT DOES: Command $FA: fills up everybody's magic points.
 */
EventNext EventRestoreMagicPoints(u16 at)
{
    MenuFillMagicPoints();
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3E7C EventMarkSaveMemory
 * WHAT IT DOES: Command $FF $9F: sets the mark that lies beside the saved games.
 */
EventNext EventMarkSaveMemory(u16 at)
{
    MenuSetSavedMark();
    return event_stop((u16)(at + 2));
}
