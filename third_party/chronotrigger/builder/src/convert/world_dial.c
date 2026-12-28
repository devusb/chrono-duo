/* world_dial.c: the dial on which the Epoch's time is chosen, and the map of the whole era. */
#include "base.h"

enum {
    ERAS = 7, SIGNS = 7, WORLDS = 8, STEPS = 32, NEEDLES = 3,
    LISTED = 64,                                /* sprite tiles the dial puts in an order of its own */
    TILE = 32,                                  /* bytes of one */
    GROUND_TILES = 32, GROUND_SIDE = 32
};

static void as_it_is(const Rom *rom, Pack *pack, const char *name, u32 place, size_t bytes, size_t element)
{
    pack_raw(pack, name, rom_bytes(rom, place, bytes), bytes, element);
}

static void sprite_tiles(const Rom *rom, Pack *pack, u32 place)
{
    Bytes tiles = rom_unpack(rom, place, NULL), sorted = { 0 }, dots = { 0 };
    const u8 *order = rom_bytes(rom, VER(rom, 0xC27321, 0xC27275), LISTED);
    int n;

    for (n = 0; n < LISTED; n++) {
        if ((size_t)(order[n] + 1) * TILE > tiles.n) {
            fail("the dial has no tile %d", order[n]);
        }
        put_bytes(&sorted, tiles.p + order[n] * TILE, TILE);
    }
    if (tiles.n > LISTED * TILE) {
        put_bytes(&sorted, tiles.p + LISTED * TILE, tiles.n - LISTED * TILE);
    }
    put_tiles(&dots, sorted.p, sorted.n, 4);
    pack_bytes(pack, "dial_sprite_tiles", &dots, 64);
}

void build_world_dial(const Rom *rom, Pack *pack)
{
    const u8 *places = rom_bytes(rom, VER(rom, 0xC27220, 0xC27174), 6 * 2);
    const u8 *dots, *signs, *sign_pictures, *across, *down;
    Bytes colours, ground, b = { 0 }, ground_tiles = { 0 }, all_signs = { 0 }, map_tiles = { 0 }, sizes = { 0 };
    int n;

    sprite_tiles(rom, pack, 0xC30000 | le16(places));
    colours = rom_unpack(rom, 0xC60000 | le16(places + 2 * 2), NULL);
    pack_bytes(pack, "dial_colours", &colours, 2);
    ground = rom_unpack(rom, 0xC60000 | le16(places + 4 * 2), NULL);
    for (n = 0; n < GROUND_SIDE * GROUND_SIDE && (size_t)n * 2 < ground.n; n++) {
        put_u8(&b, ground.p[n * 2]);
    }
    pack_bytes(pack, "dial_ground", &b, GROUND_SIDE);
    dots = rom_bytes(rom, 0xC6F700, GROUND_TILES * 32);
    for (n = 0; n < GROUND_TILES * 32; n++) {   /* two dots a byte, the left one in the upper half */
        put_u8(&ground_tiles, dots[n] >> 4);
        put_u8(&ground_tiles, dots[n] & 15);
    }
    pack_bytes(pack, "dial_ground_tiles", &ground_tiles, 64);
    as_it_is(rom, pack, "dial_places", VER(rom, 0xC26C97, 0xC26BEB), 2 * ERAS * 2, 2);
    as_it_is(rom, pack, "dial_angles", VER(rom, 0xC26CB3, 0xC26C07), ERAS * 2, 2);
    as_it_is(rom, pack, "dial_needle", VER(rom, 0xC26F2D, 0xC26E81), NEEDLES * 2, 2);
    signs = rom_bytes(rom, VER(rom, 0xC271DD, 0xC27131), SIGNS * 2);
    sign_pictures = rom_bytes(rom, VER(rom, 0xC271EB, 0xC2713F), SIGNS * 2);
    for (n = 0; n < SIGNS; n++) {
        put_bytes(&all_signs, signs + 2 * n, 2);
        put_bytes(&all_signs, sign_pictures + 2 * n, 2);
    }
    pack_bytes(pack, "dial_signs", &all_signs, 4);

    put_tiles(&map_tiles, rom_bytes(rom, 0xC6F500, 64), 64, 4);
    pack_bytes(pack, "era_map_sprite_tiles", &map_tiles, 64);
    as_it_is(rom, pack, "era_map_colours", 0xC6F540, 16 * 2, 2);
    across = rom_bytes(rom, 0xC6F560, STEPS * 2);
    down = rom_bytes(rom, 0xC6F5A0, STEPS * 2);
    for (n = 0; n < STEPS; n++) {
        put_bytes(&sizes, across + 2 * n, 2);
        put_bytes(&sizes, down + 2 * n, 2);
    }
    pack_bytes(pack, "era_map_sizes", &sizes, 4);
    as_it_is(rom, pack, "era_map_name_places", VER(rom, 0xC268E4, 0xC26838), WORLDS * 2, 2);
    as_it_is(rom, pack, "era_map_names", VER(rom, 0xC269F0, 0xC26944), WORLDS, 1);
}
