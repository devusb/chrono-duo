/* map_scroll_limits.c: where the view has to stop: at the map's limits, and while the leader is away from the middle of
   the original's screen. */
#include "field/field_objects.h"

/* The leader's place on the screen when the view goes along with it. */
enum { MIDDLE_X = 0x80, MIDDLE_Y = 0x88 };

/* Whether the view must not go to the right, or down. `edge` is the edge that leads, in units of 8 dots, `dot` where in
   a tile the view stands. */
static bool stops_onward(u8 edge, u8 limit, int dot, int dots, u8 leader, u8 middle)
{
    u8 tile = edge >> 1;

    if (tile > limit) {
        return true;
    }
    if (tile == limit) {
        return dot + dots >= TILE_DOTS;         /* in the limit's own tile, up to its end */
    }
    return middle >= leader;                    /* it waits until the leader has come to the middle */
}

/* Whether it must not go to the left, or up. */
static bool stops_back(u8 edge, u8 limit, int dot, int dots, u8 leader, u8 middle)
{
    u8 tile = edge >> 1;

    if (tile < limit) {
        return true;
    }
    if (tile == limit) {
        return dot - dots < 0;
    }
    return leader >= middle;
}

/*
 * @routine C0:99DE MapViewStepAtLimits, C0:9A1F MapViewStopsDown, C0:9A3D MapViewStopsUp, C0:9A60 MapViewStopsRight,
 *   C0:9A7E MapViewStopsLeft
 * WHAT IT DOES: Takes away the part of the frame's step that the view must not make: past a limit it stands still, in
 *   the limit's own tile it goes to the tile's end and no further, and elsewhere it waits until the leader has come to
 *   the middle of the screen.
 */
void MapViewStepAtLimits(void)
{
    const FieldObject *leader = party_object(0);
    const ScrollLimits *limits = &field_map.limits;
    int dot_x = field_map.layers[LAYER_1].x & (TILE_DOTS - 1), dot_y = field_map.layers[LAYER_1].y & (TILE_DOTS - 1);
    int x = walk_step.x, y = walk_step.y;
    u8 at_x, at_y;

    if (leader == NULL) {
        walk_step.x = walk_step.y = 0;
        return;
    }
    at_x = (u8)leader->screen_x;
    at_y = (u8)leader->screen_y;
    if ((x > 0 && stops_onward(MapViewRight(), limits->right, dot_x, x / STEP_DOT, at_x, MIDDLE_X))
        || (x < 0 && stops_back(MapViewLeft(), limits->left, dot_x, -x / STEP_DOT, at_x, MIDDLE_X))) {
        walk_step.x = 0;
    }
    if ((y > 0 && stops_onward(MapViewBottom(), limits->bottom, dot_y, y / STEP_DOT, at_y, MIDDLE_Y))
        || (y < 0 && stops_back(MapViewTop(), limits->top, dot_y, -y / STEP_DOT, at_y, MIDDLE_Y))) {
        walk_step.y = 0;
    }
}
