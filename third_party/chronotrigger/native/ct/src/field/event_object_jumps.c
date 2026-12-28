/*
 * event_object_jumps.c: event commands that move an object in one go: jumps, and steps in a direction for a number of
 * frames. The script waits until each is over.
 */
#include <stdlib.h>

#include "data/field_numbers_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"

enum { NOT_CHECKED = 0x80 };            /* walk_state: neither ground nor tile's edge ends the movement */

/* ---- jumps ---- */

/* The object takes off: it is in the air for so many frames. The upward step to begin with is half of what the fall
   takes away again in that time. */
static void take_off(FieldObject *object, u8 frames, u8 fall)
{
    object->fall = fall;
    object->steps_left = frames;
    object->step_y = (s16)(object->step_y - ((frames * fall) >> 1));
    object->command_under_way = true;
    object->jumps = true;
}

/* How many frames so many tiles take at a step. 0: there is no way to go in this direction, or no speed. */
static u8 frames_over(int tiles, int step)
{
    return tiles == 0 || step == 0 ? 0 : (u8)(abs(tiles) * TILE_PLACES / abs(step));
}

/* A jump that has begun: true when it is over. */
static bool has_landed(FieldObject *object)
{
    if (object->steps_left != 0) {
        return false;
    }
    object->command_under_way = false;
    object->jumps = false;
    return true;
}

/*
 * @routine C0:4D06 EventJumpToTile
 * WHAT IT DOES: Command $7A: the object jumps to a tile, in an arc.
 * HOW: The time in the air is what the way across takes at the object's speed, or the way down if there is none across;
 *   for a jump on the spot it is the command's last byte. That byte is also how much more the object falls each frame.
 */
EventNext EventJumpToTile(u16 at)
{
    FieldObject *object = OBJECT_NOW;
    TileSpot from = { object_column(object), object_row(object) };
    TileSpot to = { EventByte((u16)(at + 1)), EventByte((u16)(at + 2)) };
    u8 fall = EventByte((u16)(at + 3));
    bool across, down;

    if (object->command_under_way) {
        return has_landed(object) ? event_go_on((u16)(at + 4)) : event_stop(at);
    }
    ObjectStepByDirection(object, ObjectDirectionTo(from, to));
    across = to.column != from.column && object->step_x != 0;
    down = to.row != from.row && object->step_y != 0;
    if (across) {
        take_off(object, frames_over(to.column - from.column, object->step_x), fall);
    } else if (down) {
        take_off(object, frames_over(to.row - from.row, object->step_y), fall);
    } else {
        take_off(object, fall, fall);
    }
    return event_stop(at);
}

/*
 * @routine C0:4E25 EventJumpBySpeed
 * WHAT IT DOES: Command $7B: the object jumps with the steps the command gives, across and down, falls so much more
 *   each frame, and has landed after so many frames.
 */
EventNext EventJumpBySpeed(u16 at)
{
    FieldObject *object = OBJECT_NOW;

    if (object->command_under_way) {
        return has_landed(object) ? event_go_on((u16)(at + 5)) : event_stop(at);
    }
    object->step_x = (s8)EventByte((u16)(at + 1));
    object->step_y = (s8)EventByte((u16)(at + 2));
    object->fall = EventByte((u16)(at + 3));
    object->steps_left = EventByte((u16)(at + 4));
    object->command_under_way = true;
    object->jumps = true;
    return event_stop(at);
}

/* ---- in a direction ---- */

/* The movement goes on, or is over and the script with it. */
static bool is_over(FieldObject *object)
{
    if (object->steps_left != 0) {
        return false;
    }
    object->command_under_way = false;
    return true;
}

static void go_in_direction(FieldObject *object, u8 direction, u8 frames)
{
    object->walk_state = NOT_CHECKED;
    object->steps_left = frames;
    object->command_under_way = true;
    ObjectStepOnGround(object, direction);
}

/*
 * @routine C0:4E73 EventMoveInDirection
 * WHAT IT DOES: Command $92: the object walks in a direction, one of 256, for so many frames, facing that way, and then
 *   stands.
 */
EventNext EventMoveInDirection(u16 at)
{
    FieldObject *object = OBJECT_NOW;
    u8 direction = EventByte((u16)(at + 1));

    if (object->command_under_way) {
        if (!is_over(object)) {
            return event_stop(at);
        }
        ObjectAnimateStand(object);
        return event_go_on((u16)(at + 3));
    }
    object->facing = facing_of_angle[direction];
    go_in_direction(object, direction, EventByte((u16)(at + 2)));
    ObjectAnimateWalk(object);
    return event_stop(at);
}

static EventNext slide(u16 at, u8 direction, u8 frames)
{
    FieldObject *object = OBJECT_NOW;

    if (object->command_under_way) {
        return is_over(object) ? event_go_on((u16)(at + 3)) : event_stop(at);
    }
    go_in_direction(object, direction, frames);
    return event_stop(at);
}

/*
 * @routine C0:4EC7 EventSlideInDirection
 * WHAT IT DOES: Command $9C: the object moves in a direction for so many frames, without turning or walking.
 */
EventNext EventSlideInDirection(u16 at)
{
    return slide(at, EventByte((u16)(at + 1)), EventByte((u16)(at + 2)));
}

/*
 * @routine C0:4F0A EventSlideByVariables
 * WHAT IT DOES: Command $9D: the same, with direction and time from two of the script's variables.
 */
EventNext EventSlideByVariables(u16 at)
{
    return slide(at, (u8)*EventVariableAt((u16)(at + 1)), (u8)*EventVariableAt((u16)(at + 2)));
}
