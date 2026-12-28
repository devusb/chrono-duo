/*
 * screen_shapes.c: effects that cut a shape out of the picture: circles that open and close, the spot of light, the
 * shape with four corners, the wipe of a gate, and those that take the map over for a time. A script gives the effect's
 * number (event_special_scenes.c), and it goes on by a step a frame until it takes itself off. What it has made can
 * stay to be seen after that, so what is shown is kept apart from the number.
 *
 * Places are on the game's own screen; the shapes go along with the place where that stands aside in the picture
 * (field_view.c), and fill a picture of any size.
 */
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "system/window_shapes.h"

enum { ALL_LAYERS = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES, FULL_BRIGHTNESS = 15 };
enum { SHAPE_WINDOW, WIPE_WINDOW };     /* the picture's two windows */

typedef enum ShapeKind {
    SHAPE_NONE,
    SHAPE_HOLE,                         /* round, in layers 1 and 2 */
    SHAPE_SPOT,                         /* the colours are mixed inside it, and nowhere else */
    SHAPE_CORNERS,                      /* the same with four corners */
    SHAPE_GATE,                         /* the wipe */
    SHAPE_LAYER_3_INSIDE, SHAPE_LAYER_3_OUTSIDE,
    SHAPE_SHOWS_LAYER                   /* layer 1 is cut, and behind it is its own map once more, bent by waves */
} ShapeKind;

/* As the last step has left it. */
static struct {
    u8 kind;                            /* ShapeKind */
    u8 x, y;
    u8 radius, full;                    /* now, and the largest it is to have */
    WindowCorner corners[4];
} shape;

/* ---- the steps ---- */

static void circle_is(ShapeKind kind)
{
    shape.kind = (u8)kind;
    shape.x = field_effect.circle_x;
    shape.y = field_effect.circle_y;
    shape.radius = field_effect.radius;
    shape.full = field_effect.last_radius;
}

/*
 * @routine C0:220E FieldCircleOpens, C0:232A FieldSpotGrows
 * WHAT IT DOES: A circle grows by a dot a frame. When it has come to its size the effect takes itself off, and the
 *   circle stays.
 */
static void grow(ShapeKind kind)
{
    if (field_effect.radius >= field_effect.last_radius) {
        field_effect.number = EFFECT_NONE;
        field_effect.radius--;
    }
    circle_is(kind);
    field_effect.radius++;
}

/*
 * @routine C0:23E2 FieldEffectEnds
 * WHAT IT DOES: The end of the spot, or of the shape with four corners: no shape, the colours mixed everywhere again,
 *   and no tint.
 */
static void end_tint(void)
{
    field_effect.number = EFFECT_NONE;
    shape.kind = SHAPE_NONE;
    field_screen.unmixed = REGION_NEVER;
    field_screen.tint = (Tint){ .parts = TINT_RED | TINT_GREEN | TINT_BLUE, .strength = 0 };
    tint_fade.goal = 0;
    tint_fade.goes_on = false;
}

/*
 * @routine C0:2269 FieldCircleCloses, C0:238A FieldSpotShrinks
 * WHAT IT DOES: A circle shrinks by a dot a frame, and is gone when nothing is left of it.
 */
static void shrink(ShapeKind kind)
{
    if (field_effect.radius != 0) {
        field_effect.radius--;
        circle_is(kind);
    } else if (kind == SHAPE_SPOT) {
        end_tint();
    } else {
        field_effect.number = EFFECT_NONE;
        shape.kind = SHAPE_NONE;
    }
}

/*
 * @routine C0:22D8 FieldLineFade
 * WHAT IT DOES: A step of the wipe of a gate, which the script has begun, at full brightness. When it is over it says
 *   so in gate_way; the script takes the effect off then.
 */
static void wipe(void)
{
    if (field_effect.gate_way == WIPE_RESTS) {
        return;
    }
    shape.kind = SHAPE_GATE;
    field_screen.brightness = FULL_BRIGHTNESS;
    if (!WindowWipeStep()) {
        field_effect.gate_way = WIPE_RESTS;
    }
}

/* A corner's place in dots. The way there is divided into whole steps of 256ths, which can end a little short of the
   screen's edge: that is the edge all the same. */
static float corner_place(s32 place, int last)
{
    enum { PARTS = 256 };
    float dots = (float)place / PARTS;

    if (dots > 0.0f && dots < 1.0f) {
        return 0.0f;
    }
    return dots > (float)(last - 1) && dots < (float)last ? (float)last : dots;
}

/*
 * @routine C0:2409 FieldFourCornersMove, C0:24A7 FieldFourCornersStep
 * WHAT IT DOES: The shape with four corners, which move by their steps until their frames are over. It stays then.
 */
static void move_corners(void)
{
    bool over = field_effect.frames_left == 0;

    if (over) {
        field_effect.number = EFFECT_NONE;
    } else {
        field_effect.frames_left--;
    }
    shape.kind = SHAPE_CORNERS;
    for (unsigned n = 0; n < COUNT(shape.corners); n++) {
        ScreenCorner *corner = &field_effect.corners[n];

        shape.corners[n] = (WindowCorner){
            corner_place(corner->x, SCREEN_WIDTH - 1), corner_place(corner->y, SCREEN_LINES - 1)
        };
        if (over) {
            corner->step_x = corner->step_y = 0;
        }
        corner->x += corner->step_x;
        corner->y += corner->step_y;
    }
}

/* Puts a layer at a place of its map. */
static void put_layer(unsigned layer, int x, int y)
{
    MapLayer *of = &field_map.layers[layer];
    int scale = of->half_speed ? 2 : 1;

    of->x = x * scale;
    of->y = y * scale;
    field_screen.scroll_x[layer] = x;
    field_screen.scroll_y[layer] = y;
}

/* A circle near the top of the screen, in its middle, that stays as it is. */
static void fixed_circle(ShapeKind kind, u8 radius)
{
    enum { MIDDLE_X = 0x7C, MIDDLE_Y = 6 };

    field_effect.number = EFFECT_NONE;
    field_effect.circle_x = MIDDLE_X;
    field_effect.circle_y = MIDDLE_Y;
    field_effect.radius = field_effect.last_radius = radius;
    circle_is(kind);
}

enum { LAYER_2_LOWER = 0x100 };         /* where the two fixed circles want layer 2 */

/*
 * @routine C0:2514 FieldLayer3InCircle
 * WHAT IT DOES: Layer 3 is seen in a fixed circle alone, and it and layer 2 are put at places of their own.
 */
static void layer_3_inside(void)
{
    enum { RADIUS = 41, LAYER_3_X = 0x1D, LAYER_3_Y = 0x1C0 };

    put_layer(LAYER_2, field_screen.scroll_x[LAYER_2], LAYER_2_LOWER);
    put_layer(LAYER_3, LAYER_3_X, LAYER_3_Y);
    fixed_circle(SHAPE_LAYER_3_INSIDE, RADIUS);
}

/*
 * @routine C0:2589 FieldLayer3CutByCircle
 * WHAT IT DOES: Layer 3 has a fixed round hole. It alone is on the main screen, and all else is mixed into it.
 */
static void layer_3_outside(void)
{
    enum { RADIUS = 39 };
    ColourMixing mixing = { .layers = SHOW_3 };

    field_map.mixing = field_screen.mixing = mixing;
    field_map.main = field_screen.main = SHOW_3;
    field_map.sub = field_screen.sub = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    put_layer(LAYER_2, field_screen.scroll_x[LAYER_2], LAYER_2_LOWER);
    fixed_circle(SHAPE_LAYER_3_OUTSIDE, RADIUS);
}

/*
 * @routine C0:260E FieldEffectToScene
 * WHAT IT DOES: Leaves the place for a scene that begins with the picture as it is. Who is where is worked out as for a
 *   battle.
 */
static void leave_for_scene(void)
{
    enum { WHIRL_WITH_PICTURE = 0x85 };

    field_effect.number = EFFECT_NONE;
    (void)FieldPrepareBattle();
    event_leave(WAY_SCENE_AT_ONCE, WHIRL_WITH_PICTURE);
}

/* The effects that are over with a step a frame. */
static void step_effect(void)
{
    switch (field_effect.number) {
    case EFFECT_LIGHT_GROWS:
        grow(SHAPE_HOLE);
        break;
    case EFFECT_LIGHT_SHRINKS:
        shrink(SHAPE_HOLE);
        break;
    case EFFECT_GATE:
        wipe();
        break;
    case EFFECT_TINT_GROWS:
        field_screen.unmixed = REGION_OUTSIDE;
        grow(SHAPE_SPOT);
        break;
    case EFFECT_TINT_SHRINKS:
        field_screen.unmixed = REGION_OUTSIDE;
        shrink(SHAPE_SPOT);
        break;
    case EFFECT_POLYGON:
        field_screen.unmixed = REGION_OUTSIDE;
        move_corners();
        break;
    case EFFECT_LAYER_3_IN_CIRCLE:
        layer_3_inside();
        break;
    case EFFECT_LAYER_3_CUT:
        layer_3_outside();
        break;
    case EFFECT_TO_SCENE:
        leave_for_scene();
        break;
    case EFFECT_TINT_ENDS:
        end_tint();
        break;
    default:
        break;                          /* none; or one that rests, whose number a script looks at */
    }
}

/* ---- the effect that takes the map over ---- */

/* So many frames in which the circle has a radius, or one that grows or shrinks from it by so much a frame. */
typedef struct Phase { u8 frames, radius; s8 change; } Phase;
static const Phase phases[] = { { 33, 0, 0 }, { 20, 1, 2 }, { 32, 41, 0 }, { 20, 41, -2 }, { 1, 0, 0 } };
enum { PHASES = COUNT(phases) };

static void show_layer_begins(void)
{
    enum { MIDDLE_X = 0x78, MIDDLE_Y = 0x20, RADIUS_MOST = 41 };

    MapRestartLayer(LAYER_2);
    MapRestartLayer(LAYER_3);
    field_screen.waves[LAYER_2] = true;
    shape.kind = SHAPE_SHOWS_LAYER;
    shape.x = MIDDLE_X;
    shape.y = MIDDLE_Y;
    shape.radius = 0;
    shape.full = RADIUS_MOST;
}

/* It is over, and the script that waits for it sees it by the number. */
static void show_layer_ends(void)
{
    field_effect.number = EFFECT_RESTS;
    field_screen.waves[LAYER_2] = false;
    shape.kind = SHAPE_NONE;
}

/*
 * @routine C0:21E1 FieldStepEffect, C0:2329 FieldEffectRests, C0:264F FieldCircleShowsLayer
 * WHAT IT DOES: Goes one step on in the effect that a script has started.
 * HOW: Effect 12 takes more than a frame, in which nothing else goes on but the waves: a circle opens over the map in
 *   which the map itself is seen bent, stays for a while and closes again.
 */
Flow FieldStepEffect(void)
{
    enum { START, FIRST_PHASE };
    struct { u8 frame; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == START) {
        if (field_effect.number != EFFECT_CIRCLE_SHOWS_LAYER) {
            step_effect();
            return flow_done();
        }
        show_layer_begins();
        step->at = FIRST_PHASE;
    }
    if (step->at < FIRST_PHASE + PHASES && k->frame == phases[step->at - FIRST_PHASE].frames) {
        k->frame = 0;
        step->at++;
    }
    if (step->at == FIRST_PHASE + PHASES) {
        return flow_done();
    }
    if (step->at == FIRST_PHASE + PHASES - 1) {
        show_layer_ends();
    } else {
        const Phase *phase = &phases[step->at - FIRST_PHASE];

        shape.radius = (u8)(phase->radius + phase->change * k->frame);
    }
    k->frame++;
    FieldWavesStep();
    return FieldFrameEnds();
}

/* ---- the picture ---- */

/* Whether the shape is still to be seen. A place that is entered anew, or a battle, has put back what it hangs on. */
static bool still_there(void)
{
    switch ((ShapeKind)shape.kind) {
    case SHAPE_HOLE:
    case SHAPE_LAYER_3_INSIDE:
    case SHAPE_LAYER_3_OUTSIDE:
        return field_effect.number != EFFECT_NONE || field_effect.radius != 0;
    case SHAPE_SPOT:
    case SHAPE_CORNERS:
        return field_screen.unmixed != REGION_NEVER;
    case SHAPE_GATE:
        return field_effect.number == EFFECT_GATE;
    case SHAPE_SHOWS_LAYER:
        return field_effect.number == EFFECT_CIRCLE_SHOWS_LAYER;
    default:
        return false;
    }
}

/*
 * @routine C0:2725 FieldDrawStandingCircle
 * WHAT IT DOES: Draws the circle. One that is to uncover the whole screen uncovers the whole picture.
 */
static void draw_circle(RoundForm form)
{
    s16 x = (s16)(shape.x + field_slide_x), y = (s16)(shape.y + field_slide_y);

    WindowRoundDraw(SHAPE_WINDOW, &(WindowRound){
        .form = (u8)form, .x = x, .y = y, .radius = WindowRadiusForPicture(x, y, shape.radius, shape.full)
    });
}

/* The shape with four corners. Where the screen's edge cuts it off it goes on to the picture's edge, and where the
   screen stands aside in the picture, as much further. */
static void draw_corners(void)
{
    WindowCorner own[4], there[4], further[4];

    for (unsigned n = 0; n < 4; n++) {
        own[n] = shape.corners[n];
    }
    WindowCornersGoOn(own);
    for (unsigned n = 0; n < 4; n++) {
        there[n] = (WindowCorner){ own[n].x + (float)field_slide_x, own[n].y + (float)field_slide_y };
        further[n] = there[n];
    }
    WindowCornersGoOn(further);
    for (unsigned n = 0; n < 4; n++) {
        if (own[n].x != shape.corners[n].x || own[n].y != shape.corners[n].y) {
            there[n] = further[n];
        }
    }
    WindowFourCorners(SHAPE_WINDOW, there);
}

/* A window cuts some layers out of both screens. */
static void cut(u8 layers, u8 use)
{
    for (unsigned layer = 0; layer <= LAYER_SPRITES; layer++) {
        if (layers >> layer & 1) {
            picture.window_use[layer] = use;
        }
    }
    picture.window_main = picture.window_sub = layers;
}

static void show_wipe(void)
{
    WindowWipeDraw(WIPE_WINDOW);
    cut(ALL_LAYERS, NSHVC_WIN2);
}

/* Effect 12: layer 2 is the first layer's map, at the same place; screen_lines.c bends it. */
static void show_layer_again(void)
{
    s32 *rows = picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_2);

    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.layer[LAYER_2].map = &field_maps[LAYER_1];
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        rows[line] = FieldRowScroll(picture.layer[LAYER_1].scroll_y, line, FIELD_MAP_CELLS);
    }
    draw_circle(ROUND_CIRCLE);
    cut(SHOW_1, NSHVC_WIN1);
}

static void show_shape(void)
{
    switch ((ShapeKind)shape.kind) {
    case SHAPE_HOLE:
        draw_circle(ROUND_CIRCLE);
        cut(SHOW_1 | SHOW_2, NSHVC_WIN1);
        break;
    case SHAPE_SPOT:
        draw_circle(ROUND_FLAT_BELOW);
        picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1;
        break;
    case SHAPE_CORNERS:
        draw_corners();
        picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1;
        break;
    case SHAPE_GATE:
        show_wipe();
        break;
    case SHAPE_LAYER_3_INSIDE:
        draw_circle(ROUND_CIRCLE);
        cut(SHOW_3, NSHVC_WIN1 | NSHVC_WIN1_INVERT);
        picture.window_sub = 0;
        break;
    case SHAPE_LAYER_3_OUTSIDE:
        draw_circle(ROUND_CIRCLE);
        cut(SHOW_3, NSHVC_WIN1);
        picture.window_sub = 0;
        break;
    case SHAPE_SHOWS_LAYER:
        show_layer_again();
        break;
    default:
        break;
    }
}

/* The staff's names stand on a layer that goes round after the screen's width, or has the next ones beside the screen
   and below it. They are for the game's own screen alone. */
static void names_end_at_screen(void)
{
    s32 *left, *right;

    if ((credits.text == 0 && credits.text_at == 0) || shape.kind == SHAPE_GATE) {
        return;
    }
    left = picture_lines_tall(NSHVC_LINE_WIN2_LEFT);
    right = picture_lines_tall(NSHVC_LINE_WIN2_RIGHT);
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        bool own = line >= 0 && line < SCREEN_LINES;

        left[line] = own ? 0 : 1;
        right[line] = own ? SCREEN_WIDTH - 1 : 0;
    }
    picture.window_use[LAYER_3] |= NSHVC_WIN2 | NSHVC_WIN2_INVERT;
    picture.window_main |= SHOW_3;
    picture.window_sub |= SHOW_3;
}

/* Nothing of all this is done to the dialogue window. */
static void spare_dialogue(void)
{
    if (picture.math_off != REGION_NEVER) {
        FieldDialogueLinesAre(NSHVC_LINE_PREVENT, REGION_NEVER);
    }
    for (unsigned layer = 0; layer <= LAYER_SPRITES; layer++) {
        if (picture.window_main >> layer & 1) {
            FieldDialogueLinesAre((nshvc_line_field)(NSHVC_LINE_MASK_MAIN + layer), 0);
        }
        if (picture.window_sub >> layer & 1) {
            FieldDialogueLinesAre((nshvc_line_field)(NSHVC_LINE_MASK_SUB + layer), 0);
        }
    }
}

/* The effect as its last step has left it: its windows, and the layers that they cut. */
void FieldEffectShow(void)
{
    picture.layer[LAYER_2].map = &field_maps[LAYER_2];
    if (!still_there()) {
        shape.kind = SHAPE_NONE;
    }
    show_shape();
    names_end_at_screen();
    spare_dialogue();
}
