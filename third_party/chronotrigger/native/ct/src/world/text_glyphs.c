/* Drawing one letter of a text into tiles: 12 rows of up to 12 dots, in four values. */
#include "data/text_tables.h"
#include "world/text.h"

/* A dot of a line of letters. */
static u8 *line_dot(const TextCanvas *canvas, int x, int row)
{
    u32 tile = canvas->first + (row >= 8 ? canvas->row_apart : 0) + (u32)x / 8;

    return &tile_at(canvas->tiles, tile)->dots[row & 7][x & 7];
}

/* The canvas has something new in these columns of its tiles, up to the last of them. */
static void columns_changed(const TextCanvas *canvas, u32 first, u32 count)
{
    tiles_changed(canvas->tiles, canvas->first + first, count);
    tiles_changed(canvas->tiles, (u32)canvas->first + canvas->row_apart + first, count);
}

/* A whole line of letters becomes empty. */
void TextCanvasClear(const TextCanvas *canvas)
{
    tiles_clear(canvas->tiles, canvas->first, canvas->columns);
    tiles_clear(canvas->tiles, (u32)canvas->first + canvas->row_apart, canvas->columns);
}

/*
 * @routine C2:5DC4 WorldTextDrawLetter
 * @routine C2:5E36 WorldTextDrawRows
 * @routine C2:5F07 WorldTextDrawRowsDeep
 * WHAT IT DOES: Draws one letter where the text's pen stands, and moves the pen on by the letter's width.
 * HOW: The letter takes the place of what was there, and so does the empty room behind it up to the end of the last
 * tile it reaches: a line that is written over an old one need not be cleared before.
 */
void TextDrawLetter(TextWriter *writer, u16 letter)
{
    const TextCanvas *canvas = &writer->canvas;
    const Glyph *glyph;
    int from = writer->dots, to = (from + GLYPH_COLUMNS + 7) & ~7;

    if (letter >= text_glyph_count) {
        return;
    }
    glyph = &text_glyphs[letter];
    if (to > canvas->columns * 8) {
        to = canvas->columns * 8;
    }
    for (int row = 0; row < GLYPH_ROWS; row++) {
        for (int x = from; x < to; x++) {
            *line_dot(canvas, x, TEXT_FIRST_ROW + row) = x - from < GLYPH_COLUMNS ? glyph->dots[row][x - from] : 0;
        }
    }
    if (from < to) {
        columns_changed(canvas, (u32)from / 8, (u32)(to - from / 8 * 8) / 8);
    }
    writer->dots += text_glyph_widths[letter];
    writer->letters_in_line++;
}
