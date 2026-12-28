/*
 * screen_lines.c: what changes from line to line in the picture of a place: the dialogue window, and the waves that
 * bend layers 2 and 3.
 *
 * The window opens from its middle line, at the top or at the foot of the game's own screen. Its lines show other rows
 * of the maps, where its frame and its letters are, and a grey on the frame's ground; they do so in the middle of the
 * picture alone, as wide as the window is, and beside it the place goes on.
 */
#include <math.h>

#include "field/field_frame.h"


/* ---- the dialogue window ---- */

typedef struct LineRange { int first, end; } LineRange;

/* The window's lines, as far as it is open. */
static LineRange window_lines(void)
{
    enum { TOP_MIDDLE = 48, BOTTOM_MIDDLE = 171 };
    int middle = dialogue.place == DIALOGUE_BOTTOM ? BOTTOM_MIDDLE : TOP_MIDDLE;

    if (!dialogue_is_open()) {
        return (LineRange){ 0, 0 };
    }
    return (LineRange){ middle - dialogue.open_lines, middle + dialogue.open_lines };
}

/* The values of a field for the middle of all lines. Its sides have what the lines have now; once a field and frame. */
static s32 *middle_of(nshvc_line_field field)
{
    s32 *middle = picture_lines_tall(field), *sides = picture_lines_beside(field);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        sides[line] = middle[line];
    }
    return middle;
}

static void lines_are(LineRange lines, nshvc_line_field field, s32 value)
{
    s32 *middle = middle_of(field);

    for (int line = lines.first; line < lines.end; line++) {
        middle[line] = value;
    }
}

void FieldDialogueLinesAre(nshvc_line_field field, s32 value)
{
    LineRange lines = window_lines();

    if (lines.first < lines.end) {
        lines_are(lines, field, value);
    }
}

/* The window's own rows of a layer's map; `line` is the one that shows the first of them when the window is wide
   open. */
static void show_rows(LineRange lines, unsigned layer, int line)
{
    enum { TILE = 8 };

    lines_are(lines, (nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer), 0);
    lines_are(lines, (nshvc_line_field)(NSHVC_LINE_SCROLL_X_SUB + layer), 0);
    lines_are(lines, (nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer), FIELD_DIALOGUE_ROWS * TILE - line - 1);
}

/* The frame on all lines, the letters on all but the first and the last ones, and nothing on the other screen. */
static void show_layers(LineRange lines)
{
    enum { EDGE_LINES = 10 };
    int edge = dialogue.open_lines > EDGE_LINES ? EDGE_LINES : dialogue.open_lines - 1;
    s32 *letters;

    for (unsigned layer = LAYER_1; layer < FIELD_LAYERS; layer++) {
        lines_are(lines, (nshvc_line_field)(NSHVC_LINE_MAIN + layer), layer == LAYER_1);
        lines_are(lines, (nshvc_line_field)(NSHVC_LINE_SUB + layer), 0);
    }
    lines_are(lines, NSHVC_LINE_SPRITES_MAIN, 0);
    lines_are(lines, NSHVC_LINE_SPRITES_SUB, 0);
    letters = picture_lines_tall(NSHVC_LINE_MAIN + LAYER_3);
    for (int line = lines.first + edge; line < lines.end - edge; line++) {
        letters[line] = 1;
    }
}

/* The grey that is added to the frame's ground or taken from it, line by line. */
static void show_shades(LineRange lines)
{
    s32 *grey = middle_of(NSHVC_LINE_FIXED), *subtract = middle_of(NSHVC_LINE_SUBTRACT);

    for (int line = lines.first; line < lines.end; line++) {
        DialogueShade shade = FieldDialogueShade(line - lines.first);

        grey[line] = field_tint_colour((Tint){ TINT_RED | TINT_GREEN | TINT_BLUE, shade.strength });
        subtract[line] = shade.subtract;
    }
    lines_are(lines, NSHVC_LINE_BLEND_LAYERS, SHOW_1);
    lines_are(lines, NSHVC_LINE_HALF, 0);
    lines_are(lines, NSHVC_LINE_USE_FIXED, 1);
}

/*
 * @routine FD:C995 FieldTopWindowLinesOne, FD:CD0C FieldTopWindowLinesTwo, FD:CFCF FieldBottomWindowLinesOne, FD:D27E
 *   FieldBottomWindowLinesTwo
 * WHAT IT DOES: The lines of the dialogue window.
 */
static void show_window(void)
{
    enum { FRAME_FROM_TOP = 8, LETTERS_FROM_TOP = 14, FRAME_FROM_BOTTOM = 131, LETTERS_FROM_BOTTOM = 137 };
    LineRange lines = window_lines();
    bool at_foot = dialogue.place == DIALOGUE_BOTTOM;

    if (lines.first == lines.end) {
        return;
    }
    picture_middle(0, SCREEN_WIDTH - 1);
    show_rows(lines, LAYER_1, at_foot ? FRAME_FROM_BOTTOM : FRAME_FROM_TOP);
    show_rows(lines, LAYER_3, at_foot ? LETTERS_FROM_BOTTOM : LETTERS_FROM_TOP);
    show_layers(lines);
    show_shades(lines);
}

/* ---- the waves ---- */

/*
 * @routine FD:C4B5 FieldBackground2LinesOne, FD:C52E FieldBackground2LinesTwo, FD:C5A7 FieldLineScrollOne, FD:C6F7
 *   FieldLineScrollTwo, FD:CC58 FieldWaveLinesStart, FD:CC5E FieldWaveLinesOne, FD:CCB2 FieldWaveLinesSkip, FD:CCB8
 *   FieldWaveLinesTwo
 * WHAT IT DOES: Bends a layer: each line is moved across by a sine of 16 lines, up to 6 dots to either side.
 * HOW: The wave keeps to the game's own screen, whatever the layer scrolls, and it has all the fractions of a dot.
 *   While effect 12 is there layer 2 shows the first layer's map, and stands where that does.
 */
static void bend(unsigned layer)
{
    const float full_turn = 6.2831853f, reach = 6.0f;
    enum { FRAMES_A_TURN = 64, LINES_A_TURN = 16, PARTS = 256 };
    int as = layer == LAYER_2 && field_effect.number == EFFECT_CIRCLE_SHOWS_LAYER ? LAYER_1 : (int)layer;
    s32 *dots = picture_lines_tall((nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer));
    s32 *parts = picture_lines_tall((nshvc_line_field)(NSHVC_LINE_SCROLL_X_SUB + layer));
    float turned = (float)field_screen.wave_line / FRAMES_A_TURN - (float)FieldLayerSlideY(as) / LINES_A_TURN;

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        float across = reach * sinf(full_turn * (turned + (float)line / LINES_A_TURN));
        float whole = floorf(across);

        dots[line] = picture.layer[as].scroll_x + (s32)whole;
        parts[line] = (s32)fminf((across - whole) * PARTS, PARTS - 1);
    }
}

/* The waves a frame on, while there are any. */
void FieldWavesStep(void)
{
    if (field_screen.waves[LAYER_2] || field_screen.waves[LAYER_3]) {
        field_screen.wave_line++;
    }
}

/*
 * @routine FD:C2C1 FieldBuildLineTables, FD:C2EB FieldPlainLinesOne, FD:C847 FieldPlainLinesTwo, FD:C439
 *   FieldWindowEdgeOne, FD:C477 FieldWindowEdgeTwo
 * WHAT IT DOES: All that the place changes from line to line. In a battle that is the waves alone.
 * HOW: Where the other screen is empty its dots are the fixed colour, never halved. So it is said here, as the effects
 *   can draw their light at the window's own resolution then.
 */
void FieldLinesShow(bool battle)
{
    for (unsigned layer = LAYER_2; layer <= LAYER_3; layer++) {
        if (field_screen.waves[layer]) {
            bend(layer);
        }
    }
    if (battle) {
        return;
    }
    if (picture.sub == 0) {
        picture.math_with_sub = false;
        picture.math_half = false;
    }
    show_window();
}
