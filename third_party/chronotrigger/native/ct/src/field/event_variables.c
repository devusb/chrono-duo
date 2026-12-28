/*
 * event_variables.c: event commands that set the scripts' variables and the story's bytes, and reckon with them.
 * There are 256 variables of 16 bits. The commands on bytes change the low half of one and leave the high one. The
 * first byte of the story is how far it has come.
 */
#include "field/field_events.h"
#include "system/game.h"

/* The low byte of the variable whose number stands at a script position. */
static u8 low_byte_at(u16 at) { return (u8)*EventVariableAt(at); }

/* Bits are numbered from the lowest of a byte on. */
static u8 bit_of(u8 number) { return (u8)(1u << (number & 7)); }

/*
 * @routine C0:68A5 EventSetByte
 * WHAT IT DOES: Event command $4F: sets a variable's low byte to a number. Number, variable.
 */
EventNext EventSetByte(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 2)), EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:68C6 EventSetWord
 * WHAT IT DOES: Event command $50: sets a variable to a 16-bit number. Number, variable.
 */
EventNext EventSetWord(u16 at)
{
    *EventVariableAt((u16)(at + 3)) = EventWord((u16)(at + 1));
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:68E9 EventCopyByte
 * WHAT IT DOES: Event command $51: copies one variable's low byte to another. From, to.
 */
EventNext EventCopyByte(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 2)), low_byte_at((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6913 EventCopyWord
 * WHAT IT DOES: Event command $52: copies one variable to another. From, to.
 */
EventNext EventCopyWord(u16 at)
{
    *EventVariableAt((u16)(at + 2)) = *EventVariableAt((u16)(at + 1));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:693D EventGetFlagByte
 * WHAT IT DOES: Event command $53: puts a byte of the story into a variable. 16-bit number of the byte, variable.
 */
EventNext EventGetFlagByte(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 3)), EventMemoryGet(MEMORY_STORY, EventWord((u16)(at + 1))));
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:6964 EventGetFlagWord
 * WHAT IT DOES: Event command $54: puts two bytes of the story into a variable, as one number. 16-bit number of the
 *   first, variable.
 */
EventNext EventGetFlagWord(u16 at)
{
    u16 which = EventWord((u16)(at + 1));
    u8 low = EventMemoryGet(MEMORY_STORY, which), high = EventMemoryGet(MEMORY_STORY, (u16)(which + 1));

    *EventVariableAt((u16)(at + 3)) = (u16)(low | high << 8);
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:698B EventGetStory
 * WHAT IT DOES: Event command $55: puts how far the story has come into a variable.
 */
EventNext EventGetStory(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 1)), game.story[STORY_PROGRESS]);
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:69A6 EventSetFlagByte
 * WHAT IT DOES: Event command $56: sets a byte of the story to a number. Number, 16-bit number of the byte.
 */
EventNext EventSetFlagByte(u16 at)
{
    EventMemorySet(MEMORY_STORY, EventWord((u16)(at + 2)), EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:69C4 EventPutFlagByte
 * WHAT IT DOES: Event command $58: writes a variable's low byte to the story. Variable, 16-bit number of the byte.
 */
EventNext EventPutFlagByte(u16 at)
{
    EventMemorySet(MEMORY_STORY, EventWord((u16)(at + 2)), low_byte_at((u16)(at + 1)));
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:69EB EventPutFlagWord
 * WHAT IT DOES: Event command $59: writes a variable to two bytes of the story. Variable, 16-bit number of the first.
 */
EventNext EventPutFlagWord(u16 at)
{
    u16 value = *EventVariableAt((u16)(at + 1)), which = EventWord((u16)(at + 2));

    EventMemorySet(MEMORY_STORY, which, (u8)value);
    EventMemorySet(MEMORY_STORY, (u16)(which + 1), (u8)(value >> 8));
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:6A12 EventSetStory
 * WHAT IT DOES: Event command $5A: sets how far the story has come.
 */
EventNext EventSetStory(u16 at)
{
    game.story[STORY_PROGRESS] = EventByte((u16)(at + 1));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6A1F EventAddNumber
 * WHAT IT DOES: Event command $5B: adds a number to a variable's low byte. Number, variable.
 */
EventNext EventAddNumber(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable + EventByte((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6A45 EventAddByte
 * WHAT IT DOES: Event command $5D: adds one variable's low byte to another's. What to add, what to add it to.
 */
EventNext EventAddByte(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable + low_byte_at((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6A74 EventAddWord
 * WHAT IT DOES: Event command $5E: adds one variable to another. What to add, what to add it to.
 */
EventNext EventAddWord(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    *variable = (u16)(*variable + *EventVariableAt((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6AA3 EventSubtractNumber
 * WHAT IT DOES: Event command $5F: takes a number away from a variable's low byte. Number, variable.
 */
EventNext EventSubtractNumber(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable - EventByte((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6AC9 EventSubtractWord
 * WHAT IT DOES: Event command $60: takes a 16-bit number away from a variable. Number, variable.
 */
EventNext EventSubtractWord(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 3));

    *variable = (u16)(*variable - EventWord((u16)(at + 1)));
    return event_go_on((u16)(at + 4));
}

/*
 * @routine C0:6AF1 EventSubtractByte
 * WHAT IT DOES: Event command $61: takes one variable's low byte away from another's. What to take away, what to
 *   take it from.
 */
EventNext EventSubtractByte(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable - low_byte_at((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6B20 EventSetBit
 * WHAT IT DOES: Event command $63: sets one bit of a variable. Number of the bit, variable.
 */
EventNext EventSetBit(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    *variable |= bit_of(EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6B4B EventClearBit
 * WHAT IT DOES: Event command $64: clears one bit of a variable. Number of the bit, variable.
 */
EventNext EventClearBit(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    *variable &= (u16)~bit_of(EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 3));
}

/* One of the story's flags: the number of the bit, and of the byte. The bit's number has its top bit set for the
   second 256 bytes. */
static void change_flag(u16 at, bool on)
{
    enum { SECOND_HALF = 0x80 };
    u8 bit = EventByte((u16)(at + 1));
    u8 *flags = &game.story[EventByte((u16)(at + 2)) + (bit & SECOND_HALF ? STORY_BYTES / 2u : 0)];

    if (on) {
        *flags |= bit_of(bit);
    } else {
        *flags &= (u8)~bit_of(bit);
    }
}

/*
 * @routine C0:6B76 EventSetFlag
 * WHAT IT DOES: Event command $65: sets one of the story's flags.
 */
EventNext EventSetFlag(u16 at)
{
    change_flag(at, true);
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6BA4 EventClearFlag
 * WHAT IT DOES: Event command $66: clears one of the story's flags.
 */
EventNext EventClearFlag(u16 at)
{
    change_flag(at, false);
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6BD2 EventAndNumber
 * WHAT IT DOES: Event command $67: keeps only the given bits of a variable's low byte. Bits to keep, variable.
 */
EventNext EventAndNumber(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable & EventByte((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6BF7 EventOrNumber
 * WHAT IT DOES: Event command $69: sets the given bits of a variable's low byte. Bits, variable.
 */
EventNext EventOrNumber(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable | EventByte((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6C1C EventXorNumber
 * WHAT IT DOES: Event command $6B: turns the given bits of a variable's low byte round. Bits, variable.
 */
EventNext EventXorNumber(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 2));

    event_low_byte(variable, (u8)(*variable ^ EventByte((u16)(at + 1))));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6C41 EventShiftRight
 * WHAT IT DOES: Event command $6F: moves the bits of a variable's low byte down. How many places, variable. The
 *   original counted 0 places as 256, so that nothing is left either way.
 */
EventNext EventShiftRight(u16 at)
{
    u8 places = EventByte((u16)(at + 1)), value = low_byte_at((u16)(at + 2));

    event_low_byte(EventVariableAt((u16)(at + 2)), places == 0 || places > 7 ? 0 : (u8)(value >> places));
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:6C69 EventIncrementByte
 * WHAT IT DOES: Event command $71: adds 1 to a variable's low byte.
 */
EventNext EventIncrementByte(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 1));

    event_low_byte(variable, (u8)(*variable + 1));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6C85 EventIncrementWord
 * WHAT IT DOES: Event command $72: adds 1 to a variable.
 */
EventNext EventIncrementWord(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 1));

    ++*variable;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6CA1 EventDecrementByte
 * WHAT IT DOES: Event command $73: takes 1 from a variable's low byte.
 */
EventNext EventDecrementByte(u16 at)
{
    u16 *variable = EventVariableAt((u16)(at + 1));

    event_low_byte(variable, (u8)(*variable - 1));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6CBD EventSetByteToOne
 * WHAT IT DOES: Event command $75: sets a variable's low byte to 1.
 */
EventNext EventSetByteToOne(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 1)), 1);
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6CD6 EventSetWordToOne
 * WHAT IT DOES: Event command $76: sets a variable to 1.
 */
EventNext EventSetWordToOne(u16 at)
{
    *EventVariableAt((u16)(at + 1)) = 1;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6CF0 EventSetByteToZero
 * WHAT IT DOES: Event command $77: sets a variable's low byte to 0.
 */
EventNext EventSetByteToZero(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 1)), 0);
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:6D09 EventRandom
 * WHAT IT DOES: Event command $7F: puts a random number, 0 to 255, into a variable's low byte.
 */
EventNext EventRandom(u16 at)
{
    event_low_byte(EventVariableAt((u16)(at + 1)), FieldRandom());
    return event_go_on((u16)(at + 2));
}
