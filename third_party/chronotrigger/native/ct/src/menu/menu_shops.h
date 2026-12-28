/*
 * menu_shops.h: the shops. A shop may have any number of wares, and the list to sell has every kind of thing in the
 * bag.
 */
#ifndef CT_MENU_SHOPS_H
#define CT_MENU_SHOPS_H

#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* The places of the hand (LIST_SHOP). While somebody's equipment is open there are others: the four things that are
   worn, then the list of what fits. */
enum {
    SHOP_ROWS_IN_SIGHT = 8,             /* of a list; the hand is at 0 to 7 there */
    SHOP_BUY = 8, SHOP_SELL, SHOP_COUNT,
    SHOP_ARROW,                         /* the hand is never there: the arrow that points at the two choices */
    SHOP_FIRST_MEMBER,
    SHOP_FIRST_TO_WEAR = 4
};

extern u8 shop_wares[BAG_PLACES];       /* 0 behind the last */
extern u8 shop_wares_owned[BAG_PLACES];
extern u16 shop_prices[ITEMS];          /* what the shop asks, by item */
extern u8 ware_count;
extern u8 buy_cursor, buy_scroll;
extern u8 sell_items[BAG_PLACES], sell_item_counts[BAG_PLACES];
extern u8 sell_count, sell_cursor, sell_scroll;

extern u8 shop_ware, shop_ware_owned;   /* the ware under the hand, 0 for none, and how many are in the bag */
extern u8 shop_row_shown;               /* the row of the list whose ware the members are shown for; NO_ROW: show them
                                           anew */

extern u8 shop_members[CHARACTERS];     /* who are shown, by character */
extern u8 shop_member_count;
extern bool shop_member_wears[CHARACTERS];      /* the ware under the hand */
extern u8 shop_member_place;            /* the hand's place among them, to put it back */

/* The sum of the trade is text_trade_sum, the pieces are text_pieces. */
extern u8 pieces_most;                  /* so many can be bought or sold */
extern u32 piece_price;

Flow ShopStart(void);
Flow ShopCommandStep(void);
Flow ShopBuyStep(void);
Flow ShopSellStep(void);
Flow ShopSellCountStep(void);
Flow ShopBuyCountStep(void);
Flow ShopMemberStep(void);
Flow ShopWornStep(void);
Flow ShopPutOnStep(void);

void ShopOpen(void);                    /* shop_lists.c */
void ShopBuyOpen(void);
void ShopSellOpen(void);
void ShopCountOwned(void);
void ShopBuyWrite(void);
void ShopBuyWriteRow(MenuPlace at, u8 row);
void ShopMakeSellList(void);
void ShopSellWrite(void);
void ShopSellWriteRow(MenuPlace at, u8 row);
static inline MenuPlace shop_row_at(u8 row)     /* the row that comes in when a list slides is the one behind the last
                                                   in sight */
{
    enum { COLUMN = 14, FIRST_ROW = 5, ROWS_APART = 2 };

    return menu_at(LAYER_1, COLUMN, FIRST_ROW + row * ROWS_APART);
}

void ShopCountMove(void);               /* shop_count.c */
void ShopCountOpen(void);
void ShopCountClose(void);
void ShopNoExplanation(void);

void ShopShowMembers(void);             /* shop_members.c: what shop_ware would be to each of them */
void ShopMembersOpen(void);
void ShopMembersClose(void);
void ShopMemberLines(u8 member, u8 width, u8 look);
void ShopMembersLight(bool others_dark);        /* all but the one in member_row */
void ShopEquipmentOpen(void);
void ShopEquipmentClose(void);
void ShopEquipmentList(void);
bool ShopEquipmentTurn(void);           /* the page buttons: it is another member's now */
void ShopTryOn(void);
void ShopDrawWorn(void);
void ShopShowChange(u8 item);

u16 ShopPriceOf(u8 item);               /* shop_sums.c: value times the story's number, 256ths, rounded up, least 1 */
u16 ShopPaysFor(u8 item);               /* half the value, rounded up */
void ShopBuyMost(u8 item);              /* text_pieces 1, piece_price, text_trade_sum, pieces_most */
void ShopSellMost(u8 item);
void ShopMoneyAdd(void);
void ShopMoneyTake(void);

#endif
