/* script_numbers.c: the animation scripts' command that lets the numbers of hits and cures bounce over the fighters. */
#include "btlgfx/btlgfx_scripts.h"

enum { DIGITS = 4 };

/* The tiles of the word for a miss, by the numbers that digits have too. */
enum { SECOND_HALF = 0x100, TILE_MISS_LEFT = 0x9A, TILE_MISS_RIGHT = 0x9B };

/* From a fighter's place to each of the four digits, by how many of the first are left out. */
static const s8 digit_columns[DIGITS][DIGITS] = {
    { -16, -8, 0, 8 }, { -20, -12, -4, 4 }, { -24, -16, -8, 0 }, { -28, -20, -12, -4 }
};

static bool numbers_made;               /* the second of the command's three steps is done */

/* Nothing of the numbers before, and the action's colours stand still from here on. */
static void clear_numbers(void)
{
    for (unsigned fighter = 0; fighter < FIGHTERS; fighter++) {
        figures[fighter].number.on = false;
    }
    for (unsigned loop = 0; loop < COLOUR_LOOPS; loop++) {
        colour_loops[loop].on = false;
    }
}

/* Where a fighter's number begins: at their place, or in the middle of a tall enemy's body. */
static Point number_place(unsigned fighter)
{
    const Mover *mover = figure_mover(fighter);
    const BattleFigure *figure = &figures[fighter];

    if (!figure->number_on_body) {
        return (Point){ mover->x, mover->y };
    }
    return (Point){ (s16)(mover->x + figure->body_x), (s16)(mover->y + figure->body_y) };
}

static unsigned places_left_out(unsigned points)
{
    return points < 10 ? 3 : points < 100 ? 2 : points < 1000 ? 1 : 0;
}

/* Makes the four digits of one fighter's number, or the word for a miss, in the middle over the place. */
static void make_number(unsigned fighter, const ShownPoints *shown)
{
    BattleFigure *figure = &figures[fighter];
    Point place = number_place(fighter);
    u16 tiles[DIGITS] = { 0, 0, TILE_MISS_LEFT, TILE_MISS_RIGHT };
    unsigned left_out = 2;
    bool gain = shown->kind == POINTS_HP_GAIN || shown->kind == POINTS_MP_GAIN;

    if (shown->kind == POINTS_NONE) {
        return;
    }
    if (shown->kind != POINTS_MISS) {
        BattleGfxNumberTiles(shown->points, tiles);
        left_out = places_left_out(shown->points);
    }
    if (shown->kind == POINTS_MP_GAIN || shown->kind == POINTS_MP_LOSS) {
        figure->number_bounces_low = true;
    }
    for (unsigned n = 0; n < DIGITS; n++) {
        figure->number.digits[n] = (Sprite){
            .x = (s16)(place.x + digit_columns[left_out][n]), .y = place.y,
            .tile = (u16)(COMMON_TILES + (tiles[n] | SECOND_HALF)),
            .palette = gain ? PALETTE_GAIN : PALETTE_LOSS, .priority = 3, .shown = n >= left_out
        };
    }
    figure->number.on = true;
}

/*
 * @routine C1:5ADB BattleGfxScriptNumbers
 * WHAT IT DOES: Six commands, one for each blow of an action, that show the numbers of points over all fighters. The
 *   script stays at the command until they have bounced and gone.
 * HOW: Three steps: in the first frame what was there is cleared, in the second the digits are made, and then the frame
 *   work moves them (BattleGfxBounceNumbers).
 */
u8 BattleGfxScriptNumbers(unsigned part, const u8 *command)
{
    enum { PAGE = 0x07 };

    (void)part;
    if (!action_show.numbers_shown) {
        action_show.numbers_shown = true;
        numbers_made = false;
        clear_numbers();
        return 0;
    }
    if (!numbers_made) {
        numbers_made = true;
        action_show.number_step = 0;
        action_show.number_page = command[0] & PAGE;
        for (unsigned fighter = 0; fighter < FIGHTERS; fighter++) {
            make_number(fighter, &shown_points[action_show.number_page][fighter]);
        }
        action_show.numbers_bounce = true;
        return 0;
    }
    if (action_show.numbers_bounce) {
        return 0;
    }
    action_show.numbers_shown = false;
    return 1;
}
