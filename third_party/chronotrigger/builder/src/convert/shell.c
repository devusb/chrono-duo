/* shell.c: what the program round the game shows of it (src/data/shell_tables.h): the touch controls' pictures and the letters
 * of a lock, and the names that the game itself gives. The controls' windows and words are drawn with what the
 * pause screen has (shell.py).
 *
 * A picture is cut to its dots, with the place of its first dot from the point it stands on, a palette and a byte a dot. They
 * are all here together because the controls are over every part of the game at once and may not wait for one to load its
 * art. */
#include "text.h"

enum { TILE = 64 };                             /* bytes of a tile, a dot each */
enum { MEMBERS = 7, FACES = 8 };                /* the last face is the Epoch's */
enum { ERAS = 8 };

/* Animations of the seven, by their lists (figure_movements_table). */
enum { RUNNING = 6 };
static const u8 dances[] = { 0x1B, 0x15, 0x1A, 0x09 };  /* what the buttons X, Y, L and R do in the dance of old, by its script */
enum { TENT = 0x1B2, SET_POSE = 0xAC };         /* Norstein Bekkler's: which function of a member's object has the pose for */
static const u8 tent_deeds[] = { 4, 3, 6, 5 };  /* the left arm, the right one, the laugh and the start */
enum { UP, DOWN, LEFT, RIGHT };

/* ---- a picture that is being put together ---- */

/* Dots round the point that a picture stands on, none of them 0: that one is clear. */
enum { REACH = 160 };
typedef struct Dots { u8 at[2 * REACH][2 * REACH]; int left, right, top, bottom; } Dots;

static Dots *new_dots(void)
{
    Dots *dots = NEW(Dots, 1);

    dots->left = dots->top = REACH;
    dots->right = dots->bottom = -REACH - 1;
    return dots;
}

static void put_dot(Dots *dots, int x, int y, u8 dot)
{
    if (x < -REACH || x >= REACH || y < -REACH || y >= REACH) {
        fail("a picture for the controls is too large");
    }
    dots->at[y + REACH][x + REACH] = dot;
    dots->left = MIN(dots->left, x);
    dots->right = MAX(dots->right, x);
    dots->top = MIN(dots->top, y);
    dots->bottom = MAX(dots->bottom, y);
}

static void put_tile(Dots *dots, int x, int y, const u8 *tile, bool hflip, bool vflip)
{
    int i;

    for (i = 0; i < TILE; i++) {
        if (tile[i]) {
            int across = i % 8, down = i / 8;

            put_dot(dots, x + (hflip ? 7 - across : across), y + (vflip ? 7 - down : down), tile[i]);
        }
    }
}

/* One tile of the cartridge's form, of four planes. */
static void put_packed_tile(Dots *dots, int x, int y, const u8 *data, bool hflip, bool vflip)
{
    size_t before = mark();
    Bytes tile = { 0 };

    put_tiles(&tile, data, 32, 4);
    put_tile(dots, x, y, tile.p, hflip, vflip);
    release(before);
}

/* One block: wide, high, the first dot from the point it stands on, the 16 colours, the dots. An even number of bytes, so
 * that the next one's colours stand well. */
static void add_picture(Blocks *pictures, const Dots *dots, const u16 *colours)
{
    int wide = dots->right + 1 - dots->left, high = dots->bottom + 1 - dots->top, i;
    Bytes b = { 0 };

    if (wide <= 0) {
        fail("a picture for the controls is empty");
    }
    put_u8(&b, wide);
    put_u8(&b, high);
    put_u8(&b, dots->left);
    put_u8(&b, dots->top);
    for (i = 0; i < 16; i++) {
        put_u16(&b, colours[i]);
    }
    for (i = 0; i < high; i++) {
        put_bytes(&b, &dots->at[dots->top + REACH + i][dots->left + REACH], (size_t)wide);
    }
    put_zeros(&b, (size_t)(wide * high & 1));
    block_add(pictures, b.p, b.n);
}

static void colours_from(u16 *to, const Rom *rom, u32 place, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        to[i] = (u16)rom_u16(rom, place + 2 * (u32)i);
    }
}

static Bytes tiles_of(const Rom *rom, u32 place, int count, int planes)
{
    size_t bytes = (size_t)(count * planes * 8);
    Bytes out = { 0 };

    put_tiles(&out, rom_bytes(rom, place, bytes), bytes, planes);
    return out;
}

/* ---- the menus' ---- */

/* Two tiles by two, whose colours are the last four of a palette. */
static void menu_sprite(Blocks *pictures, const Rom *rom, u32 place)
{
    Bytes sheet = tiles_of(rom, place, 4, 4);
    Dots *dots = new_dots();
    u16 colours[16] = { 0 };
    int part;
    size_t i;

    for (i = 0; i < sheet.n; i++) {
        sheet.p[i] &= 3;
    }
    for (part = 0; part < 4; part++) {
        put_tile(dots, part % 2 * 8, part / 2 * 8, sheet.p + part * TILE, false, false);
    }
    colours_from(colours, rom, 0xFF9DF0 + 2 * 12, 4);
    add_picture(pictures, dots, colours);
}

/* The lit picture of one of the main menu's six choices, by the row it stands in there. */
static void choice(Blocks *pictures, const Rom *rom, int number)
{
    Bytes icons = tiles_of(rom, 0xFFDBE4, 0x95, 3);
    Dots *dots = new_dots();
    u16 colours[16] = { 0 };
    int part;

    for (part = 0; part < 4; part++) {
        int tile = 64 + part / 2 * 12 + 2 * number + part % 2;

        put_tile(dots, part % 2 * 8, part / 2 * 8, icons.p + tile * TILE, false, false);
    }
    colours_from(colours, rom, 0xFFCC24 + 16 * (u32)number, 8);
    add_picture(pictures, dots, colours);
}

/* Six tiles by six. That of the Epoch lies apart. */
static void face(Blocks *pictures, const Rom *rom, int number)
{
    Bytes sheet = tiles_of(rom, number < MEMBERS ? 0xFF0000 + (u32)number * 36 * 32 : 0xFFEB88, 36, 4);
    Dots *dots = new_dots();
    u16 colours[16];
    int x, y;

    for (y = 0; y < 48; y++) {
        for (x = 0; x < 48; x++) {
            put_dot(dots, x, y, sheet.p[(y / 8 * 6 + x / 8) * TILE + y % 8 * 8 + x % 8]);
        }
    }
    colours_from(colours, rom, 0xFF0000 + (u32)rom_u16(rom, 0xFFCE78 + 2 * (u32)number), 16);
    add_picture(pictures, dots, colours);
}

/* ---- figures ---- */

/* A body of the field's: its tiles, poses, animations and colours, by the record of its looks. */
typedef struct Figure {
    const Rom *rom;
    const u8 *art;
    size_t art_bytes;
    u32 layouts;
    int sprites;
    u16 colours[16];
    const u8 *moves;
    int move_bytes, way_bytes;
} Figure;

static Figure figure_of(const Rom *rom, u32 record, bool packed)
{
    static const u8 sprites[] = { 4, 8, 12 };
    const u8 *look = rom_bytes(rom, record, 5);
    u32 art = rom_u24(rom, 0xE42000 + 3 * (u32)look[0]);
    int first = rom_u16(rom, 0xE42600 + 2 * (u32)look[3]), end = rom_u16(rom, 0xE42600 + 2 * (u32)look[3] + 2);
    Figure f = { .rom = rom };

    if (packed) {
        Bytes tiles = rom_unpack(rom, art, NULL);

        f.art = tiles.p;
        f.art_bytes = tiles.n;
    } else {
        f.art_bytes = 0x10000 - (art & 0xFFFF);
        f.art = rom_bytes(rom, art, f.art_bytes);
    }
    f.layouts = rom_u24(rom, 0xE42300 + 3 * (u32)look[1]);
    if ((look[4] & 3) >= COUNT(sprites) || end < first) {
        fail("a figure for the controls has no such size or moves");
    }
    f.sprites = sprites[look[4] & 3];
    colours_from(f.colours + 1, rom, 0xE40000 + 24 * (u32)look[2], 12);
    f.colours[15] = 0x7FFF;
    f.move_bytes = end - first;
    f.moves = rom_bytes(rom, 0xE40000 + (u32)first, (size_t)f.move_bytes);
    f.way_bytes = f.move_bytes / 4;
    return f;
}

/* An animation's poses up to the end of the list; how many. */
static int animation(const Figure *f, int way, int number, const u8 **poses)
{
    int at = way * f->way_bytes + number * 4, end = at;

    while (end < f->move_bytes && f->moves[end] != 0xFF) {
        end++;
    }
    if (end >= f->move_bytes || end == at) {
        fail("an animation for the controls has no poses or no end");
    }
    *poses = f->moves + at;
    return end - at;
}

/* Sprites of two tiles by two: the upper halves of four, then their lower ones; behind all their places. */
static void add_pose(Blocks *pictures, const Figure *f, int number)
{
    const u8 *words = rom_bytes(f->rom, f->layouts + (u32)(number * f->sprites * 10), (size_t)f->sprites * 10);
    const u8 *places = words + f->sprites * 8;
    Dots *dots = new_dots();
    int sprite, part;

    for (sprite = 0; sprite < f->sprites; sprite++) {
        for (part = 0; part < 4; part++) {
            u32 word = le16(words + 2 * (sprite / 4 * 16 + part / 2 * 8 + sprite % 4 * 2 + part % 2));
            size_t tile = (word & 0x3FF) * 32;

            if (tile + 32 <= f->art_bytes) {
                put_packed_tile(dots, (s8)places[sprite * 2] + part % 2 * 8, (s8)places[sprite * 2 + 1] + part / 2 * 8,
                                f->art + tile, word & 0x4000, false);
            }
        }
    }
    add_picture(pictures, dots, f->colours);
}

/* The script of a place, behind the number of its objects. */
static Bytes event_script(const Rom *rom, int place)
{
    u32 number = (u32)rom_u16(rom, 0xF60008 + 14 * (u32)place);
    Bytes script = rom_unpack(rom, rom_u24(rom, VER(rom, 0xFCF9F0, 0xF6A000) + 3 * number), NULL);

    if (script.n == 0) {
        fail("the script of place %d is empty", place);
    }
    script.p++;
    script.n--;
    return script;
}

/* A pose that the clone of a member takes when it is told to, by the place's script: its objects 1 to 7. */
static int tent_pose(const Bytes *script, int number, int deed)
{
    size_t object = (size_t)(number + 1) * 32 + (size_t)deed * 2;
    size_t at = object + 2 <= script->n ? le16(script->p + object) : script->n;

    if (at + 2 > script->n || script->p[at] != SET_POSE) {
        fail("object %d of the tent has no pose", number + 1);
    }
    return script->p[at + 1];
}

/* As enum MemberPicture has them. */
static void member_pictures(Blocks *pictures, const Rom *rom, int number, const Bytes *tent)
{
    Figure figure = figure_of(rom, 0xE4F000 + 5 * (u32)number, false);
    const u8 *poses;
    int count, i;

    animation(&figure, DOWN, 0, &poses);
    add_pose(pictures, &figure, poses[0]);
    count = animation(&figure, RIGHT, RUNNING, &poses);
    if (count < 4) {
        fail("member %d has too few poses to run", number);
    }
    for (i = 0; i < 4; i++) {
        add_pose(pictures, &figure, poses[count == 4 || i < 2 ? i : i + 1]);
    }
    for (i = 0; i < COUNT(dances); i++) {
        count = animation(&figure, DOWN, dances[i], &poses);
        add_pose(pictures, &figure, poses[0]);
        add_pose(pictures, &figure, poses[1 % count]);
    }
    for (i = 0; i < COUNT(tent_deeds); i++) {
        add_pose(pictures, &figure, tent_pose(tent, number, tent_deeds[i]));
    }
}

static Bytes block(const Rom *rom, u32 table, int number)
{
    return rom_unpack(rom, rom_u24(rom, table + 3 * (u32)number), NULL);
}

/* ---- a chest ---- */

/* A map's tile of 16 dots: four small ones out of the place's sheets, which lie from tile 256 on. */
static void chest(Blocks *pictures, const Rom *rom)
{
    enum { PLACE = 0x2F, SHUT = 0x1E0 };        /* a wooden one, and the number of its tile on the map */
    enum { FIRST_TILE = 0x100, SHEET = 0x1000, SHEETS = 6 };
    const u8 *record = rom_bytes(rom, 0xF60000 + 14 * PLACE, 4);
    const u8 *numbers = rom_bytes(rom, 0xF61C00 + 8 * (u32)record[1], SHEETS);
    u8 *sheets = NEW(u8, SHEETS * SHEET);
    Bytes map = block(rom, 0xF62100, record[1]);
    Dots *dots = new_dots();
    u16 colours[16] = { 0 };
    int part, palette = -1;

    for (part = 0; part < SHEETS; part++) {
        if (numbers[part] != 0xFF) {
            Bytes data = block(rom, 0xF62220, numbers[part]);

            memcpy(sheets + part * SHEET, data.p, MIN(data.n, SHEET));
        }
    }
    if (map.n < SHUT * 8 + 8) {
        fail("there is no chest");
    }
    for (part = 0; part < 4; part++) {
        int word = (int)le16(map.p + SHUT * 8 + part * 2), tile = (word & 0x3FF) - FIRST_TILE;

        if (palette >= 0 && palette != (word >> 10 & 7)) {
            fail("the chest has more than one palette");
        }
        palette = word >> 10 & 7;
        if (tile < 0 || tile >= SHEETS * SHEET / 32) {
            fail("the chest has no such tile");
        }
        put_packed_tile(dots, part % 2 * 8, part / 2 * 8, sheets + tile * 32, word & 0x4000, word & 0x8000);
    }
    colours_from(colours + 1, rom, 0xF624C0 + 210 * (u32)record[3] + 30 * (u32)(palette - 1), 15);
    add_picture(pictures, dots, colours);
}

/* ---- the worlds ---- */

static const u8 *world_record(const Rom *rom, int world)
{
    return rom_bytes(rom, 0xC60000 + (u32)rom_u16(rom, 0xC6FD00 + 2 * (u32)world), 24);
}

static u16 *world_colours(const Rom *rom, int world)
{
    Bytes data = block(rom, 0xC6FEA0, world_record(rom, world)[10]);
    u16 *colours = NEW(u16, 256);
    int i;

    if (data.n != 256 * 2) {
        fail("world %d has not 256 colours", world);
    }
    for (i = 0; i < 256; i++) {
        colours[i] = (u16)le16(data.p + 2 * i);
    }
    return colours;
}

enum { EPOCH_STANDS = 0x18, EPOCH_FLIES = 28 };
enum { DACTYL_STANDS = 0x24, DACTYL_FLIES = 37, DACTYLS_WORLD = 3 };

/* The Epoch and the Dactyls: the pictures that a script of the world's objects shows. */
enum { CRAFT_SHEET = 0x4000, CRAFT_PART = 0x1000 };
enum { KEPT = 0xC800 };                         /* where the tiles lie that such a script fetches one after the other */
typedef struct Craft { const Rom *rom; Bytes kept; u8 *sheet; const u16 *colours; } Craft;

static Craft craft_of(const Rom *rom, int world, int palette)
{
    const u8 *record = world_record(rom, world);
    Craft c = { .rom = rom, .kept = block(rom, 0xC6FDF0, 1), .sheet = NEW(u8, CRAFT_SHEET) };
    int part;

    for (part = 0; part < 4; part++) {
        if (record[12 + part] < 0x80) {
            Bytes data = block(rom, 0xC6FDF0, record[12 + part]);

            if (data.n < CRAFT_PART) {
                fail("the tiles of a craft are not a whole sheet");
            }
            memcpy(c.sheet + part * CRAFT_PART, data.p, CRAFT_PART);
        }
    }
    c.colours = world_colours(rom, world) + 128 + 16 * palette;
    return c;
}

static void put_craft_part(Dots *dots, const Craft *c, int x, int y, u32 word)
{
    bool hflip = word & 0x4000, vflip = word & 0x8000;
    int part;

    for (part = 0; part < 4; part++) {
        size_t tile = ((word & 0x1FF) + (u32)(part % 2 + part / 2 * 16)) * 32;

        if (tile < CRAFT_SHEET) {
            put_packed_tile(dots, x + (part % 2 ^ hflip) * 8, y + (part / 2 ^ vflip) * 8, c->sheet + tile, hflip, vflip);
        }
    }
}

/* The first pictures of a script, without the one on the craft's back, who sits in the leader's own tiles. */
static void craft_frames(Blocks *pictures, Craft *c, int script, int count)
{
    enum { SHOW = 4, SEND = 6, BACK = 3, RIDER = 0x100 };
    const Rom *rom = c->rom;
    u32 at = 0xC30000 | (u32)rom_u16(rom, 0xC3E000 + 2 * (u32)script);
    bool rides = script == DACTYL_STANDS || script == DACTYL_FLIES;

    while (count > 0) {
        int command = rom_u8(rom, at);

        if (command == SHOW) {
            u32 place = 0xC30000 | (u32)rom_u16(rom, at + 1);
            Dots *dots = new_dots();
            int part;

            for (part = rom_u8(rom, place) - 1; part >= 0; part--) {
                const u8 *one = rom_bytes(rom, place + 1 + 4 * (u32)part, 4);
                u32 word = le16(one + 2);

                if (!(rides && (word & 0x1FF) == RIDER)) {
                    put_craft_part(dots, c, (s8)one[0], (s8)one[1], word);
                }
            }
            add_picture(pictures, dots, c->colours);
            count--;
            at += 4;
        } else if (command == SEND) {
            int source = rom_u16(rom, at + 2) - KEPT, target = rom_u16(rom, at + 4) * 2, size = rom_u16(rom, at + 6);

            if (source < 0 || (size_t)(source + size) > c->kept.n || target + size > CRAFT_SHEET) {
                fail("a craft fetches tiles that are not there");
            }
            memcpy(c->sheet + target, c->kept.p + source, (size_t)size);
            at += 8;
        } else if (command == BACK) {
            at += (u32)rom_s8(rom, at + 1);
        } else {
            fail("a craft has no command %d", command);
        }
    }
}

/* The whole world, 96 by 64 blocks of 16 dots, each dot of the picture the light of three blocks by three. */
enum { BLOCKS_WIDE = 96, BLOCKS_HIGH = 64, LAYER_BLOCKS = BLOCKS_WIDE * BLOCKS_HIGH, SIZE = 3, ONE_LAYER = 5 };
typedef struct Light { int part[3]; bool known; } Light;

/* The three parts of the colour of one block of both layers, summed. A dot that is clear in both has the first colour. */
static void light_of(Light *light, const u8 *lower, const u8 *upper, const u8 *sheet, const u16 *colours)
{
    int part, i, k;

    for (part = 0; part < 4; part++) {
        u32 below = le16(lower + 2 * part), above = le16(upper + 2 * part);
        const u8 *under = sheet + (below & 0x3FF) * TILE, *over = sheet + (above & 0x3FF) * TILE;

        for (i = 0; i < TILE; i++) {
            int dot = over[i] ? (int)(above >> 10 & 7) * 16 + over[i] : under[i] ? (int)(below >> 10 & 7) * 16 + under[i] : 0;

            for (k = 0; k < 3; k++) {
                light->part[k] += colours[dot] >> 5 * k & 31;
            }
        }
    }
    light->known = true;
}

static void put_era_map(Bytes *out, const Rom *rom, int world)
{
    enum { SHEET_BYTES = 0x8000, PART_BYTES = 0x1000 };
    const u8 *record = world_record(rom, world);
    const u16 *colours = world_colours(rom, world);
    Bytes big = block(rom, 0xC6FF00, record[16]), maps = block(rom, 0xC6FF20, record[17]), sheet = { 0 };
    u8 *packed = NEW(u8, SHEET_BYTES);
    Light *seen = NEW(Light, 0x10000);
    int part, x, y, i, j, k;

    for (part = 0; part < 7; part++) {
        if (record[part] < 0x80) {
            Bytes data = block(rom, 0xC6FE20, record[part]);

            memcpy(packed + part * PART_BYTES, data.p, MIN(data.n, (size_t)(SHEET_BYTES - part * PART_BYTES)));
        }
    }
    put_tiles(&sheet, packed, SHEET_BYTES, 4);
    if (big.n != 2048 * 2 || maps.n < 2 * LAYER_BLOCKS) {
        fail("world %d is not whole", world);
    }
    for (y = 0; y < BLOCKS_HIGH / SIZE; y++) {
        for (x = 0; x < BLOCKS_WIDE / SIZE; x++) {
            int sum[3] = { 0 }, colour = 0;

            for (j = 0; j < SIZE; j++) {
                for (i = 0; i < SIZE; i++) {
                    int at = (y * SIZE + j) * BLOCKS_WIDE + x * SIZE + i, under = maps.p[at], over = maps.p[LAYER_BLOCKS + at];
                    const u8 *lower = big.p + under * 8;
                    Light *light = &seen[under << 8 | over];

                    if (!light->known) {
                        light_of(light, lower, world != ONE_LAYER ? big.p + 2048 + over * 8 : lower, sheet.p, colours);
                    }
                    for (k = 0; k < 3; k++) {
                        sum[k] += light->part[k];
                    }
                }
            }
            for (k = 0; k < 3; k++) {
                colour += sum[k] / (256 * SIZE * SIZE) << 5 * k;
            }
            put_u16(out, colour);
        }
    }
}

/* ---- */

/* The names, by the command of the first place that writes them all. */
static void pack_first_names(const Rom *rom, Pack *pack)
{
    static const u8 command[] = { 0x4E, 0x23, 0x2C, 0x7E, 0x32, 0x00 };
    enum { NAMES = 8, LETTERS = 6 };
    Bytes script = event_script(rom, 0);
    size_t at;

    for (at = 0; at + sizeof command + NAMES * LETTERS <= script.n; at++) {
        if (memcmp(script.p + at, command, sizeof command) == 0) {
            pack_raw(pack, "first_names", script.p + at + sizeof command, NAMES * LETTERS, LETTERS);
            return;
        }
    }
    fail("the first names are not there");
}

static void pack_lock_letters(const Rom *rom, Pack *pack)
{
    static const struct { char letter; int japanese; } letters[] = {
        { 'A', 241 }, { 'B', 242 }, { 'L', 244 }, { 'R', 245 }, { 'X', 125 }, { 'Y', 243 },
    };
    int count, i;
    const u8 *dots = text_glyphs(rom, &count);
    Bytes out = { 0 };

    for (i = 0; i < COUNT(letters); i++) {
        put_bytes(&out, dots + VER(rom, 0xA0 + letters[i].letter - 'A', letters[i].japanese) * GLYPH_DOTS, GLYPH_DOTS);
    }
    pack_bytes(pack, "lock_letters", &out, GLYPH_DOTS);
}

void build_shell(const Rom *rom, Pack *pack)
{
    Blocks pictures = { 0 };
    Bytes maps = { 0 }, tent;
    Craft epoch, dactyls;
    Figure light;
    const u8 *poses;
    int count, i;

    share("touch_pictures");
    pack_first_names(rom, pack);
    pack_lock_letters(rom, pack);
    if (rom->jp) {
        return;
    }
    epoch = craft_of(rom, 0, 0);
    dactyls = craft_of(rom, DACTYLS_WORLD, 4);
    tent = event_script(rom, TENT);
    menu_sprite(&pictures, rom, 0xFF9CF0);
    menu_sprite(&pictures, rom, 0xFF9D70);
    choice(&pictures, rom, 4);
    choice(&pictures, rom, 5);
    chest(&pictures, rom);
    light = figure_of(rom, 0xE4F023 + 5 * 0x79, true);
    count = animation(&light, DOWN, 0, &poses);
    for (i = 0; i < count; i++) {
        add_pose(&pictures, &light, poses[i]);
    }
    craft_frames(&pictures, &epoch, EPOCH_STANDS, 1);
    craft_frames(&pictures, &epoch, EPOCH_FLIES, 2);
    craft_frames(&pictures, &dactyls, DACTYL_STANDS, 1);
    craft_frames(&pictures, &dactyls, DACTYL_FLIES, 4);
    for (i = 0; i < FACES; i++) {
        face(&pictures, rom, i);
    }
    for (i = 0; i < MEMBERS; i++) {
        member_pictures(&pictures, rom, i, &tent);
    }
    pack_blocks(pack, "touch_pictures", &pictures);
    for (i = 0; i < ERAS; i++) {
        put_era_map(&maps, rom, i);
    }
    pack_bytes(pack, "era_map_pictures", &maps, 2);
}
