/* event_values.c: event commands that fetch values for the script: the answer of the last question, the party's leader,
   where an object stands and which way it faces, and a byte of the game's own state. */
#include "field/field_events.h"
#include "system/game.h"

/*
 * @routine C0:653B EventResultFromVariable, C0:655C EventSetResult
 * WHAT IT DOES: Event command $19: makes a variable the object's result, as if a question had been answered with it.
 */
EventNext EventResultFromVariable(u16 at)
{
    OBJECT_NOW->result = *EventVariableAt((u16)(at + 1));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:654E EventResultFromFlags
 * WHAT IT DOES: Event command $1C: makes a word of the story the object's result. The command has its 16-bit number.
 */
EventNext EventResultFromFlags(u16 at)
{
    u16 which = EventWord((u16)(at + 1));
    u8 low = EventMemoryGet(MEMORY_STORY, which), high = EventMemoryGet(MEMORY_STORY, (u16)(which + 1));

    OBJECT_NOW->result = (u16)(low | high << 8);
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6568 EventIfResult
 * WHAT IT DOES: Event command $1A: goes on if the object's result is the number given; jumps if not. Scripts use it
 *   after a question. Number, distance.
 */
EventNext EventIfResult(u16 at)
{
    return event_if((u8)OBJECT_NOW->result == EventByte((u16)(at + 1)), (u16)(at + 2));
}

/*
 * @routine C0:658F EventGetLeader
 * WHAT IT DOES: Event command $20: puts the number of the party's first character, 0 to 6, into a variable.
 */
EventNext EventGetLeader(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 1)), game.march[0]);
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:65B2 EventStorePlace
 * WHAT IT DOES: Puts the tile an object stands on into the two variables a command names, its column and its row. For
 *   nobody they stay as they are.
 */
static EventNext store_place(const FieldObject *object, u16 at)
{
    if (object != NULL) {
        u8 column = object_column(object), row = object_row(object);

        event_low_byte(EventVariableAt((u16)(at + 2)), column);
        event_low_byte(EventVariableAt((u16)(at + 3)), row);
    }
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:65AA EventGetPlace
 * WHAT IT DOES: Event command $21: puts the tile an object stands on into two variables. Object, variable for the
 *   column, variable for the row.
 */
EventNext EventGetPlace(u16 at)
{
    return store_place(&field_objects[EventObjectAt((u16)(at + 1))], at);
}

/*
 * @routine C0:65EB EventGetMemberPlace
 * WHAT IT DOES: Event command $22: the same for one of the party's three members.
 */
EventNext EventGetMemberPlace(u16 at)
{
    return store_place(EventMemberAt((u16)(at + 1)), at);
}

/*
 * @routine C0:6600 EventStoreFacing
 * WHAT IT DOES: Puts the way an object faces into the variable a command names. For nobody it stays as it is.
 */
static EventNext store_facing(const FieldObject *object, u16 at)
{
    if (object != NULL) {
        event_low_byte(EventVariableAt((u16)(at + 2)), object->facing);
    }
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:65F8 EventGetFacing
 * WHAT IT DOES: Event command $23: puts the way an object faces, a Facing, into a variable. Object, variable.
 */
EventNext EventGetFacing(u16 at)
{
    return store_facing(&field_objects[EventObjectAt((u16)(at + 1))], at);
}

/*
 * @routine C0:661F EventGetMemberFacing
 * WHAT IT DOES: Event command $24: the same for one of the party's three members.
 */
EventNext EventGetMemberFacing(u16 at)
{
    return store_facing(EventMemberAt((u16)(at + 1)), at);
}

/*
 * @routine C0:6788 EventSetSpriteTime
 * WHAT IT DOES: Event command $47: said how long the original might take in a frame to draw new poses. Here all of them
 *   are drawn in each frame, and the command is passed over.
 */
EventNext EventSetSpriteTime(u16 at)
{
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6792 EventReadByte
 * WHAT IT DOES: Event command $48: puts a byte of the game's state into a variable. What it is, which byte of that, and
 *   the variable.
 */
EventNext EventReadByte(u16 at)
{
    u8 value = EventMemoryGet((EventMemory)EventByte((u16)(at + 1)), EventWord((u16)(at + 2)));

    event_low_byte(EventVariableAt((u16)(at + 4)), value);
    return event_go_on((u16)(at + 5));
}
