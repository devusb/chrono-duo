/*
 * colour_parts.c: a colour darkened or lightened in some of its three parts: the sums behind the fades
 * (colour_fades.c), which the battle's display uses too. A colour is 5 bits of red, 5 of green and 5 of blue, from the
 * lowest bit up.
 */
#include "field/field_colours.h"

enum { PART_BITS = 5, PART_FULL = 31, COLOUR_PARTS = 3 };

/* The parts by the number that a script gives. The two sorts of fades have them in different orders. */
u8 colour_parts_dark(u8 parts)
{
    static const u8 by_number[] = {
        PARTS_ALL, PART_GREEN | PART_BLUE, PART_RED | PART_BLUE, PART_BLUE, PART_RED | PART_GREEN, PART_GREEN, PART_RED
    };

    return by_number[parts < COUNT(by_number) ? parts : COUNT(by_number) - 1];
}

u8 colour_parts_light(u8 parts)
{
    static const u8 by_number[] = {
        PARTS_ALL, PART_RED, PART_GREEN, PART_RED | PART_GREEN, PART_BLUE, PART_RED | PART_BLUE, PART_GREEN | PART_BLUE
    };

    return by_number[parts < COUNT(by_number) ? parts : COUNT(by_number) - 1];
}

/*
 * @routine FD:E64F FieldDarkenAll, FD:E6A1 FieldDarkenBlue, FD:E6D1 FieldDarkenGreen, FD:E708 FieldDarkenRed, FD:E73A
 *   FieldDarkenRedBlue, FD:E779 FieldDarkenRedGreen, FD:E7C0 FieldDarkenGreenBlue
 * WHAT IT DOES: A colour with some of its parts weakened: each is multiplied by the level, in 256ths.
 */
u16 colour_darken(u16 colour, u8 parts, u8 level)
{
    unsigned result = 0;

    for (unsigned n = 0; n < COLOUR_PARTS; n++) {
        unsigned part = colour >> PART_BITS * n & PART_FULL;

        if (parts >> n & 1) {
            part = part * level >> 8;
        }
        result |= part << PART_BITS * n;
    }
    return (u16)result;
}

/*
 * @routine FD:E8D7 FieldLightenAll, FD:E935 FieldLightenBlue, FD:E962 FieldLightenRed, FD:E98F FieldLightenGreen,
 *   FD:E9CA FieldLightenRedBlue, FD:EA11 FieldLightenGreenBlue, FD:EA5C FieldLightenRedGreen
 * WHAT IT DOES: A colour with some of its parts strengthened: what each lacks of its full strength is multiplied by the
 *   level, in 256ths, and added.
 */
u16 colour_lighten(u16 colour, u8 parts, u8 level)
{
    unsigned result = 0;

    for (unsigned n = 0; n < COLOUR_PARTS; n++) {
        unsigned part = colour >> PART_BITS * n & PART_FULL;

        if (parts >> n & 1) {
            part += (PART_FULL - part) * level >> 8;
        }
        result |= part << PART_BITS * n;
    }
    return (u16)result;
}
