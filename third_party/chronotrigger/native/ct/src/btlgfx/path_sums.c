/* path_sums.c: whether a mover has come close to its goal. */
#include <stdlib.h>

#include "btlgfx/btlgfx_ways.h"

/*
 * @routine CF:F957 BattleGfxIsNear
 * WHAT IT DOES: Whether a place is less than so many dots from a goal, both across and down.
 */
bool BattleGfxIsNear(Point place, Point goal, int limit)
{
    return abs(place.x - goal.x) < limit && abs(place.y - goal.y) < limit;
}
