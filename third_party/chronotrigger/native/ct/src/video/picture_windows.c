/*
 * picture_windows.c: windows whose edges lie between the columns (picture.h), as shapes drawn at the window's resolution.
 *
 * The engine's windows go by whole columns and lines. What the game does with a round or slanting one is nearly always one
 * of two things, and both can be a drawn shape: the fixed colour is added or taken away inside it (light, a beam, a spot),
 * or all outside it is black (a picture that opens and closes). Any other use goes by the columns, as picture_draw.c rounds
 * them. This changes nothing of the picture.
 */
#include <math.h>
#include <stdlib.h>

#include "video/picture.h"
#include "video/picture_lines.h"

enum { CORNERS_OF_TWO = 6, WHOLE = 0xFF };

/* A window with edges, and whether what is meant is inside it or outside. */
typedef struct Shape { unsigned window; bool outside; } Shape;

/* What a set of NSHVC_WIN bits covers, if that is one window with edges. */
static bool shape_of(u8 use, Shape *shape)
{
    bool first = (use & NSHVC_WIN1) != 0, second = (use & NSHVC_WIN2) != 0;

    if (first == second) {
        return false;
    }
    shape->window = second ? 1 : 0;
    shape->outside = (use & (second ? NSHVC_WIN2_INVERT : NSHVC_WIN1_INVERT)) != 0;
    return picture.window_has_edges[shape->window] != WINDOW_HAS_COLUMNS;
}

static bool any_lines(unsigned first, unsigned count)
{
    for (unsigned field = first; field < first + count; field++) {
        if (line_on[field]) {
            return true;
        }
    }
    return false;
}

/* What the windows do is the same on all lines and in all columns. */
static bool same_everywhere(void)
{
    return !any_lines(NSHVC_LINE_WIN_USE + LAYER_BACKDROP, 1) && !any_lines(NSHVC_LINE_CLIP, 1)
        && !any_lines(NSHVC_LINE_PREVENT, 1) && !any_lines(NSHVC_LINE_SUBTRACT, 1) && !any_lines(NSHVC_LINE_HALF, 1)
        && !any_lines(NSHVC_LINE_USE_FIXED, 1) && picture.lowered_by == 0
        && (!picture.side_ground_on || picture.wide);
}

static Shape black;

/* All that is shown is cut by one and the same window, and the backdrop behind it is black. */
static bool all_is_cut(Shape *shape)
{
    bool any = false;

    if (picture.main == 0 || (picture.main & ~picture.window_main) != 0 || picture.colours[0] != 0
        || (picture.math_layers & SHOW_BACKDROP) != 0 || any_lines(NSHVC_LINE_MASK_MAIN, LAYER_SPRITES + 1)
        || any_lines(NSHVC_LINE_WIN_USE, LAYER_SPRITES + 1) || any_lines(NSHVC_LINE_MAIN, LAYERS)
        || any_lines(NSHVC_LINE_SPRITES_MAIN, 1) || line_on[NSHVC_LINE_PALETTE]) {
        return false;
    }
    for (unsigned layer = 0; layer <= LAYER_SPRITES; layer++) {
        Shape own;

        if ((picture.main >> layer & 1) == 0) {
            continue;
        }
        if (!shape_of(picture.window_use[layer], &own)
            || (any && (own.window != shape->window || own.outside != shape->outside))) {
            return false;
        }
        *shape = own;
        any = true;
    }
    return any;
}

/* ---- the light ----
 *
 * It is worked out row by row, since some rows may do another thing with the fixed colour, as those of a battle's windows,
 * and may do it in the middle alone.
 */

/* A field's value on a row of the picture, in its middle or at its sides. */
static s32 value_on(nshvc_line_field field, int row, bool side)
{
    bool window = field >= NSHVC_LINE_WIN1_LEFT && field <= NSHVC_LINE_WIN2_RIGHT;
    int line = row;

    window = window || field == NSHVC_LINE_WIN_USE + LAYER_BACKDROP;
    if (picture.lowered_by > 0) {
        int from = row - picture.lowered_by;
        bool lowered = from >= picture.lowered_first && from < picture.lowered_end;

        if (lowered && (!side || window)) {
            line = from;
        } else if (row >= picture.lowered_first) {
            side = true;
        }
    }
    if (!line_on[field]) {
        return line_present_value(field);
    }
    if (!tall_on[field]) {
        line = line < 0 ? 0 : line < SCREEN_LINES ? line : SCREEN_LINES - 1;
    }
    return (side && picture.wide && beside_on[field] ? beside_values : line_values)[field][MARGIN_ROWS_MOST + line];
}

typedef enum { LIT_NOWHERE, LIT_INSIDE, LIT_OUTSIDE, LIT_ALL } Lit;
typedef struct LightRow {
    Lit lit;                            /* of one window, or of what both cover, joined as `use` says */
    WindowRow window[2];
    u8 use;                             /* NSHVC_WIN bits */
    bool fine;                          /* a window has edges between the columns */
} LightRow;

enum { BOTH_WINDOWS = NSHVC_WIN1 | NSHVC_WIN2, JOINED = NSHVC_WIN_XNOR };

/* A window on a row, whatever its edges are. */
static WindowRow window_on(unsigned window, int row, bool side)
{
    nshvc_line_field left = window ? NSHVC_LINE_WIN2_LEFT : NSHVC_LINE_WIN1_LEFT;
    nshvc_line_field right = window ? NSHVC_LINE_WIN2_RIGHT : NSHVC_LINE_WIN1_RIGHT;
    WindowEdge edge;

    if (picture.window_has_edges[window] != WINDOW_HAS_COLUMNS) {
        return picture_window_row(window, row);
    }
    edge = (WindowEdge){ (float)value_on(left, row, side), (float)(value_on(right, row, side) + 1) };
    return (WindowRow){ edge, edge };
}

/* The light on a row; false: it can not be had as a shape. */
static bool light_on(int row, bool side, LightRow *light)
{
    s32 region = value_on(NSHVC_LINE_PREVENT, row, side), mode = value_on(NSHVC_LINE_MODE, row, side);
    u8 use = (u8)value_on((nshvc_line_field)(NSHVC_LINE_WIN_USE + LAYER_BACKDROP), row, side);
    bool first = (use & NSHVC_WIN1) != 0, second = (use & NSHVC_WIN2) != 0, outside;

    *light = (LightRow){ .lit = LIT_NOWHERE };
    if (value_on(NSHVC_LINE_CLIP, row, side) != REGION_NEVER) {
        return false;
    }
    if (value_on(NSHVC_LINE_BLEND_LAYERS, row, side) == 0 || region == REGION_ALWAYS) {
        return true;
    }
    if (picture.ground.on && row >= picture.ground.first && row < picture.ground.end) {
        mode = 3;
    }
    if (value_on(NSHVC_LINE_USE_FIXED, row, side) == 0 || mode == 0 || mode == 7) {
        return false;                   /* the sub screen is needed for itself, or has no room for the light's layer */
    }
    if (region == REGION_NEVER) {
        light->lit = LIT_ALL;
        return true;
    }
    if (!first && !second) {            /* nothing is inside */
        light->lit = region == REGION_INSIDE ? LIT_ALL : LIT_NOWHERE;
        return true;
    }
    outside = !(first && second) && (use & (second ? NSHVC_WIN2_INVERT : NSHVC_WIN1_INVERT)) != 0;
    light->lit = outside == (region == REGION_INSIDE) ? LIT_INSIDE : LIT_OUTSIDE;
    light->use = use;
    for (unsigned window = 0; window < 2; window++) {
        if (window == 0 ? first : second) {
            light->window[window] = window_on(window, row, side);
            light->fine = light->fine || picture.window_has_edges[window] != WINDOW_HAS_COLUMNS;
        }
    }
    return true;
}

/* Every row's light can be a shape, and one of them at least has edges for which it is worth it. */
static bool light_is_shape(void)
{
    bool fine = false;

    if (picture.window_has_edges[0] == WINDOW_HAS_COLUMNS && picture.window_has_edges[1] == WINDOW_HAS_COLUMNS) {
        return false;
    }
    if (picture.side_ground_on && !picture.wide) {
        return false;
    }
    for (int row = -picture_rows_above(); row < SCREEN_LINES + picture_rows_below(); row++) {
        LightRow middle, sides;

        if (!light_on(row, false, &middle) || !light_on(row, true, &sides)) {
            return false;
        }
        fine = fine || middle.fine || sides.fine;
    }
    return fine;
}

ShapesDrawn picture_shapes(void)
{
    ShapesDrawn drawn = { 0 };
    Shape inside;
    bool by_window = picture.math_black == REGION_INSIDE || picture.math_black == REGION_OUTSIDE;

    if (picture.off) {
        return drawn;
    }
    if (by_window && same_everywhere() && shape_of(picture.window_use[LAYER_BACKDROP], &inside)
        && (picture.math_layers == 0 || picture.math_off == picture.math_black || picture.math_off == REGION_ALWAYS)) {
        drawn.black = true;             /* and if any mathematics are done there, they do not show under it */
        black = inside;
        black.outside ^= picture.math_black == REGION_OUTSIDE;
        return drawn;
    }
    drawn.black = drawn.cut = all_is_cut(&black);
    drawn.light = light_is_shape();
    return drawn;
}

/* ---- the shapes ---- */

static void put_part(nshvc_vertex *to, int row, const float left[2], const float right[2], u32 colour)
{
    static const u8 order[CORNERS_OF_TWO] = { 0, 1, 2, 2, 1, 3 };

    for (unsigned i = 0; i < CORNERS_OF_TWO; i++) {
        unsigned below = order[i] >> 1;

        to[i] = (nshvc_vertex){
            .x = (order[i] & 1 ? right : left)[below] + (float)view.margin, .y = (float)(row + (int)below + picture_rows_above()),
            .colour = colour
        };
    }
}

static u32 full_colour(u16 colour)
{
    u32 whole = (u32)WHOLE << 24;

    for (unsigned part = 0; part < 3; part++) {
        u32 value = colour >> 5 * part & 31;

        whole |= (value << 3 | value >> 2) << (16 - 8 * part);
    }
    return whole;
}

/* A row can have a shape in its middle and two beside it, and each of them three parts. */
enum { CORNERS_A_ROW = 3 * 3 * CORNERS_OF_TWO };
static nshvc_vertex *corners;
static int corner_count;

static void shapes_begin(void)
{
    static int room;
    int rows = SCREEN_LINES + 2 * view.margin_rows;

    corner_count = 0;
    if (room < rows) {
        room = rows;
        corners = realloc(corners, (size_t)room * CORNERS_A_ROW * sizeof *corners);
        if (corners == NULL) {
            abort();
        }
    }
}

static void shapes_end(nshvc_draw_list list)
{
    static const nshvc_material plain;

    if (corner_count > 0) {
        nshvc_draw_tris(list, corners, (u32)corner_count, &plain);
    }
}

static void add_part(int row, const float left[2], const float right[2], u32 colour)
{
    if (left[0] < right[0] || left[1] < right[1]) {
        put_part(&corners[corner_count], row, left, right, colour);
        corner_count += CORNERS_OF_TWO;
    }
}

/* One row of a shape, inside the window or outside it, as far as it lies between two columns. */
static void add_row(int row, WindowRow window, bool outside, float from, float to, u32 colour)
{
    const float starts[2] = { from, from }, ends[2] = { to, to };
    float left[2] = { window.upper.left, window.lower.left }, right[2] = { window.upper.right, window.lower.right };
    bool nothing = left[0] >= right[0] && left[1] >= right[1];

    for (unsigned i = 0; i < 2; i++) {
        left[i] = nothing ? from : fmaxf(fminf(left[i], to), from);
        right[i] = nothing ? from : fmaxf(fminf(right[i], to), from);
    }
    if (outside) {
        add_part(row, starts, left, colour);
        add_part(row, right, ends, colour);
    } else {
        add_part(row, left, right, colour);
    }
}

/* Where an edge of a window lies on a row, at the row's upper edge and at its lower one. */
typedef struct Edge { float at[2]; } Edge;

static float middle_of(Edge edge) { return (edge.at[0] + edge.at[1]) / 2; }

/* Whether what two windows cover together has a place on a row's middle in it. */
static bool joined_at(const LightRow *light, const Edge edges[4], float x)
{
    bool in[2];

    for (unsigned window = 0; window < 2; window++) {
        bool inverted = (light->use & (window ? NSHVC_WIN2_INVERT : NSHVC_WIN1_INVERT)) != 0;

        in[window] = (x > middle_of(edges[2 * window]) && x < middle_of(edges[2 * window + 1])) != inverted;
    }
    switch (light->use & JOINED) {
    case NSHVC_WIN_AND: return in[0] && in[1];
    case NSHVC_WIN_XOR: return in[0] != in[1];
    case NSHVC_WIN_XNOR: return in[0] == in[1];
    default: return in[0] || in[1];
    }
}

/* One row of what two windows cover together, as a ring is what only one of two circles has: the windows' four edges, in
   their order, part the row, and each part is in or out as a whole. */
static void add_joined_row(int row, const LightRow *light, float from, float to, u32 colour)
{
    enum { EDGES = 4 };
    const Edge first = { { from, from } }, last = { { to, to } };
    Edge edges[EDGES], order[EDGES + 2];
    float left[2];
    bool open = false;

    for (unsigned window = 0; window < 2; window++) {
        const WindowRow *own = &light->window[window];

        edges[2 * window] = (Edge){ { own->upper.left, own->lower.left } };
        edges[2 * window + 1] = (Edge){ { own->upper.right, own->lower.right } };
    }
    order[0] = first;
    order[EDGES + 1] = last;
    for (unsigned n = 1; n <= EDGES; n++) {
        Edge edge = edges[n - 1];
        unsigned place = n;

        for (unsigned i = 0; i < 2; i++) {
            edge.at[i] = fmaxf(fminf(edge.at[i], to), from);
        }
        for (; place > 1 && middle_of(order[place - 1]) > middle_of(edge); place--) {
            order[place] = order[place - 1];
        }
        order[place] = edge;
    }
    for (unsigned n = 0; n <= EDGES; n++) {
        const Edge *start = &order[n], *end = &order[n + 1];
        bool lit;

        if (middle_of(*start) >= middle_of(*end)) {
            continue;
        }
        lit = joined_at(light, edges, (middle_of(*start) + middle_of(*end)) / 2) == (light->lit == LIT_INSIDE);
        if (lit && !open) {
            left[0] = start->at[0];
            left[1] = start->at[1];
        } else if (!lit && open) {
            const float right[2] = { fmaxf(start->at[0], left[0]), fmaxf(start->at[1], left[1]) };

            add_part(row, left, right, colour);
        }
        open = lit;
    }
    if (open) {
        add_part(row, left, last.at, colour);
    }
}

static void add_light(int row, bool side, float from, float to)
{
    static const WindowRow nothing = { { 1, 0 }, { 1, 0 } };
    LightRow light;
    u32 colour = full_colour((u16)value_on(NSHVC_LINE_FIXED, row, side));

    if (!light_on(row, side, &light) || light.lit == LIT_NOWHERE) {
        return;
    }
    if (light.lit == LIT_ALL) {
        add_row(row, nothing, true, from, to, colour);
    } else if ((light.use & BOTH_WINDOWS) == BOTH_WINDOWS) {
        add_joined_row(row, &light, from, to, colour);
    } else {
        add_row(row, light.window[light.use & NSHVC_WIN2 ? 1 : 0], light.lit != LIT_INSIDE, from, to, colour);
    }
}

static void cleared(nshvc_draw_list *list)
{
    if (list->id == 0) {
        *list = nshvc_draw_list_create();
    }
    nshvc_draw_list_clear(*list, (u32)(SCREEN_WIDTH + 2 * view.margin), (u32)(SCREEN_LINES + 2 * view.margin_rows));
}

nshvc_draw_list picture_light(void)
{
    static nshvc_draw_list list;
    const float left = (float)-view.margin, right = (float)(SCREEN_WIDTH + view.margin);

    shapes_begin();
    for (int row = -picture_rows_above(); row < SCREEN_LINES + picture_rows_below(); row++) {
        add_light(row, false, middle_left, middle_right + 1);
        add_light(row, true, left, middle_left);
        add_light(row, true, middle_right + 1, right);
    }
    cleared(&list);
    shapes_end(list);
    return list;
}

void picture_black_off(void)
{
    nshvc_overlay_set(BLACK_OVERLAY, (nshvc_image){ 0 }, NULL, 0);
}

/* It is made as an image that is laid over the whole picture, letters and sprites too. */
void picture_black(ShapesDrawn shapes)
{
    enum { WIDTH = 3840, HEIGHT = 2160 };
    static nshvc_draw_list list;
    static nshvc_image image;
    nshvc_display window;
    float corners[6];

    if (!shapes.black) {
        picture_black_off();
        return;
    }
    if (image.id == 0) {
        image = nshvc_image_create(WIDTH, HEIGHT, NSHVC_IMAGE_RGBA);
    }
    shapes_begin();
    for (int row = -picture_rows_above(); row < SCREEN_LINES + picture_rows_below(); row++) {
        add_row(row, picture_window_row(black.window, row), black.outside,
                (float)-view.margin, (float)(SCREEN_WIDTH + view.margin), full_colour(0));
    }
    cleared(&list);
    shapes_end(list);
    nshvc_draw_list_to_image(list, image);
    window = nshvc_display_info();
    corners[0] = corners[4] = 0.0f;
    corners[1] = corners[3] = (float)view.top;
    corners[2] = (float)window.width;
    corners[5] = (float)(view.top + view.high);
    nshvc_overlay_set(BLACK_OVERLAY, image, corners, 1.0f);
}
