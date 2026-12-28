/* event_compare.c: the comparisons that the scripts' conditional jumps use: eight ways, for bytes and for words. */
#include "field/field_events.h"

typedef enum CompareWay {
    COMPARE_EQUAL, COMPARE_NOT_EQUAL, COMPARE_GREATER, COMPARE_LESS, COMPARE_AT_LEAST, COMPARE_AT_MOST,
    COMPARE_COMMON_BIT,                 /* the two have a bit in common */
    COMPARE_ANY_BIT                     /* either has any bit */
} CompareWay;

/*
 * @routine C0:64CF EventCompareWordEqual, C0:64DB EventCompareWordNotEqual, C0:64E7 EventCompareWordGreater,
 *   C0:64F5 EventCompareWordLess, C0:6503 EventCompareWordAtLeast, C0:6511 EventCompareWordAtMost,
 *   C0:6523 EventCompareWordAnyBit, C0:652F EventCompareWordEitherBit
 * WHAT IT DOES: Tells whether a value compares with another one in the way that a script gives by number. Both are
 *   without a sign.
 */
bool EventCompareWords(u8 way, u16 value, u16 other)
{
    switch ((CompareWay)way) {
    case COMPARE_EQUAL:
        return value == other;
    case COMPARE_NOT_EQUAL:
        return value != other;
    case COMPARE_GREATER:
        return value > other;
    case COMPARE_LESS:
        return value < other;
    case COMPARE_AT_LEAST:
        return value >= other;
    case COMPARE_AT_MOST:
        return value <= other;
    case COMPARE_COMMON_BIT:
        return (value & other) != 0;
    case COMPARE_ANY_BIT:
        return (value | other) != 0;
    }
    return false;                       /* there is no other way */
}

/*
 * @routine C0:6487 EventCompareByteEqual, C0:648F EventCompareByteNotEqual, C0:6497 EventCompareByteGreater,
 *   C0:64A1 EventCompareByteLess, C0:64A9 EventCompareByteAtLeast, C0:64B5 EventCompareByteAtMost,
 *   C0:64BF EventCompareByteAnyBit, C0:64C7 EventCompareByteEitherBit
 * WHAT IT DOES: The same for bytes.
 */
bool EventCompareBytes(u8 way, u8 value, u8 other)
{
    return EventCompareWords(way, value, other);
}
