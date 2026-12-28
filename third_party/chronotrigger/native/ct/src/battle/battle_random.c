/* The battle's numbers by chance: from a table of 256 mixed ones, in which each battle reads on where the last one
   stopped. */
#include <string.h>

#include "battle/battle_flow.h"
#include "data/battle_party_tables.h"

static u8 draw_place;                   /* in battle_random_numbers */
static u8 aside_place;                  /* for BattleRandomBetweenAside */

u8 fighter_order_drawn[FIGHTERS];
u8 fighters_counted;
u8 enemy_order_drawn[ENEMIES];

void draws_begin(void)
{
    draw_place = aside_place = game.number_begun;
}

void draws_end(void)
{
    game.number_begun = draw_place;
}

static u8 draw(u16 end, u8 low, u8 *place)
{
    if (battle_request.setup & SETUP_SHOW) {
        return low;
    }
    if (end <= low) {
        return (u8)end;
    }
    return (u8)(low + battle_random_numbers[(*place)++] % (end - low));
}

/*
 * @routine C1:AF22 BattleRandomBetween
 * WHAT IT DOES: Draws a number from the least one given up to one below the end.
 * HOW: The rest of the next number of the table divided by the width, added to the least one.
 */
u8 BattleRandomBetween(u16 end, u8 low)
{
    return draw(end, low, &draw_place);
}

/*
 * @routine C1:AF79 BattleRandomBetweenAside
 * WHAT IT DOES: The same as the other draw, with a place of its own in the table, so that the common one is not moved
 * on.
 */
u8 BattleRandomBetweenAside(u16 end, u8 low)
{
    return draw(end, low, &aside_place);
}

/* Takes the numbers of a list one after the other by chance. */
static void shuffle(u8 *drawn, u8 *left, unsigned entries)
{
    while (entries != 0) {
        unsigned place = BattleRandomBetween((u16)entries, 0);

        *drawn++ = left[place];
        entries--;
        memmove(&left[place], &left[place + 1], entries - place);
    }
}

/* For the timers: the members who are there, and all places of enemies, whether somebody stands there or is still to
   come. For the choices of the scripts: the places of the enemies who take part. */
void draw_orders(void)
{
    u8 left[FIGHTERS];
    unsigned entries = 0, fighter;

    memset(fighter_order_drawn, FIGHTER_NONE, sizeof fighter_order_drawn);
    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        if (fighter >= FIRST_ENEMY || who_stands[fighter] != WHO_NONE) {
            left[entries++] = (u8)fighter;
        }
    }
    fighters_counted = (u8)entries;
    shuffle(fighter_order_drawn, left, entries);

    entries = 0;
    memset(enemy_order_drawn, FIGHTER_NONE, sizeof enemy_order_drawn);
    for (fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        if (who_takes_part[fighter] != WHO_NONE) {
            left[entries++] = (u8)(fighter - FIRST_ENEMY);
        }
    }
    shuffle(enemy_order_drawn, left, entries);
}
