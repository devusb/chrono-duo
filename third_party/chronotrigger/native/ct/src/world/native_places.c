/* native_places.c: some of the scripts' routines for places and speeds, and the coasts where the Epoch cannot land. */
#include "data/world_figures_tables.h"
#include "world/world_craft.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

/*
 * @routine C6:E2B5 WorldLayer3DriftFaster
 *
 * WHAT IT DOES: Layer 3 drifts by the object's speed, along with the party, and ever faster.
 */
void WorldLayer3DriftFaster(WorldObject *object, s32 given)
{
    enum { MORE_ACROSS = 0x0DDB, MORE_DOWN = 0x0800 };
    Layer *layer = &picture.layer[LAYER_3];

    (void)given;
    object->x = (u16)object->x + object->x_speed;
    object->y = (u16)object->y + object->y_speed;
    layer->scroll_x = (s16)(layer->scroll_x + world_whole(object->x) + world_map.moved_x);
    layer->scroll_y = (s16)(layer->scroll_y + world_whole(object->y) + world_map.moved_y);
    layer->scroll_x_part = (u8)(object->x >> 8);
    layer->scroll_y_part = (u8)(object->y >> 8);
    world_map.moved_x = 0;
    world_map.moved_y = 0;
    object->x_speed += MORE_ACROSS;
    object->y_speed += MORE_DOWN;
}

/*
 * @routine C6:E694 WorldPlaceByChanceInView
 *
 * WHAT IT DOES: Puts the object somewhere in the middle of what is seen.
 */
void WorldPlaceByChanceInView(WorldObject *object, s32 given)
{
    enum { ACROSS = 0x7F, DOWN = 0x3F, LEFT = 0x40, TOP = 0x60 };
    int x = (world_map.layers[1].x & ~7) + LEFT + (WorldChanceNumber() & ACROSS);
    int y = TOP + (WorldChanceNumber() & DOWN);

    (void)given;
    world_put_object(object, x, y);
}

/*
 * @routine C6:E77F WorldSpeedUpBySlot
 *
 * WHAT IT DOES: The object falls faster, by the 16.16 number in the first four of its own.
 */
void WorldSpeedUpBySlot(WorldObject *object, s32 given)
{
    u32 more = (u16)world_number_pair(object, 0) | (u32)(u16)world_number_pair(object, 2) << 16;

    (void)given;
    object->y_speed = (s32)((u32)object->y_speed + more);
}

/*
 * @routine C6:E797 WorldEpochMayNotLand
 * @routine C6:E7CA WorldNoLandingWorld0
 * @routine C6:E7D2 WorldNoLandingWorld1
 * @routine C6:E7DA WorldNoLandingNowhere
 * @routine C6:E7DC WorldNoLandingWorld3
 * @routine C6:E7E4 WorldNoLandingWorld4
 * @routine C6:E7EA WorldIsInBox
 * @routine C6:E74E WorldWhereToBox
 *
 * WHAT IT DOES: Whether a place is in the part of its world where the Epoch must not land, however good the ground is.
 */
bool WorldEpochMayNotLand(Spot place)
{
    /* small tiles; the last ones are not part of it */
    static const struct { u8 left, right, top, foot; } closed[WORLDS] = {
        { 0x41, 0x72, 0x64, 0x7F }, { 0x60, 0x6E, 0x76, 0x7F }, { 0, 0, 0, 0 }, { 0x00, 0x0E, 0x00, 0x34 },
        { 0x00, 0x20, 0x60, 0x7F }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }
    };
    unsigned column = place.x / 8u, row = place.y / 8u;
    unsigned world = world_map.number;

    return column >= closed[world].left && column < closed[world].right && row >= closed[world].top
        && row < closed[world].foot;
}
