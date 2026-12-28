/* btlgfx_figures.c: numbers that the figures of a battle go by (src/data/btlgfx_figures_tables.h; btlgfx_figures.py). Their
 * tiles, poses and animations are in field_figures.c. */
#include "take.h"

enum { STATE_LOOKS = 16, STATE_MARKS = 8, TURNS = 32, GLOWS = 14, MOVES = 26 };

/* Two lists as one, a byte of each in turn. */
static void take_pairs(const Rom *rom, Pack *pack, const char *name, u32 one, u32 other, int count, int element)
{
    const u8 *a = rom_bytes(rom, one, (size_t)count), *b = rom_bytes(rom, other, (size_t)count);
    Bytes out = { 0 };
    int i;

    for (i = 0; i < count; i++) {
        put_u8(&out, a[i]);
        put_u8(&out, b[i]);
    }
    pack_bytes(pack, name, &out, (size_t)element);
}

static void states(const Rom *rom, Pack *pack)
{
    enum { MARK_FRAMES = 4, GLOW_BYTES = 62 * 2 };
    const u8 *mark = rom_bytes(rom, VER(rom, 0xCCF6D4, 0xCCF6EF), STATE_MARKS * MARK_FRAMES * 4);
    Bytes marks = { 0 }, glows = { 0 };
    int i;

    take(rom, pack, "state_looks", VER(rom, 0xCCF77F, 0xCCF79A), STATE_LOOKS, 4);
    for (i = 0; i < STATE_MARKS * MARK_FRAMES; i++, mark += 4) {        /* across, down, tile, and what goes with it */
        put_u8(&marks, (s8)mark[0]);
        put_u8(&marks, (s8)mark[1]);
        put_u16(&marks, mark[2] | (mark[3] & 1) << 8);
        put_u8(&marks, mark[3] >> 1 & 1);
        put_u8(&marks, 0);
    }
    pack_bytes(pack, "state_marks", &marks, MARK_FRAMES * 6);
    take(rom, pack, "state_mark_frames", VER(rom, 0xCCF5FD, 0xCCF618), 7, 1);
    for (i = 0; i < GLOWS; i++) {
        u32 place = 0xCE0100 + (u32)rom_u16(rom, VER(rom, 0xCCF754, 0xCCF76F) + 2 * (u32)i);

        put_bytes(&glows, rom_bytes(rom, place, GLOW_BYTES), GLOW_BYTES);
    }
    pack_bytes(pack, "glow_colours", &glows, GLOW_BYTES);
    take(rom, pack, "state_figure_colours", VER(rom, 0xCCF77B, 0xCCF796), 2, 2);
}

static void colours(const Rom *rom, Pack *pack)
{
    Bytes marks = { 0 };

    take(rom, pack, "pointer_colours", 0xD15980, 62, 2);
    put_bytes(&marks, rom_bytes(rom, 0xD138F2, 6), 6);
    put_bytes(&marks, rom_bytes(rom, 0xD138FA, 6), 6);
    pack_bytes(pack, "mark_colours", &marks, 6);
    take(rom, pack, "number_colours", 0xD14D80, 2, 8);
    take(rom, pack, "panel_colours", 0xFF9E0A, 3, 2);
}

static void moves(const Rom *rom, Pack *pack)
{
    const u8 *squares = rom_bytes(rom, VER(rom, 0xCCF454, 0xCCF46F), TURNS);
    const u8 *corners = rom_bytes(rom, VER(rom, 0xCCF474, 0xCCF48F), TURNS);
    Bytes bounces = { 0 }, looks = { 0 };
    int i;

    take_pairs(rom, pack, "hop_ways", VER(rom, 0xCCF494, 0xCCF4AF), VER(rom, 0xCCF594, 0xCCF5AF), TURNS * 8, 16);
    put_bytes(&bounces, rom_bytes(rom, 0xD15E10, 56), 56);
    put_bytes(&bounces, rom_bytes(rom, 0xD15E49, 56), 56);
    pack_bytes(pack, "number_bounces", &bounces, 56);
    take(rom, pack, "fallen_pictures", 0xD15F42, 7, 4);
    take_pairs(rom, pack, "path_turns", VER(rom, 0xCCF414, 0xCCF42F), VER(rom, 0xCCF434, 0xCCF44F), TURNS, 2);
    for (i = 0; i < 4; i++) {
        put_bytes(&looks, squares + i * 8, 3);
        put_bytes(&looks, corners + i * 8, 3);
    }
    pack_bytes(pack, "path_looks", &looks, 6);
    take_pairs(rom, pack, "enemy_moves", VER(rom, 0xCCFB91, 0xCCFBB4), VER(rom, 0xCCFBAB, 0xCCFBCE), MOVES, 2);
    take(rom, pack, "strikes_from_near", VER(rom, 0xCCF63C, 0xCCF657), 7, 1);
    take_pairs(rom, pack, "speed_steps", VER(rom, 0xCCF4BC, 0xCCF4D7), VER(rom, 0xCCF5BC, 0xCCF5D7), 8, 2);
    take(rom, pack, "walk_pauses", VER(rom, 0xCCF544, 0xCCF55F), 4, 4);
}

void build_btlgfx_figures(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "state_looks", "state_marks", "state_mark_frames", "glow_colours", "state_figure_colours", "pointer_colours",
        "mark_colours", "number_colours", "panel_colours", "hop_ways", "number_bounces", "fallen_pictures", "path_turns",
        "path_looks", "enemy_moves", "strikes_from_near", "speed_steps", "walk_pauses", "shake_frames", "shake_layers",
        "dissolve_fade", "dissolve_steps", "flash_times", "flash_steps",
    };

    share_all(same, COUNT(same));
    states(rom, pack);
    colours(rom, pack);
    moves(rom, pack);

    /* ---- the screen's shakes and flashes, and how an enemy vanishes ---- */
    take(rom, pack, "shake_frames", 0xD1F69C, 2, 8);
    take(rom, pack, "shake_layers", 0xD1F6AC, 2, 4);
    take(rom, pack, "dissolve_fade", VER(rom, 0xCEEFE1, 0xCEEFA5), 1, 9);
    take(rom, pack, "dissolve_steps", VER(rom, 0xCEEFEA, 0xCEEFAE), 8, 1);
    take(rom, pack, "flash_times", VER(rom, 0xCEF126, 0xCEF0EA), 8, 4);
    take(rom, pack, "flash_steps", VER(rom, 0xCEF146, 0xCEF10A), 8, 2);

    /* ---- what differs between the versions ---- */
    take(rom, pack, "special_enemies", 0xE1DE00, 10, 4);
    take(rom, pack, "enemy_names_hidden", 0xE1DE80, 251, 1);
}
