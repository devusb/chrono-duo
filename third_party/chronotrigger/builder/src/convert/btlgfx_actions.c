/* btlgfx_actions.c: what a battle's actions look like (src/data/btlgfx_actions_tables.h): which script, art, colours and
 * frames each weapon, technique, item and enemy's attack has, the animation scripts, the lists of frames and colours they play,
 * and how the pictures of the effect sprites are made of tiles (btlgfx_actions.py).
 *
 * The cartridge keeps the party's scripts and all lists of frames in bank CE and the enemies' scripts and all lists of colours
 * in bank CD, each found by pointers of two bytes. Here all scripts are one section: the party's, the enemies', and the pieces
 * that all of them call. */
#include "take.h"

enum { PARTY_BANK = 0xCE0000, PARTY_END = 0x8870 };     /* where its scripts end and the lists of frames begin */
enum { ENEMY_BANK = 0xCD0000, ENEMY_FROM = 0x6E0C, ENEMY_END = 0xEE23 };
enum { COMMON_FROM = 0xD428, COMMON_END = 0xDC10, COMMON_PIECES = 78 };
#define NO_PLACE 0xFFFFFFFFu
enum { PARTS = 16, LISTS = 16, LAYOUTS = 32 };
enum { FRAMES_END = COMMON_FROM };                      /* the lists of frames lie before the common pieces */
enum { COLOURS_FROM = 0xEE23, COLOURS_END = 0xF200 };
enum { NONE = 0xFF };

/* ---- scripts ---- */

/* Where a pointer of a script leads to in the section of all scripts. */
static u32 place_in_scripts(u32 bank, u32 address)
{
    if (bank == PARTY_BANK) {
        if (COMMON_FROM <= address && address < COMMON_END) {
            return PARTY_END + ENEMY_END - ENEMY_FROM + address - COMMON_FROM;
        }
        return address < PARTY_END ? address : NO_PLACE;
    }
    return ENEMY_FROM <= address && address < ENEMY_END ? PARTY_END + address - ENEMY_FROM : NO_PLACE;
}

/* For both sets of parts of a script the place each part begins at. The script has two words of bits, high byte first, the
 * first part the highest, and then a pointer for each bit that is set. */
static void put_script_head(Bytes *heads, const Rom *rom, u32 bank, u32 address)
{
    bool there = place_in_scripts(bank, address) != NO_PLACE;
    u32 at = bank + address + 4;
    int set, part;

    for (set = 0; set < 2; set++) {
        int bits = there ? rom_u8(rom, bank + address + 2 * (u32)set) << 8 | rom_u8(rom, bank + address + 2 * (u32)set + 1) : 0;

        for (part = 0; part < PARTS; part++) {
            if (bits & 0x8000 >> part) {
                put_u32(heads, place_in_scripts(bank, (u32)rom_u16(rom, at)));
                at += 2;
            } else {
                put_u32(heads, NO_PLACE);
            }
        }
    }
}

static void scripts(const Rom *rom, Pack *pack, const Bytes *heads)
{
    Bytes all = { 0 }, pieces = { 0 };
    int i;

    put_bytes(&all, rom_bytes(rom, PARTY_BANK, PARTY_END), PARTY_END);
    put_bytes(&all, rom_bytes(rom, ENEMY_BANK + ENEMY_FROM, ENEMY_END - ENEMY_FROM), ENEMY_END - ENEMY_FROM);
    put_bytes(&all, rom_bytes(rom, PARTY_BANK + COMMON_FROM, COMMON_END - COMMON_FROM), COMMON_END - COMMON_FROM);
    pack_bytes(pack, "action_scripts", &all, 1);
    pack_bytes(pack, "action_script_heads", heads, 2 * PARTS * 4);
    for (i = 0; i < COMMON_PIECES; i++) {
        put_u32(&pieces, place_in_scripts(PARTY_BANK, (u32)rom_u16(rom, PARTY_BANK + 2 * (u32)i)));
    }
    pack_bytes(pack, "script_common_pieces", &pieces, 4);
}

/* ---- frames ---- */

/* The lists of frames, sixteen for a set: { u8 picture; s8 x, y; u8 frames; bool single; u8 mark }. */
enum { FRAME_BYTES = 6, SET_BYTES = 5 * LISTS };
typedef struct Frames { const Rom *rom; Bytes rows, sets; Map numbers; } Frames;

static void put_frame_set(Frames *f, u32 at)
{
    int middles[LISTS] = { 0 }, steps = 0, list = 0, i;

    put_u32(&f->sets, (s64)(f->rows.n / FRAME_BYTES));
    for (;; at += 4) {
        const u8 *frame = rom_bytes(f->rom, PARTY_BANK + at, 4);
        int picture = frame[0];

        put_u8(&f->rows, picture & 0x1F);
        put_u8(&f->rows, (s8)frame[1]);
        put_u8(&f->rows, (s8)frame[2]);
        put_u8(&f->rows, frame[3] & 0x7F);
        put_u8(&f->rows, frame[3] >> 7);
        put_u8(&f->rows, picture & 0xE0);
        steps++;
        if (!(picture & 0xE0)) {
            continue;
        }
        if (!(picture & 0x80)) {
            middles[list] = picture & 0x40 ? steps : 0; /* each facing has so many */
        }
        steps = 0;
        if (!(picture & 0x80) && picture & 0x40) {
            continue;
        }
        if (++list == LISTS) {
            break;
        }
        put_u32(&f->sets, (s64)(f->rows.n / FRAME_BYTES));
    }
    for (i = 0; i < LISTS; i++) {
        put_u8(&f->sets, middles[i]);
    }
}

static int frame_set(Frames *f, int address)
{
    s64 *there;

    if (address < PARTY_END || address >= FRAMES_END) {
        address = 0;
    }
    there = map_find(&f->numbers, address);
    if (there == NULL) {
        there = map_put(&f->numbers, address, (s64)(f->sets.n / SET_BYTES));
        if (address) {
            put_frame_set(f, (u32)address);
        } else {
            put_zeros(&f->sets, SET_BYTES);
        }
    }
    return (int)*there;
}

/* ---- who has which look ---- */

/* A list of places of two bytes each, and one of them. */
typedef struct Table { u32 place; int count; } Table;
static const Table script_tables[] = {
    { 0xCD5EC6, 21 }, { 0xCD5EF0, 128 }, { 0xCD63F0, 96 }, { 0xCD5FF0, 256 }, { 0xCD61F0, 256 },
};
enum { ENEMY_TABLES = 3 };                              /* from this one on they lead into the enemies' bank */
static const Table frame_tables[] = { { 0xCD64B0, 95 }, { 0xCD656E, 128 }, { 0xCD666E, 256 } };
static const Table colour_tables[] = { { 0xCD686E, 95 }, { 0xCD692C, 128 }, { 0xCD6C2C, 96 }, { 0xCD6A2C, 256 } };

static int place_of(const Rom *rom, const Table *table, int number)
{
    if (number >= table->count) {
        fail("a look has the number %d of %d", number, table->count);
    }
    return rom_u16(rom, table->place + 2 * (u32)number);
}

static int colours_at(const Rom *rom, int table, int number)
{
    int address = place_of(rom, &colour_tables[table], number);

    return COLOURS_FROM <= address && address < COLOURS_END ? (address - COLOURS_FROM) / 2 : 0;
}

/* A look as the cartridge has it, and which tables its numbers are of. */
typedef struct Look { int script, pictures, pictures_2, layouts, colours, frames, layer_effect; } Look;
typedef struct Kind { int first_head, layouts_from, colour_table, frame_table; } Kind;
enum { ART_BYTES = 12 };                                /* ActionArt */

static void put_look(Bytes *b, Frames *frames, Look look, Kind kind)
{
    put_u16(b, kind.first_head + look.script);
    put_u16(b, kind.layouts_from + look.layouts);
    put_u16(b, colours_at(frames->rom, kind.colour_table, look.colours));
    put_u16(b, frame_set(frames, place_of(frames->rom, &frame_tables[kind.frame_table], look.frames)));
    put_u8(b, look.pictures);
    put_u8(b, look.pictures_2);
    put_u8(b, look.layer_effect);
    put_zeros(b, 1);
}

static Look look_of(const u8 *d, int layer_effect)
{
    return (Look){ d[0], d[1], d[2], d[3], d[4], d[5], layer_effect };
}

/* ---- layouts ---- */

enum { SINGLES = 16, OWN_LAYOUTS = 48, SETS = OWN_LAYOUTS + 256 };      /* those of the weapons, and behind them of all others */
enum { PIECE_BYTES = 8 };

static void put_piece(Bytes *b, int x, int y, int tile, int marks)
{
    put_u8(b, x);
    put_u8(b, y);
    put_u16(b, tile | (marks & 1) << 8);
    put_u8(b, marks >> 1 & 7);
    put_u8(b, marks >> 4 & 3);
    put_u8(b, marks >> 6 & 1);
    put_u8(b, marks >> 7);
}

/* The layouts of a packed set: for each its pieces (x, y, tile, palette, priority, flipped across, flipped down), and which
 * those are. */
static int put_layout_set(Bytes *layouts, Bytes *pieces, const Rom *rom, u32 place)
{
    Bytes data = rom_unpack(rom, place, NULL);
    size_t at = 0;
    int n = 0, row, column;

    put_zeros(&data, 2);
    while (n < LAYOUTS && at < data.n && data.p[at]) {
        int rows = data.p[at] & 0x0F;
        const u8 *masks = data.p + at + 1;
        size_t first = pieces->n / PIECE_BYTES;

        at += 1 + (size_t)rows;
        for (row = 0; row < rows; row++) {
            for (column = 0; column < 8; column++) {
                if (at + 2 > data.n) {
                    fail("a set of layouts has no end");
                }
                if (masks[row] & 0x80 >> column) {
                    put_piece(pieces, column * 16, row * 16, data.p[at], data.p[at + 1]);
                    at += 2;
                }
            }
        }
        put_u16(layouts, (int)first);
        put_u16(layouts, (int)(pieces->n / PIECE_BYTES - first));
        n++;
        at += 2;
    }
    return n;
}

static void layouts(const Rom *rom, Pack *pack, const bool *used)
{
    const u8 *single = rom_bytes(rom, 0xD150A2, 6 * SINGLES);
    Bytes pieces = { 0 }, all = { 0 };
    int number, n;

    for (number = 0; number < SINGLES; number++) {      /* first the single sprites that every action has */
        put_u16(&all, number);
        put_u16(&all, 1);
        put_piece(&pieces, 0, 0, single[number * 6], single[number * 6 + 1]);
    }
    for (number = 0; number < SETS; number++) {
        u32 place = 0xD10000 + (u32)rom_u16(rom, 0xD10000 + 2 * (u32)number);

        for (n = used[number] ? put_layout_set(&all, &pieces, rom, place) : 0; n < LAYOUTS; n++) {
            put_u16(&all, (int)(pieces.n / PIECE_BYTES));
            put_u16(&all, 0);
        }
    }
    pack_bytes(pack, "effect_pieces", &pieces, PIECE_BYTES);
    pack_bytes(pack, "effect_layouts", &all, 4);
}

/* ---- */

static void colours(const Rom *rom, Pack *pack)
{
    const u8 *steps = rom_bytes(rom, ENEMY_BANK + COLOURS_FROM, COLOURS_END - COLOURS_FROM);
    Bytes rows = { 0 };
    int i;

    for (i = 0; i + 1 < COLOURS_END - COLOURS_FROM; i += 2) {
        put_u8(&rows, steps[i]);
        put_u8(&rows, (steps[i + 1] & 3) * 4);
        put_u8(&rows, steps[i + 1] >> 7);
        put_u8(&rows, 0);
    }
    pack_bytes(pack, "action_colours", &rows, 4);
    take(rom, pack, "effect_small_colours", 0xD14100, 128, 6);
    take(rom, pack, "effect_large_colours", 0xD14400, 128, 14);
    take(rom, pack, "fighter_effect_colours", 0xD14D90, 32, 24);
}

/* Looks of seven bytes, of one kind. `used` notes the layouts that they name. */
static void looks(Frames *frames, Pack *pack, const char *name, u32 place, int count, Kind kind, bool *used)
{
    Bytes rows = { 0 };
    int i;

    for (i = 0; i < count; i++) {
        const u8 *d = rom_bytes(frames->rom, place + 7 * (u32)i, 7);

        used[kind.layouts_from + d[3]] = true;
        put_look(&rows, frames, look_of(d, d[6]), kind);
    }
    pack_bytes(pack, name, &rows, ART_BYTES);
}

void build_btlgfx_actions(const Rom *rom, Pack *pack)
{
    static const char *const same[] = {
        "weapon_looks", "party_technique_looks", "item_looks", "enemy_technique_looks", "enemy_attack_looks",
        "character_attack_scripts", "weapon_sounds", "weapon_colours", "action_scripts", "action_script_heads",
        "script_common_pieces", "action_frames", "action_frame_sets", "action_colours", "action_colour_starts",
        "effect_small_colours", "effect_large_colours", "effect_pieces", "effect_layouts", "fighter_effect_colours",
    };
    enum { WEAPONS = 95, TECHNIQUES = 128, USED_ITEMS = 32, ENEMIES = 256 };    /* items: those that can be used in a battle */
    Frames frames = { .rom = rom };
    Bytes heads = { 0 }, weapons = { 0 }, attacks = { 0 }, sounds = { 0 }, weapon_colours = { 0 };
    int first_head[COUNT(script_tables)], i, n;
    bool used[SETS] = { false };

    share_all(same, COUNT(same));
    for (i = 0; i < COUNT(script_tables); i++) {
        first_head[i] = (int)(heads.n / (2 * PARTS * 4));
        for (n = 0; n < script_tables[i].count; n++) {
            put_script_head(&heads, rom, i < ENEMY_TABLES ? PARTY_BANK : ENEMY_BANK, (u32)place_of(rom, &script_tables[i], n));
        }
    }

    /* ---- who has which look ---- */
    /* A weapon's script is its bearer's: character_attack_scripts.
     * A weapon has three looks, an enemy two attacks: each together is one element. */
    for (i = 0; i < WEAPONS * 3; i++) {
        const u8 *d = rom_bytes(rom, 0xCD4015 + 5 * (u32)i, 5);

        used[d[2]] = true;
        put_look(&weapons, &frames, (Look){ 0, d[0], d[1], d[2], d[3], d[4], NONE }, (Kind){ first_head[0], 0, 0, 0 });
    }
    pack_bytes(pack, "weapon_looks", &weapons, ART_BYTES * 3);
    looks(&frames, pack, "party_technique_looks", 0xCD45A6, TECHNIQUES, (Kind){ first_head[1], OWN_LAYOUTS, 1, 1 }, used);
    looks(&frames, pack, "item_looks", 0xCD5C26, USED_ITEMS, (Kind){ first_head[2], OWN_LAYOUTS, 2, 1 }, used);
    for (i = 0; i < ENEMIES * 2; i++) {
        const u8 *d = rom_bytes(rom, 0xCD4926 + (u32)(i % 2) * 0x600 + 6 * (u32)(i / 2), 6);

        used[OWN_LAYOUTS + d[3]] = true;
        put_look(&attacks, &frames, look_of(d, NONE), (Kind){ first_head[3], OWN_LAYOUTS, 3, 2 });
    }
    pack_bytes(pack, "enemy_attack_looks", &attacks, ART_BYTES * 2);
    looks(&frames, pack, "enemy_technique_looks", 0xCD5526, ENEMIES, (Kind){ first_head[4], OWN_LAYOUTS, 3, 2 }, used);
    take(rom, pack, "character_attack_scripts", 0xCD4000, 3, 7);
    for (i = 0; i < WEAPONS; i++) {
        put_u8(&sounds, rom_u8(rom, 0xCD6D4C + (u32)i));
        put_u8(&sounds, rom_u8(rom, 0xCD6DAC + (u32)i));
        put_bytes(&weapon_colours, rom_bytes(rom, 0xD14B00 + 6 * (u32)rom_u8(rom, 0xCD6CEC + (u32)i), 6), 6);
    }
    pack_bytes(pack, "weapon_sounds", &sounds, 2);
    pack_bytes(pack, "weapon_colours", &weapon_colours, 6);

    scripts(rom, pack, &heads);
    pack_bytes(pack, "action_frames", &frames.rows, FRAME_BYTES);
    pack_bytes(pack, "action_frame_sets", &frames.sets, SET_BYTES);
    colours(rom, pack);
    layouts(rom, pack, used);
}
