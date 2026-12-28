/* object_move.c: objects moving on the map: a step of the frame added to the place, and the place on the screen that
   comes of it. */
#include "field/field_objects.h"

/* One way of a step for an object that must stay in its tile: a step out of it is not made, and the walk is over. */
static u16 step_in_tile(FieldObject *object, u16 place, s16 step)
{
    u16 to = (u16)(place + step);

    if (to >> 8 != place >> 8) {
        object->steps_left = 0;
        return place;
    }
    return to;
}

/*
 * @routine C0:AA07 ObjectMove, C0:AAFD ObjectMoveMember, C0:AAC7 ObjectMoveInArc
 * WHAT IT DOES: Moves an object by its step, as long as its walk lasts.
 * HOW: One that falls or jumps goes wherever its step leads, and its step down grows every frame. So do the party's
 *   three, without the growing. All others may leave their tile only if walk_state allows it: 1 to 127 allow it for
 *   one step, 128 and more for good; without it a step over the tile's edge is left out and ends the walk.
 */
void ObjectMove(FieldObject *object)
{
    enum { ANY_EDGE = 0x80 };

    if (object->steps_left == 0) {
        return;
    }
    object->steps_left--;
    if (object->jumps) {
        object->step_y = (s16)(object->step_y + object->fall);
    } else if (!object_is_party(object)) {
        if (object->walk_state == 0) {
            object->x = step_in_tile(object, object->x, object->step_x);
            object->y = step_in_tile(object, object->y, object->step_y);
            return;
        }
        if (object->walk_state < ANY_EDGE) {
            object->walk_state = 0;
        }
    }
    object->x = (u16)(object->x + object->step_x);
    object->y = (u16)(object->y + object->step_y);
}

/*
 * @routine C0:AB45 ObjectScreenPlace
 * WHAT IT DOES: Works out where on the original's screen an object stands, in dots. A place left of the map or above
 *   it is below 0.
 */
void ObjectScreenPlace(FieldObject *object)
{
    const MapLayer *view = &field_map.layers[LAYER_1];

    object->screen_x = (s16)(((s16)object->x >> 4) - view->x);
    object->screen_y = (s16)(((s16)object->y >> 4) - view->y);
}
