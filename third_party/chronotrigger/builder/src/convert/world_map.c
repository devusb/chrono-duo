/* world_map.c: the eight world maps: tiles, colours, the maps of both layers, the kinds of ground, the regions, the exits
 * and other places, and the places' names. Both cartridges have the same ones but for the names and some art. */
#include "cloud_field.h"
#include "scene_quilt.h"
#include "text.h"
#include "world_1999.h"
#include "world_sky.h"

enum {
    RECORDS = 0xC6FD00, WORLDS = 8, RECORD_BYTES = 23,
    COLOURS_OF = 10, BIG_TILES_OF = 16, MAP_OF = 17, PLACES_OF = 21,    /* in a world's record: numbers in the lists */
    MIST_TILES = 20,
    TO_PLACE = 0x1FF,
    /* the world over the clouds: from this line of layer 1 on there are clouds, from that one on they are not pressed flat */
    FLOATING = 5, CLOUDS_FROM = 352, CLOUDS_FLAT_FROM = 400, CLOUDS_WIDE = 768, FLOATING_HIGH = MAP_HIGH * 16,
    FIXED_COLOURS = 0xC6F5E0,
    NAMES = 0xC6F400, NAME_COUNT = 112, NAME_ENDS = 9
};

/* the lists of packed blocks, three bytes for each place, and how many are there */
typedef struct List { u32 place; int count; } List;
static const List sprites = { 0xC6FDF0, 14 }, tile_blocks = { 0xC6FE20, 37 }, colour_blocks = { 0xC6FEA0, 19 },
    big_tiles = { 0xC6FF00, 6 }, map_blocks = { 0xC6FF20, 8 }, layer_3_maps = { 0xC6FF40, 6 }, ground_kinds = { 0xC6FF80, 7 },
    region_maps = { 0xC6FFA0, 3 }, place_lists = { 0xC6FFC0, 10 };

/* what is needed more than once, unpacked */
typedef struct Lists { Blocks tiles, colours, big, maps; } Lists;

static Blocks unpacked(const Rom *rom, List list)
{
    Blocks out = { 0 };
    int n;

    for (n = 0; n < list.count; n++) {
        Bytes one = rom_unpack(rom, rom_u24(rom, list.place + 3 * (u32)n), NULL);

        block_add(&out, one.p, one.n);
    }
    return out;
}

/* Two numbers a byte, the left one in the upper half. */
static void put_halves(Bytes *out, const u8 *data, size_t bytes)
{
    size_t n;

    for (n = 0; n < bytes; n++) {
        put_u8(out, data[n] >> 4);
        put_u8(out, data[n] & 15);
    }
}

static void put_cells(Bytes *out, const u8 *words, size_t bytes)
{
    size_t n;

    for (n = 0; n + 1 < bytes; n += 2) {
        put_cell(out, (int)le16(words + n));
    }
}

static bool of_layer_3(int n) { return n == 20 || n == 21 || n == 34 || n == 35 || n == 36; }   /* tiles of four colours */

static const u8 *record_of(const Rom *rom, int world)
{
    return rom_bytes(rom, 0xC60000 | (u32)rom_u16(rom, RECORDS + 2 * (u32)world), RECORD_BYTES);
}

/* A block of a list, which has to have so many bytes. */
static const u8 *block_of(const Blocks *blocks, int number, size_t bytes)
{
    if (number >= blocks->n || blocks->p[number].n < bytes) {
        fail("a world's record goes by a block %d that is not there or is cut short", number);
    }
    return blocks->p[number].data;
}

/* ---- the maps ---- */
static const int *look_of(const Rom *rom, const Lists *lists, int world)
{
    const u8 *record = record_of(rom, world), *colours = block_of(&lists->colours, record[COLOURS_OF], 0);

    return world_1999_big_tiles(record, &lists->tiles, block_of(&lists->big, record[BIG_TILES_OF], BIG_WORDS * 2), colours,
                                (int)(lists->colours.p[record[COLOURS_OF]].n / 2));
}

static void maps(const Rom *rom, Pack *pack, const Lists *lists)
{
    Bytes out = { 0 };
    u8 *new_map = get_copy(block_of(&lists->maps, NEW_MAP, MAP_BYTES), MAP_BYTES);
    int n;

    world_1999_whole_map(new_map, block_of(&lists->maps, OLD_MAP, MAP_BYTES), look_of(rom, lists, OLD_WORLD),
                         look_of(rom, lists, NEW_WORLD));
    for (n = 0; n < lists->maps.n; n++) {
        put_bytes(&out, n == NEW_MAP ? new_map : lists->maps.p[n].data, lists->maps.p[n].n);
    }
    pack_bytes(pack, "world_maps", &out, MAP_BYTES);
}

/* Layer 1 of the world over the clouds for a wide window, in which the clouds do not come again. */
static void clouds_below(const Rom *rom, Pack *pack, const Lists *lists)
{
    enum { SIDE = CLOUD_SIDE };
    const u8 *record = record_of(rom, FLOATING), *map = block_of(&lists->maps, record[MAP_OF], MAP_BYTES);
    const u8 *big = block_of(&lists->big, record[BIG_TILES_OF], BIG_WORDS * 2), *tiles = world_tiles_of(record, &lists->tiles);
    const u8 *colours = block_of(&lists->colours, record[COLOURS_OF], 0);
    int colour_count = (int)(lists->colours.p[record[COLOURS_OF]].n / 2), colour_of[0x100] = { 0 }, x, y, n;
    u8 *art = NEW(u8, FLOATING_HIGH * SIDE);
    Strip rows = { NEW(u8, FLOATING_HIGH * CLOUDS_WIDE), CLOUDS_WIDE, FLOATING_HIGH };

    for (n = 0; n < 0x100 && n < colour_count; n++) {
        colour_of[n] = (int)le16(colours + 2 * n);
    }
    for (y = 0; y < FLOATING_HIGH; y++) {
        for (x = 0; x < SIDE; x++) {
            int tile = map[(y >> 4) * MAP_WIDE + (x >> 4)];
            int cell = (int)le16(big + 2 * (tile * 4 + (y >> 3 & 1) * 2 + (x >> 3 & 1)));
            int across = cell & 0x4000 ? 7 - x % 8 : x % 8, down = cell & 0x8000 ? 7 - y % 8 : y % 8;

            art[y * SIDE + x] = (u8)((cell >> 10 & 7) * 16 + tiles[(cell & 0x3FF) * 64 + down * 8 + across]);
        }
    }
    for (y = 0; y < CLOUDS_FROM; y++) {
        for (x = 0; x < CLOUDS_WIDE; x++) {
            rows.dots[y * CLOUDS_WIDE + x] = art[y * SIDE + x % SIDE];
        }
    }
    memcpy(rows.dots + CLOUDS_FROM * CLOUDS_WIDE,
           cloud_field(art + CLOUDS_FROM * SIDE, FLOATING_HIGH - CLOUDS_FROM, CLOUDS_WIDE, CLOUDS_FLAT_FROM - CLOUDS_FROM,
                       colour_of), (size_t)(FLOATING_HIGH - CLOUDS_FROM) * CLOUDS_WIDE);
    pack_strip(pack, "world_wide_clouds", &rows, rows.dots[(FLOATING_HIGH - 1) * CLOUDS_WIDE] >> 4, 16);
}

/* Layer 3: the console's maps, and the long ones. */
static void skies(const Rom *rom, Pack *pack, const Lists *lists)
{
    Blocks own = unpacked(rom, layer_3_maps), maps_out = { 0 }, long_maps = { 0 };
    Bytes mist = { 0 };
    int n, k;

    put_tiles(&mist, lists->tiles.p[MIST_TILES].data, lists->tiles.p[MIST_TILES].n, 2);
    for (n = 0; n < own.n; n++) {
        Bytes cells = { 0 }, long_cells = { 0 };
        int count = (int)(own.p[n].n / 2);
        u16 *words = NEW(u16, count);
        const u16 *made;

        for (k = 0; k < count; k++) {
            words[k] = (u16)le16(own.p[n].data + 2 * k);
        }
        put_cells(&cells, own.p[n].data, own.p[n].n);
        block_add(&maps_out, cells.p, cells.n);
        made = world_sky_long_map(n, words, count, &mist);
        for (k = 0; made != NULL && k < SKY_CELLS; k++) {
            put_cell(&long_cells, made[k]);
        }
        block_add(&long_maps, long_cells.p, long_cells.n);
    }
    pack_blocks(pack, "world_layer_3_maps", &maps_out);
    pack_blocks(pack, "world_long_layer_3_maps", &long_maps);
}

/* ---- the worlds' records and places ---- */
static void records(const Rom *rom, Pack *pack)
{
    enum { EXITS, EVENTS, MARKS, KINDS };
    static const u8 sizes[KINDS] = { 7, 3, 3 }, made[KINDS] = { 10, 4, 4 };     /* bytes of one, there and here */
    Bytes rows = { 0 }, out[KINDS] = { { 0 } };
    int world, kind, n;

    for (world = 0; world < WORLDS; world++) {
        const u8 *record = record_of(rom, world);
        Bytes places = rom_unpack(rom, rom_u24(rom, place_lists.place + 3 * (u32)record[PLACES_OF]), NULL);
        size_t at = 0;
        int counts[KINDS], firsts[KINDS];

        for (kind = 0; kind < KINDS; kind++) {
            firsts[kind] = (int)(out[kind].n / made[kind]);
            if (at >= places.n || at + 1 + (size_t)places.p[at] * sizes[kind] > places.n) {
                fail("the places of world %d are cut off", world);
            }
            counts[kind] = places.p[at++];
            for (n = 0; n < counts[kind]; n++, at += sizes[kind]) {
                const u8 *one = places.p + at;

                put_u8(&out[kind], one[0] >> 7);
                put_u8(&out[kind], one[0] & 0x7F);
                put_u8(&out[kind], one[1]);
                put_u8(&out[kind], one[2]);
                if (kind == EXITS) {            /* a place's name, and where it leads to */
                    put_u16(&out[kind], (int)le16(one + 3) & TO_PLACE);
                    put_u8(&out[kind], one[4] >> 1);
                    put_bytes(&out[kind], one + 5, 2);
                    put_u8(&out[kind], 0);
                }
            }
        }
        put_bytes(&rows, record, 7);
        put_u8(&rows, record[8]);
        put_u8(&rows, record[10]);
        put_u8(&rows, record[11]);
        put_bytes(&rows, record + 12, 9);
        for (kind = 0; kind < KINDS; kind++) {
            put_u8(&rows, counts[kind]);
        }
        for (kind = 0; kind < KINDS; kind++) {
            put_u16(&rows, firsts[kind]);
        }
    }
    pack_bytes(pack, "world_records", &rows, 28);
    pack_bytes(pack, "world_exits", &out[EXITS], made[EXITS]);
    pack_bytes(pack, "world_events", &out[EVENTS], made[EVENTS]);
    pack_bytes(pack, "world_marks", &out[MARKS], made[MARKS]);
}

/* The places' names with their ends: 0, in the Japanese version the end of a page. */
static void place_names(const Rom *rom, Pack *pack)
{
    Blocks names = { 0 };
    int n;

    for (n = 0; n < NAME_COUNT; n++) {
        u32 place = 0xC60000 | (u32)rom_u16(rom, NAMES + 2 * (u32)n);
        size_t length = text_length(rom, place, VER(rom, -1, NAME_ENDS));

        block_add(&names, rom_bytes(rom, place, length), length);
    }
    pack_blocks(pack, "world_place_names", &names);
}

void build_world_map(const Rom *rom, Pack *pack)
{
    Lists lists = { unpacked(rom, tile_blocks), unpacked(rom, colour_blocks), unpacked(rom, big_tiles),
                    unpacked(rom, map_blocks) };
    Blocks blocks, out = { 0 };
    Bytes b = { 0 };
    int n;

    share_strip("world_wide_clouds");
    if (!rom->jp) {
        clouds_below(rom, pack, &lists);
    }
    for (n = 0; n < lists.tiles.n; n++) {
        b.n = 0;
        put_tiles(&b, lists.tiles.p[n].data, lists.tiles.p[n].n, of_layer_3(n) ? 2 : 4);
        block_add(&out, b.p, b.n);
    }
    pack_blocks(pack, "world_tile_blocks", &out);
    blocks = unpacked(rom, sprites);
    out = (Blocks){ 0 };
    for (n = 0; n < blocks.n; n++) {
        b.n = 0;
        put_tiles(&b, blocks.p[n].data, blocks.p[n].n, 4);
        block_add(&out, b.p, b.n);
    }
    pack_blocks(pack, "world_sprite_blocks", &out);
    pack_blocks(pack, "world_colour_blocks", &lists.colours);
    pack_raw(pack, "world_fixed_colours", rom_bytes(rom, FIXED_COLOURS, 3 * 16 * 2), 3 * 16 * 2, 2);
    b = (Bytes){ 0 };
    for (n = 0; n < lists.big.n; n++) {
        put_cells(&b, lists.big.p[n].data, lists.big.p[n].n);
    }
    pack_bytes(pack, "world_big_tiles", &b, BIG_WORDS * 6);
    maps(rom, pack, &lists);
    b = (Bytes){ 0 };
    blocks = unpacked(rom, ground_kinds);
    for (n = 0; n < blocks.n; n++) {
        put_halves(&b, blocks.p[n].data, blocks.p[n].n);
    }
    pack_bytes(pack, "world_ground_kinds", &b, 256 * 4);
    b = (Bytes){ 0 };
    blocks = unpacked(rom, region_maps);
    for (n = 0; n < blocks.n; n++) {
        put_halves(&b, blocks.p[n].data, blocks.p[n].n);
    }
    pack_bytes(pack, "world_regions", &b, MAP_WIDE * MAP_HIGH);
    skies(rom, pack, &lists);
    records(rom, pack);
    place_names(rom, pack);
}
