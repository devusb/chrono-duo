/* field_numbers_tables.c: the numbers, bound to their sections. */
#include "data/field_numbers_tables.h"

const GroundSlope *ground_slopes;
const u8 (*quarter_directions)[QUARTER_STEPS];
const u8 *facing_of_angle;
const s8 *sine_table;
const u8 *fine_sine_table;
const u8 *random_numbers;
const s16 *small_wave_offsets;

void data_bind_field_numbers(void)
{
    DATA_BIND(ground_slopes, "ground_slopes", GROUND_SLOPES);
    DATA_BIND(quarter_directions, "quarter_directions", QUARTER_STEPS);
    DATA_BIND(facing_of_angle, "facing_of_angle", 256);
    DATA_BIND(sine_table, "sine_table", 256);
    DATA_BIND(fine_sine_table, "fine_sine_table", 1024);
    DATA_BIND(random_numbers, "random_numbers", 256);
    DATA_BIND(small_wave_offsets, "small_wave_offsets", 64);
}
