/* healing.c: healing in the menus: giving hit points and magic points back, and the numbers that jump up over the
   figures of those who got some. */
#include "data/field_numbers_tables.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

Healing healing;
u8 target_row, target_first_row;
bool target_has_points, target_can_use;
s16 numbers_shown[2][PARTY];

enum { NUMBER_HP, NUMBER_MP, NUMBER_KINDS };
enum { NUMBER_FIRST_COLOUR = SPRITE_COLOURS + 4, NUMBER_COLOURS = 4 };

/* ---- the healing ---- */

/*
 * @routine C2:8ECC MenuHealAmounts
 * WHAT IT DOES: Works out how much each of the three gets back, for both kinds: so many times the strength.
 * HOW: Unless it is always the same each gets a little more by chance: the strength and one, times a number from the
 * table of random numbers, of which it is a part in 256. The numbers follow each other from the frame count on.
 */
static void MenuHealAmounts(u16 amounts[NUMBER_KINDS][PARTY])
{
    enum { AMOUNTS = NUMBER_KINDS * PARTY, RANDOM_NUMBERS = 256 };

    for (unsigned n = 0; n < AMOUNTS; n++) {
        unsigned amount = healing.strength * healing.times;

        if (!healing.always_the_same) {
            u8 chance = random_numbers[(menu_frame_count + AMOUNTS - 1 - n) % RANDOM_NUMBERS];

            amount += chance * (healing.strength + 1u) / RANDOM_NUMBERS;
        }
        amounts[n / PARTY][n % PARTY] = (u16)amount;
    }
}

/* Gives points back up to the most there can be, and says how many are to be shown. */
static u16 give_back(u16 *points, u16 most, u16 amount)
{
    enum { MOST_SHOWN = 999 };
    unsigned sum;

    if (healing.everything) {
        amount = most;
    }
    if (amount > MOST_SHOWN) {
        amount = MOST_SHOWN;
    }
    sum = (unsigned)*points + amount;
    *points = (u16)(sum < most ? sum : most);
    return amount;
}

static void no_numbers(void)
{
    for (unsigned n = 0; n < PARTY; n++) {
        numbers_shown[NUMBER_HP][n] = NO_NUMBER;
        numbers_shown[NUMBER_MP][n] = NO_NUMBER;
    }
}

/*
 * @routine C2:8E2D MenuHeal
 * @routine C2:8E82 MenuHealHitPoints
 * @routine C2:8EAB MenuHealMagicPoints
 * WHAT IT DOES: Gives hit points, magic points or both back to the chosen character or to the whole party.
 */
static void MenuHeal(void)
{
    u16 amounts[NUMBER_KINDS][PARTY];

    no_numbers();
    MenuHealAmounts(amounts);
    for (unsigned row = 0; row < PARTY && row < party_count; row++) {
        Character *of = &game.characters[member_list[row] % CHARACTERS];

        if (!healing.for_all && row != target_row) {
            continue;
        }
        if (healing.hp) {
            numbers_shown[NUMBER_HP][row] = (s16)give_back(&of->hp, of->hp_most_with_gear, amounts[NUMBER_HP][row]);
        }
        if (healing.mp) {
            numbers_shown[NUMBER_MP][row] = (s16)give_back(&of->mp, of->mp_most, amounts[NUMBER_MP][row]);
        }
    }
}

/*
 * @routine C2:8F55 MenuHealAndShow
 * WHAT IT DOES: Heals and lets the numbers jump up over the figures.
 */
Flow MenuHealAndShow(void)
{
    enum { BEGIN, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == BEGIN) {
        MenuHeal();
        MenuColours(NUMBER_FIRST_COLOUR, menu_number_colours, NUMBER_COLOURS);
        step->at = SHOWING;
    }
    if (MenuShowNumbers() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* A 1 jumps up over the figure of the one in target_row, for a figure that was raised by one for good. */
Flow MenuShowRise(void)
{
    enum { BEGIN, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == BEGIN) {
        no_numbers();
        numbers_shown[NUMBER_HP][target_row % PARTY] = 1;
        MenuColours(NUMBER_FIRST_COLOUR, menu_letter_colours, NUMBER_COLOURS);
        step->at = SHOWING;
    }
    if (MenuShowNumbers() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* ---- the numbers ---- */

/*
 * @routine C2:8F6C MenuShowNumbers
 * WHAT IT DOES: Lets numbers_shown jump up over the figures, and waits until they have gone.
 */
Flow MenuShowNumbers(void)
{
    enum { BEGIN, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == BEGIN) {
        MenuTaskStart(SLOT_NUMBERS, TASK_NUMBERS);
        step->at = SHOWING;
        return flow_wait();
    }
    return MenuTaskRuns(SLOT_NUMBERS) ? flow_wait() : flow_done();
}

/*
 * @routine C2:9093 MenuDrawNumber
 * WHAT IT DOES: Draws one number over a figure, so many dots above it and in the middle of it. Hands back the next free
 * sprite.
 */
static unsigned MenuDrawNumber(unsigned sprite, unsigned number, const MenuFigure *over, u8 height)
{
    enum { TEN = 10, DIGIT_DOTS = 8, IN_FRONT = 3 };
    unsigned digits = 1;

    for (unsigned rest = number / TEN; rest != 0; rest /= TEN) {
        digits++;
    }
    for (unsigned n = digits; n-- != 0; number /= TEN) {
        picture.sprites[sprite++] = (Sprite){
            .x = (s16)(over->x + (int)(n * DIGIT_DOTS) - (int)(digits * DIGIT_DOTS / 2)), .y = (s16)(over->y - height),
            .tile = (u16)(SPRITE_TILE_DIGITS + number % TEN), .priority = IN_FRONT, .shown = true
        };
    }
    return sprite;
}

static bool any_number(unsigned kind)
{
    for (unsigned row = 0; row < PARTY; row++) {
        if (numbers_shown[kind][row] != NO_NUMBER) {
            return true;
        }
    }
    return false;
}

/* How high the numbers are in a frame, by a list for each kind; 0 when it is over. */
static u8 height_in_frame(unsigned kind, unsigned frame)
{
    enum { MP_HEIGHTS = 42, HEIGHTS_END = 255 };
    unsigned at = (kind == NUMBER_MP ? MP_HEIGHTS : 0) + frame;
    u8 height = at < NUMBER_HEIGHTS ? menu_number_heights[at] : HEIGHTS_END;

    return height != HEIGHTS_END ? height : 0;
}

/*
 * @routine C2:9016 MenuNumbersTask
 * @routine C2:9047 MenuJumpNumbers
 * WHAT IT DOES: The task that lets the numbers jump up and stand for a while: first the hit points, then the magic
 * points, each with a sound of its own.
 */
Flow MenuNumbersTask(void)
{
    static const u8 sounds[NUMBER_KINDS] = { 6, 7 };
    struct { u8 kind, frame; } *k;
    unsigned sprite = SPRITES_NUMBERS;

    (void)FLOW_ENTER(k);
    while (k->kind < NUMBER_KINDS && (!any_number(k->kind) || height_in_frame(k->kind, k->frame) == 0)) {
        k->kind++;
        k->frame = 0;
    }
    if (k->kind == NUMBER_KINDS) {
        return flow_done();
    }
    if (k->frame == 0) {
        MenuSoundLowerVoices(sounds[k->kind]);
    }
    for (unsigned row = 0; row < PARTY && row < party_count; row++) {
        if (numbers_shown[k->kind][row] != NO_NUMBER) {
            sprite = MenuDrawNumber(sprite, (unsigned)numbers_shown[k->kind][row],
                                    &menu_figures[member_list[row] % CHARACTERS],
                                    height_in_frame(k->kind, k->frame));
        }
    }
    k->frame++;
    return flow_wait();
}
