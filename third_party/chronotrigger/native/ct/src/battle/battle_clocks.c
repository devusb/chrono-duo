/* The battle's clocks: how long each fighter waits for his turn, and how long states last. They go by rounds of the
   battle, which are its pace. */
#include <string.h>

#include "battle/battle_flow.h"
#include "data/battle_party_tables.h"

FighterClock clocks[TIMERS][FIGHTERS];

/* Where each timer looks on in fighter_order_drawn, and whether it has found somebody. */
static u8 timer_places[TIMERS];
static bool timer_found[TIMERS];

void clock_start(Timer timer, u8 fighter)
{
    FighterClock *clock = &clocks[timer][fighter];

    clock->left = clock->length;
    clock->runs = true;
    clock->ran_out = false;
}

/* Behind the last who was found; at the beginning of the order it is the last of it. TIMER_TURN can look on and come to
   the end while it is still not served. */
u8 clock_fighter(Timer timer)
{
    unsigned place = timer_places[timer] == 0 ? fighters_counted : timer_places[timer];

    return fighter_order_drawn[place - 1];
}

bool clock_was_found(Timer timer)
{
    return timer_found[timer];
}

void clock_is_served(Timer timer)
{
    timer_found[timer] = false;
}

/* One step off each clock that runs. As long as a fighter is stopped, his other clocks stand still, and each of them
   takes its step off the time he is stopped for: the more that he has on him, the sooner he moves again. */
void clocks_run(void)
{
    unsigned timer, fighter;

    for (timer = 0; timer < TIMERS; timer++) {
        for (fighter = 0; fighter < FIGHTERS; fighter++) {
            FighterClock *stop = &clocks[TIMER_STOP][fighter];
            FighterClock *clock = &clocks[timer][fighter];

            if (!clock->runs || clock->ran_out) {
                continue;
            }
            if (stop->runs || stop->ran_out) {
                clock = stop;
            }
            if (clock->left != 0) {
                clock->left--;
            }
            if (clock->left == 0) {
                clock->ran_out = true;
            }
        }
    }
}

/* Each timer goes on from where it stopped to the next fighter whose clock ran out, one a round. Behind the last place
   it takes a round to begin with the first again. That each finds only one a round, and is asked in every other one, is
   the pace at which turns follow on each other. */
void clocks_find(void)
{
    unsigned timer;

    for (timer = 0; timer < TIMERS; timer++) {
        for (;;) {
            u8 fighter;

            if (timer_places[timer] >= FIGHTERS) {
                timer_places[timer] = 0;
                break;
            }
            fighter = fighter_order_drawn[timer_places[timer]++];
            if (fighter != FIGHTER_NONE && clocks[timer][fighter].ran_out) {
                timer_found[timer] = true;
                break;
            }
        }
    }
}

/*
 * @routine FD:B0D5 BattleClearClocks
 * WHAT IT DOES: Stops all clocks of the fighters and gives them their rounds; and says of which enemies the life may be
 * shown.
 */
void BattleClearClocks(void)
{
    unsigned timer, fighter, enemy;

    memset(clocks, 0, sizeof clocks);
    memset(timer_places, 0, sizeof timer_places);
    memset(timer_found, 0, sizeof timer_found);
    for (timer = 0; timer < TIMERS; timer++) {
        for (fighter = 0; fighter < FIGHTERS; fighter++) {
            clocks[timer][fighter].rounds = CLOCK_ROUNDS;
        }
    }
    enemy_life_shown = false;
    for (enemy = 0; enemy < ENEMIES; enemy++) {
        enemy_life_known[enemy] = who_takes_part[FIRST_ENEMY + enemy] != WHO_NONE
                                  && !(fighters[FIRST_ENEMY + enemy].enemy_kind & KIND_HIDES_LIFE);
    }
}

/*
 * @routine FD:B223 BattleNumberFighters
 * WHAT IT DOES: Lets every fighter stand for himself.
 */
void BattleNumberFighters(void)
{
    unsigned fighter;

    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        fighter_stand_in[fighter] = (u8)fighter;
    }
}

enum { WAIT_WITHOUT_SPEED = 105, WAIT_LESS_FOR_SPEED = 6 };

/*
 * @routine FD:B4E7 BattleSetClockLengths
 * WHAT IT DOES: Sets how long each state lasts: the same for all fighters.
 */
void BattleSetClockLengths(void)
{
    static const u8 lengths[TIMERS] = {
        [TIMER_STOP] = 60, [TIMER_POISON] = 150, [TIMER_SLOW] = 90, [TIMER_HASTE] = 110, [TIMER_NIMBLE] = 90,
        [TIMER_SHIELD] = 60, [TIMER_BLEEDS] = 30, [TIMER_GAINS_MP] = 25, [TIMER_BARRIER] = 60,
        [TIMER_TURN] = WAIT_WITHOUT_SPEED,
    };
    unsigned timer, fighter;

    for (timer = 0; timer < TIMERS; timer++) {
        for (fighter = 0; fighter < FIGHTERS; fighter++) {
            clocks[timer][fighter].length = clocks[timer][fighter].left = lengths[timer];
        }
    }
}

/* The usual wait of a fighter, whose speed counts only up to a limit and is held to it. */
static u8 usual_wait(Fighter *fighter)
{
    u8 row;

    if (fighter->now.speed > SPEED_THAT_COUNTS) {
        fighter->now.speed = SPEED_THAT_COUNTS;
    }
    row = fighter->now.speed == 0 ? 0 : fighter->now.speed - 1;
    return (u8)(WAIT_WITHOUT_SPEED - WAIT_LESS_FOR_SPEED * fighter->now.speed
                + wait_added_by_speed[game.settings.battle_speed][row]);
}

/*
 * @routine FD:B7EB BattleStartWaits
 * WHAT IT DOES: Sets how long each fighter waits for his turns, and starts the first waits.
 * HOW: 105 less 6 times the speed, and a number from a table by the battle speed chosen in the settings and the
 * fighter's speed. Then all waits are shortened alike, so that the one who is first begins with 1. An enemy who is kept
 * back has his wait too, for when he comes.
 */
void BattleStartWaits(void)
{
    u8 shortest = LONGEST_WAIT;
    unsigned fighter;

    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        FighterClock *clock = &clocks[TIMER_TURN][fighter];

        clock->left = LONGEST_WAIT;
        if ((is_member((u8)fighter) ? who_stands : who_takes_part)[fighter] == WHO_NONE) {
            continue;
        }
        clock->length = clock->left = usual_wait(&fighters[fighter]);
        clock->runs = who_stands[fighter] != WHO_NONE;
        if (clock->runs && clock->left != 0 && clock->left < shortest) {
            shortest = clock->left;
        }
    }
    for (fighter = 0; fighter < FIGHTERS; fighter++) {
        FighterClock *clock = &clocks[TIMER_TURN][fighter];

        if (clock->runs && clock->left != 0) {
            clock->left = (u8)(clock->left - (shortest - 1));
        }
    }
    for (fighter = 0; fighter < MEMBERS; fighter++) {
        gauge_wait_shown[fighter] = gauge_length_shown[fighter] = clocks[TIMER_TURN][fighter].left;
    }
}
