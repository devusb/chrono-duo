/* event_object_facing.c: event commands that turn an object: to one of the four sides, or towards another object. */
#include "data/field_numbers_tables.h"
#include "field/field_events.h"

/*
 * @routine C0:554D EventTurnObject, C0:554B EventFaceSide
 * WHAT IT DOES: Turns an object to one of the four sides; its new picture comes at once. The object at work is done for
 *   this frame, and goes on at `next`.
 */
static EventNext turn(FieldObject *object, u8 side, u16 next)
{
    object->facing = side % FACINGS;
    object->pose_ticks = 0;
    return event_stop(next);
}

/*
 * @routine C0:5535 EventFaceUp
 * WHAT IT DOES: Event command $0F: the object turns to face up.
 */
EventNext EventFaceUp(u16 at)
{
    return turn(OBJECT_NOW, FACE_UP, (u16)(at + 1));
}

/*
 * @routine C0:5539 EventFaceDown
 * WHAT IT DOES: Event command $17: the object turns to face down.
 */
EventNext EventFaceDown(u16 at)
{
    return turn(OBJECT_NOW, FACE_DOWN, (u16)(at + 1));
}

/*
 * @routine C0:553D EventFaceLeft
 * WHAT IT DOES: Event command $1B: the object turns to face left.
 */
EventNext EventFaceLeft(u16 at)
{
    return turn(OBJECT_NOW, FACE_LEFT, (u16)(at + 1));
}

/*
 * @routine C0:5541 EventFaceRight
 * WHAT IT DOES: Event command $1D: the object turns to face right.
 */
EventNext EventFaceRight(u16 at)
{
    return turn(OBJECT_NOW, FACE_RIGHT, (u16)(at + 1));
}

/*
 * @routine C0:5545 EventFace
 * WHAT IT DOES: Event command $A6: the object turns to the side the command gives, a Facing.
 */
EventNext EventFace(u16 at)
{
    return turn(OBJECT_NOW, EventByte((u16)(at + 1)), (u16)(at + 2));
}

/*
 * @routine C0:5557 EventFaceByVariable
 * WHAT IT DOES: Event command $A7: the object turns to the side that one of the script's variables gives.
 */
EventNext EventFaceByVariable(u16 at)
{
    return turn(OBJECT_NOW, (u8)*EventVariableAt((u16)(at + 1)), (u16)(at + 2));
}

/* The four commands that turn an object which the command names. */
static EventNext turn_other(u16 at, Facing side)
{
    return turn(&field_objects[EventObjectAt((u16)(at + 1))], (u8)side, (u16)(at + 2));
}

/*
 * @routine C0:556C EventFaceOtherUp
 * WHAT IT DOES: Event command $1E: turns another object to face up.
 */
EventNext EventFaceOtherUp(u16 at)
{
    return turn_other(at, FACE_UP);
}

/*
 * @routine C0:5579 EventFaceOtherDown
 * WHAT IT DOES: Event command $1F: turns another object to face down.
 */
EventNext EventFaceOtherDown(u16 at)
{
    return turn_other(at, FACE_DOWN);
}

/*
 * @routine C0:5586 EventFaceOtherLeft
 * WHAT IT DOES: Event command $25: turns another object to face left.
 */
EventNext EventFaceOtherLeft(u16 at)
{
    return turn_other(at, FACE_LEFT);
}

/*
 * @routine C0:5593 EventFaceOtherRight
 * WHAT IT DOES: Event command $26: turns another object to face right.
 */
EventNext EventFaceOtherRight(u16 at)
{
    return turn_other(at, FACE_RIGHT);
}

/*
 * @routine C0:55A9 EventTurnTowards
 * WHAT IT DOES: Turns the object at work towards another one. If that is nobody, or out of play, nothing happens, and
 *   the script goes on at once.
 * HOW: The direction is worked out from tile to tile, or from their places within the tile if both stand on the same
 *   one, and the nearest of the four sides is taken.
 */
static EventNext turn_towards(const FieldObject *other, u16 at)
{
    FieldObject *object = OBJECT_NOW;
    TileSpot from, to;

    if (other == NULL || other->out_of_play) {
        return event_go_on((u16)(at + 2));
    }
    from = (TileSpot){ object_column(object), object_row(object) };
    to = (TileSpot){ object_column(other), object_row(other) };
    if (from.column == to.column && from.row == to.row) {
        from = (TileSpot){ (u8)object->x, (u8)object->y };
        to = (TileSpot){ (u8)other->x, (u8)other->y };
    }
    return turn(object, facing_of_angle[ObjectDirectionTo(from, to)], (u16)(at + 2));
}

/*
 * @routine C0:55A0 EventFaceObject
 * WHAT IT DOES: Event command $A8: the object turns towards another object.
 */
EventNext EventFaceObject(u16 at)
{
    return turn_towards(&field_objects[EventObjectAt((u16)(at + 1))], at);
}

/*
 * @routine C0:5605 EventFaceMember
 * WHAT IT DOES: Event command $A9: the object turns towards a member of the party.
 */
EventNext EventFaceMember(u16 at)
{
    return turn_towards(EventMemberAt((u16)(at + 1)), at);
}
