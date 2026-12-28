/* field_moving.c: what moves by itself in a place (src/data/field_moving_tables.h): tiles that go through eight pictures,
 * and runs of colours that turn or go through pictures of their own. Both versions have the same. */
#include "base.h"

enum { SETS = 64, TILE_SLOTS = 12, COLOUR_SLOTS = 6, STEPS = 8, NO_TILES = 0x80, COLOUR_SETS = 88 };
enum { PICTURES = 0x6000 };                     /* where the two sheets lay unpacked, 0x1000 bytes apart */
enum { GROUND_TILES = 0x1000 };                 /* the word of video memory that the ground's tile 0 would have */
enum { IN_ORDER = 1, BY_LIST = 8 };

/* The pictures' two sheets for each tile set: the second lies over the first's latter half. */
static void sheets(const Rom *rom, Pack *pack, const bool *used)
{
    Blocks all = { 0 };
    int number, part;

    for (number = 0; number < SETS; number++) {
        u8 *room = get(0x8000);
        Bytes dots = { 0 };
        bool any = false;
        int i;

        for (part = 0; part < 2; part++) {
            int sheet = rom_u8(rom, 0xF61C06 + 8 * (u32)number + (u32)part);

            if (used[number] && sheet != 0xFF) {
                Bytes data = rom_unpack(rom, rom_u24(rom, 0xF62220 + 3 * (u32)sheet), NULL);

                memcpy(room + part * 0x1000, data.p, MIN(data.n, 0x7000));
            }
        }
        for (i = 0; i < 0x2000; i++) {
            any |= room[i] != 0;
        }
        if (any) {
            put_tiles(&dots, room, 0x2000, 4);
        }
        block_add(&all, dots.p, dots.n);
    }
    pack_blocks(pack, "moving_tile_sheets", &all);
}

static void tiles(const Rom *rom, Pack *pack, const bool *used)
{
    Bytes rows = { 0 };
    int number, slot, n;

    for (number = 0; number < SETS; number++) {
        u32 at = 0xFDF310 + (u32)rom_u16(rom, 0xFDF290 + 2 * (u32)number);

        for (slot = 0; slot < TILE_SLOTS; slot++) {
            int pictures = rom_u8(rom, at++), again;

            if (!used[number] || pictures == NO_TILES) {
                put_u16(&rows, 0xFFFF);
                put_zeros(&rows, 4 * STEPS);
                continue;
            }
            again = pictures ? STEPS / pictures : 0;
            if (again * pictures != STEPS) {
                fail("moving tiles with %d pictures", pictures);
            }
            put_u16(&rows, (rom_u16(rom, at) - GROUND_TILES) >> 4);
            for (n = 0; n < STEPS; n++) {
                put_u16(&rows, rom_u8(rom, at + 2 + (u32)(n % pictures)) << 2);
            }
            for (n = 0; n < STEPS; n++) {
                put_u16(&rows, (rom_u16(rom, at + 2 + (u32)pictures + 2 * (u32)(n % pictures)) - PICTURES) >> 5);
            }
            at += 2 + 3 * (u32)pictures;
        }
    }
    pack_bytes(pack, "place_moving_tiles", &rows, TILE_SLOTS * 34);
}

static void colours(const Rom *rom, Pack *pack)
{
    Bytes rows = { 0 };
    Ints pictures = { 0 }, lists = { 0 };
    int number, slot, n;

    for (number = 0; number < COLOUR_SETS; number++) {
        u32 at = 0xFDFA77 + (u32)rom_u16(rom, 0xFDF9C7 + 2 * (u32)number);

        for (slot = 0; slot < COLOUR_SLOTS; slot++) {
            const u8 *of = rom_bytes(rom, at, 4);
            int kind = of[0], first = of[1], count = of[2], frames = of[3], steps = (kind & 15) + 1, shown = 0, order = 0;

            if (kind < 0x10) {
                at++;
                put_zeros(&rows, 10);
                continue;
            }
            at += 4;
            kind >>= 4;
            if (kind == IN_ORDER || kind == BY_LIST) {
                u32 source = 0xF60000 | (u32)rom_u16(rom, at);
                int needed = steps;

                at += 3;
                if (kind == BY_LIST) {
                    order = lists.n;
                    needed = 0;
                    for (n = 0; n < steps; n++) {
                        int listed = rom_u8(rom, at++);

                        needed = MAX(needed, listed + 1);
                        add_int(&lists, listed);
                    }
                }
                shown = pictures.n;
                for (n = 0; n < needed * count; n++) {
                    add_int(&pictures, rom_u16(rom, source + 2 * (u32)n));
                }
            }
            put_u8(&rows, kind);
            put_u8(&rows, steps);
            put_u8(&rows, first);
            put_u8(&rows, count);
            put_u8(&rows, frames);
            put_u8(&rows, 0);
            put_u16(&rows, shown);
            put_u16(&rows, order);
        }
    }
    pack_bytes(pack, "place_moving_colours", &rows, COLOUR_SLOTS * 10);
    pack_u16(pack, "moving_colour_pictures", pictures.p, pictures.n);
    pack_u8(pack, "moving_colour_lists", lists.p, lists.n);
}

void build_field_moving(const Rom *rom, Pack *pack)
{
    bool used[256] = { false };
    int n;

    share("moving_tile_sheets");
    share("moving_tile_sheets.starts");
    share("place_moving_tiles");
    share("place_moving_colours");
    share("moving_colour_pictures");
    share("moving_colour_lists");
    for (n = 0; n < 512; n++) {
        used[rom_u8(rom, 0xF60001 + 14 * (u32)n)] = true;
    }
    sheets(rom, pack, used);
    tiles(rom, pack, used);
    colours(rom, pack);
}
