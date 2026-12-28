/* epoch_ripple.c: the ground of the dial, which ripples. */
#include <math.h>

#include "world/world_craft.h"

/*
 * @routine C2:6F85 WorldEpochRipple
 * @routine C2:6F92 WorldEpochRippleStart
 * @routine C2:7087 WorldEpochRippleFlow
 *
 * WHAT IT DOES: Lays the dial's ground anew in each frame, bent like the picture in moving water.
 *
 * HOW: Every line sees the ground from an angle of its own, a 256th of a turn on from the one above it, and all of it
 * moves up a line in each frame.
 */
bool WorldEpochRipple(WorldObject *object)
{
    enum { LINES_A_TURN = 256, ROWS_TO_MIDDLE = 112 };
    const float reach = 255.0f / 256, eighth = (float)M_PI / 4;
    int first = picture_first_line(), end = picture_last_line() + 1;
    GroundEdge *edges = picture_ground(&world_dial_ground_tiles, &world_dial_ground_map, first, end);

    picture.ground.outside = GROUND_REPEATS;
    for (int row = first; row <= end; row++) {
        float turn = (float)((row + object->frames) % LINES_A_TURN) * (2.0f * (float)M_PI / LINES_A_TURN);
        float along = reach * cosf(turn), aside = reach * sinf(turn + eighth);
        float right = -(float)SCREEN_WIDTH / 2, down = (float)(row + 1 - ROWS_TO_MIDDLE);

        edges[row] = (GroundEdge){
            .x = along * right + aside * down, .y = aside * right + along * down,
            .across_x = along, .across_y = aside
        };
    }
    return false;
}
