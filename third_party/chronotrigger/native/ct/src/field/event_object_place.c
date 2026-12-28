/*
 * event_object_place.c: event commands that put an object somewhere, say how fast it moves, how it stands in others'
 * way and between the map's layers, and show or hide it.
 */
#include "field/field_events.h"
#include "field/field_objects.h"

enum { TILE_MIDDLE = 0x80, TILE_FOOT = 0xFF };  /* where in its tile an object is put: the middle of its lower edge */
enum { ORDINARY_PRIORITY = 2, PRIORITY_IN_FRONT = 3 };

/*
 * @routine C0:4867 EventSetSolidity
 * WHAT IT DOES: Command $84: says how the object stands in others' way: bit 0 stops others from walking through it,
 *   with bit 1 the leader can push it.
 */
EventNext EventSetSolidity(u16 at)
{
    enum { SOLID = 0x01, CAN_BE_PUSHED = 0x02 };
    u8 how = EventByte((u16)(at + 1));

    OBJECT_NOW->solid = (how & SOLID) != 0;
    OBJECT_NOW->can_be_pushed = (how & CAN_BE_PUSHED) != 0;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4876 EventSetScriptSpeed
 * WHAT IT DOES: Command $87: sets how often the object's script gets a turn: the frames from one to the next, less one.
 *   The count that is running starts anew.
 */
EventNext EventSetScriptSpeed(u16 at)
{
    OBJECT_NOW->script_delay = (u8)(EventByte((u16)(at + 1)) + 1);
    OBJECT_NOW->script_countdown = OBJECT_NOW->script_delay;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4B49 EventSetWalkSpeed
 * WHAT IT DOES: Command $89: sets how fast the object walks.
 */
EventNext EventSetWalkSpeed(u16 at)
{
    OBJECT_NOW->speed = EventByte((u16)(at + 1));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4B58 EventSetWalkSpeedByVariable
 * WHAT IT DOES: Command $8A: the same from one of the script's variables.
 */
EventNext EventSetWalkSpeedByVariable(u16 at)
{
    OBJECT_NOW->speed = (u8)*EventVariableAt((u16)(at + 1));
    return event_go_on((u16)(at + 2));
}

/* ---- the place ---- */

/* The glint of a thing that lies there to be picked up. */
enum { GLINT = 112 };

/*
 * An object that goes by the ground: whether each half of it stands before the layers' high tiles is as its tile says,
 * the same way round as for those who walk: feet behind a chair's back, the head before the wall. The original had the
 * two halves the other way round here. Only the glint keeps that, for one lies on a counter, whose tile would hide it.
 */
static void follow_ground(FieldObject *object)
{
    const MapGround *ground;
    bool upper, lower;

    if (!object->depth_by_ground) {
        return;
    }
    ground = MapGroundOf(MapInside(object_column(object), object_row(object)));
    upper = ground->upper_in_front;
    lower = ground->lower_in_front;
    if (object->type == OBJECT_PERSON && object->kind == GLINT) {
        upper = ground->lower_in_front;
        lower = ground->upper_in_front;
    }
    object->upper_priority = upper ? PRIORITY_IN_FRONT : ORDINARY_PRIORITY;
    object->lower_priority = lower ? PRIORITY_IN_FRONT : ORDINARY_PRIORITY;
}

/*
 * @routine C0:4B74 EventPlaceOnTile
 * WHAT IT DOES: Command $8B: puts the object on a tile, in the middle of its lower edge.
 */
EventNext EventPlaceOnTile(u16 at)
{
    object_to_tile(OBJECT_NOW, EventByte((u16)(at + 1)), EventByte((u16)(at + 2)), TILE_MIDDLE, TILE_FOOT);
    follow_ground(OBJECT_NOW);
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:4BC3 EventPlaceOnTileByVariables
 * WHAT IT DOES: Command $8C: puts the object on the tile that two of the script's variables name. Its place within the
 *   tile from left to right stays as it was.
 */
EventNext EventPlaceOnTileByVariables(u16 at)
{
    FieldObject *object = OBJECT_NOW;

    object_to_tile(object, (u8)*EventVariableAt((u16)(at + 1)), (u8)*EventVariableAt((u16)(at + 2)), (u8)object->x,
                   TILE_FOOT);
    follow_ground(object);
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:4C27 EventPlaceExactly
 * WHAT IT DOES: Command $8D: puts the object at an exact place.
 */
EventNext EventPlaceExactly(u16 at)
{
    OBJECT_NOW->x = EventWord((u16)(at + 1));
    OBJECT_NOW->y = EventWord((u16)(at + 3));
    follow_ground(OBJECT_NOW);
    return event_go_on((u16)(at + 5));
}

/*
 * @routine C0:4C74 EventSetPriority
 * WHAT IT DOES: Command $8E: says which layers of the map the object stands before.
 * HOW: With the top bit the ground decides from now on, beginning with the tile it stands on. Else bits 4 and 5 are the
 *   lower half's priority and bits 0 and 1 the upper half's. Bits 2 and 3 have it drawn behind all others or before
 *   them. It is drawn anew in either case.
 */
EventNext EventSetPriority(u16 at)
{
    enum { BEHIND_OTHERS = 0x04, BEFORE_OTHERS = 0x08, BY_GROUND = 0x80 };
    FieldObject *object = OBJECT_NOW;
    u8 rule = EventByte((u16)(at + 1));

    object->depth_list = rule & BEHIND_OTHERS ? DEPTH_BEHIND : rule & BEFORE_OTHERS ? DEPTH_BEFORE : DEPTH_ORDINARY;
    object->depth_by_ground = (rule & BY_GROUND) != 0;
    if (object->depth_by_ground) {
        follow_ground(object);
    } else {
        object->lower_priority = (rule >> 4) & 3;
        object->upper_priority = rule & 3;
    }
    object->pose = NO_POSE;
    object->pose_ticks = 0;
    return event_go_on((u16)(at + 2));
}

/* ---- shown and hidden ---- */

typedef enum Showing { KEPT_BACK = -1, HIDDEN = 0, SHOWN = 1 } Showing;

/*
 * @routine C0:4CD9 EventSetShown
 * WHAT IT DOES: Shows or hides an object; the common part of five commands. The object whose script it is is done for
 *   this frame.
 */
static EventNext set_shown(FieldObject *object, Showing showing, u16 next)
{
    object->drawing_state = (s8)showing;
    return event_stop(next);
}

/*
 * @routine C0:4CD5 EventShowObject
 * WHAT IT DOES: Command $90: shows the object.
 */
EventNext EventShowObject(u16 at)
{
    return set_shown(OBJECT_NOW, SHOWN, (u16)(at + 1));
}

/*
 * @routine C0:4CE0 EventHideObject
 * WHAT IT DOES: Command $91: hides the object.
 */
EventNext EventHideObject(u16 at)
{
    return set_shown(OBJECT_NOW, HIDDEN, (u16)(at + 1));
}

/*
 * @routine C0:4CE6 EventHideObject80
 * WHAT IT DOES: Command $7E: hides the object, and keeps it back for a battle that brings it out.
 */
EventNext EventHideObject80(u16 at)
{
    return set_shown(OBJECT_NOW, KEPT_BACK, (u16)(at + 1));
}

/*
 * @routine C0:4CEC EventShowOther
 * WHAT IT DOES: Command $7C: shows another object.
 */
EventNext EventShowOther(u16 at)
{
    return set_shown(&field_objects[EventObjectAt((u16)(at + 1))], SHOWN, (u16)(at + 2));
}

/*
 * @routine C0:4CF9 EventHideOther
 * WHAT IT DOES: Command $7D: hides another object.
 */
EventNext EventHideOther(u16 at)
{
    return set_shown(&field_objects[EventObjectAt((u16)(at + 1))], HIDDEN, (u16)(at + 2));
}
