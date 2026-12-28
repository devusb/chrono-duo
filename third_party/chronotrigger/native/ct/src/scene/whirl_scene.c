/*
 * whirl_scene.c: the whirl that takes everybody along. The room stays as it was, seen in the wrong way through two
 * round windows, one in the other: waves are in the inner one, and round it the room's own floor turns and swells over
 * itself. Four figures circle in the middle (whirl_figures.c).
 *
 * The original turned the floor tile by tile, with the tiles themselves upright; here it is turned as a whole. It comes
 * round after 32 tiles as it did there: the many floors are the pattern.
 */
#include <math.h>
#include <string.h>

#include "field/field_video.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "system/window_shapes.h"

enum {
    MIDDLE_X = 0x80, MIDDLE_Y = 0x70,
    INNER = 1, OUTER = 0,               /* the two windows */
    OUTER_WHOLE = 0x88,                 /* the outer window's size, which was all but the screen's corners */
    PATTERN_CELLS = 32, PATTERN_DOTS = PATTERN_CELLS * 8,
    NATURAL_SIZE = 32,                  /* at which the pattern is as large as the room */
    BLOCK_CELLS_ACROSS = 64, BLOCK_CELLS_DOWN = 32
};

WhirlState whirl;

/* The room's floor from the screen's corner on. */
static TileMap pattern_map = MAP(PATTERN_CELLS, PATTERN_CELLS);

/* A dot for each block that is shown, for as long as there are blocks. */
static TileSet block_tiles = TILES(256, BLOCK_CELLS_ACROSS * BLOCK_CELLS_DOWN);
static TileMap block_map = MAP(BLOCK_CELLS_ACROSS, BLOCK_CELLS_DOWN);

static void take_pattern(void)
{
    int left = SceneFieldScrollX(LAYER_1) >> 3, top = (SceneFieldScrollY(LAYER_1) + 1) >> 3;

    for (int row = 0; row < PATTERN_CELLS; row++) {
        for (int column = 0; column < PATTERN_CELLS; column++) {
            u32 x = (u32)(left + column) % FIELD_MAP_CELLS, y = (u32)(top + row) % FIELD_MAP_CELLS;

            *map_at(&pattern_map, (u32)column, (u32)row) = *map_at(&field_maps[LAYER_1], x, y);
        }
    }
    map_changed(&pattern_map, 0, PATTERN_CELLS);
    for (u32 n = 0; n < BLOCK_CELLS_ACROSS * BLOCK_CELLS_DOWN; n++) {
        map_put(&block_map, n % BLOCK_CELLS_ACROSS, n / BLOCK_CELLS_ACROSS, (Cell){ .tile = (u16)n });
    }
}

/*
 * @routine 7E:7092 SceneWhirlStart
 * WHAT IT DOES: Sets up the whirl: the turning pattern, the four figures and the round windows, over the picture that
 * is there.
 * HOW: The original wrote the pattern over the map of the room's second layer, whose place it still has.
 */
void SceneWhirlStart(void)
{
    enum { WAVES = LAYER_3, ROOM = LAYER_2, TURNING = LAYER_1 };

    whirl = (WhirlState){ 0 };
    picture_lines_off_all();
    take_pattern();
    SceneTakeFieldLayer(LAYER_1, &scene_maps[ROOM]);
    SceneLayerShows(ROOM, &field_ground_tiles);
    picture.layer[ROOM].scroll_x = (s16)(SceneFieldScrollX(LAYER_1) % (SCENE_MAP_WIDTH * 8));
    picture.layer[ROOM].scroll_y = (s16)(SceneFieldScrollY(LAYER_1) % (SCENE_MAP_HEIGHT * 8));
    for (u32 row = 0; row < SCENE_MAP_HEIGHT; row++) {
        for (u32 column = 0; column < SCENE_MAP_WIDTH; column++) {
            *map_at(&scene_maps[WAVES], column, row) = *map_at(&field_maps[LAYER_3], column % FIELD_MAP_CELLS, row);
        }
    }
    map_changed(&scene_maps[WAVES], 0, SCENE_MAP_HEIGHT);
    SceneLayerShows(WAVES, &field_over_tiles);
    picture.layer[TURNING] = (Layer){ 0 };
    picture.ground = (Ground){ .layer = TURNING, .outside = GROUND_REPEATS, .keeps_mode = true };

    picture.mode = 1;
    picture.layer_3_front = false;
    picture.main = SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.sub = SHOW_1;
    picture.window_main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.window_sub = SHOW_1;
    memset(picture.window_use, 0, sizeof picture.window_use);
    picture.window_use[TURNING] = NSHVC_WIN1 | NSHVC_WIN1_INVERT | NSHVC_WIN2;
    picture.window_use[ROOM] = NSHVC_WIN2;
    picture.window_use[WAVES] = NSHVC_WIN2 | NSHVC_WIN2_INVERT;
    picture.math_with_sub = true;
    picture.math_layers = SHOW_2;
    picture.math_half = true;
    picture.math_subtract = false;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_NEVER;
    picture.fixed_colour = 0;
    picture.wide = true;
    picture.tall = true;

    scene_light = 15;
    scene_fade_frames = scene_fade_left = 2;
    SceneScriptStart(MOVING_OBJECT, SCRIPT_WHIRL_WINDOWS);
    SceneScriptStart(VIEW_OBJECT, SCRIPT_WHIRL_PATTERN);
    SceneScriptRun(VIEW_OBJECT);
    SceneScriptRun(MOVING_OBJECT);
    SceneWhirlSizeWindows();
    WhirlFiguresStart();
}

/*
 * @routine 7E:7193 SceneWhirlStepMosaic
 * WHAT IT DOES: A frame task: lets the blocks of the pattern grow step by step, and start again from the smallest after
 * the eighth.
 */
void SceneWhirlStepMosaic(void)
{
    enum { SIZES = 8 };

    if (--whirl.frames_left == 0) {
        whirl.frames_left = whirl.step_frames;
        whirl.mosaic = (whirl.mosaic + 1) % SIZES;
    }
}

/*
 * @routine 7E:7286 SceneWhirlPickScript
 * WHAT IT DOES: Called by the pattern's script: sends it to one of four movements, as chance has it, once the scene
 * allows that.
 */
void SceneWhirlPickScript(void)
{
    enum { MOVES = 4 };

    if (whirl.moves) {
        SceneScriptStart(VIEW_OBJECT, (SceneScript)(SCRIPT_WHIRL_MOVES + SystemRandom() % MOVES));
    }
}

/*
 * @routine 7E:7325 SceneWhirlSizeWindows
 * WHAT IT DOES: A frame task: draws the two round windows as large as the script has them.
 * HOW: The outer one was the screen but for its corners, and so it is in a window of any width.
 */
void SceneWhirlSizeWindows(void)
{
    int outer = scene_moving.whirl.outer_window, inner = scene_moving.whirl.inner_window;

    if (view.margin > 0 || view.margin_rows > 0) {
        float across = MIDDLE_X + (float)view.margin, down = MIDDLE_Y + (float)view.margin_rows;

        outer = (int)((float)outer * hypotf(across, down) / hypotf(MIDDLE_X, MIDDLE_Y));
    }
    WindowCircle(OUTER, MIDDLE_X, MIDDLE_Y, (u16)outer);
    WindowCircle(INNER, MIDDLE_X, MIDDLE_Y, (u16)inner);
}

/*
 * @routine 7E:737E SceneWhirlShowMosaic
 * WHAT IT DOES: A frame task: where the blocks' sizes jump about, a new one every fourth frame.
 * HOW: One of four, and never the one that is there.
 */
void SceneWhirlShowMosaic(void)
{
    enum { SIZES = 4, SMALLEST = 2 };
    u8 size;

    if (whirl.mosaic != MOSAIC_JUMPS || (scene_frame & 3) != 0) {
        return;
    }
    do {
        size = (u8)(SystemRandom() % SIZES + SMALLEST);
    } while (size == whirl.jumped);
    whirl.jumped = size;
}

/*
 * @routine 7E:73AA SceneWhirlWave
 * WHAT IT DOES: A frame task: lets a wave run up the inner window: each line is moved along and down by it.
 * HOW: The original kept the lines' places and took in a new one at the foot each frame. The wave is known for every
 * line from its angle there and from how fast that goes on; a line it has not come to lies still.
 */
void SceneWhirlWave(void)
{
    enum { PARTS = 256 };
    s32 *lines[] = {
        picture_lines_tall(NSHVC_LINE_SCROLL_X + LAYER_3), picture_lines_tall(NSHVC_LINE_SCROLL_X_SUB + LAYER_3),
        picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_3), picture_lines_tall(NSHVC_LINE_SCROLL_Y_SUB + LAYER_3)
    };
    int foot = picture_last_line();

    whirl.frames++;
    whirl.wave_angle = fmodf(whirl.wave_angle + scene_moving.whirl.wave_speed, TURN);
    for (int line = picture_first_line(); line <= foot; line++) {
        float strength = PARTS / 4.0f, moved = 0.0f;

        if (foot - line < whirl.frames) {
            moved = strength * SceneSineFine(whirl.wave_angle - (float)(scene_moving.whirl.wave_speed * (foot - line)));
        }
        lines[0][line] = lines[2][line] = (s32)floorf(moved);
        lines[1][line] = lines[3][line] = (s32)((moved - floorf(moved)) * PARTS);
    }
}

/* How the pattern lies: turned about the middle of the room's part that it is made of. */
static SceneEye pattern_eye(void)
{
    float part_x = SceneFieldScrollX(LAYER_1) & 7, part_y = (SceneFieldScrollY(LAYER_1) + 1) & 7;

    return (SceneEye){
        .centre_x = -scene_view.scroll_x * 8.0f + part_x, .centre_y = -scene_view.scroll_y * 8.0f + part_y,
        .scroll_x = part_x, .scroll_y = part_y - 1.0f
    };
}

/* The pattern in blocks of `size` dots: each has the colour of its first one. */
static void show_blocks(int size)
{
    const SceneEye eye = pattern_eye();
    float along = SceneCosineFine(scene_view.angle) * scene_view.size / NATURAL_SIZE;
    float aside = SceneSineFine(scene_view.angle) * scene_view.size / NATURAL_SIZE;
    int left = (picture_first_column() - size + 1) / size, top = (picture_first_line() - size + 1) / size;
    int columns = picture_last_column() / size + 1 - left, rows = picture_last_line() / size + 1 - top;
    GroundEdge *edge = picture_ground(&block_tiles, &block_map, picture_first_line(), picture_last_line() + 1);

    columns = columns < BLOCK_CELLS_ACROSS * 8 ? columns : BLOCK_CELLS_ACROSS * 8;
    rows = rows < BLOCK_CELLS_DOWN * 8 ? rows : BLOCK_CELLS_DOWN * 8;
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            float across = (float)((left + column) * size) + eye.scroll_x - eye.centre_x;
            float down = (float)((top + row) * size + 1) + eye.scroll_y - eye.centre_y;
            int x = (int)floorf(eye.centre_x + along * across + aside * down);
            int y = (int)floorf(eye.centre_y - aside * across + along * down);

            tile_at(&block_tiles, (u32)(row / 8 * BLOCK_CELLS_ACROSS + column / 8))->dots[row % 8][column % 8] =
                SceneDotOf(&field_ground_tiles, &pattern_map, x, y);
        }
    }
    tiles_changed(&block_tiles, 0, block_tiles.count);
    for (int line = picture_first_line(); line <= picture_last_line() + 1; line++) {
        edge[line] = (GroundEdge){
            .x = (float)-left, .y = (float)line / (float)size - (float)top, .across_x = 1.0f / (float)size
        };
    }
}

/*
 * @routine 7E:73C6 SceneWhirlSetTurn
 * @routine 7E:7441 SceneWhirlTurnMap
 * @routine 7E:783C SceneWhirlUploadMap
 * WHAT IT DOES: A frame task: shows the pattern as it is turned and swollen now, in blocks when there are any.
 */
void SceneWhirlSetTurn(void)
{
    enum { WHOLE = 256 };
    u8 more = whirl.mosaic == MOSAIC_JUMPS ? whirl.jumped : whirl.mosaic;
    SceneEye eye = pattern_eye();

    if (more != 0) {
        show_blocks(more + 1);
    } else {
        SceneGroundTurned(&field_ground_tiles, &pattern_map, &eye, scene_view.angle,
                          (float)scene_view.size * WHOLE / NATURAL_SIZE);
    }
}

/*
 * @routine 7E:78AB SceneWhirlCycleColors
 * WHAT IT DOES: A blank task: lets three colours of the picture run round, a step every eighth frame.
 */
void SceneWhirlCycleColors(void)
{
    enum { FIRST = 21 };
    u16 first = shown_colours[FIRST];

    if ((scene_frame & 7) != 0) {
        return;
    }
    shown_colours[FIRST] = shown_colours[FIRST + 1];
    shown_colours[FIRST + 1] = shown_colours[FIRST + 2];
    shown_colours[FIRST + 2] = first;
}
