/* field_numbers_tables.h: numbers that the field, the battle's display, the menus and the scenes reckon with. An angle has 256
   steps to a full turn: 0 right, 0x40 down, 0x80 left, 0xC0 up. */
#ifndef CT_FIELD_NUMBERS_TABLES_H
#define CT_FIELD_NUMBERS_TABLES_H

#include "data/data.h"

/* A slanting line between the two grounds of a tile. Its height at a spot is `beginning` plus the way across (from the right if
   `from_right`) shifted down by `shift`, in quarters of a dot; `below` says on which side of it the second ground is. */
typedef struct GroundSlope { u8 shift; bool from_right; u8 beginning; bool second_beyond; } GroundSlope;
enum { GROUND_SLOPES = 22, QUARTER_STEPS = 32 };

extern const GroundSlope *ground_slopes;                /* by GroundShape - GROUND_SLOPE */
extern const u8 (*quarter_directions)[QUARTER_STEPS];   /* 0 to 0x40: the angle for a way down and a way across, up to 31 */
extern const u8 *facing_of_angle;                       /* 256: the Facing that is nearest */
extern const s8 *sine_table;                            /* 256: 127 at the highest */
extern const u8 *fine_sine_table;                       /* 1024 steps to a full turn, without the sign */
extern const u8 *random_numbers;                        /* 256: every number from 0 to 255 in a mixed order */
extern const s16 *small_wave_offsets;                   /* 64: a sine of 6 dots with 32 steps, twice */

void data_bind_field_numbers(void);

#endif
