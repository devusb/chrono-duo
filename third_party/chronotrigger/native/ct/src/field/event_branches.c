/* event_branches.c: event commands that jump in the script, always or if a comparison does not hold. A jump's
   distance is one byte, counted from that byte itself. */
#include "field/field_events.h"
#include "system/game.h"

/*
 * @routine C0:62B5 EventJumpForward
 * WHAT IT DOES: Event command $10: jumps ahead in the script.
 */
EventNext EventJumpForward(u16 at)
{
    return event_go_on((u16)(at + 1 + EventByte((u16)(at + 1))));
}

/*
 * @routine C0:62CB EventJumpBack
 * WHAT IT DOES: Event command $11: jumps back in the script.
 */
EventNext EventJumpBack(u16 at)
{
    return event_go_on((u16)(at + 1 - EventByte((u16)(at + 1))));
}

/*
 * @routine C0:62DE EventIfByte
 * WHAT IT DOES: Event command $12: goes on if a variable's low byte compares with a number in the way asked for;
 *   jumps if not. Variable, number, way of comparing, distance.
 */
EventNext EventIfByte(u16 at)
{
    u8 value = (u8)*EventVariableAt((u16)(at + 1));

    return event_if(EventCompareBytes(EventByte((u16)(at + 3)), value, EventByte((u16)(at + 2))), (u16)(at + 4));
}

/*
 * @routine C0:6313 EventIfWord
 * WHAT IT DOES: Event command $13: the same for a whole variable and a 16-bit number.
 */
EventNext EventIfWord(u16 at)
{
    u16 value = *EventVariableAt((u16)(at + 1));

    return event_if(EventCompareWords(EventByte((u16)(at + 4)), value, EventWord((u16)(at + 2))), (u16)(at + 5));
}

/*
 * @routine C0:6361 EventIfVariableByte
 * WHAT IT DOES: Event command $14: goes on if the low bytes of two variables compare in the way asked for; jumps if
 *   not. Two variables, way of comparing, distance.
 */
EventNext EventIfVariableByte(u16 at)
{
    u8 value = (u8)*EventVariableAt((u16)(at + 1)), other = (u8)*EventVariableAt((u16)(at + 2));

    return event_if(EventCompareBytes(EventByte((u16)(at + 3)), value, other), (u16)(at + 4));
}

/*
 * @routine C0:63A4 EventIfVariableWord
 * WHAT IT DOES: Event command $15: the same for two whole variables.
 */
EventNext EventIfVariableWord(u16 at)
{
    u16 value = *EventVariableAt((u16)(at + 1)), other = *EventVariableAt((u16)(at + 2));

    return event_if(EventCompareWords(EventByte((u16)(at + 3)), value, other), (u16)(at + 4));
}

/*
 * @routine C0:63E6 EventIfFlags
 * WHAT IT DOES: Event command $16: goes on if a byte of the story compares with a number in the way asked for; jumps if
 *   not. Number of the byte, number to compare with, way of comparing, distance.
 * HOW: The way's top bit picks the second 256 bytes of the story.
 */
EventNext EventIfFlags(u16 at)
{
    enum { SECOND_HALF = 0x80 };
    u8 way = EventByte((u16)(at + 3));
    unsigned flags = EventByte((u16)(at + 1)) + (way & SECOND_HALF ? STORY_BYTES / 2u : 0);

    return event_if(EventCompareBytes(way & (u8)~SECOND_HALF, game.story[flags], EventByte((u16)(at + 2))),
                    (u16)(at + 4));
}

/*
 * @routine C0:6442 EventIfStoryBefore
 * WHAT IT DOES: Event command $18: goes on if the story has not yet come to a point; jumps if it has. Point, distance.
 */
EventNext EventIfStoryBefore(u16 at)
{
    return event_if(game.story[STORY_PROGRESS] < EventByte((u16)(at + 1)), (u16)(at + 2));
}
