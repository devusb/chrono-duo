/* field_numbers.c: numbers that the field, the battle's display, the menus and the scenes reckon with
 * (src/data/field_numbers_tables.h; field_numbers.py). Both versions have the same. */
#include "take.h"

enum { SLOPES = 22 };

void build_field_numbers(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "ground_slopes", "quarter_directions", "facing_of_angle", "sine_table", "fine_sine_table", "random_numbers",
        "small_wave_offsets",
    };
    Bytes slopes = { 0 };
    u32 i;

    share_all(same, COUNT(same));
    for (i = 0; i < SLOPES; i++) {
        int shift = rom_u8(rom, 0xC09BF5 + i);

        put_u8(&slopes, shift & 7);
        put_u8(&slopes, shift >> 7);
        put_u8(&slopes, rom_u8(rom, 0xC09C0B + i));
        put_u8(&slopes, rom_u8(rom, 0xC09C21 + i) != 0);
    }
    pack_bytes(pack, "ground_slopes", &slopes, 4);
    take(rom, pack, "quarter_directions", 0xC0F300, 32, 32);
    take(rom, pack, "facing_of_angle", 0xC0F700, 256, 1);
    take(rom, pack, "sine_table", 0xC0F800, 256, 1);
    take(rom, pack, "fine_sine_table", 0xC0F900, 1024, 1);
    take(rom, pack, "random_numbers", 0xC0FE00, 256, 1);
    take(rom, pack, "small_wave_offsets", 0xC0FF30, 64, 2);
}
