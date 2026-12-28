/* event_waits.c: event commands that only let time pass: waits of a set length, the end of a turn, and the end of a
   script. */
#include "field/field_events.h"

/*
 * @routine C0:2FD4 EventWaitTurns
 * WHAT IT DOES: One more turn of a wait. The count is the object's own and has to reach the length for the script to go
 *   on.
 * HOW: If the count is past the length already, which happens when another wait was cut off, it begins again at 0, and
 *   the same command is read once more at once.
 */
static EventNext wait_turns(u8 turns, u16 at, u16 command_bytes)
{
    FieldObject *object = OBJECT_NOW;

    if (object->wait_turns < turns) {
        object->wait_turns++;
        return event_stop(at);
    }
    if (object->wait_turns == turns) {
        at = (u16)(at + command_bytes);
    }
    object->wait_turns = 0;
    return event_go_on(at);
}

/*
 * @routine C0:2F96 EventWait
 * WHAT IT DOES: Event command $AD: the object's script waits for a number of the object's turns.
 */
EventNext EventWait(u16 at)
{
    return wait_turns(EventByte((u16)(at + 1)), at, 2);
}

/*
 * @routine C0:2FC6 EventWait4
 * WHAT IT DOES: Event command $B9: waits for 4 turns.
 */
EventNext EventWait4(u16 at)
{
    return wait_turns(4, at, 1);
}

/*
 * @routine C0:2FCA EventWait8
 * WHAT IT DOES: Event command $BA: waits for 8 turns.
 */
EventNext EventWait8(u16 at)
{
    return wait_turns(8, at, 1);
}

/*
 * @routine C0:2FD2 EventWait16
 * WHAT IT DOES: Event command $BC: waits for 16 turns.
 */
EventNext EventWait16(u16 at)
{
    return wait_turns(16, at, 1);
}

/*
 * @routine C0:2FCE EventWait32
 * WHAT IT DOES: Event command $BD: waits for 32 turns.
 */
EventNext EventWait32(u16 at)
{
    return wait_turns(32, at, 1);
}

/*
 * @routine C0:353F EventEndTurn
 * WHAT IT DOES: Event command $B1: the object is done for this frame and goes on after the command at its next turn.
 */
EventNext EventEndTurn(u16 at)
{
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3543 EventStayHere
 * WHAT IT DOES: Event command $B2: the script stays at this command for ever; only another object, or the player, can
 *   start another of the object's functions.
 */
EventNext EventStayHere(u16 at)
{
    return event_stop(at);
}
