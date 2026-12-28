/*
 * credits_lines.c: lines of large letters over the map, as the endings and the titles of the story use them, on layer
 * 3, which event command $29 has made ready for them (event_layers.c); and the wipe of that layer.
 */
#include "data/field_screen_tables.h"
#include "field/field_frame.h"

enum { HALF_COLUMNS = 32, HALF_ROWS = 32, LINE_CELLS = 32, LETTER_PALETTE = 3 };

/* One cell of the layer, in every repeat of it that the map has. Rows from 32 on are the layer's second half: it lies
   below the first where the layer is 64 rows high, else beside it. */
static void put_cell(unsigned column, unsigned row, Cell cell)
{
    const MapLayer *layer = &field_map.layers[LAYER_3];
    unsigned columns = layer->loop_columns != 0 ? layer->loop_columns : HALF_COLUMNS;
    unsigned rows = layer->loop_rows != 0 ? layer->loop_rows : 2 * HALF_ROWS;

    if (row >= rows) {
        row -= HALF_ROWS;
        column += HALF_COLUMNS;
    }
    for (unsigned y = row; y < FIELD_MAP_CELLS; y += rows) {
        for (unsigned x = column; x < FIELD_MAP_CELLS; x += columns) {
            map_put(&field_maps[LAYER_3], x, y, cell);
        }
    }
}

static u16 tile_of(u8 letter)
{
    enum { DOT = 0x1B, BEFORE_A = 0x40 };

    if (letter == ' ') {
        return 0;
    }
    return letter == '.' ? DOT : (u16)(letter - BEFORE_A);
}

/*
 * @routine C0:27EB FieldPlaceLetterLine
 * WHAT IT DOES: Writes the next line of the text at the column and row that a script has set, up to the right end of
 *   the layer's 32 columns, and goes on by a row. When the text is over the wish for it is taken back, a row more is
 *   left free, and the next one asked for is the text after it.
 */
static void write_line(void)
{
    enum { LAYER_ROWS = 2 * HALF_ROWS };
    Bytes text = credits.text < credits_texts.count ? block(&credits_texts, credits.text) : (Bytes){ 0 };
    unsigned row = credits.row % LAYER_ROWS;
    u32 at = credits.text_at;

    for (unsigned column = credits.column % LINE_CELLS; column < LINE_CELLS; column++) {
        Cell cell = { 0 };

        if (at < text.size && text.at[at] != '/') {
            cell = (Cell){ .tile = tile_of(text.at[at]), .palette = LETTER_PALETTE, .priority = 1 };
            at++;
        }
        put_cell(column, row, cell);
    }
    while (at < text.size && text.at[at] != '/') {
        at++;
    }
    credits.row++;
    if (at < text.size) {
        credits.text_at = (u16)(at + 1);
        return;
    }
    credits.row++;
    credits.text++;
    credits.text_at = 0;
    credits.write_line = false;
}

/* Empties a half of the layer. */
static void wipe(unsigned first_row)
{
    for (unsigned row = first_row; row < first_row + HALF_ROWS; row++) {
        for (unsigned column = 0; column < HALF_COLUMNS; column++) {
            put_cell(column, row, (Cell){ 0 });
        }
    }
}

/* Whether a tile lies between two edges of the view, which count in cells of 8 dots. */
static bool in_view(u8 first_edge, u8 last_edge, u8 tile)
{
    return first_edge >> 1 < tile && last_edge >> 1 >= tile;
}

/*
 * @routine C0:274D FieldRunLetterLines
 * WHAT IT DOES: One frame of the letters' work: writes a line, or wipes the layer, when a script asks for it. Without
 *   either it watches that a chest's text is not left open when the chest has gone out of view: the window rolls up.
 */
void FieldRunLetterLines(void)
{
    if (credits.write_line) {
        write_line();
        return;
    }
    if (credits.wipe_upper || credits.wipe_lower) {
        if (credits.wipe_upper) {
            wipe(0);
        }
        if (credits.wipe_lower) {
            wipe(HALF_ROWS);
        }
        credits.wipe_upper = credits.wipe_lower = false;
        return;
    }
    if (dialogue.own_text && !(in_view(MapViewLeft(), MapViewRight(), field_doors.chest.column)
                               && in_view(MapViewTop(), MapViewBottom(), field_doors.chest.row))) {
        dialogue.step = DIALOGUE_ROLLS_UP;
    }
}
