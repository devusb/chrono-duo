/* btlgfx_screen_state.c: the state of a battle's screen and its effects, and the small sums that go with it
   (btlgfx_screen.h). */
#include "btlgfx/btlgfx_screen.h"

#include "system/state.h"

BattleLook battle_look;
u8 look_layers_allowed;

u8 scroll_way;
bool layer_waves[FIELD_LAYERS];
s16 line_waves[TALL_WAVE_LINES];
u8 wave_angle;
s8 edge_waves[256];
s16 place_drift_x, place_drift_y;
s16 line_drifts[DRIFT_LINES];
bool line_drifts_on[DRIFT_LINES];
Tint colour_band[BAND_LINES];
u8 colour_band_layers;
u8 colour_band_dimming;
ScreenShake screen_shake;

BattleScreen battle_screen;

ScreenScript screen_scripts[SCREEN_SCRIPTS];
ScreenEffect screen_effect;
u8 band_half_height, band_side;
u8 wave_count, wave_clock;
u8 bar_across, bar_upright;
u8 spiral_count;
u8 line_split_distance;

ScreenCircle screen_circles[2];
ScreenTriangle screen_triangles[2];
ScreenTriangle saved_triangles[SAVED_TRIANGLES][2];
FinePoint beam_corners[2][4];
SlantingLine slanting_line;

MovingColours ordered_flash[2], ordered_fade;
bool flash_ordered, fade_ordered;
u8 kept_colour_kinds[PLACE_COLOUR_RECORDS];
u16 kept_effect_colours[EFFECT_COLOURS];
LivingScene living_scene;

/* What has a value for each line the picture can have, those above and below the screen too. */
enum { ALL_LINES = LINES_LAST - LINES_FIRST + 1 };
typedef struct LineTables {
    WindowRow rows[2][ALL_LINES], before[2][ALL_LINES];
    LineScroll scroll[ALL_LINES];
} LineTables;
static LineTables *line_tables;

static LineTables *tables(void)
{
    if (line_tables == NULL) {
        state_room(&line_tables, sizeof *line_tables);
    }
    return line_tables;
}

static unsigned line_index(int line)
{
    int within = line < LINES_FIRST ? LINES_FIRST : line > LINES_LAST ? LINES_LAST : line;

    return (unsigned)(within - LINES_FIRST);
}

/* ---- the windows' shapes ---- */

WindowRow *window_row(unsigned window, int line) { return &tables()->rows[window][line_index(line)]; }

const WindowRow *window_row_before(unsigned window, int line) { return &tables()->before[window][line_index(line)]; }

void window_rows_note(void)
{
    LineTables *all = tables();

    for (unsigned window = 0; window < 2; window++) {
        for (int line = battle_first_line(); line <= battle_last_line(); line++) {
            all->before[window][line_index(line)] = all->rows[window][line_index(line)];
        }
    }
}

void window_rows_fill(unsigned window, int first, int end, WindowEdge edge)
{
    int from = first > battle_first_line() ? first : battle_first_line();
    int to = end <= battle_last_line() ? end : battle_last_line() + 1;

    for (int line = from; line < to; line++) {
        *window_row(window, line) = window_straight(edge);
    }
}

LineScroll *effect_line_scroll(int line) { return &tables()->scroll[line_index(line)]; }

/* ---- the bytes that scripts give ---- */

void look_take_control(u8 control)
{
    battle_look.with_sub = (control & 0x02) != 0;
    battle_look.unmixed = (ColourRegion)(control >> 4 & 3);
    battle_look.black = (ColourRegion)(control >> 6);
}

void look_take_math(u8 math)
{
    ColourMixing mixing = FieldMixingOf(math);

    battle_look.math_layers = mixing.layers;
    battle_look.half = mixing.half;
    battle_look.subtract = mixing.subtract;
}

void look_take_tint(u8 tint)
{
    battle_look.tint = (Tint){ .parts = tint >> 5, .strength = tint & 31 };
}

void look_take_windows(int first_layer, u8 use)
{
    enum { OUTSIDE_1 = 1, IN_1 = 2, OUTSIDE_2 = 4, IN_2 = 8 };

    for (int layer = first_layer; layer < first_layer + 2; layer++, use >>= 4) {
        unsigned first = (use & IN_1 ? NSHVC_WIN1 : 0u) | (use & OUTSIDE_1 ? NSHVC_WIN1_INVERT : 0u);
        unsigned second = (use & IN_2 ? NSHVC_WIN2 : 0u) | (use & OUTSIDE_2 ? NSHVC_WIN2_INVERT : 0u);

        battle_look.window_use[layer] = (u8)(first | second);
    }
}

void screen_go_back(ScreenScript *script, const u8 *operands, unsigned distance)
{
    script->place = (u16)(operands - screen_script_code - (int)distance + 1);
}

/* ---- where the windows stand ---- */

WindowPlaces battle_window_places(void)
{
    enum { HEAD = 8, FOOT = 208 };      /* the original's first line at the head, the one behind the last at the foot */
    int top = picture_first_line(), last = picture_last_line(), head, foot;

    top = field_cut.top > top ? field_cut.top : top;            /* a place that is lower than the picture is shown alone */
    last = field_cut.foot < last ? field_cut.foot : last;
    head = HEAD + top;
    foot = FOOT + last - (SCREEN_LINES - 1);

    if (battle_screen.windows_low) {
        return (WindowPlaces){ .windows = (s16)(foot - WINDOW_LINES), .band = (s16)head };
    }
    return (WindowPlaces){ .windows = (s16)head, .band = (s16)(foot - BAND_WINDOW_LINES) };
}
