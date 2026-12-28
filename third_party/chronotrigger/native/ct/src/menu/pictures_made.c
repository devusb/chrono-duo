/* pictures_made.c: what changes on every line of the picture by a rule of its own: the pattern behind the exchange of
   members, which drifts and waves, and the shading of the window that explains the entering of a name. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"

/* ---- the pattern behind the exchange of members ---- */

enum { BANDS = 6, BAND_TILES = 16, TILE_DOTS = 8, PATTERN_LINES = BANDS * TILE_DOTS };
enum { PARTS = 256 };                   /* places and phases are counted in 256ths */
static u32 pattern_frames;              /* since the pattern began to move */

/* The remainder that is never less than 0. */
static s32 round_at(s32 value, s32 period)
{
    s32 left = value % period;

    return left < 0 ? left + period : left;
}

/*
 * @routine FF:F677 MenuExchangeBackground
 * WHAT IT DOES: Makes the picture behind the exchange of members: its map, its colours, and which layers are seen
 * where. It fills the window to its edges.
 * HOW: Six bands of sixteen tiles, over and over across and down. While the list of those who wait glides, the lines
 * above and below the windows show the pattern in place of the first screen's ground.
 */
void MenuExchangeBackground(void)
{
    enum { COLOURS = 24, COLOUR_COUNT = 8, LINES_WHILE_GLIDING = 2, EDGE_LINES = 20 };
    static const u8 palettes[BANDS] = { 6, 7, 6, 6, 7, 6 };
    RunList *seen = &menu_lines[LINES_WHILE_GLIDING].runs;

    for (int row = 0; row < PAGE_ROWS; row++) {
        int band = row % BANDS;

        for (int column = 0; column < MENU_ROW; column++) {
            u16 tile = (u16)(FRONT_EXCHANGE + band * BAND_TILES + column % BAND_TILES);

            menu_cells[menu_at(LAYER_3, column, row)] = menu_cell(tile, palettes[band] * LOOK_FIRST_PALETTE);
        }
    }
    MenuColours(COLOURS, menu_exchange_colours, COLOUR_COUNT);
    MenuShow(SHOW_LAYER_3);

    seen->run[0] = (LineRun){ .lines = EDGE_LINES, .value = { SHOW_2 | SHOW_3 } };
    seen->run[1] = (LineRun){ .lines = SCREEN_LINES - 2 * EDGE_LINES,
                              .value = { SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES } };
    seen->run[2] = seen->run[0];
    seen->count = 3;
    menu_mix.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.wide = true;
    picture.tall = true;
    pattern_frames = 0;
}

/*
 * @routine FF:F716 MenuExchangeWaves
 * WHAT IT DOES: Moves the picture behind the exchange of members on by a frame.
 */
void MenuExchangeWaves(void)
{
    pattern_frames++;
}

/* How far a line is pushed aside by the wave, whose table comes round after 32 entries: between two of them it goes on
   evenly. A line is two entries further on than the one above it. */
static s32 wave_on(int line)
{
    enum { ENTRIES = 32, A_LINE = 2 * PARTS, A_FRAME = PARTS / 4 };
    s32 phase = round_at((s32)(pattern_frames % (ENTRIES * PARTS)) * A_FRAME + line * A_LINE, ENTRIES * PARTS);
    s32 from = menu_exchange_waves[phase / PARTS], to = menu_exchange_waves[phase / PARTS + 1];

    return from * PARTS + (to - from) * (phase % PARTS);
}

/* The pattern as it stands now, on all lines of the picture: it drifts to the left and down, a dot in eight frames, and
   the wave goes through it. Beside the screen and above and below it there is nothing else. */
static void show_pattern(void)
{
    enum { A_FRAME = PARTS / 8, ACROSS_DOTS = BAND_TILES * TILE_DOTS };
    s32 across = (s32)(pattern_frames * A_FRAME % (ACROSS_DOTS * PARTS));
    s32 down = round_at(-PARTS - (s32)(pattern_frames * A_FRAME % (PATTERN_LINES * PARTS)), PATTERN_LINES * PARTS);
    s32 *scroll_x = picture_lines_tall(NSHVC_LINE_SCROLL_X + LAYER_3);
    s32 *scroll_x_part = picture_lines_tall(NSHVC_LINE_SCROLL_X_SUB + LAYER_3);
    s32 *scroll_y = picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_3);
    s32 *scroll_y_part = picture_lines_tall(NSHVC_LINE_SCROLL_Y_SUB + LAYER_3);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        s32 x = round_at(across + wave_on(line), ACROSS_DOTS * PARTS);

        scroll_x[line] = x / PARTS;
        scroll_x_part[line] = x % PARTS;
        scroll_y[line] = round_at(line + down / PARTS, PATTERN_LINES) - line;   /* so no line comes to the map's end */
        scroll_y_part[line] = down % PARTS;
        if (line < 0 || line >= SCREEN_LINES) {
            picture_line_set_tall(LINE_SET_MAIN, line, SHOW_3);
        }
    }
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        picture_line_set_beside(LINE_SET_MAIN, line, SHOW_3);
    }
}

/* ---- the window over the letters of a name ---- */

/*
 * @routine FF:FC04 MenuNameLineTable
 * WHAT IT DOES: Shades the window that explains the entering of a name, which lies over the one with the letters: from
 * its top to its foot sixteen strips, each a shade darker than the one above.
 */
static void MenuNameLineTable(void)
{
    enum { FIRST_LINE = 96, STRIP_LINES = 3, STRIPS = 16, LIGHTEST = 8, GREY = 0x0421 };
    s32 *layers = picture_lines(NSHVC_LINE_BLEND_LAYERS), *half = picture_lines(NSHVC_LINE_HALF);
    s32 *darker = picture_lines(NSHVC_LINE_SUBTRACT), *colour = picture_lines(NSHVC_LINE_FIXED);

    for (int n = 0; n < STRIPS * STRIP_LINES; n++) {
        int light = LIGHTEST - n / STRIP_LINES;

        layers[FIRST_LINE + n] = SHOW_2;
        half[FIRST_LINE + n] = false;
        darker[FIRST_LINE + n] = light < 0;
        colour[FIRST_LINE + n] = (light < 0 ? -light : light) * GREY;
    }
}

/* ---- the whole ---- */

/* Behind all that menu_lines say: a picture that is seen up to the window's edges has the pattern. */
void MenuPartyLines(void)
{
    if (picture.wide) {
        show_pattern();
    }
    if (name_notice_open()) {
        MenuNameLineTable();
    }
}
