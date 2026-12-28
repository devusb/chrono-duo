/* event_object_switches.c: event commands that switch an object, its script or its functions on and off, and set how it
   moves. */
#include "field/field_events.h"

/*
 * @routine C0:6240 EventFunctionsOff
 * WHAT IT DOES: Event command $08: the object no longer answers: it can neither be talked to nor called.
 */
EventNext EventFunctionsOff(u16 at)
{
    OBJECT_NOW->functions_off = true;
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:624B EventFunctionsOn
 * WHAT IT DOES: Event command $09: the object answers again when it is talked to or called.
 */
EventNext EventFunctionsOn(u16 at)
{
    OBJECT_NOW->functions_off = false;
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:6254 EventRemoveObject
 * WHAT IT DOES: Event command $0A: takes an object out of play for good. It is no longer drawn.
 */
EventNext EventRemoveObject(u16 at)
{
    FieldObject *object = &field_objects[EventObjectAt((u16)(at + 1))];

    object->out_of_play = true;
    object->drawing_state = 0;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6269 EventScriptOff
 * WHAT IT DOES: Event command $0B: switches an object's script off. One that switches itself off is done at once.
 */
EventNext EventScriptOff(u16 at)
{
    u8 object = EventObjectAt((u16)(at + 1));

    field_objects[object].script_off = true;
    return object == current_object ? event_stop((u16)(at + 2)) : event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6282 EventScriptOn
 * WHAT IT DOES: Event command $0C: switches an object's script on again.
 */
EventNext EventScriptOn(u16 at)
{
    field_objects[EventObjectAt((u16)(at + 1))].script_off = false;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6295 EventSetMoveSwitches
 * WHAT IT DOES: Event command $0D: sets what may stop the object when it walks: closed ground, and other objects.
 */
EventNext EventSetMoveSwitches(u16 at)
{
    enum { CLOSED_GROUND = 0x01, OBJECTS = 0x02 };
    u8 switches = EventByte((u16)(at + 1));

    OBJECT_NOW->keeps_off_closed = (switches & CLOSED_GROUND) != 0;
    OBJECT_NOW->stops_for_objects = (switches & OBJECTS) != 0;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:62A4 EventSetArrival
 * WHAT IT DOES: Event command $0E: sets how exactly the object's walks end.
 */
EventNext EventSetArrival(u16 at)
{
    enum { MID_TILE = 0x01, EXACTLY = 0x02 };
    u8 how = EventByte((u16)(at + 1));

    OBJECT_NOW->arrives_mid_tile = (how & MID_TILE) != 0;
    OBJECT_NOW->arrives_exactly = (how & EXACTLY) != 0;
    return event_go_on((u16)(at + 2));
}
