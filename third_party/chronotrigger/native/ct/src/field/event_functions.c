/*
 * event_functions.c: event commands that start another object's functions, and the one that ends a function. An
 * object's script has up to 16 functions. Each runs at a level from 0, the most urgent, to 7, at which nothing runs.
 * A function begun at a more urgent level interrupts the one under way, whose position is kept under its own level.
 */
#include "field/field_events.h"

enum { LEVEL_IDLE = EVENT_LEVELS - 1, CALL_BYTES = 3 };

/* What a call asks for: the command's last byte. */
typedef struct Call { u8 level, function; } Call;

static Call call_at(u16 at)
{
    u8 what = EventByte((u16)(at + 2));

    return (Call){ .level = what >> 4, .function = what & 15 };
}

static u8 number_of(const FieldObject *object) { return (u8)(object - field_objects); }

/* Nobody, somebody out of play and somebody whose script is switched off are not called, nor waited for. */
static bool can_be_called(const FieldObject *object)
{
    return object != NULL && !object->out_of_play && !object->script_off;
}

/* The object drops what it is at, to go on with it later, and begins the function at its next turn, which is when it
   would have been. */
static void begin(FieldObject *object, Call call)
{
    u8 countdown = object->script_countdown;
    u8 number = number_of(object);

    EventBeginFunction(number, call.level, EventFunction(number, call.function));
    object->script_countdown = countdown;
}

/*
 * @routine C0:5F74 EventReturn
 * WHAT IT DOES: Event command $00: ends the function that is running. The object goes on with what the function had
 *   interrupted.
 * HOW: What was kept for the level that ends is forgotten; then the levels after it are looked through for the next one
 *   with a position. At the last level there is nothing to go back to, and the command stays where it is as the
 *   object's rest. The start-up parts never come here: they stop at the command itself.
 */
EventNext EventReturn(u16 at)
{
    FieldObject *object = OBJECT_NOW;

    if (object->level >= LEVEL_IDLE) {
        return event_stop(at);
    }
    object->saved_at[object->level] = 0;
    do {
        object->level++;
    } while (object->saved_at[object->level] == 0 && object->level < LEVEL_IDLE);
    return object->saved_at[object->level] == 0 ? event_stop(at) : event_go_on(object->saved_at[object->level]);
}

/*
 * @routine C0:5FBE EventCallObject
 * WHAT IT DOES: Has an object run one of its functions at the level asked for, now or as soon as it can.
 * HOW: If the level is more urgent than what the object is at, it is interrupted at once. If it is the same, the call
 *   is lost. If it is less urgent, the function's beginning is kept as if it had been interrupted, so that it runs
 *   later, unless something is kept for that level already.
 */
static EventNext call(FieldObject *object, u16 at)
{
    Call call = call_at(at);

    if (can_be_called(object) && !object->functions_off) {
        if (call.level < object->level) {
            begin(object, call);
        } else if (call.level > object->level && call.level < EVENT_LEVELS && object->saved_at[call.level] == 0) {
            object->saved_at[call.level] = EventFunction(number_of(object), call.function);
        }
    }
    return event_go_on((u16)(at + CALL_BYTES));
}

/*
 * @routine C0:6086 EventCallObjectWaitStart
 * WHAT IT DOES: Has an object run one of its functions, and stays at the command until the object is free to begin: as
 *   long as it is at something as urgent or more so, or its functions are switched off.
 */
static EventNext call_wait_start(FieldObject *object, u16 at)
{
    Call call = call_at(at);

    if (object != NULL && object->functions_off) {
        return event_stop(at);
    }
    if (can_be_called(object)) {
        if (call.level >= object->level) {
            return event_stop(at);
        }
        begin(object, call);
    }
    return event_go_on((u16)(at + CALL_BYTES));
}

/*
 * @routine C0:6122 EventCallObjectWaitEnd, C0:61AF EventAwaitObject
 * WHAT IT DOES: Has an object run one of its functions, and stays at the command until that is over.
 * HOW: The calling object knows which half it is in. First the function has to begin, as when only that is waited for.
 *   Then it is over when the object is at a less urgent level than the call's.
 */
static EventNext call_wait_end(FieldObject *object, u16 at)
{
    FieldObject *caller = OBJECT_NOW;
    Call call = call_at(at);

    if (!caller->awaits_call) {
        if (object != NULL && object->functions_off) {
            return event_stop(at);
        }
        if (!can_be_called(object)) {
            return event_go_on((u16)(at + CALL_BYTES));
        }
        if (call.level < object->level) {
            begin(object, call);
            caller->awaits_call = true;
        }
        return event_stop(at);
    }
    if (can_be_called(object) && call.level >= object->level) {
        return event_stop(at);
    }
    caller->awaits_call = false;
    return event_go_on((u16)(at + CALL_BYTES));
}

static FieldObject *object_called(u16 at) { return &field_objects[EventObjectAt((u16)(at + 1))]; }
static FieldObject *member_called(u16 at) { return EventMemberAt((u16)(at + 1)); }

/*
 * @routine C0:5FB6 EventCall
 * WHAT IT DOES: Event command $02: has another object run one of its functions, and goes on without waiting. Object,
 *   level and function.
 */
EventNext EventCall(u16 at)
{
    return call(object_called(at), at);
}

/*
 * @routine C0:607E EventCallWaitStart
 * WHAT IT DOES: Event command $03: the same, and waits until the function has begun.
 */
EventNext EventCallWaitStart(u16 at)
{
    return call_wait_start(object_called(at), at);
}

/*
 * @routine C0:6109 EventCallWaitEnd, C0:611A EventCallWaitEndBegin, C0:61A7 EventCallWaitEndGoOn
 * WHAT IT DOES: Event command $04: the same, and waits until the function is over.
 */
EventNext EventCallWaitEnd(u16 at)
{
    return call_wait_end(object_called(at), at);
}

/*
 * @routine C0:61E9 EventCallMember
 * WHAT IT DOES: Event command $05: as $02, but the object is the party's first, second or third member. A place with
 *   nobody in it is passed over, here and in the two commands after it.
 */
EventNext EventCallMember(u16 at)
{
    return call(member_called(at), at);
}

/*
 * @routine C0:61FE EventCallMemberWaitStart
 * WHAT IT DOES: Event command $06: as $03, for a member of the party.
 */
EventNext EventCallMemberWaitStart(u16 at)
{
    return call_wait_start(member_called(at), at);
}

/*
 * @routine C0:6214 EventCallMemberWaitEnd
 * WHAT IT DOES: Event command $07: as $04, for a member of the party.
 */
EventNext EventCallMemberWaitEnd(u16 at)
{
    return call_wait_end(member_called(at), at);
}
