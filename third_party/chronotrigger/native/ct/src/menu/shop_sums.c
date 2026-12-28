/* shop_sums.c: the shop's sums: prices, how many can be bought or sold, and the purse with its limit. */
#include "menu/menu_shops.h"

u16 shop_prices[ITEMS];
u8 pieces_most;
u32 piece_price;

/* What the shop asks for an item: its value times the number that the story gives the shops. */
u16 ShopPriceOf(u8 item)
{
    enum { WHOLE = 256, MOST = 0xFFFF, TOO_HIGH = 65000 };
    u32 price = ((u32)item_facts[item].value * story_word(STORY_SHOP_PRICES) + WHOLE - 1) / WHOLE;

    return price == 0 ? 1 : price > MOST ? TOO_HIGH : (u16)price;
}

u16 ShopPaysFor(u8 item)
{
    return (u16)((item_facts[item].value + 1) / 2);
}

/* One piece to begin with, and as many at the most as so much money is the price of. */
static void begin_trade(u16 price, u32 money)
{
    u32 most = price != 0 ? money / price : MOST_OF_ONE;

    text_pieces = 1;
    piece_price = price;
    text_trade_sum = price;
    pieces_most = (u8)(most < MOST_OF_ONE ? most : MOST_OF_ONE);
}

/*
 * @routine C2:FCB2 ShopBuyMost
 * WHAT IT DOES: Gets ready to choose how many pieces to buy, and works out how many the money is enough for.
 */
void ShopBuyMost(u8 item)
{
    begin_trade(shop_prices[item], game.money);
}

/*
 * @routine C2:FCE1 ShopSellMost
 * WHAT IT DOES: Gets ready to choose how many pieces to sell, and works out for how many the purse has room.
 */
void ShopSellMost(u8 item)
{
    begin_trade(ShopPaysFor(item), game.money < MOST_MONEY ? MOST_MONEY - game.money : 0);
}

/*
 * @routine C2:FD97 ShopMoneyAdd
 * @routine C2:FDDF ShopMoneyLimit
 * WHAT IT DOES: Puts what the shop pays into the purse, which holds 9999999 at the most.
 */
void ShopMoneyAdd(void)
{
    u32 money = game.money + text_trade_sum;

    game.money = money < MOST_MONEY ? money : MOST_MONEY;
}

/*
 * @routine C2:FDBB ShopMoneyTake
 * WHAT IT DOES: Takes the sum of a purchase from the purse.
 */
void ShopMoneyTake(void)
{
    game.money -= text_trade_sum < game.money ? text_trade_sum : game.money;
}
