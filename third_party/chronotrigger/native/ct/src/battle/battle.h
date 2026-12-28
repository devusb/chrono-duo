/* battle.h: what the rest of the game calls and sees of the battle's rules. The fighters' records, which the battle's
   display reads too, are in battle/fighters.h. */
#ifndef CT_BATTLE_H
#define CT_BATTLE_H

#include "system/flow.h"
#include "system/game.h"

/* A whole battle, from the setting up to the end, called by the display's opening (btlgfx/battle_open_close.c). The
   result is in game.story[STORY_BATTLE_RESULT]. */
Flow BattleMain(void);

/* ---- the party's things (item_and_money_services.c): the original's services 0 to 5 by their own names ----
 *
 * An item is its number in item_facts (data/items_tables.h); 0 is none, of which nothing is had or changed. */

enum { MOST_OF_ITEM = 99 };

unsigned bag_place_of(u8 item);         /* where it is in the bag, or the first empty place for 0; BAG_PLACES */
bool BattleHasItem(u8 item);            /* 0: at least one is in the bag */
/* 1: one more. How many there are now; 0 when none was added, because there are MOST_OF_ITEM or no place is empty. */
u8 BattleAddItem(u8 item);
bool BattleTakeItem(u8 item);           /* 2: one less, and the last one's place is empty; whether there was one */
bool BattleCanPay(u32 amount);          /* 3 */
bool BattleAddMoney(u32 amount);        /* 4: up to MOST_MONEY; false when that was too little room */
bool BattlePay(u32 amount);             /* 5: false when there is not enough, and nothing is taken */

#endif
