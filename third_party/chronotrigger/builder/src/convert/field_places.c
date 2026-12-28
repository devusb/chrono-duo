/* field_places.c: the places of the game (src/data/field_places_tables.h): a record for each, the layouts their maps are
 * laid out by, the sets of map tiles, the sheets of dots, the colours, the exits and the chests.
 *
 * A place that only the Japanese version has something left in (number 0x58) is taken from the US version, as everything
 * here. */
#include "base.h"

enum { PLACES = 512, NOTHING = 0xFF, TILE_SETS = 64, OVER_SETS = 32, SHEETS = 224, LAYOUTS = 201 };

typedef struct Layouts { Bytes rows, tiles, ground; int tile_count, ground_count; Blocks kinds; } Layouts;

/* A step in 16ths of a dot from four bits: a power of two in the lower three, the way in the fourth. */
static int drift(int setting)
{
    int power = setting & 7, step = power ? 1 << (power - 1) : 0;

    return setting & 8 ? -step : step;
}

/* The number of a MapGround (src/data/field_places_tables.h) from the three bytes of a tile. */
static int ground(Layouts *l, int shape, int first, int second)
{
    static const u8 pushes[4] = { 0, 8, 16, 32 };
    u8 kind[12] = {
        (u8)shape, first & 3, pushes[first >> 2 & 3], first >> 4 & 1, first >> 6 & 1, (u8)(first >> 7), second & 3,
        second >> 2 & 1,
        second >> 3 & 3, second >> 5 & 1, second >> 6 & 1, (u8)(second >> 7)
    };

    return block_number(&l->kinds, kind, sizeof kind);
}

/* A layout: six bytes of settings, the numbers of the layers' tiles row by row, and three bytes for each tile of layer 1's
 * size, with run lengths. */
static void add_layout(Layouts *l, const u8 *data, size_t bytes)
{
    int sizes = data[0], switches = data[1], drift_2 = data[2], drift_3 = data[3], screens = data[4], mixing = data[5];
    int size[6], layer, n, i, tiles_of, found = 0;
    bool there = switches & 0x80;
    size_t at = 6, from[3], end[3];
    u8 *properties;

    for (n = 0; n < 4; n++) {
        size[n] = ((sizes >> 2 * n & 3) + 1) * 16;
    }
    size[4] = ((switches & 3) + 1) * 16;
    size[5] = ((switches >> 2 & 3) + 1) * 16;
    for (layer = 0; layer < 3; layer++) {
        size_t count = layer < 2 || there ? (size_t)(size[layer * 2] * size[layer * 2 + 1]) : 0;

        from[layer] = MIN(at, bytes);
        end[layer] = MIN(at + count, bytes);
        at += count;
    }
    /* Five layouts end a few tiles too early: those are closed to all. */
    tiles_of = size[0] * size[1];
    properties = get((size_t)tiles_of * 3);
    while (found < tiles_of && at < bytes) {
        u8 three[3];
        int run = 1;

        if (at + 3 > bytes) {
            fail("a layout ends in the middle of a tile");
        }
        memcpy(three, data + at, 3);
        at += 3;
        if (three[0] & 0x80) {
            if (at >= bytes) {
                fail("a layout ends in the middle of a run");
            }
            run = data[at] ? data[at] : 256;
            at++;
        }
        three[0] &= 0x7F;
        for (; run > 0 && found < tiles_of; run--) {
            memcpy(properties + 3 * found++, three, 3);
        }
    }
    for (layer = 0; layer < 3; layer++) {
        int wide = size[layer * 2];

        put_u32(&l->rows, l->tile_count);
        for (n = 0; n < (int)(end[layer] - from[layer]); n++) {
            /* Layers 1 and 2 have a ninth bit of their numbers with the ground. */
            int more = 0;

            if (layer < 2) {
                more = properties[3 * (n / wide * size[0] + n % wide)] >> layer & 1;
            }
            put_u16(&l->tiles, data[from[layer] + (size_t)n] | more << 8);
            l->tile_count++;
        }
    }
    put_u32(&l->rows, l->ground_count);
    for (i = 0; i < tiles_of; i++) {
        const u8 *of = properties + 3 * i;

        put_u16(&l->ground, ground(l, of[0] >> 2, of[1], of[2]));
        l->ground_count++;
    }
    for (n = 0; n < 6; n++) {
        put_u8(&l->rows, size[n]);
    }
    put_u8(&l->rows, there);
    put_u8(&l->rows, switches >> 4 & 1);
    put_u8(&l->rows, switches >> 5 & 1);
    put_u8(&l->rows, switches >> 6 & 1);
    put_u8(&l->rows, drift(drift_2));
    put_u8(&l->rows, drift(drift_2 >> 4));
    put_u8(&l->rows, drift(drift_3));
    put_u8(&l->rows, drift(drift_3 >> 4));
    put_u8(&l->rows, (screens & 7) | (screens & 8) << 1);
    put_u8(&l->rows, (screens >> 4 & 7) | (screens >> 3 & 0x10));
    put_u8(&l->rows, mixing);
    put_zeros(&l->rows, 3);
}

/* Map tiles: four cells each, upper left, upper right, lower left, lower right. */
static void tile_sets(const Rom *rom, Pack *pack, const char *name, u32 at, int count, const bool *used, size_t words)
{
    Blocks sets = { 0 };
    int number;

    for (number = 0; number < count; number++) {
        Bytes cells = { 0 };

        if (used[number]) {
            Bytes data = rom_unpack(rom, rom_u24(rom, at + 3 * (u32)number), NULL);
            size_t n;

            if (data.n != 0 && data.n != words * 2) {
                fail("a set of map tiles of %lu bytes", (unsigned long)data.n);
            }
            for (n = 0; n < data.n; n += 2) {
                put_cell(&cells, (int)le16(data.p + n));
            }
        }
        block_add(&sets, cells.p, cells.n);
    }
    pack_blocks(pack, name, &sets);
}

static void sheets(const Rom *rom, Pack *pack, const char *name, const bool *used, int planes)
{
    Blocks out = { 0 };
    int number;

    for (number = 0; number < SHEETS; number++) {
        size_t m = mark();
        Bytes data = { 0 }, dots = { 0 };

        if (used[number]) {
            data = rom_unpack(rom, rom_u24(rom, 0xF62220 + 3 * (u32)number), NULL);
        }
        put_zeros(&data, (size_t)mod(-(int)data.n, planes * 8));
        put_tiles(&dots, data.p, data.n, planes);
        if (dots.n == 0) {
            release(m);
        }
        block_add(&out, dots.p, dots.n);
    }
    pack_blocks(pack, name, &out);
}

/* The place's exits, seven bytes each. */
static void exits(const Rom *rom, Pack *pack)
{
    Blocks all = { 0 };
    int place;

    for (place = 0; place < PLACES; place++) {
        int at = rom_u16(rom, 0xE50000 + 2 * (u32)place), end = rom_u16(rom, 0xE50002 + 2 * (u32)place);
        Bytes block = { 0 };

        for (; at < end; at += 7) {
            const u8 *of = rom_bytes(rom, 0xE50000 + (u32)at, 7);
            int size = of[2], facing = of[4];

            put_u8(&block, of[0]);
            put_u8(&block, of[1]);
            put_u8(&block, (size & 0x7F) + 1);
            put_u8(&block, size >> 7);
            put_u16(&block, of[3] | (facing & 1) << 8);
            put_u8(&block, of[5]);
            put_u8(&block, of[6]);
            put_u8(&block, (facing >> 1 & 0x0F) | (facing & 0x80));
            put_u8(&block, 0);
        }
        block_add(&all, block.p, block.n);
    }
    pack_blocks(pack, "place_exits", &all);
}

/* Chests, four bytes each. A list whose first position is 0 stands for that of another place. */
static void chests(const Rom *rom, Pack *pack)
{
    const u8 *starts = rom_bytes(rom, 0xF5F000, 2 * (PLACES + 1));
    int first = (int)le16(starts), number;
    Blocks all = { 0 };

    for (number = 0; number < PLACES; number++) {
        int at = (int)le16(starts + 2 * number), end = (int)le16(starts + 2 * number + 2);
        Bytes block = { 0 };

        while (at < end && rom_u16(rom, 0xF50000 + (u32)at) == 0) {
            int other = rom_u16(rom, 0xF50002 + (u32)at);

            if (other >= PLACES) {
                fail("the chests of a place that is not there: %d", other);
            }
            at = (int)le16(starts + 2 * other);
            end = (int)le16(starts + 2 * other + 2);
        }
        for (; at < end; at += 4) {
            int position = rom_u16(rom, 0xF50000 + (u32)at), holds = rom_u16(rom, 0xF50002 + (u32)at), kind = 0,
                what = holds & 0x1FF;

            if (holds & 0x8000) {
                kind = 1;
                what = (holds & 0x7FFF) * 2;
            } else if (holds & 0x4000) {
                kind = 2;
                what = 0;
            }
            put_u8(&block, position & 0xFF);
            put_u8(&block, position >> 8);
            put_u8(&block, kind);
            put_u8(&block, 0);
            put_u16(&block, what);
            put_u16(&block, floor_div(at - first, 4));
        }
        block_add(&all, block.p, block.n);
    }
    pack_blocks(pack, "place_chests", &all);
}

void build_field_places(const Rom *rom, Pack *pack)
{
    static const char *const shared[] = {
        "place_records", "place_layouts", "layout_tiles", "layout_ground", "ground_kinds", "place_tile_sets",
        "place_tile_sets.starts", "place_over_sets", "place_over_sets.starts", "ground_sheet_sets", "ground_sheets",
        "ground_sheets.starts", "over_sheets", "over_sheets.starts", "place_colours", "place_exits",
        "place_exits.starts", "place_chests", "place_chests.starts"
    };
    static const u8 empty_start[6] = { 0, 0, 0, 0, 0x03, 0 }, empty_end[4] = { 0x80, 0, 0, 0 };
    const u8 *chosen = rom_bytes(rom, 0xF61C00, TILE_SETS * 8);
    bool *used = NEW(bool, 0x10000), ground_sets[256] = { false }, over_sets[256] = { false }, of_ground[256] = { false };
    Bytes rows = { 0 }, empty = { 0 };
    Layouts layouts = { 0 };
    int n, i, most = 0;

    for (n = 0; n < COUNT(shared); n++) {
        share(shared[n]);
    }

    /* ---- the records ---- */
    for (n = 0; n < PLACES; n++) {
        const u8 *record = rom_bytes(rom, 0xF60000 + 14 * (u32)n, 14);

        put_bytes(&rows, record, 6);
        put_bytes(&rows, record + 8, 2);
        put_u8(&rows, record[10] & 0x7F);
        put_u8(&rows, record[12]);
        put_u8(&rows, record[11]);
        put_u8(&rows, record[13]);
        put_u8(&rows, record[10] >> 7);
        put_u8(&rows, 0);
        used[le16(record + 4)] = true;
        if (record[1] != NOTHING) {
            ground_sets[record[1]] = true;
        }
        if (record[2] != NOTHING) {
            over_sets[record[2]] = true;
        }
        if (record[3] != NOTHING) {
            most = MAX(most, record[3]);
        }
    }
    pack_bytes(pack, "place_records", &rows, 14);

    /* ---- the layouts ---- */
    put_bytes(&empty, empty_start, sizeof empty_start);
    put_zeros(&empty, 512);
    put_bytes(&empty, empty_end, sizeof empty_end);
    for (n = 0; n < LAYOUTS; n++) {
        Bytes data = used[n] ? rom_unpack(rom, rom_u24(rom, 0xF61E00 + 3 * (u32)n), NULL) : empty;

        add_layout(&layouts, data.p, data.n);
    }
    pack_bytes(pack, "place_layouts", &layouts.rows, 36);
    pack_bytes(pack, "layout_tiles", &layouts.tiles, 2);
    pack_bytes(pack, "layout_ground", &layouts.ground, 2);
    rows.n = 0;
    for (n = 0; n < layouts.kinds.n; n++) {
        put_bytes(&rows, layouts.kinds.p[n].data, 12);
    }
    pack_bytes(pack, "ground_kinds", &rows, 12);

    /* ---- map tiles and sheets of dots ---- */
    tile_sets(rom, pack, "place_tile_sets", 0xF62100, TILE_SETS, ground_sets, 512 * 4);
    tile_sets(rom, pack, "place_over_sets", 0xF621C0, OVER_SETS, over_sets, 256 * 4);
    pack_raw(pack, "ground_sheet_sets", chosen, TILE_SETS * 8, 8);
    for (n = 0; n < TILE_SETS; n++) {
        for (i = 0; ground_sets[n] && i < 8; i++) {
            of_ground[chosen[n * 8 + i]] = true;
        }
    }
    of_ground[NOTHING] = false;
    sheets(rom, pack, "ground_sheets", of_ground, 4);
    sheets(rom, pack, "over_sheets", over_sets, 2);

    /* ---- colours: 1 to 15 of the palettes 1 to 7 ---- */
    pack_raw(pack, "place_colours", rom_bytes(rom, 0xF624C0, (size_t)(most + 1) * 210), (size_t)(most + 1) * 210, 210);
    exits(rom, pack);
    chests(rom, pack);
}
