/*
 * flight_light.c: the last picture of the ending flight: a falling star draws a beam behind it, which spreads over the
 * planet and sinks out of the picture after it, and the last words come up.
 *
 * The light is a window with four corners, and what is seen in it is a sky of fine dust that is added to the picture.
 * In a larger window the star goes across all of it, and the beam ends at its edge.
 */
#include <math.h>
#include <string.h>

#include "data/scene_flight_tables.h"
#include "data/scene_staff_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "system/window_shapes.h"

enum { LIGHT_WINDOW = 0, DUST_TILE = 0x80, WORDS_COLOURS_FIRST = 224 };

/* The corners' heights go in quarters of a line. */
typedef struct Light {
    s16 point_x;                        /* where the star is; 0 once it has gone out of the picture */
    s16 star, left_lower, right_lower, right_upper;     /* the star's is the beam's upper left corner */
    float dust_y;                       /* the dust sinks */
} Light;
static Light light;

/*
 * The dust is a square of 32 dots. On the console's screen it lies side by side; a wide window would show that as a
 * grid, and has its cells strewn, always in the same way. No speck crosses a cell's edge that would be cut.
 */
static void lay_dust(void)
{
    enum { CELLS = STAR_DUST_CELLS * STAR_DUST_CELLS };
    u32 chance = 0;

    for (u32 row = 0; row < SCENE_MAP_HEIGHT; row++) {
        for (u32 column = 0; column < SCENE_MAP_WIDTH; column++) {
            u32 cell = row % STAR_DUST_CELLS * STAR_DUST_CELLS + column % STAR_DUST_CELLS;

            if (view.margin > 0) {
                chance = chance * 1103515245u + 12345u;
                cell = (chance >> 16) % CELLS;
            }
            map_put(&scene_maps[LAYER_2], column, row, (Cell){ .tile = (u16)(DUST_TILE + cell) });
        }
    }
}

/*
 * @routine 7E:8DF3 SceneFlightPartLight
 * @routine 7E:9F2B SceneRollUploadLetters
 * @routine 7E:9F39 SceneRollUploadMap
 * @routine 7E:9F47 SceneRollUploadPattern
 * WHAT IT DOES: Called by the script: gets the last part ready: its art, its colours, and the corners of the light in
 * one point at the right end of the screen. The last words are black at first.
 */
void SceneFlightPartLight(void)
{
    enum { STAR_COLOURS_FIRST = 240, COLOURS = 16, START_X = 0xE0, START_Y = 0x80 };

    tiles_write(&scene_sprite_tiles, FLIGHT_LAST_WORDS_TILE, last_words_tiles, LAST_WORDS_TILES);
    tiles_write(&scene_tiles, DUST_TILE, star_dust_tiles, STAR_DUST_CELLS * STAR_DUST_CELLS);
    lay_dust();
    memcpy(&screen_colours[STAR_COLOURS_FIRST], falling_star_colours, COLOURS * sizeof *falling_star_colours);
    memcpy(screen_colours, star_dust_colours, COLOURS * sizeof *star_dust_colours);
    SceneCopyColours();
    memset(&shown_colours[WORDS_COLOURS_FIRST], 0, COLOURS * sizeof *shown_colours);
    light = (Light){ START_X, START_Y, START_Y, START_Y, START_Y, scene_view.scroll_y };
    flight.light_opens = true;
}

/*
 * @routine 7E:8E44 SceneFlightShowLight
 * WHAT IT DOES: A blank task for once: from now on the dust and the sprites are added to the picture, the dust only in
 * the light.
 */
void SceneFlightShowLight(void)
{
    picture_lines_off(NSHVC_LINE_FIXED);
    picture.fixed_colour = 0;
    SceneLayerShows(LAYER_2, &scene_tiles);
    picture.layer[LAYER_2].scroll_x = 0;
    picture.main = SHOW_1;
    picture.sub = SHOW_2 | SHOW_SPRITES;
    picture.window_use[LAYER_2] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
    picture.window_main = 0;
    picture.window_sub = SHOW_2;
    picture.math_with_sub = true;
    picture.math_subtract = false;
    picture.math_layers = SHOW_1 | SHOW_BACKDROP;
    SceneRemoveFrameTask(RUN_ROLL_STEP);
    SceneRemoveBlankTask(RUN_ROLL_UPLOAD_LINE);
    SceneEndTask();
}

/*
 * @routine 7E:8E88 SceneFlightShowScroll
 * WHAT IT DOES: A blank task: shows the dust as far as it has sunk.
 */
void SceneFlightShowScroll(void)
{
    enum { PARTS = 256 };
    float whole = floorf(light.dust_y);

    picture.layer[LAYER_2].scroll_y = (s16)whole;
    picture.layer[LAYER_2].scroll_y_part = (u8)((light.dust_y - whole) * PARTS);
    SceneFlightShowGround();
}

/*
 * @routine 7E:99FA SceneFlightDrawStanding
 * WHAT IT DOES: A frame task: draws the last words.
 */
void SceneFlightDrawStanding(void)
{
    enum { X = 0x3C, Y = 0x90 };

    for (unsigned i = 0; i < LAST_WORDS_PARTS; i++) {
        ScenePart part = last_words_parts[i];

        part.tile += FLIGHT_LAST_WORDS_TILE - LAST_WORDS_FIRST_TILE;
        SceneDrawPart(&part, X, Y);
    }
}

static void draw_star(float x, float y)
{
    enum { TAIL = 0x0C };

    for (unsigned i = 0; i < FALLING_STAR_PARTS; i++) {
        ScenePart part = falling_star[i];

        part.tile += FLIGHT_LAST_WORDS_TILE - LAST_WORDS_FIRST_TILE;
        SceneDrawPart(&part, (int)lrintf(x) - TAIL, (int)lrintf(y));
    }
}

enum { THROUGH = 0x390 };               /* below the picture */

/* A corner's height goes on until it is through. */
static void sink(s16 *height, s16 step)
{
    if (*height < THROUGH) {
        *height += step;
    }
}

static float line_of(s16 height, int below)
{
    return FlightDown((float)height / 4.0f + (float)below);
}

/*
 * @routine 7E:9A0C SceneFlightOpenLight
 * WHAT IT DOES: A frame task: opens the light: the star runs in from the right, drawing a beam behind it, and then the
 * beam sinks out of the picture.
 * HOW: Two corners of the window are at the star and two at the right end of the picture. The upper right one is the
 * last to be through; then the window is closed, and the task ends itself.
 */
void SceneFlightOpenLight(void)
{
    enum { STAR_ACROSS = 2, STAR_DOWN = 4, SLOW = 1, FAST = 3, UPPER_LEFT = 8, LOWER_LEFT = 9 };
    float right = (float)picture_last_column(), left = FlightAcross(light.point_x);
    WindowCorner corners[4] = {
        { left, line_of(light.star, UPPER_LEFT) }, { left, line_of(light.left_lower, LOWER_LEFT) },
        { right, line_of(light.right_lower, 0) }, { right, line_of(light.right_upper, 0) }
    };

    WindowFourCorners(LIGHT_WINDOW, corners);
    if (light.point_x != 0) {
        draw_star(left, line_of(light.star, 0));
        light.point_x -= STAR_ACROSS;
        light.star += STAR_DOWN;
        light.left_lower = light.star;
    } else {
        sink(&light.star, SLOW);
        sink(&light.left_lower, FAST);
    }
    if (light.right_upper >= THROUGH) {
        picture_window_edges_off(LIGHT_WINDOW);
        picture.window[LIGHT_WINDOW] = (nshvc_window){ 1, 0 };
        SceneEndTask();
        return;
    }
    sink(&light.right_upper, SLOW);
    sink(&light.right_lower, FAST);
    light.dust_y -= 0.5f;
}

bool FlightIsOver(void)
{
    u16 at = scene_objects[VIEW_OBJECT].at;

    return flight.light_opens && scene_scripts[at].does == SCRIPT_GO_ON_NEXT_FRAME && scene_scripts[at].to == at;
}
