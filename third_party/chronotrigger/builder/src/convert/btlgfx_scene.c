/* btlgfx_scene.c: the living background of the last battle (src/data/btlgfx_scene_tables.h). Its sheets of tiles are among
 * the places' own: ground_sheets of field_places.c. With them goes what a wide picture shows beside the pictures
 * (last_battle_eras.c). */
#include "last_battle_eras.h"

enum {
    PICTURES = ERA_COUNT, SHEETS = 4, SET_COLOURS = 14, SETS = 9, WAVE_LINES = 32,
    CELLS = ERA_CELLS * ERA_CELLS, COLOUR_BYTES = ERA_PALETTES * 16 * 2,
    TILE = 64, ART_TILES = 1024, FIRST_SHEET = 256, SHEET_TILES = 128, NO_SHEET = 0xFF
};

/* Each picture's map with its sides, and the tiles of these. */
static void wide_picture(const Rom *rom, SideMaps *maps, int picture, const u8 *cells, const u8 *sheets, Bytes *wide, Blocks *art)
{
    const u8 *from = rom_bytes(rom, 0xD0FA00 + (u32)rom_u16(rom, 0xD1ECCF + 2 * (u32)picture), COLOUR_BYTES);
    u8 *own_art = get(ART_TILES * TILE);
    int colours[ERA_PALETTES][16], n;
    Blocks tiles = { 0 };
    Bytes all = { 0 }, map;

    for (n = 0; n < ERA_PALETTES * 16; n++) {
        colours[n / 16][n % 16] = (int)le16(from + 2 * n);
    }
    for (n = 0; n < SHEETS; n++) {
        if (sheets[n] != NO_SHEET) {
            if (sheets[n] >= maps->sheets[0].n) {
                fail("the last battle has no sheet %d", sheets[n]);
            }
            memcpy(own_art + (FIRST_SHEET + n * SHEET_TILES) * TILE, maps->sheets[0].p[sheets[n]].data,
                   MIN(maps->sheets[0].p[sheets[n]].n, SHEET_TILES * TILE));
        }
    }
    map = last_battle_eras_wide(maps, picture, cells, own_art, colours, &tiles);
    put_bytes(wide, map.p, map.n);
    for (n = 0; n < tiles.n; n++) {
        put_bytes(&all, tiles.p[n].data, tiles.p[n].n);
    }
    block_add(art, all.p, all.n);
}

void build_btlgfx_scene(const Rom *rom, Pack *pack)
{
    static const char *const shared[] = {
        "scene_pictures", "last_battle_maps", "scene_colours", "scene_other_colours", "scene_colour_sets", "scene_starts",
        "scene_waves", "scene_wide_maps", "scene_side_art", "scene_side_art.starts"
    };
    const u8 *sheets = rom_bytes(rom, 0xD1ECDB, PICTURES * SHEETS);
    SideMaps *maps = side_maps(rom);
    Bytes cells = { 0 }, wide = { 0 }, colours = { 0 }, sets = { 0 }, waves = { 0 };
    Blocks art = { 0 };
    int n, k;

    for (n = 0; n < COUNT(shared); n++) {
        share(shared[n]);
    }
    for (n = 0; n < PICTURES; n++) {
        Bytes data = rom_unpack(rom, rom_u24(rom, 0xD0E000 + 3 * (u32)n), NULL);

        if (data.n < CELLS * 2) {
            fail("a picture of the last battle is too short");
        }
        for (k = 0; k < CELLS; k++) {
            put_cell(&cells, (int)le16(data.p + 2 * k));
        }
        put_bytes(&colours, rom_bytes(rom, 0xD0FA00 + (u32)rom_u16(rom, 0xD1ECCF + 2 * (u32)n), COLOUR_BYTES), COLOUR_BYTES);
    }
    for (n = 0; n < PICTURES; n++) {
        breathe();
        wide_picture(rom, maps, n, cells.p + n * CELLS * ERA_CELL_BYTES, sheets + n * SHEETS, &wide, &art);
    }
    for (n = 0; n < SETS; n++) {
        u32 first = (u32)rom_u16(rom, 0xD1E9EF + 2 * (u32)n);

        put_bytes(&sets, rom_bytes(rom, 0xD0FBE2 + first, SET_COLOURS * 2), SET_COLOURS * 2);
    }
    for (n = 0; n < WAVE_LINES * 2; n++) {
        int wave = rom_s16(rom, 0xCEE08E + 2 * (u32)n);

        if (wave < -128 || wave > 127) {
            fail("a wave of the last battle is %d high", wave);
        }
        put_u8(&waves, wave);
    }
    pack_raw(pack, "scene_pictures", sheets, PICTURES * SHEETS, SHEETS);
    pack_bytes(pack, "last_battle_maps", &cells, CELLS * ERA_CELL_BYTES);
    pack_bytes(pack, "scene_wide_maps", &wide, ERA_CELLS * ERA_WIDE * ERA_CELL_BYTES);
    pack_blocks(pack, "scene_side_art", &art);
    pack_bytes(pack, "scene_colours", &colours, COLOUR_BYTES);
    pack_raw(pack, "scene_other_colours", rom_bytes(rom, 0xD0FD00, COLOUR_BYTES), COLOUR_BYTES, 0x20);
    pack_bytes(pack, "scene_colour_sets", &sets, SET_COLOURS * 2);
    pack_raw(pack, "scene_starts", rom_bytes(rom, 0xD1EA21, 3 * SET_COLOURS), 3 * SET_COLOURS, SET_COLOURS);
    pack_bytes(pack, "scene_waves", &waves, 2);
}
