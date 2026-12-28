/* object_ahead.c: what stands in an object's way: the search for another solid object just ahead, and four small tests
   of where an object is by the limits of the scrolling. */
#include "field/field_objects.h"

/*
 * @routine C0:5B63 ObjectReachedLowerEdge
 * WHAT IT DOES: Tells whether an object stands below the row that is the scrolling's lower limit.
 */
bool ObjectReachedLowerEdge(const FieldObject *object)
{
    return object_row(object) >= field_map.limits.bottom + 1;
}

/*
 * @routine C0:5B71 ObjectReachedUpperEdge
 * WHAT IT DOES: Tells whether an object stands at or above the row under the scrolling's upper limit.
 */
bool ObjectReachedUpperEdge(const FieldObject *object)
{
    return field_map.limits.top + 1 >= object_row(object);
}

/*
 * @routine C0:5B79 ObjectReachedRightEdge
 * WHAT IT DOES: Tells whether an object stands at or beyond the column that is the scrolling's right limit.
 */
bool ObjectReachedRightEdge(const FieldObject *object)
{
    return object_column(object) >= field_map.limits.right;
}

/*
 * @routine C0:5B86 ObjectReachedLeftEdge
 * WHAT IT DOES: Tells whether an object stands at or before the column that is the scrolling's left limit.
 */
bool ObjectReachedLeftEdge(const FieldObject *object)
{
    return field_map.limits.left >= object_column(object);
}

/*
 * @routine C0:5BFA ObjectAheadUp, C0:5C20 ObjectAheadDown, C0:5C47 ObjectAheadLeft, C0:5C6D ObjectAheadRight,
 *   C0:5C43 ObjectNotAhead
 * WHAT IT DOES: Tells whether another object lies ahead of one: less than a tile further on the way it faces, and less
 *   than a tile to either side.
 */
static bool is_ahead(const FieldObject *object, const FieldObject *other)
{
    int right = (s16)(other->x - object->x), down = (s16)(other->y - object->y);
    int along, aside;

    switch ((Facing)object->facing) {
    case FACE_UP:
        along = -down;
        aside = right;
        break;
    case FACE_DOWN:
        along = down;
        aside = right;
        break;
    case FACE_LEFT:
        along = -right;
        aside = down;
        break;
    default:
        along = right;
        aside = down;
        break;
    }
    return along > 0 && along < TILE_PLACES && aside > -TILE_PLACES && aside < TILE_PLACES;
}

/*
 * @routine C0:5B95 ObjectFindBlocker
 * WHAT IT DOES: Tells whether another solid object stands within a tile ahead of an object, so that it must not walk
 *   on. One that is not on the screen, or that a script lets walk through others, is never held up.
 */
bool ObjectFindBlocker(const FieldObject *object)
{
    if (!object->on_screen || !object->stops_for_objects) {
        return false;
    }
    for (int number = object_count - 1; number > 0; number--) {
        const FieldObject *other = &field_objects[number];

        if (other != object && other->on_screen && !other->out_of_play && other->solid && is_ahead(object, other)) {
            return true;
        }
    }
    return false;
}
