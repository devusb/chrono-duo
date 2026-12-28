/*
 * path_lines.c: straight ways, and leaps along them, for figures and for effect sprites.
 *
 * A mover's way is a step across and one down, added up in parts of a dot; the whole dots are added to the place it
 * started from. A leap is a height besides: it rises by a speed that shrinks with every step, falls by one that grows,
 * and bounces when that has run over. Speed and height are in 1/65536 dot. The height counts twice, unless the mover
 * asks for the single one.
 */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_ways.h"

enum { FULL_SPEED = 0xFFFF, HEIGHT_BITS = 16, HIGH_LEAP_STEPS = 4 };

/* One step along the ground. */
static void go_along(Mover *mover)
{
    mover->moved_x += mover->step_x;
    mover->moved_y += mover->step_y;
}

static Point place_on_way(const Mover *mover)
{
    return (Point){ (s16)(mover->from.x + (mover->moved_x >> 8)), (s16)(mover->from.y + (mover->moved_y >> 8)) };
}

static void put_at(Mover *mover, Point place)
{
    mover->x = place.x;
    mover->y = place.y;
}

/* The leap's speed changes by the gravity, and at the top and at a bounce it turns round. Says whether this is the top.
   */
static bool turn_leap(Mover *mover)
{
    if (!mover->falling) {
        if (mover->rise < mover->gravity) {
            mover->rise = 0;
            mover->falling = true;
            return true;
        }
        mover->rise -= mover->gravity;
        return false;
    }
    mover->rise += mover->gravity;
    if (mover->rise > FULL_SPEED) {
        mover->rise = mover->first_rise;
        mover->falling = false;
    }
    return false;
}

/* So many steps of the leap. Says whether it came to its top. */
static bool leap_on(Mover *mover, unsigned steps)
{
    bool top = false;

    while (steps-- > 0) {
        top |= turn_leap(mover);
        mover->height += mover->falling ? -mover->rise : mover->rise;
    }
    return top;
}

/* How far down from the ground the mover is seen: below 0 for up. */
static int leap_shift(const Mover *mover)
{
    int dots = mover->height >> HEIGHT_BITS;

    if (mover->leap_height == 0) {
        dots *= 2;
    }
    return mover->leap_downwards ? dots : -dots;
}

static s8 shift_of_figure(int dots)
{
    return (s8)(dots < -128 ? -128 : dots > 127 ? 127 : dots);
}

/* One step less of a number of steps that are left. Says whether that was the last. */
static bool last_step(u8 *left)
{
    return *left == 0 || --*left == 0;
}

/* ---- straight ways ---- */

static void step_line(Mover *mover)
{
    if (mover->over) {
        return;
    }
    if (mover->line_steps != 0) {
        go_along(mover);
        put_at(mover, place_on_way(mover));
    }
    mover->over = last_step(&mover->line_steps);
}

/*
 * @routine CF:F03E BattleGfxFigureLine
 * WHAT IT DOES: Moves a figure one step along a straight line, and marks it as arrived after the last.
 */
void BattleGfxFigureLine(unsigned number)
{
    step_line(figure_mover(number));
}

/*
 * @routine CF:F4B2 BattleGfxEffectLine
 * WHAT IT DOES: The same for an effect sprite.
 */
void BattleGfxEffectLine(unsigned number)
{
    step_line(sprite_mover(number));
}

/* ---- leaps along a line ---- */

/*
 * @routine CF:F087 BattleGfxFigureLeapLine
 * WHAT IT DOES: Moves a figure one step along a straight line while it leaps, upwards or downwards.
 * HOW: The height becomes the figure's shift, so that its shadow stays on the ground. For each step on the ground the
 *   leap has as many as the step has dots.
 */
void BattleGfxFigureLeapLine(unsigned number)
{
    Mover *mover = figure_mover(number);
    BattleFigure *figure = &figures[number];

    if (mover->over) {
        return;
    }
    if (mover->leap_steps != 0) {
        go_along(mover);
        leap_on(mover, mover->speed);
        put_at(mover, place_on_way(mover));
        figure->shift_y = shift_of_figure(leap_shift(mover));
    }
    if (last_step(&mover->leap_steps)) {
        figure->shift_y = 0;
        mover->over = true;
    }
}

/* An effect sprite has no shadow, so the height goes into its place. */
static void put_sprite(Mover *mover)
{
    Point place = place_on_way(mover);

    place.y = (s16)(place.y + leap_shift(mover));
    put_at(mover, place);
}

/*
 * @routine CF:F503 BattleGfxEffectLeapLine
 * WHAT IT DOES: Moves an effect sprite one step along a straight line while it leaps, upwards or downwards.
 */
void BattleGfxEffectLeapLine(unsigned number)
{
    Mover *mover = sprite_mover(number);

    if (mover->over) {
        return;
    }
    if (mover->leap_steps != 0) {
        go_along(mover);
        leap_on(mover, mover->speed);
        put_sprite(mover);
    }
    mover->over = last_step(&mover->leap_steps);
}

/* ---- high leaps ---- */

/* Whether the mover has gone further along the ground than its goal lies. */
static bool is_past_goal(const Mover *mover)
{
    s32 way_x = (mover->goal.x - mover->from.x) * 256, way_y = (mover->goal.y - mover->from.y) * 256;

    return (way_x > 0 && mover->moved_x > way_x) || (way_x < 0 && mover->moved_x < way_x)
        || (way_y > 0 && mover->moved_y > way_y) || (way_y < 0 && mover->moved_y < way_y);
}

/*
 * One step of a high leap. The script is told three times that the motion is over: at the top, when the mover comes
 * down close to its goal, and when it stands on it. It takes the mark away each time and lets the mover go on.
 * `close` is what the mover itself calls close. Says whether it has moved.
 */
static bool step_high_leap(Mover *mover, bool close)
{
    if (mover->falling) {
        if (mover->leap_part != LEAP_FALLS) {
            if (close || is_past_goal(mover)) {
                mover->over = true;
                mover->leap_part = LEAP_FALLS;
                return false;
            }
        } else if (BattleGfxIsNear(mover_place(mover), mover->goal, 1) || is_past_goal(mover)) {
            mover->over = true;
            return false;
        }
    }
    go_along(mover);
    if (leap_on(mover, HIGH_LEAP_STEPS)) {
        mover->over = true;
        if (mover->leap_part == LEAP_RISES) {
            mover->leap_part = LEAP_IS_ABOVE;
        }
    }
    return true;
}

/*
 * @routine CF:F23D BattleGfxFigureLeapTo
 * WHAT IT DOES: Lets a figure leap high and come down on its goal.
 * HOW: Four steps of the leap for one on the ground. It is close when it is less than 16 dots away and no more than 24
 *   above the ground.
 */
void BattleGfxFigureLeapTo(unsigned number)
{
    enum { CLOSE = 16, LOW = -24 };
    Mover *mover = figure_mover(number);
    BattleFigure *figure = &figures[number];
    bool low = figure->shift_y >= LOW && figure->shift_y < 0;

    if (step_high_leap(mover, low && BattleGfxIsNear(mover_place(mover), mover->goal, CLOSE))) {
        put_at(mover, place_on_way(mover));
        figure->shift_y = shift_of_figure(leap_shift(mover));
    }
}

/*
 * @routine CF:F6E2 BattleGfxEffectLeapTo
 * WHAT IT DOES: The same for an effect sprite, for which less than 24 dots away is close.
 */
void BattleGfxEffectLeapTo(unsigned number)
{
    enum { CLOSE = 24 };
    Mover *mover = sprite_mover(number);

    if (step_high_leap(mover, BattleGfxIsNear(mover_place(mover), mover->goal, CLOSE))) {
        put_sprite(mover);
    }
}
