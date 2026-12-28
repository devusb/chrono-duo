/*
 * path_circles.c: movers that go round a point, on a circle or on an oval half as high as it is wide, those that walk
 * on in one direction, and figures that shake.
 *
 * A figure stands in the middle of its circle, and the way from there is its shift, so that its shadow stays; an effect
 * sprite is put on the circle itself.
 */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_ways.h"

/* So far from a middle at an angle; `height` is the size of the way down. */
static Point way_round(u8 angle, int width, int height)
{
    return (Point){ BattleGfxSineTimes((u8)(angle + QUARTER_TURN), width), BattleGfxSineTimes(angle, height) };
}

/* ---- walking on ---- */

/* What a mover may not come closer to the picture's sides and its top than. */
enum { MARGIN = 16 };

static bool is_at_edge(Point place, int left, int right, int top, int bottom)
{
    return place.x < left + MARGIN || place.x > right - MARGIN || place.y < top + MARGIN || place.y > bottom;
}

/*
 * One step of a walk. It is over at the picture's edge, or when its steps are done. In a picture that is wider or
 * higher than the original's the mover goes on to that picture's edge: what the original stopped at its own edge, and
 * so out of sight, does not stop in the middle of the picture, and the steps out there are not counted. Whoever set out
 * at the original's edge does not walk, as it was.
 */
static void walk_on(Mover *mover)
{
    Point place = mover_place(mover), way;
    bool is_out;

    if (mover->over) {
        return;
    }
    is_out = is_at_edge(place, 0, SCREEN_WIDTH - 1, 0, SCREEN_LINES - 1);
    if (is_at_edge(place, battle_first_column(), battle_last_column(), battle_first_line(), battle_last_line())
        || (is_out && mover->walked == 0) || (!is_out && --mover->steps_left == 0)) {
        mover->over = true;
        return;
    }
    if (mover->walked + mover->speed > UINT8_MAX) {     /* it is measured anew from here */
        mover->from = place;
        mover->walked = 0;
    }
    mover->walked = (u8)(mover->walked + mover->speed);
    mover->heading = mover->walk_heading;
    way = way_round(mover->walk_heading, mover->walked, mover->walked);
    mover->x = (s16)(mover->from.x + way.x);
    mover->y = (s16)(mover->from.y + way.y);
}

/*
 * @routine CF:F194 BattleGfxFigureFlyOut
 * WHAT IT DOES: Moves a figure a step on in its direction, until its steps are done or it comes to the picture's edge.
 */
void BattleGfxFigureFlyOut(unsigned number)
{
    walk_on(figure_mover(number));
}

/*
 * @routine CF:F61F BattleGfxEffectFlyOut
 * WHAT IT DOES: The same for an effect sprite.
 */
void BattleGfxEffectFlyOut(unsigned number)
{
    walk_on(sprite_mover(number));
}

/* ---- round a point ---- */

/* The angle's next step. `half_as_high` for an oval. Answers how far from the middle the mover is then. */
static Point turn_on(Mover *mover, bool half_as_high)
{
    int radius = mover->circle.radius;

    mover->circle.angle = (u8)(mover->circle.angle + mover->circle.turn);
    if (--mover->circle.steps == 0) {
        mover->over = true;
    }
    return way_round(mover->circle.angle, radius, half_as_high ? radius / 2 : radius);
}

static void turn_figure(unsigned number, bool half_as_high)
{
    Mover *mover = figure_mover(number);
    Point way;

    if (mover->over) {
        return;
    }
    way = turn_on(mover, half_as_high);
    figures[number].shift_x = (s8)way.x;
    figures[number].shift_y = (s8)way.y;
}

static void turn_sprite(Mover *mover, bool half_as_high)
{
    Point way = turn_on(mover, half_as_high);

    mover->x = (s16)(mover->circle.middle.x + way.x);
    mover->y = (s16)(mover->circle.middle.y + way.y);
}

/*
 * @routine CF:F1F8 BattleGfxFigureCircle
 * WHAT IT DOES: Moves a figure a step round on its circle.
 */
void BattleGfxFigureCircle(unsigned number)
{
    turn_figure(number, false);
}

/*
 * @routine CF:F354 BattleGfxFigureOval
 * WHAT IT DOES: Moves a figure a step round on its oval.
 */
void BattleGfxFigureOval(unsigned number)
{
    turn_figure(number, true);
}

/*
 * @routine CF:F68D BattleGfxEffectCircle
 * WHAT IT DOES: Moves an effect sprite a step round on its circle.
 */
void BattleGfxEffectCircle(unsigned number)
{
    if (!sprite_mover(number)->over) {
        turn_sprite(sprite_mover(number), false);
    }
}

/*
 * @routine CF:F7FC BattleGfxEffectOrbit
 * WHAT IT DOES: Moves an effect sprite a step round a fighter on an oval: on the lower half of it the sprite is drawn
 *   before him, on the upper half behind him.
 */
void BattleGfxEffectOrbit(unsigned number)
{
    Mover *mover = sprite_mover(number);
    EffectSprite *sprite = &effect_sprites[number];

    if (mover->over) {
        return;
    }
    if (sprite->order_figure < FIGHTERS) {
        sprite->order[sprite->order_figure] = mover->circle.angle < HALF_TURN ? ORDER_BEFORE : ORDER_BEHIND;
    }
    turn_sprite(mover, true);
}

/* ---- shaking ---- */

static void shift_figure(BattleFigure *figure, Point shift)
{
    figure->shift_x = (s8)shift.x;
    figure->shift_y = (s8)shift.y;
}

/*
 * @routine CF:F39F BattleGfxShake, CF:F3BA BattleGfxShakeFigure
 * WHAT IT DOES: Shakes a figure: every few frames it is beside its place, in the direction it is heading, or back on
 *   it, until its frames are over. Where the first and the seventh enemy are one body, the seventh goes along.
 */
void BattleGfxShake(unsigned number)
{
    enum { SEVENTH_ENEMY = FIRST_ENEMY + 6 };
    BattleFigure *figure = &figures[number];
    Mover *mover = figure_mover(number);

    if (--figure->shake.frames == 0) {
        shift_figure(figure, (Point){ 0, 0 });
        mover->moving = false;
    } else if (--figure->shake.countdown == 0) {
        figure->shake.countdown = figure->shake.delay;
        figure->shake.other_side = !figure->shake.other_side;
        shift_figure(figure, figure->shake.other_side ? (Point){ 0, 0 }
            : way_round(mover->heading, figure->shake.width, figure->shake.width));
    }
    if (number == FIRST_ENEMY && figure_show.joined_enemy) {
        figures[SEVENTH_ENEMY].shift_x = figure->shift_x;
        figures[SEVENTH_ENEMY].shift_y = figure->shift_y;
    }
}
