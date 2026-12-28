/* state_timers.c: what happens when a clock runs out: states that wear off, and those that act on the points again and
   again. */
#include "battle/battle_attacks.h"
#include "battle/battle_enemies.h"

/* Counts one round off a clock; true when that was the last. */
static bool last_round(FighterClock *clock)
{
    if (--clock->rounds != 0) {
        return false;
    }
    clock->rounds = CLOCK_ROUNDS;
    return true;
}

/* The common way of the states that wear off: the clock starts over, and at the tenth time it stops, and the states
   named by `bits` end. */
static Flow wear_off(Timer timer, StateRow row, u8 bits)
{
    u8 fighter = clock_fighter(timer);
    FighterClock *clock = &clocks[timer][fighter];

    FLOW_ENTER_PLAIN();
    clock_start(timer, fighter);
    clock_is_served(timer);
    if (last_round(clock)) {
        fighters[fighter].states[row] &= (u8)~bits;
        clock->runs = false;
    }
    return flow_done();
}

/*
 * @routine C1:8876 BattleTimerStop
 * WHAT IT DOES: A fighter who is stopped gets a round nearer to moving again.
 */
Flow BattleTimerStop(void)
{
    return wear_off(TIMER_STOP, ROW_AILMENTS, STATE_STOPPED);
}

/*
 * @routine C1:8975 BattleTimerSlow
 * WHAT IT DOES: Counts the rounds of a fighter who is slow. The state itself is not taken off, unlike the others, so
 * that the clock runs again in the next round: slowness never wears off by itself.
 */
Flow BattleTimerSlow(void)
{
    return wear_off(TIMER_SLOW, ROW_AILMENTS, 0);
}

/*
 * @routine C1:89B9 BattleTimerHaste
 * WHAT IT DOES: Haste gets a round nearer to its end.
 */
Flow BattleTimerHaste(void)
{
    return wear_off(TIMER_HASTE, ROW_HELP, STATE_HASTE);
}

/*
 * @routine C1:8A05 BattleTimerRow4Bit6
 * WHAT IT DOES: The state that raises evasion gets a round nearer to its end.
 */
Flow BattleTimerNimble(void)
{
    return wear_off(TIMER_NIMBLE, ROW_HELP, STATE_NIMBLE);
}

/*
 * @routine C1:8A51 BattleTimerFirstBarrier
 * WHAT IT DOES: The barrier against blows gets a round nearer to its end.
 */
Flow BattleTimerFirstBarrier(void)
{
    return wear_off(TIMER_SHIELD, ROW_BARRIERS, STATE_SHIELD);
}

/*
 * @routine C1:8BB9 BattleTimerSecondBarrier
 * WHAT IT DOES: The barrier against magic gets a round nearer to its end.
 */
Flow BattleTimerSecondBarrier(void)
{
    return wear_off(TIMER_BARRIER, ROW_BARRIERS, STATE_BARRIER);
}

/* Shows a change of one fighter's points that a clock made, and then takes it off them. */
static Flow show_change(void)
{
    FLOW_ENTER_PLAIN();
    if (BattleShowMessage(TECHNIQUE_NUMBERS_ONLY) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleClearShownResults();
    return flow_done();
}

/*
 * @routine C1:88C5 BattleTimerPoison
 * WHAT IT DOES: Poison takes hit points from a fighter who still stands, and shows it.
 * HOW: The loss is the most hit points divided by 8 more than half his stamina. The next time is the later, the more
 * stamina he has.
 */
Flow BattleTimerPoison(void)
{
    enum { LOSES, SHOWN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == LOSES) {
        u8 fighter = clock_fighter(TIMER_POISON);
        const Fighter *who = &fighters[fighter];
        FighterClock *clock = &clocks[TIMER_POISON][fighter];
        unsigned loss, length = clock->length + who->now.stamina;

        clock_is_served(TIMER_POISON);
        if ((who->states[ROW_FALLEN] & STATE_FALLEN) || !(who->states[ROW_AILMENTS] & STATE_POISONED)) {
            clock->ran_out = false;
            return flow_done();
        }
        clock_start(TIMER_POISON, fighter);
        clock->left = (u8)(length < LONGEST_WAIT ? length : LONGEST_WAIT);
        loss = who->hp_most / (8 + who->now.stamina / 2);
        BattleShowPoints(0, fighter, loss, POINTS_HP_LOSS);
        BattleEnterResult(0, fighter, (s32)loss, false);
        step->at = SHOWN;
    }
    return show_change() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}

/* Starts a clock whose time is halved by haste and doubled by slowness, which is looked at last and wins. `help` are
   the states that are asked for haste. */
static void start_by_speed(Timer timer, u8 fighter, u8 help)
{
    const Fighter *who = &fighters[fighter];
    FighterClock *clock = &clocks[timer][fighter];

    clock_start(timer, fighter);
    if (help & STATE_HASTE) {
        clock->left = clock->length / 2;
    }
    if (who->states[ROW_AILMENTS] & STATE_SLOW) {
        clock->left = (u8)(clock->length * 2);
    }
}

/*
 * @routine C1:8A9F BattleTimerLosePoint
 * WHAT IT DOES: One who bleeds loses 1 hit point each time, without a picture of its own.
 */
Flow BattleTimerLosePoint(void)
{
    u8 fighter = clock_fighter(TIMER_BLEEDS);

    FLOW_ENTER_PLAIN();
    start_by_speed(TIMER_BLEEDS, fighter, states_of(&fighters[fighter], ROW_HELP));
    clock_is_served(TIMER_BLEEDS);
    if (fighters[fighter].states[ROW_AILMENTS] & STATE_BLEEDS) {
        BattleEnterResult(0, fighter, 1, false);
        BattleEnterPoints();
    }
    return flow_done();
}

/*
 * @routine C1:8B10 BattleTimerGainMagicPoints
 * WHAT IT DOES: Every tenth time a fighter whose state or gear gives him magic points gets 5 of them, and it is shown.
 * HOW: Of all haste only that of the gear makes them come faster, which is kept as part of the balance.
 */
Flow BattleTimerGainMagicPoints(void)
{
    enum { GAINS, SHOWN };
    enum { GAIN = 5 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == GAINS) {
        u8 fighter = clock_fighter(TIMER_GAINS_MP);
        const Fighter *who = &fighters[fighter];

        start_by_speed(TIMER_GAINS_MP, fighter, who->gear_states[0]);
        clock_is_served(TIMER_GAINS_MP);
        if (!last_round(&clocks[TIMER_GAINS_MP][fighter]) || (who->states[ROW_FALLEN] & STATE_FALLEN)
            || !(states_of(who, ROW_BARRIERS) & STATE_GAINS_MP)) {
            return flow_done();
        }
        BattleShowPoints(0, fighter, GAIN, POINTS_MP_GAIN);
        BattleEnterResult(0, fighter, -GAIN, true);
        step->at = SHOWN;
    }
    return show_change() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}

/*
 * @routine C1:895B BattleShowMessage
 * WHAT IT DOES: Plays one of the techniques that are only pictures, or with TECHNIQUE_NUMBERS_ONLY only the changes of
 * points that are waiting, and then takes those off the fighters' points.
 */
Flow BattleShowMessage(u8 technique)
{
    enum { ORDERS, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == ORDERS) {
        battle_action = (BattleAction){
            .kind = ACTION_TECHNIQUE, .number = technique, .partners = { FIGHTER_NONE, FIGHTER_NONE },
        };
        step->at = SHOWS;
    }
    return BattleShowActionAndSettle() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}
