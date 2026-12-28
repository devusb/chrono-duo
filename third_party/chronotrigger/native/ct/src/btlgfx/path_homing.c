/*
 * path_homing.c: movers that fly to their goal in a curve: they turn towards it a little with every step, and once they
 * look straight at it they go on looking at it.
 */
#include "btlgfx/btlgfx_ways.h"

/* The direction for this step: turned towards the goal's by up to so many parts of a turn. */
static u8 turn_to_goal(Mover *mover, u8 goal)
{
    u8 angle = mover->homing.angle;

    if (mover->homing.straight || angle == goal) {
        return goal;
    }
    for (unsigned step = 0; step < mover->speed; step++) {
        angle = (u8)(mover->homing.shrinks ? angle - 1 : angle + 1);
        if (angle == goal) {
            mover->homing.straight = true;
            break;
        }
    }
    return angle;
}

/* One step of a curve. Above the screen or left of it the mover aims as from its edge, which keeps the curves as wide
   as they are meant to be. */
static void home_in(Mover *mover)
{
    Point place = { mover->x < 0 ? 0 : mover->x, mover->y < 0 ? 0 : mover->y };
    enum { NEAR = 16 };

    if (BattleGfxIsNear(place, mover->goal, NEAR)) {
        mover->over = true;
        return;
    }
    mover->homing.angle = turn_to_goal(mover, BattleGfxAngleBetween(place, mover->goal));
    mover->facing = BattleGfxFacingOf(mover->homing.angle);
    mover->x = (s16)(mover->x + BattleGfxSineTimes((u8)(mover->homing.angle + QUARTER_TURN), mover->speed));
    mover->y = (s16)(mover->y + BattleGfxSineTimes(mover->homing.angle, mover->speed));
}

/*
 * @routine CF:F405 BattleGfxFigureHoming
 * WHAT IT DOES: Moves a figure a step along its curve, until it is less than 16 dots from its goal.
 */
void BattleGfxFigureHoming(unsigned number)
{
    home_in(figure_mover(number));
}

/*
 * @routine CF:F884 BattleGfxEffectHoming
 * WHAT IT DOES: The same for an effect sprite.
 */
void BattleGfxEffectHoming(unsigned number)
{
    home_in(sprite_mover(number));
}
