/* way_measures.c: a way over the field measured, before a script sends somebody along it. */
#include <stdlib.h>

#include "btlgfx/btlgfx_ways.h"

enum { DOT = 256 };                     /* the steps of a way are counted in parts of a dot */

/*
 * @routine C1:6549 BattleGfxWayQuarter
 * WHAT IT DOES: The point at the end of the first quarter of a way.
 */
Point BattleGfxWayQuarter(Point from, Point to)
{
    /* cut towards the start, on either side of it */
    return (Point){ (s16)(from.x + (to.x - from.x) / 4), (s16)(from.y + (to.y - from.y) / 4) };
}

/* A part of a dot for each dot of the longer side. */
static s16 share_of(int way, int longer)
{
    int share = abs(way) * DOT / longer;

    return (s16)(way < 0 ? -share : share);
}

/*
 * @routine C1:65BA BattleGfxWaySteps
 * WHAT IT DOES: Divides a way into steps of one dot along its longer side, with the right part of a dot along the
 *   shorter one.
 */
WayMeasure BattleGfxWaySteps(Point from, Point to)
{
    int across = to.x - from.x, down = to.y - from.y;
    bool longer_down = abs(down) > abs(across);
    int longer = longer_down ? abs(down) : abs(across);

    if (longer == 0) {
        return (WayMeasure){ 0 };
    }
    return (WayMeasure){
        .step_x = share_of(across, longer), .step_y = share_of(down, longer), .longer = (u16)longer,
        .longer_down = longer_down
    };
}

/*
 * @routine C1:6671 BattleGfxWayPeak
 * WHAT IT DOES: Divides the way of a high leap into 64 steps, and notes for the one who is to meet the leaper in the
 *   air where that is, above the middle of the way, and how many frames the leaper needs to get there.
 */
WayMeasure BattleGfxWayPeak(Point from, Point to)
{
    enum { STEPS = 64, HEIGHT = 64, FRAMES_UP = 36 };
    int across = to.x - from.x, down = to.y - from.y;
    int peak = from.y + down / 2 - HEIGHT;

    leap_peak = (Point){ (s16)(from.x + across / 2), (s16)(peak < 0 ? 0 : peak) };
    leap_wait = FRAMES_UP;
    return (WayMeasure){
        .step_x = (s16)(across * (DOT / STEPS)), .step_y = (s16)(down * (DOT / STEPS)), .longer = STEPS,
        .longer_down = abs(down) > abs(across)
    };
}
