/* btlgfx_effects.c: the art and the scripts of a battle's effects (data/btlgfx_effects_tables.h of the game): the tiles of
 * the effect sprites, and for the effects over the whole screen their tiles, maps, colours and scripts.
 *
 * Tiles are kept once in the cartridge and put together by lists, turned and with more planes made of the ones they have;
 * here every set of a list is there as it is seen. */
#include "effect_sides.h"

enum {
    EFFECTS = 139, SCRIPTS = 148, SPRITE_SETS = 256, SCREEN_SETS = 128, COLOUR_SETS = 71,
    CODE = 0x6594, CODE_END = 0xA233,           /* the scripts in bank D1 */
    MAP_CELLS = 16,                             /* a map is so many cells of 16 dots wide and high */
    EMPTY_CELL = 0x00EE,
    SET_TILES = 32, DOTS = 64                   /* tiles of a set, dots of a tile */
};

/* How many operands each opcode of the screen's scripts has. */
static const int operands[122] = {
    1, 1, 1, 1, 0, 1, 0, 1, 1, 4, 4, 1, 1, 1, 7, 3,     1, 2, 0, 3, 1, 1, 1, 3, 1, 1, 1, 1, 2, 1, 1, 1,
    1, 1, 4, 7, 7, 1, 1, 4, 9, 2, 1, 1, 2, 1, 1, 1,     1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 1, 1, 1,
    8, 1, 5, 0, 1, 1, 7, 1, 1, 0, 2, 2, 1, 1, 1, 1,     1, 1, 1, 1, 1, 2, 2, 1, 2, 2, 2, 1, 1, 1, 1, 3,
    1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 0,     1, 1, 1, 1, 1, 1, 1, 1, 2, 2
};
enum { CALL = 0x11, RETURN = 0x12, JUMP = 0x4A, LOOP_CALL = 0x4B, JUMP_BY_LOW = 0x50, JUMP_BY_HIGH = 0x51, END = 0xFF };

/* Which operand has the way back; -1: the opcode does not go back. */
static int way_back(int opcode)
{
    switch (opcode) {
    case 0x29: case 0x55: case 0x56:
        return 1;
    case 0x3F: case 0x71: case 0x76:
        return 0;
    default:
        return -1;
    }
}

/* ---- tiles ---- */
/* A tile of 64 dots as a list's word wants it: bit 14 mirrored, bit 15 upside down. */
static void put_turned(Bytes *out, const u8 *tile, u32 entry)
{
    int turn = (entry & 0x4000 ? 7 : 0) | (entry & 0x8000 ? 56 : 0), n;
    u8 dots[DOTS];

    for (n = 0; n < DOTS; n++) {
        dots[n] = tile[n ^ turn];
    }
    put_bytes(out, dots, DOTS);
}

/* A tile of sixteen colours made of the two or three planes that it has. `field` says which of the two upper planes are
 * filled where the tile has a dot. */
static void put_sprite_tile(const Rom *rom, Bytes *out, u32 entry, u32 field)
{
    const u8 *data = rom_bytes(rom, 0xD00000 + ((entry & 0x1FFF) << 3), 24);
    const u8 *masks = rom_bytes(rom, 0xCD1300 + field * 2, 2);
    u8 tile[DOTS];
    int row, dot;

    for (row = 0; row < 8; row++) {
        int first = data[row * 2], second = data[row * 2 + 1];
        int third = (first | second) & masks[0], fourth = (first | second) & masks[1];

        if (!(entry & 0x2000)) {
            int own = data[16 + row], both = (third | own) & masks[0];

            third = (fourth & masks[1]) | own;
            fourth = both;
        }
        for (dot = 0; dot < 8; dot++) {
            int at = 7 - dot;

            tile[row * 8 + dot] = (u8)((first >> at & 1) | (second >> at & 1) << 1 | (third >> at & 1) << 2
                                       | (fourth >> at & 1) << 3);
        }
    }
    put_turned(out, tile, entry);
}

static void sprite_tiles(const Rom *rom, Pack *pack)
{
    Bytes out = { 0 };
    u32 set, n;

    for (set = 0; set < SPRITE_SETS; set++) {
        const u8 *planes = rom_bytes(rom, 0xCFE000 + set * 2, 2), *entries = rom_bytes(rom, 0xCFA000 + set * 64, SET_TILES * 2);

        for (n = 0; n < SET_TILES; n++) {
            put_sprite_tile(rom, &out, le16(entries + 2 * n), planes[n >> 3 & 1] >> (n & 6) & 3);
        }
    }
    pack_bytes(pack, "effect_sprite_tiles", &out, SET_TILES * DOTS);
}

static void screen_tiles(const Rom *rom, Pack *pack)
{
    const u8 *entries = rom_bytes(rom, 0xCF8000, SCREEN_SETS * SET_TILES * 2);
    Bytes out = { 0 }, tile = { 0 };
    int n;

    for (n = 0; n < SCREEN_SETS * SET_TILES; n++) {
        u32 entry = le16(entries + 2 * n);

        tile.n = 0;
        put_tiles(&tile, rom_bytes(rom, 0xCF0000 + ((entry & 0x1FFF) << 3), 16), 16, 2);
        put_turned(&out, tile.p, entry);
    }
    pack_bytes(pack, "effect_screen_tiles", &out, SET_TILES * DOTS);
}

/* ---- effects ---- */
/* One picture of an effect, 16 by 16 cells of layer 3. Its packed form is a step, two bytes a row that say which cells are
 * not empty, and a byte for each of those. */
static void put_effect_map(const Rom *rom, Bytes *out, u32 number, int rows, u32 first_set)
{
    const u8 *bits = rom_bytes(rom, VER(rom, 0xCEF03E, 0xCEF002), 8);
    u32 at = 0xD10000 + (u32)rom_u16(rom, 0xD1A575 + number * 2), offset = 0, ring = 0;
    u32 step = (u32)rom_u8(rom, at), base = at + 1 + (u32)rows * 2;
    const u8 *masks = rom_bytes(rom, at + 1, (size_t)rows * 2);
    int row, column;

    if (rows > MAP_CELLS) {
        fail("a picture of an effect has %d rows", rows);
    }
    for (row = 0; row < MAP_CELLS; row++) {
        for (column = 0; column < MAP_CELLS; column++) {
            u32 value, tile, half;

            if (row >= rows || !(masks[row * 2 + (column >> 3)] & 0x80 >> (column & 7))) {
                put_cell(out, EMPTY_CELL);
                continue;
            }
            value = (u32)rom_u8(rom, base + offset);
            if (step & 0x80) {                  /* one after the other, round and round in 32 */
                ring++;
                offset = ring & 31;
            } else {
                offset += step;
            }
            tile = (value & 0x38) << 2 | (value & 7) << 1;
            half = tile >> 1;
            put_cell(out, (int)(tile | (u32)(rom_u8(rom, 0xCFE200 + (((half >> 3) + first_set) & 0xFF)) & bits[half & 7]
                                             ? 0x3C : 0x38) << 8 | (value & 0xC0) << 8));
        }
    }
}

static void effects(const Rom *rom, Pack *pack)
{
    Bytes records = { 0 }, colours = { 0 };
    Blocks maps = { 0 }, sides;
    u32 effect, n;

    for (effect = 0; effect < EFFECTS; effect++) {
        const u8 *own = rom_bytes(rom, 0xD1A233 + effect * 6, 6);
        u32 count = own[0] & 0x3F, first_set = own[1] | (u32)(own[0] >> 6 & 1) << 8;
        Bytes map = { 0 };

        put_bytes(&records, rom_bytes(rom, 0xD16240 + effect * 4, 4), 4);
        put_u16(&records, (int)first_set);
        put_u16(&records, (int)count);
        for (n = 0; n < count; n++) {
            put_effect_map(rom, &map, le16(own + 2) + n, own[5], first_set);
        }
        block_add(&maps, map.p, map.n);
    }
    pack_bytes(pack, "effect_records", &records, 8);
    pack_blocks(pack, "effect_maps", &maps);
    sides = effect_side_blocks(&maps);
    pack_blocks(pack, "effect_side_maps", &sides);
    for (n = 0; n < COLOUR_SETS; n++) {
        put_bytes(&colours, rom_bytes(rom, 0xD16002 + n * 8, 6), 6);
    }
    pack_bytes(pack, "effect_colours", &colours, 6);
}

/* ---- scripts ---- */
/* Marks the places in the scripts' code, a bank of it, that hold a place in it. */
static void find_words(const Rom *rom, bool *is_word)
{
    const u8 *code = rom_bytes(rom, 0xD10000, 0x10000);
    bool *seen = NEW(bool, 0x10000);
    Ints ways = { 0 };
    int n;

    for (n = 0; n < SCRIPTS; n++) {
        add_int(&ways, rom_u16(rom, 0xD1646C + 2 * (u32)n) + 1);        /* a script's first byte is its pace */
    }
    while (ways.n) {
        int at = pop_int(&ways);

        for (;;) {
            int opcode, own, back;

            if (at < 0 || at > 0xFFC0) {
                fail("a script of the screen's effects goes to %X", (unsigned)at);
            }
            if (seen[at]) {
                break;
            }
            seen[at] = true;
            if (code[at] < 0x80) {
                at++;
                continue;
            }
            opcode = code[at] & 0x7F;
            own = at + 1;
            if (code[at] == END || opcode == RETURN) {
                break;
            }
            if (opcode == JUMP) {
                is_word[own] = true;
                at = (int)le16(code + own);
                continue;
            }
            if (opcode == CALL || opcode == LOOP_CALL) {
                is_word[own] = true;
                add_int(&ways, (int)le16(code + own));
            }
            back = way_back(opcode);
            if (back >= 0) {
                add_int(&ways, own - code[own + back] + 1);
            }
            if (opcode == JUMP_BY_LOW || opcode == JUMP_BY_HIGH) {      /* a list of places, up to the first of them */
                int entry, end = own + 33;

                for (entry = own + 1; entry < end; entry += 2) {
                    int way = (int)le16(code + entry);

                    is_word[entry] = true;
                    add_int(&ways, way);
                    if (way > entry) {
                        end = MIN(end, way);
                    }
                }
                break;
            }
            if (opcode >= COUNT(operands)) {
                fail("no opcode %02X in the scripts of the screen's effects", opcode);
            }
            at = own + operands[opcode];
        }
    }
}

static void scripts(const Rom *rom, Pack *pack)
{
    u8 *code = get_copy(rom_bytes(rom, 0xD10000 + CODE, CODE_END - CODE), CODE_END - CODE);
    bool *is_word = NEW(bool, 0x10000);
    int starts[SCRIPTS], n;

    find_words(rom, is_word);
    for (n = 0; n < 0x10000; n++) {
        if (is_word[n]) {
            int way = rom_u16(rom, 0xD10000 | (u32)n) - CODE;

            if (way < 0 || n < CODE || n + 2 > CODE_END) {
                fail("the scripts of the screen's effects have a place at %04X", (unsigned)n);
            }
            code[n - CODE] = (u8)way;
            code[n - CODE + 1] = (u8)(way >> 8);
        }
    }
    pack_raw(pack, "screen_script_code", code, CODE_END - CODE, 1);
    for (n = 0; n < SCRIPTS; n++) {
        starts[n] = rom_u16(rom, 0xD1646C + 2 * (u32)n) - CODE;
    }
    pack_u16(pack, "screen_script_starts", starts, SCRIPTS);
    pack_u8(pack, "screen_opcode_operands", operands, COUNT(operands));
}

void build_btlgfx_effects(const Rom *rom, Pack *pack)
{
    static const char *const shared[] = {
        "effect_sprite_tiles", "effect_screen_tiles", "effect_records", "effect_maps", "effect_maps.starts",
        "effect_side_maps", "effect_side_maps.starts", "effect_colours", "screen_script_code", "screen_script_starts",
        "screen_opcode_operands", "fall_curve", "screen_edge_points", "triangle_models", "scene_fades", "flash_kinds",
        "battle_sines"
    };
    int n;

    for (n = 0; n < COUNT(shared); n++) {
        share(shared[n]);
    }
    sprite_tiles(rom, pack);
    screen_tiles(rom, pack);
    effects(rom, pack);
    scripts(rom, pack);

    /* shapes, curves and colour changes */
    pack_raw(pack, "fall_curve", rom_bytes(rom, VER(rom, 0xCEF1D2, 0xCEF196), 124), 124, 1);
    pack_raw(pack, "screen_edge_points", rom_bytes(rom, VER(rom, 0xCEF28E, 0xCEF252), 512), 512, 2);
    pack_raw(pack, "triangle_models", rom_bytes(rom, 0xD1EC5F, 112), 112, 16);
    pack_raw(pack, "scene_fades", rom_bytes(rom, VER(rom, 0xCEEFFE, 0xCEEFC2), 64), 64, 16);
    pack_raw(pack, "flash_kinds", rom_bytes(rom, VER(rom, 0xCEF0E6, 0xCEF0AA), 64), 64, 16);
    pack_raw(pack, "battle_sines", rom_bytes(rom, VER(rom, 0xCEF48E, 0xCEF452), 256), 256, 1);
}
