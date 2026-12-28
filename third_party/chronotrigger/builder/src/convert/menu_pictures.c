/* menu_pictures.c: the menus' tiles and colours (src/data/menu_pictures_tables.h; menu_pictures.py).
 *
 * The cartridge has the letters and signs with four colours and other pictures with eight. When the menus opened, their planes
 * were spread, doubled and filled in the work RAM, a piece at a time, and each piece was sent off before the next was made in
 * the same place. That is done here in the same order, so that every tile is the one the screens expect under its number. */
#include "take.h"

enum { BANK = 0xFF0000 };
enum { LAYER_BYTES = 1024 * 32, FRONT_BYTES = 256 * 16, SPRITE_BYTES = 512 * 32 };

/* The work RAM the tiles were made in, and the picture's memory. */
typedef struct Work { u8 ram[0x10000], layer[LAYER_BYTES], front[FRONT_BYTES], sprites[SPRITE_BYTES]; } Work;

static void load(Work *w, const Rom *rom, int to, int place, int size)
{
    memcpy(w->ram + to, rom_bytes(rom, BANK | (u32)place, (size_t)size), (size_t)size);
}

static void copy(Work *w, int to, int start, int size) { memmove(w->ram + to, w->ram + start, (size_t)size); }

/* The dots of the first planes together in the planes named: they move to other colours of the sixteen. */
enum { THIRD = 1, FOURTH = 2 };
static void fill(Work *w, int at, int count, int planes)
{
    int tile, line;

    for (tile = at; tile < at + count * 32; tile += 32) {
        for (line = tile; line < tile + 16; line += 2) {
            u8 dots = w->ram[line] | w->ram[line + 1];

            if (planes == FOURTH) {
                dots |= w->ram[line + 16];
            }
            if (planes & THIRD) {
                w->ram[line + 16] = dots;
            }
            w->ram[line + 17] = planes & FOURTH ? dots : 0;
        }
    }
}

static void send(const Work *w, u8 *to, int start, int size) { memcpy(to, w->ram + start, (size_t)size); }

static void pack_dots(Pack *pack, const char *name, const u8 *data, size_t bytes, int planes)
{
    Bytes dots = { 0 };

    put_tiles(&dots, data, bytes, planes);
    pack_bytes(pack, name, &dots, 64);
}

static void shared_tiles(const Rom *rom, Pack *pack)
{
    static const int hand[][2] = { { 0x3200, 0x9CF0 }, { 0x3400, 0x9D30 }, { 0x3240, 0x9D70 }, { 0x3440, 0x9DB0 } };
    Work *w = NEW(Work, 1);
    int at, bars, n, k;

    /* The letters, for the layer in front as they are, and spread to sixteen colours for the others. */
    load(w, rom, 0x5000, 0x8E60, 0x0E00);
    load(w, rom, 0x5100, VER(rom, 0xC9FC, 0xC896), 0x0100);
    for (n = 0; n < 0xF0; n++) {
        copy(w, 0x3000 + n * 32, 0x4F00 + n * 16, 16);
    }
    fill(w, 0x33E0, 1, THIRD);
    for (at = VER(rom, 0x4880, 0x3C60); at < VER(rom, 0x49C0, 0x3DA0); at += 32) {
        fill(w, at, 1, THIRD);
    }
    send(w, w->layer, 0x2E00, 0x2000);
    send(w, w->front, 0x4E00, 0x1000);
    /* Pictures of eight colours, some of them in the upper half of sixteen. */
    if (!rom->jp) {
        load(w, rom, 0x4E00, 0xD5E4, 0x0600);
    }
    at = VER(rom, 0x5400, 0x4E00);
    for (n = 0; n < VER(rom, 0x95, 0x75); n++) {
        const u8 *data = rom_bytes(rom, (BANK | (u32)VER(rom, 0xDBE4, 0xD298)) + (u32)n * 24, 24);
        u8 *to = w->ram + at + n * 32;

        memcpy(to, data, 16);
        for (k = 0; k < 8; k++) {
            to[16 + 2 * k] = data[16 + k];
            to[17 + 2 * k] = 0;
        }
    }
    fill(w, at, VER(rom, 8, 0x18), FOURTH);
    copy(w, 0x2E00, 0x4E00, VER(rom, 0x12A0, 0x0EA0));
    send(w, w->layer + 0x100 * 32, 0x2E00, VER(rom, 0x1300, 0x0D00));
    /* The windows' designs, 20 tiles each. The faces between, which had to share this room, are menu_face_tiles. */
    load(w, rom, 0x2E00, 0x9E10, 0x1400);
    copy(w, 0x4200, VER(rom, 0x5F00, 0x5B00), 0x01A0);
    fill(w, 0x2E00, 0xA4, FOURTH);
    send(w, w->layer + 0x300 * 32, 0x2E00, VER(rom, 0x2000, 0x1700));
    memcpy(w->layer + 0x1E0 * 32, rom_bytes(rom, BANK | (u32)VER(rom, 0xE55C, 0xDD90), 0x380), 0x380);
    /* The hand and the other sprites. */
    bars = VER(rom, 0x5C00, 0x5800);
    memset(w->ram + 0x2E00, 0, 0x1000);
    copy(w, 0x2E80, bars, 0x0180);
    copy(w, 0x3080, bars + 0x0180, 0x0180);
    copy(w, 0x3200, 0x2E00, 0x0400);
    fill(w, 0x3200, 0x20, FOURTH);
    for (n = 0; n < COUNT(hand); n++) {
        load(w, rom, hand[n][0], hand[n][1], 0x40);
    }
    fill(w, 0x3200, 4, THIRD | FOURTH);
    fill(w, 0x3400, 4, THIRD | FOURTH);
    send(w, w->sprites, 0x2E00, 0x0800);
    /* The digits that jump out of who is healed. */
    load(w, rom, 0x5000, 0x9390, 0xA0);
    memset(w->ram + 0x8E80, 0, 0x140);
    for (n = 0; n < 10; n++) {
        copy(w, 0x8E80 + n * 32, 0x5000 + n * 16, 16);
    }
    fill(w, 0x8E80, 10, THIRD);
    send(w, w->sprites + 0x174 * 32, 0x8E80, 0x140);

    pack_dots(pack, "menu_loaded_tiles", w->layer, LAYER_BYTES, 4);
    pack_dots(pack, "menu_loaded_front_tiles", w->front, FRONT_BYTES, 2);
    pack_dots(pack, "menu_loaded_sprite_tiles", w->sprites, SPRITE_BYTES, 4);
}

/* Tiles with a whole number in each: 0 to 99 with two digits, the digits 0 to 9 alone, then the hundreds none, 1 and 2, each
 * beside the left part of the ten tens. The digits are five dots wide: the ones fill a tile's right side, and the tens, moved
 * left by five, stick out. */
static void shop_numbers(const Rom *rom, Pack *pack)
{
    enum { TILE = 16, SHOWN = 0x1100 / 2 };
    const u8 *digits = rom_bytes(rom, BANK | (u32)VER(rom, 0xCAFC, 0xC996), 10 * TILE);
    Bytes out = { 0 };
    int left, tens, ones, n;

    for (tens = 0; tens < 10; tens++) {
        for (ones = 0; ones < 10; ones++) {
            for (n = 0; n < TILE; n++) {
                put_u8(&out, (digits[tens * TILE + n] << 5 & 0xFF) | digits[ones * TILE + n]);
            }
        }
    }
    put_bytes(&out, digits, 10 * TILE);
    for (left = 0; left < 3; left++) {
        for (tens = 0; tens < 10; tens++) {
            for (n = 0; n < TILE; n++) {
                int hundreds = left ? digits[left * TILE + n] : 0;

                put_u8(&out, left == 0 && tens == 0 ? 0 : (hundreds << 2 & 0xFF) | (digits[tens * TILE + n] >> 3 & 3));
            }
        }
    }
    pack_dots(pack, "menu_shop_number_tiles", out.p, SHOWN, 2);
}

static void faces_and_modes(const Rom *rom, Pack *pack)
{
    enum { FACES = 7, FACE_BYTES = 0x480 };
    u32 mode = BANK | (u32)VER(rom, 0xF008, 0xE83C);
    Bytes faces = { 0 }, dots = { 0 }, whole = { 0 }, exchange;
    int n;

    /* Seven characters, and the Epoch somewhere else. */
    put_bytes(&faces, rom_bytes(rom, BANK, FACES * FACE_BYTES), FACES * FACE_BYTES);
    put_bytes(&faces, rom_bytes(rom, BANK | (u32)VER(rom, 0xEB88, 0xE3BC), FACE_BYTES), FACE_BYTES);
    put_tiles(&dots, faces.p, faces.n, 4);
    pack_bytes(pack, "menu_face_tiles", &dots, 36 * 64);
    /* The pictures behind the choice of a mode. The last twelve tiles have only four colours. */
    put_bytes(&whole, rom_bytes(rom, mode, 0x480), 0x480);
    for (n = 0; n < 12; n++) {
        put_bytes(&whole, rom_bytes(rom, mode + 0x480 + (u32)n * 16, 16), 16);
        put_zeros(&whole, 16);
    }
    pack_dots(pack, "menu_mode_tiles", whole.p, whole.n, 4);
    exchange = rom_unpack(rom, BANK | (u32)VER(rom, 0xE8DC, 0xE110), NULL);
    pack_dots(pack, "menu_exchange_tiles", exchange.p, MIN(exchange.n, 0x600), 2);
    if (rom->jp) {
        /* "No data", a word that is put together out of seven letters' tiles. */
        Bytes word = { 0 };

        for (n = 0; n < 7; n++) {
            put_bytes(&word, rom_bytes(rom, rom_u24(rom, 0xC2D370 + 3 * (u32)n), 16), 16);
        }
        pack_dots(pack, "menu_no_data_tiles", word.p, word.n, 2);
    }
}

/* ---- colours ---- */

static void first_colours(const Rom *rom, Pack *pack)
{
    static const struct { int at, us, jp, count; } sets[] = {
        { 0, 0x9C68, 0x9C68, 4 }, { 4, 0x9C68, 0x9C68, 4 }, { 16, 0x9C78, 0x9C78, 4 },
        { 20, 0xCBBC, 0xCA56, 4 }, { 112, 0xCBC4, 0xCA5E, 16 }, { 128, 0x9DF0, 0x9DF0, 16 },
    };
    u8 first[256 * 2] = { 0 };
    int i;

    for (i = 0; i < COUNT(sets); i++) {
        size_t bytes = (size_t)sets[i].count * 2;

        memcpy(first + sets[i].at * 2, rom_bytes(rom, BANK | (u32)VER(rom, sets[i].us, sets[i].jp), bytes), bytes);
    }
    pack_raw(pack, "menu_first_colours", first, sizeof first, 2);
}

/* Each `together` colours are one element. */
static void colours(const Rom *rom, Pack *pack, const char *name, int us, int jp, int count, int together)
{
    take(rom, pack, name, BANK | (u32)VER(rom, us, jp), count / together, together * 2);
}

/* Sets of colours that a list of places leads to. */
static void colours_listed(const Rom *rom, Pack *pack, const char *name, int places, int sets, int count, int together)
{
    Bytes out = { 0 };
    int i;

    for (i = 0; i < sets; i++) {
        u32 place = BANK | (u32)rom_u16(rom, BANK | (u32)(places + 2 * i));

        put_bytes(&out, rom_bytes(rom, place, (size_t)count * 2), (size_t)count * 2);
    }
    pack_bytes(pack, name, &out, (size_t)together * 2);
}

void build_menu_pictures(const Rom *rom, Pack *pack)
{
    Bytes elements = { 0 };
    int i;

    share("menu_window_colours");
    shared_tiles(rom, pack);
    shop_numbers(rom, pack);
    faces_and_modes(rom, pack);

    first_colours(rom, pack);
    colours(rom, pack, "menu_window_colours", 0xB210, 0xB210, 64, 8);
    colours(rom, pack, "menu_hand_colours", 0x9DF0, 0x9DF0, 16, 1);
    colours(rom, pack, "menu_low_colours", 0x9C70, 0x9C70, 4, 1);
    colours(rom, pack, "menu_letter_colours", 0xCBAC, 0xCA46, 4, 1);
    colours(rom, pack, "menu_second_letter_colours", 0xCBB4, 0xCA4E, 4, 1);
    colours(rom, pack, "menu_settings_colours", 0xCBE4, 0xCA7E, 24, 1);
    colours(rom, pack, "menu_dull_choice_colours", 0xCC14, 0xCAAE, 8, 1);
    colours(rom, pack, "menu_choice_colours", 0xCC24, 0xCABE, 48, 8);
    colours(rom, pack, "menu_small_picture_colours", 0xCC84, 0xCB1E, 112, 16);
    colours(rom, pack, "menu_technique_colours", 0xCDF4, 0xCC4E, 8, 1);
    colours(rom, pack, "menu_second_technique_colours", 0xCE04, 0xCC5E, 8, 1);
    colours(rom, pack, "menu_files_colours", 0xCE30, 0xCC8A, 16, 1);
    colours(rom, pack, "menu_mode_colours", 0xCE9A, 0xCCF4, 16, 1);
    colours(rom, pack, "menu_number_colours", 0xCB9C, 0xCA36, 4, 1);
    colours(rom, pack, "menu_exchange_colours", 0xF706, 0xEF3A, 8, 1);
    colours(rom, pack, "menu_choice_edge_colours", 0x9E0A, 0x9E0A, 3, 1);
    colours_listed(rom, pack, "menu_face_colours", VER(rom, 0xCE78, 0xCCD2), 8, 16, 16);
    /* A picture for each kind of magic: English has them larger, with twice the colours. */
    colours_listed(rom, pack, "menu_element_colours", VER(rom, 0xCE92, 0xCCEC), VER(rom, 5, 4), VER(rom, 16, 8), 1);
    for (i = 0; i < VER(rom, 5, 4); i++) {
        int word = rom_u16(rom, BANK | (u32)(VER(rom, 0xCE88, 0xCCE2) + 2 * i));

        put_u16(&elements, word & 0x3FF);
        put_u8(&elements, word >> 8 & 0xFC);
        put_u8(&elements, 0);
    }
    pack_bytes(pack, "menu_element_pictures", &elements, 4);
}
