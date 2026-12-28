/*
 * warp.c: the way through time as it is seen from the craft: the place's first layer stretched and pressed together by
 * waves that run across it, over its second one, with flashes of their colours. In the short form a ragged wipe opens
 * and closes it.
 *
 * The place itself is the art (field/field_video.h). One that is nothing but a pattern goes on to the window's edges;
 * one that is a picture does so with the scenery that stands beside it in the place (field/map_sides.c), which is bent
 * along with it.
 *
 * The original moved the layer by whole tiles, each column of 8 dots by itself. Here the stretching is even.
 */
#include <math.h>
#include <string.h>

#include "field/field_map.h"
#include "field/field_video.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "system/state.h"
#include "system/window_shapes.h"

enum {
    CELLS = 32, DOTS = 8, SIDE = CELLS * DOTS,  /* the piece of the place, each way */
    ROUND = FIELD_MAP_CELLS,            /* and with its sides: the place's map goes round after so many columns */
    EMPTY_ROWS = 10,                    /* of the bent layer, at its top: the craft's own window is left free of it */
    EMPTY_TILE = 0x100,
    UPPER_LINES = 70,                   /* so many lines of the layer behind are the first layer, unbent */
    SHEET_TILES = 16,
    STRIP_TILES = 2,                    /* a strip has a column of the layer and a dot more on each side */
    STRIPS_A_ROW = SHEET_TILES / STRIP_TILES,
    SHEET_ROWS = ROUND / STRIPS_A_ROW * CELLS,
    BENDS = SIDE / 2,                   /* the wave rises over so many dots and falls over as many */
    SLOPES = 8,                         /* the slope's own: how many dots further for each 8 */
    COPIES = 3,                         /* one above the other, in a tall window */
    COLUMNS_MOST = 1024
};

/* The bent layer, cut into strips, the dots by their number among all colours. */
static TileSet bent_tiles = TILES(256, SHEET_TILES * SHEET_ROWS);
static u8 art[SIDE][ROUND * DOTS];
static bool is_pattern;                 /* the first layer is one tile over and over */
static bool has_sides;                  /* it is a picture that goes on past the original's screen */
static u16 travelled;                   /* the wave: how far it has run to the left */
static u8 slope;
static Figure strips[COPIES * COLUMNS_MOST];
STATE_LINKS(strips, tiles);

/*
 * @routine 7E:6ACD SceneWarpColourEffects
 * WHAT IT DOES: Prepares the warp's two runs of colours, on 32 each, both alike.
 */
static void colour_effects(ColourFadeKind kind, u8 speed, u8 from, u8 to)
{
    enum { COUNT_OF_EACH = 32 };
    static const u8 firsts[2] = { 32, 80 };

    for (unsigned i = 0; i < COUNT(firsts); i++) {
        scene_colour_fades[i] = (ColourFade){
            .kind = (u8)kind, .first = firsts[i], .count = COUNT_OF_EACH, .step = speed, .frames = 1,
            .level = from, .end = to
        };
    }
}

static bool short_form(void)
{
    return (scene_number & SCENE_SHORT) != 0;
}

static bool layer_is_pattern(void)
{
    Cell first = *map_at(&field_maps[LAYER_1], 0, 0);

    for (u32 n = 0; n < CELLS * CELLS; n++) {
        Cell cell = *map_at(&field_maps[LAYER_1], n % CELLS, n / CELLS);

        if (cell.tile != first.tile || cell.palette != first.palette) {
            return false;
        }
    }
    return true;
}

/* The column of the place's map that a column of the scene's shows. Without sides the piece is there over and over. */
static u32 place_column(int column)
{
    return (u32)column % (has_sides ? ROUND : CELLS);
}

/* The place's first layer with the rows at its top empty. In a wide picture of a place with sides it begins where the
   upper lines of the layer behind end: a horizon that curves down to both sides goes on below them. */
static void take_bent_layer(void)
{
    int empty = has_sides && view.margin > 0 ? UPPER_LINES : EMPTY_ROWS * DOTS;

    for (int y = 0; y < SIDE; y++) {
        for (int column = 0; column < ROUND * DOTS; column++) {
            int x = (int)place_column(column / DOTS) * DOTS + column % DOTS;

            if (y < empty) {
                art[y][column] = tile_at(&field_ground_tiles, EMPTY_TILE)->dots[y % DOTS][x % DOTS];
            } else {
                art[y][column] = SceneDotOf(&field_ground_tiles, &field_maps[LAYER_1], x, y);
            }
        }
    }
}

/* The layer behind: the place's second one, and below that in the same map the first one, for the picture's upper
   lines. */
static void take_flat_layer(void)
{
    TileMap *map = &scene_maps[LAYER_2];

    for (int row = 0; row < 2 * CELLS; row++) {
        unsigned layer = row < CELLS ? LAYER_2 : LAYER_1;

        for (int column = -SCENE_MAP_WIDTH / 2; column < SCENE_MAP_WIDTH / 2; column++) {
            /* a pattern goes on in the tile it has at its edge */
            bool inside = column >= 0 && column < CELLS;
            u32 from = inside || has_sides ? place_column(column) : (u32)column & 1;

            *map_at(map, (u32)column, (u32)row) = inside || is_pattern || has_sides
                ? *map_at(&field_maps[layer], from, (u32)row % CELLS) : (Cell){ 0 };
        }
    }
    map_changed(map, 0, 2 * CELLS);
}

/*
 * @routine 7E:671F SceneWarpSetUp
 * WHAT IT DOES: Sets up the warp: takes over the place's layers as they stand, starts the scripts of the two objects,
 * the window, the layers and the runs of colours.
 */
void SceneWarpSetUp(void)
{
    is_pattern = layer_is_pattern();
    has_sides = !is_pattern && MapHasSides();
    take_bent_layer();
    take_flat_layer();
    travelled = 0;
    slope = 0;
    SceneScriptStart(VIEW_OBJECT, short_form() ? SCRIPT_WARP_SHORT : SCRIPT_WARP);
    SceneScriptStart(MOVING_OBJECT, short_form() ? SCRIPT_WARP_GROUND_SHORT : SCRIPT_WARP_GROUND);
    SceneScriptRun(VIEW_OBJECT);

    picture.mode = 1;
    SceneLayerShows(LAYER_2, &field_ground_tiles);
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.sub = SHOW_2 | SHOW_SPRITES;
    picture.math_with_sub = true;
    picture.math_layers = SHOW_1;
    picture.wide = is_pattern || has_sides;
    picture.tall = is_pattern;
    if (short_form()) {
        picture.window_main = SHOW_1 | SHOW_2;
        picture.window_use[LAYER_1] = picture.window_use[LAYER_2] = NSHVC_WIN2;
    }
    SceneNoColourFades();
    memcpy(screen_colours, shown_colours, sizeof screen_colours);
    colour_effects(FADE_DARK, 1, 0, 0);
    SceneRunSoundSystem();
    scene_wipe_out = WIPE_COVERS;
}

/*
 * @routine 7E:6844 SceneWarpWindow
 * WHAT IT DOES: A frame task: a step of the ragged wipe that opens and closes the short form.
 */
void SceneWarpWindow(void)
{
    enum { WIPE_WINDOW = 1 };

    (void)WindowWipeStep();
    WindowWipeDraw(WIPE_WINDOW);
}

/*
 * @routine 7E:69AF SceneWarpColumns
 * WHAT IT DOES: A frame task: the wave that stretches the layer runs on, and what is left of the way grows less.
 * HOW: The second object's script gives the slope, of which the lowest three bits count; the wave runs as many dots a
 * frame.
 */
void SceneWarpColumns(void)
{
    slope = scene_moving.warp.slope & (SLOPES - 1);
    scene_moving.warp.slope = slope;
    travelled = (u16)((travelled + slope) % SIDE);
    scene_moving.warp.frames_left--;
}

/* The screen's column that shows a dot of the bent layer: on the rising half of the wave a dot is seen narrower, on the
   falling half wider. */
static float column_of(float dot)
{
    float height = slope * (float)SLOPES, at = dot + travelled;
    float round = floorf((at + height) / SIDE) * SIDE;
    float in = at - round;

    in = in < BENDS + height ? (in + height) / (1.0f + (float)slope / SLOPES)
                             : BENDS + (in - BENDS - height) / (1.0f - (float)slope / SLOPES);
    return in + round - travelled;
}

/* A strip's first tile in the sheet. */
static u32 strip_tile(u32 column)
{
    return column / STRIPS_A_ROW * CELLS * SHEET_TILES + column % STRIPS_A_ROW * STRIP_TILES;
}

/*
 * @routine 7E:6A23 SceneWarpShear
 * WHAT IT DOES: Puts the bent layer's dots together, every second line moved aside by the slope and the lines between
 * not.
 * HOW: Which lines are moved changes from frame to frame.
 */
static void make_sheets(void)
{
    for (int y = 0; y < SIDE; y++) {
        int aside = ((y ^ (int)scene_frame) & 1) != 0 ? slope : 0;

        for (int column = 0; column < ROUND; column++) {
            u32 first = strip_tile((u32)column) + (u32)(y / DOTS * SHEET_TILES);

            for (int dot = 0; dot < DOTS + 2; dot++) {
                tile_at(&bent_tiles, first + (u32)(dot / DOTS))->dots[y % DOTS][dot % DOTS]
                    = art[y][(u32)(column * DOTS + dot - 1 + aside) % (ROUND * DOTS)];
            }
        }
    }
    tiles_changed(&bent_tiles, 0, bent_tiles.count);
}

/* A strip for each column of the layer that is seen. The strips lie over each other by a dot, so that nothing shows
   between them. */
static u32 lay_strips(void)
{
    int first = (int)floorf((float)(picture_first_column() - slope * SLOPES) / DOTS) - 1;
    int top = picture.tall && picture_rows_above() > 0 ? -1 : 0, end = picture.tall && picture_rows_below() > 0 ? 2 : 1;
    u32 count = 0;

    for (int column = first; count + COPIES <= COUNT(strips); column++) {
        float left = column_of((float)column * DOTS), right = column_of((float)(column + 1) * DOTS);
        float dot = (right - left) / DOTS;

        if (left > (float)(picture_last_column() + 1)) {
            break;
        }
        if (right <= (float)picture_first_column()) {
            continue;
        }
        left -= dot;
        right = left + STRIP_TILES * DOTS * dot;
        for (int copy = top; copy < end; copy++) {
            strips[count++] = (Figure){
                .tiles = &bent_tiles, .tile = (u16)strip_tile((u32)column % ROUND),
                .wide = STRIP_TILES, .high = CELLS, .layer = LAYER_1,
                .corner = {
                    { left, (float)(copy * SIDE) }, { right, (float)(copy * SIDE) },
                    { left, (float)((copy + 1) * SIDE) }, { right, (float)((copy + 1) * SIDE) }
                }
            };
        }
    }
    return count;
}

/*
 * @routine 7E:66DD SceneWarpSendColumns
 * WHAT IT DOES: A blank task: shows the bent layer as the wave has it now, and the one behind, whose lower part comes
 * nearer the more of the way is done.
 */
void SceneWarpSendColumns(void)
{
    s32 *scroll = picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_2);
    int lower = scene_moving.warp.frames_left >> 2;

    make_sheets();
    picture.figure_count = lay_strips();
    picture.figures = strips;
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        /* the row it shows, kept inside the half of the map that it is taken from */
        int row = line < UPPER_LINES ? SIDE + ((line + 1) & (SIDE - 1)) : (lower + line + 1) & (SIDE - 1);

        scroll[line] = row - line - 1;
    }
}

/*
 * @routine 7E:6A51 SceneWarpColoursOut
 * WHAT IT DOES: A frame task, the first of three in turn: the colours come up out of the dark.
 */
void SceneWarpColoursOut(void)
{
    if (scene_colour_fades[0].kind == FADE_NONE) {
        colour_effects(FADE_DARK, short_form() ? 6 : 1, 0, 0xFF);
        SceneReplaceTask(RUN_WARP_COLOURS_BACK);
    }
}

/*
 * @routine 7E:6A74 SceneWarpColoursBack
 * WHAT IT DOES: A frame task, the second of three in turn: once they are up, the colours go on to white.
 */
void SceneWarpColoursBack(void)
{
    if (scene_colour_fades[0].kind == FADE_NONE) {
        colour_effects(FADE_LIGHT, short_form() ? 8 : 4, 0, 0xFF);
        SceneReplaceTask(RUN_WARP_COLOURS_LAST);
    }
}

/*
 * @routine 7E:6A97 SceneWarpColoursLast
 * WHAT IT DOES: A frame task, the last of three in turn: once all is white the two layers are no longer added to each
 * other, and the colours come back.
 */
void SceneWarpColoursLast(void)
{
    if (scene_colour_fades[0].kind == FADE_NONE) {
        picture.sub = 0;
        colour_effects(FADE_LIGHT, short_form() ? 8 : 3, 0xFF, 0);
        SceneEndTask();
    }
}
