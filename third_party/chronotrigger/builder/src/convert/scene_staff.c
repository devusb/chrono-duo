/* scene_staff.c: the staff roll and the five short pages of names: letters, texts, the stars behind them and the last
 * words. */
#include <stdio.h>

#include "scene_program.h"

static const Piece letters_at = { 0xAE, 0xB4 }, stars = { 0x33, 0x33 }, star_colours = { 0x39, 0x39 };
static const Piece last_words = { 0x8D, 0x93 }, last_words_map = { 0xD5, 0xD5 }, last_colours = { 0xA8, 0xAE };
enum {
    LETTER_BYTES = 0x200, PAGE_LETTERS = 0x100, PAGE_LETTER_BYTES = 0x36 * 16,
    STANDING = 0xA1A1, MAP_ROWS = 8,
    ROLL_SHORT = 0xAB1A, ROLL_LONG = 0xB099,    /* over the stars; the longer one of the ending flight */
    PAGES = 5, PAGE_NAMES = 0x6CAC, PAGE_DUTIES = 0x6CB6,
    NAMES_MAP = 0x0400,                         /* where the pages' names lie in video memory */
    COLUMNS = 32, FIRST_COLUMN = 8
};

/* Tiles of 4 colours, so many bytes of them from a place on. */
static void widened(Pack *pack, const char *name, Bytes data, size_t from, size_t bytes)
{
    Bytes out;

    from = MIN(from, data.n);
    out = scene_dots_of_four(data.p + from, MIN(bytes, data.n - from) / 16 * 16);
    pack_bytes(pack, name, &out, 64);
}

/* Lines of tiles: a line of text ends with a stroke, the text with a backslash; a 0 and the two bytes after it say nothing
 * here. */
static void roll(const Program *program, Pack *pack, const char *name, int at)
{
    Bytes out = { 0 };
    u8 line[COLUMNS] = { 0 };
    int column = FIRST_COLUMN, letter;

    while ((letter = program_u8(program, at++)) != '\\') {
        if (letter == '/') {
            put_bytes(&out, line, COLUMNS);
            memset(line, 0, COLUMNS);
            column = FIRST_COLUMN;
        } else if (letter == 0) {
            at += 2;
        } else {
            if (column < COLUMNS) {
                line[column] = letter == ' ' ? 0 : (u8)(letter - '@');
            }
            column++;
        }
    }
    pack_bytes(pack, name, &out, 1);
}

static void put_four(Bytes *rows, int a, int b, int c)
{
    put_u8(rows, a);
    put_u8(rows, b);
    put_u8(rows, c);
    put_u8(rows, 0);
}

/* Tiles at their places: column, line, tile. */
static void page_names(const Program *program, int at, Bytes *rows)
{
    while (program_u8(program, at) != 0xFF) {
        int place = program_u16(program, at) - NAMES_MAP, letter;

        for (at += 2; (letter = program_u8(program, at)) != 0; at++) {
            if (letter != ' ') {
                put_four(rows, mod(place, COLUMNS), floor_div(place, COLUMNS), (letter - 0x40) & 0xFF);
            }
            place++;
        }
        at++;
    }
}

/* Small sprites: column, line, tile. */
static void page_duties(const Program *program, int at, Bytes *rows)
{
    while (program_u8(program, at) != 0xFF) {
        int x = program_u8(program, at), y = program_u8(program, at + 1), letter;

        for (at += 2; (letter = program_u8(program, at)) != 0; at++) {
            if (letter != ' ') {
                put_four(rows, x, y, (letter - 0x21) & 0xFF);
            }
            x += 5;
        }
        at++;
    }
}

static void lists(const Program *program, Pack *pack, const char *name, int places,
                  void (*list)(const Program *, int, Bytes *))
{
    Ints starts = { 0 };
    Bytes rows = { 0 };
    char of[NAME_BYTES];
    int n;

    add_int(&starts, 0);
    for (n = 0; n < PAGES; n++) {
        list(program, program_own(program, program_u16(program, places + 2 * n)), &rows);
        add_int(&starts, (int)(rows.n / 4));
    }
    snprintf(of, sizeof of, "%s_starts", name);
    pack_u16(pack, of, starts.p, starts.n);
    pack_bytes(pack, name, &rows, 4);
}

void build_scene_staff(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Bytes piece = program_piece(&program, letters_at), out;
    Parts parts;

    widened(pack, "roll_letters", piece, 0, LETTER_BYTES);
    widened(pack, "page_letters", piece, PAGE_LETTERS, PAGE_LETTER_BYTES);
    piece = program_piece(&program, stars);
    out = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "star_tiles", &out, 64);
    scene_pack_words(pack, "star_colours", program_plain(&program, star_colours, 32));
    piece = program_piece(&program, last_words);
    out = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "last_words_tiles", &out, 64);
    piece = program_piece(&program, last_words_map);
    piece.n = MIN(piece.n, 2 * COLUMNS * MAP_ROWS);
    out = scene_map_cells(piece);
    pack_bytes(pack, "last_words_map", &out, 6);
    scene_pack_words(pack, "last_words_colours", program_plain(&program, last_colours, 32));
    parts = program_parts(&program, STANDING, PART_LARGE);
    scene_pack_parts(pack, "last_words_parts", parts.p, parts.n);
    roll(&program, pack, "roll_short", ROLL_SHORT);
    roll(&program, pack, "roll_long", ROLL_LONG);
    lists(&program, pack, "page_names", PAGE_NAMES, page_names);
    lists(&program, pack, "page_duties", PAGE_DUTIES, page_duties);
}
