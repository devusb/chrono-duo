/* text.c: the text program's data (src/data/text_tables.h): the letters as dots with their widths, the common words, and the
 * names that a text can put in (text.py). What other parts read their texts with is in text.h. */
#include "text.h"

/* The codes with a byte behind them: the letters with numbers from 256 and from 512 up, a pause's length, and the second
 * part of the common words. */
bool text_has_operand(int code) { return code == 1 || code == 2 || code == 3 || code == 0x12; }

size_t text_length(const Rom *rom, u32 place, int other_end)
{
    u32 at = place;

    for (;;) {
        int code = rom_u8(rom, at);

        at += text_has_operand(code) ? 2 : 1;
        if (code == 0 || code == other_end) {
            return at - place;
        }
    }
}

/* As many places as there is room for before the first thing that they lead to. */
static int places_before_first(const Rom *rom, u32 place)
{
    u32 first = 0x10000;
    int count = 0;

    while ((place & 0xFFFF) + (u32)count * 2 < first) {
        u32 at = (u32)rom_u16(rom, place + (u32)count * 2);

        first = MIN(first, at);
        count++;
    }
    return count;
}

Blocks text_list(const Rom *rom, u32 place, int count)
{
    Blocks out = { 0 };
    int i;

    if (count < 0) {
        count = places_before_first(rom, place);
    }
    for (i = 0; i < count; i++) {
        u32 at = (place & 0xFF0000) | (u32)rom_u16(rom, place + (u32)i * 2);
        size_t length = text_length(rom, at, -1);

        block_add(&out, rom_bytes(rom, at, length), length);
    }
    return out;
}

/* The font is in two parts, the left 8 dots of every letter and the right 4, where two letters share a byte. A row is two
 * bytes, one for each bit of the dots. */
u8 *text_glyphs(const Rom *rom, int *count)
{
    int letters = VER(rom, 256, 768), glyph, row, plane, dot;
    const u8 *wide = rom_bytes(rom, 0xFF2060, (size_t)letters * 24);
    const u8 *narrow = rom_bytes(rom, VER(rom, 0xFF3860, 0xFF6860), (size_t)letters * 12);
    u8 *out = NEW(u8, letters * GLYPH_DOTS), *to = out;

    for (glyph = 0; glyph < letters; glyph++) {
        for (row = 0; row < GLYPH_ROWS; row++) {
            int planes[2];

            for (plane = 0; plane < 2; plane++) {
                int left = wide[glyph * 24 + row * 2 + plane];
                int right = narrow[(glyph >> 1) * 24 + row * 2 + plane];

                planes[plane] = left << 4 | (glyph & 1 ? right & 15 : right >> 4);
            }
            for (dot = GLYPH_COLUMNS - 1; dot >= 0; dot--) {
                *to++ = (u8)((planes[0] >> dot & 1) | (planes[1] >> dot & 1) << 1);
            }
        }
    }
    *count = letters;
    return out;
}

Blocks text_common_words(const Rom *rom)
{
    u32 place = VER(rom, 0xDEFA00, 0xF6A610);
    int count = places_before_first(rom, place), n;
    Blocks words = { 0 };

    for (n = 0; n < count; n++) {
        u32 at = (place & 0xFF0000) | (u32)rom_u16(rom, place + (u32)n * 2), end;
        int letters = rom_u8(rom, at++);

        for (end = at; letters > 0; letters--) {
            int letter = rom_u8(rom, end);

            end += letter == 1 || letter == 2 ? 2 : 1;
        }
        block_add(&words, rom_bytes(rom, at, end - at), end - at);
    }
    return words;
}

/* How far the pen goes on. Every Japanese letter is 12 dots wide. The English table begins with letter 0xA0; those before
 * it are empty and in no text. */
static void pack_widths(const Rom *rom, Pack *pack, int count)
{
    enum { FIRST = 0xA0, WIDTHS = 96 };
    u8 *widths = NEW(u8, count);

    if (rom->jp) {
        memset(widths, GLYPH_COLUMNS, (size_t)count);
    } else {
        memcpy(widths + FIRST, rom_bytes(rom, 0xC260E6, WIDTHS), WIDTHS);
    }
    pack_raw(pack, "text_glyph_widths", widths, (size_t)count, 1);
}

static void pack_names(const Rom *rom, Pack *pack, const char *name, u32 place, int count, int letters)
{
    size_t bytes = (size_t)(count * letters);

    pack_raw(pack, name, rom_bytes(rom, place, bytes), bytes, (size_t)letters);
}

void build_text(const Rom *rom, Pack *pack)
{
    int count;
    u8 *dots = text_glyphs(rom, &count);
    Blocks words = text_common_words(rom);

    pack_raw(pack, "text_glyphs", dots, (size_t)count * GLYPH_DOTS, GLYPH_DOTS);
    pack_widths(rom, pack, count);
    pack_blocks(pack, "text_common_words", &words);
    /* A name of an item begins with its picture. Those that are shorter end with 0xEF in English and 0xFF in Japanese. */
    pack_names(rom, pack, "item_names", 0xCC0B5E, 242, VER(rom, 11, 9));
    pack_names(rom, pack, "technique_names", VER(rom, 0xCC15C4, 0xCC13E0), 117, VER(rom, 11, 8));
    pack_names(rom, pack, "enemy_names", VER(rom, 0xCC6500, 0xCC6700), 251, VER(rom, 11, 8));
    if (!rom->jp) {
        pack_raw(pack, "text_second_nickname", rom_bytes(rom, 0xC26146, 5), 5, 1);
    }
}
