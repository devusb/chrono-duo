/*
 * flight_view.c: what the ending flight flies over: the island and the land, seen in depth or from right above, the
 * moon that sinks behind the clouds, and the planet.
 *
 * The land was a square of 512 dots, which came round again and again up to the horizon. The one that is shown has been
 * made larger from the same tiles (tools/convert/scene_planes.py).
 */
#include <math.h>

#include "data/scene_flight_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"

enum { BOX_WINDOW = 0, HALF_SCREEN = 0x80 };

static TileMap land_map = MAP(FLIGHT_DAY_CELLS, FLIGHT_DAY_CELLS);
static bool land_is_laid;

static void lay_land(void)
{
    for (u32 row = 0; row < FLIGHT_DAY_CELLS; row++) {
        for (u32 column = 0; column < FLIGHT_DAY_CELLS; column++) {
            map_put(&land_map, column, row, (Cell){ .tile = flight_day_map[row * FLIGHT_DAY_CELLS + column] });
        }
    }
    land_is_laid = true;
}

/* ---- places ---- */

float FlightAcross(float x)
{
    float middle = SCREEN_WIDTH / 2.0f;

    return middle + (x - middle) * (float)(picture_last_column() + 1 - picture_first_column()) / SCREEN_WIDTH;
}

float FlightDown(float y)
{
    float first = (float)picture_first_line(), end = (float)(picture_last_line() + 1);

    return first + y * (end - first) / SCREEN_LINES;
}

/* ---- the picture's lines and its window ---- */

void FlightViewOff(void)
{
    picture_ground_off();
    picture_lines_off_all();
    picture_window_edges_off(BOX_WINDOW);
    picture.at_head = false;
    picture.figures = NULL;
    picture.figure_count = 0;
    picture.window_main = 0;
    picture.window_sub = 0;
    flight.box_shows = false;
    flight.flyer_shows = false;
}

/* Sprites are drawn over everything in the sky and in the box round the ready picture. Everywhere else they are light
   that is added to the ground. */
static void show_box(int sky_end)
{
    WindowRow *rows = picture_window_rows(BOX_WINDOW);
    const FlightBox *box = &flight.box;
    WindowEdge inside = { floorf(box->x), ceilf(box->x + box->wide) };
    int first = (int)floorf(box->y), end = (int)ceilf(box->y + box->high);

    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        WindowEdge edge = { 0.0f, 0.0f };

        if (line < sky_end) {
            edge = (WindowEdge){ PICTURE_LEFT, PICTURE_RIGHT };
        } else if (flight.box_shows && line >= first && line < end) {
            edge = inside;
        }
        rows[line] = (WindowRow){ edge, edge };
    }
    flight.box_shows = false;
}

/* The land far away lies in the dark: a grey that is taken from it, less with each line. */
static void show_fog(int horizon)
{
    enum { FOG_LINES = 30, DARKEST = 14, FOG = SHOW_1 | SHOW_SPRITES };
    s32 *fixed, *subtract, *layers;

    if (!(flight.lines & FLIGHT_FOG) || flight.large) {
        picture_lines_off(NSHVC_LINE_FIXED);
        picture_lines_off(NSHVC_LINE_SUBTRACT);
        picture_lines_off(NSHVC_LINE_BLEND_LAYERS);
        return;
    }
    fixed = picture_lines_tall(NSHVC_LINE_FIXED);
    subtract = picture_lines_tall(NSHVC_LINE_SUBTRACT);
    layers = picture_lines_tall(NSHVC_LINE_BLEND_LAYERS);
    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        int into = line - horizon;
        bool fog = into >= 0 && into < FOG_LINES;
        int grey = fog ? DARKEST - into / 2 : 0;

        fixed[line] = grey | grey << 5 | grey << 10;
        subtract[line] = fog;
        layers[line] = fog ? FOG : SHOW_1;
    }
}

/* ---- the island and the land ---- */

/*
 * @routine 7E:9ABD SceneFlightRefreshView
 * @routine 7E:9AF3 SceneFlightPlaceView
 * @routine 7E:9B46 SceneFlightScales
 * @routine 7E:9080 SceneFlightSetHorizon
 * WHAT IT DOES: The ground in depth, from the horizon down.
 * HOW: The view goes round the place it looks from, as far away as the moving object's script says; it turns about the
 * middle of the screen's foot. In a tall window there is more ground below, and the horizon stays at the head.
 */
static void show_in_depth(TileMap *map)
{
    float angle = scene_view.angle, reach = scene_moving.flyer.reach;
    SceneEye eye = {
        .scroll_x = scene_view.scroll_x + reach * SceneSineFine(angle),
        .scroll_y = scene_view.scroll_y + reach * SceneCosineFine(angle)
    };
    SceneGround ground = {
        .angle = angle, .length = (float)(scene_view.size & 0xFF),
        .nearness = (float)(scene_view.nearness + 1), .step = 1.0f
    };

    eye.centre_x = eye.scroll_x + HALF_SCREEN;
    eye.centre_y = eye.scroll_y + SCREEN_LINES;
    picture.at_head = true;
    ground.first = scene_view.horizon;
    ground.end = (s16)(picture_last_line() + 1);
    SceneGroundDeep(&scene_plane_tiles, map, &eye, &ground);
    if (map == &land_map) {
        FlightLampsShow(&eye, &ground);
    }
}

/*
 * @routine 7E:9DBC SceneFlightShowView
 * WHAT IT DOES: A blank task: shows the ground as it is seen now, and the flyer that has been drawn before it.
 * HOW: Where the flyer is seen from above the ground is seen so too, and turns about the middle of the screen.
 */
void SceneFlightShowView(void)
{
    TileMap *map = &scene_plane_map;

    if (flight.plane == PLANE_DAY) {
        if (!land_is_laid) {
            lay_land();
        }
        map = &land_map;
    }
    picture.ground.outside = flight.plane == PLANE_DAY ? GROUND_REPEATS : GROUND_TILE_0;
    picture.ground.layer = LAYER_1;
    picture.figure_count = flight.flyer_shows ? 1 : 0;
    flight.flyer_shows = false;
    if (flight.large) {
        SceneEye eye = {
            .scroll_x = scene_view.scroll_x, .scroll_y = scene_view.scroll_y,
            .centre_x = scene_view.scroll_x + HALF_SCREEN, .centre_y = scene_view.scroll_y + HALF_SCREEN
        };

        picture.at_head = false;
        SceneGroundTurned(&scene_plane_tiles, map, &eye, scene_view.angle, (u16)scene_view.size);
    } else {
        show_in_depth(map);
    }
    show_box(flight.large ? LINES_FIRST : scene_view.horizon);
    show_fog(scene_view.horizon);
}

/*
 * @routine 7E:90C1 SceneFlightFlyOn
 * WHAT IT DOES: A frame task: moves the ground on under the flight by the flyer's speed.
 */
void SceneFlightFlyOn(void)
{
    enum { ROUND = FLIGHT_DAY_CELLS * 8 };

    scene_view.scroll_y = (s16)((scene_view.scroll_y + scene_moving.flyer.radius) & (ROUND - 1));
}

/* ---- the moon and the planet ---- */

/*
 * @routine 7E:9E2B SceneFlightShowGround
 * WHAT IT DOES: A blank task: shows the moon or the planet, near or far.
 */
void SceneFlightShowGround(void)
{
    const SceneEye eye = { scene_view.centre_x, scene_view.centre_y, scene_view.scroll_x, scene_view.scroll_y };
    bool planet = flight.plane == PLANE_PLANET;
    int first = picture_first_line(), end = picture_last_line() + 1;
    GroundEdge *edges = picture_ground(planet ? &scene_fine_tiles : &scene_plane_tiles,
                                       planet ? &scene_maps[LAYER_1] : &scene_plane_map, first, end);

    picture.ground.outside = GROUND_ENDS;
    for (int row = first; row <= end; row++) {
        edges[row] = SceneGroundEdgeStraight(&eye, row, (float)(u16)scene_view.size / 256.0f);
    }
    if (!planet) {
        show_box(LINES_FIRST);
    }
}

/*
 * @routine 7E:9E19 SceneFlightShowGroundAndSky
 * @routine 7E:8B52 SceneFlightShowHorizon
 * WHAT IT DOES: A blank task: the moon above the clouds, which come up with the way the flight looks up or down.
 * HOW: The view's angle is the line that the clouds begin on. In a tall window they begin lower by the rows below the
 * screen, so that they reach its foot as they did, and the moon with them.
 */
void SceneFlightShowGroundAndSky(void)
{
    enum { MOON_X = -176, MOON_Y = 0x80, CLOUDS_DOWN = 0x31, FAR_CLOUDS_UP = 0x20 };
    int lowered = picture_rows_below(), angle = scene_view.angle;
    int line = (angle < SCREEN_LINES ? angle : SCREEN_LINES) + lowered, first = picture_first_line();
    const SceneEye eye = { scene_view.centre_x, scene_view.centre_y, MOON_X, (float)(MOON_Y - angle - lowered) };
    GroundEdge *edges;

    picture.ground.outside = GROUND_ENDS;
    edges = picture_ground(&scene_plane_tiles, &scene_plane_map, first, line);
    for (int row = first; row <= line; row++) {
        edges[row] = SceneGroundEdgeStraight(&eye, row, (float)(u16)scene_view.size / 256.0f);
    }
    picture.layer[LAYER_1].scroll_x = scene_view.scroll_x;
    picture.layer[LAYER_1].scroll_y = (s16)-(angle + lowered + CLOUDS_DOWN);
    picture.layer[LAYER_2].scroll_x = scene_view.backdrop;
    picture.layer[LAYER_2].scroll_y = (s16)(picture.layer[LAYER_1].scroll_y + FAR_CLOUDS_UP);
    for (int row = first; row <= picture_last_line(); row++) {
        picture_line_set_tall(LINE_SET_MAIN, row, row < line ? SHOW_1 | SHOW_SPRITES : SHOW_1 | SHOW_2 | SHOW_SPRITES);
    }
}

/* ---- colours ---- */

/*
 * @routine 7E:9702 SceneFlightTakeColors
 * WHAT IT DOES: Called by the script: shows the first set of the land's colours at once, without a fade.
 */
void SceneFlightTakeColors(void)
{
    for (unsigned i = 0; i < FLIGHT_DAY_COLOURS; i++) {
        shown_colours[i] = flight_day_colours[0][i];
    }
}

/*
 * @routine 7E:98F6 SceneFlightFadeToColorsOne
 * @routine 7E:9903 SceneFlightFadeToColors
 * WHAT IT DOES: Called by the script: lets the land go over into its first set of colours.
 */
void SceneFlightFadeToColorsOne(void)
{
    SceneColoursChange(GOAL_LAND);
}

/*
 * @routine 7E:98FB SceneFlightFadeToColorsTwo
 * WHAT IT DOES: Called by the script: lets the land go over into its second set of colours.
 */
void SceneFlightFadeToColorsTwo(void)
{
    SceneColoursChange((ColourGoal)(GOAL_LAND + 1));
}

/*
 * @routine 7E:9900 SceneFlightFadeToColorsThree
 * WHAT IT DOES: Called by the script: lets the land go over into its third set of colours.
 */
void SceneFlightFadeToColorsThree(void)
{
    SceneColoursChange((ColourGoal)(GOAL_LAND + 2));
}

static void swap(u16 *one, u16 *other)
{
    u16 kept = *one;

    *one = *other;
    *other = kept;
}

/*
 * @routine 7E:9D48 SceneFlightGlitter
 * WHAT IT DOES: A frame task: lets the ground glitter: every eighth frame four pairs of colours change places, those
 * that are shown and those that a fade leads to.
 */
void SceneFlightGlitter(void)
{
    enum { FRAMES = 8 };
    static const u8 pairs[][2] = { { 20, 21 }, { 17, 18 }, { 13, 45 }, { 14, 46 } };

    if (scene_frame % FRAMES != 0) {
        return;
    }
    for (unsigned i = 0; i < COUNT(pairs); i++) {
        swap(&shown_colours[pairs[i][0]], &shown_colours[pairs[i][1]]);
        swap(&screen_colours[pairs[i][0]], &screen_colours[pairs[i][1]]);
    }
}

/*
 * @routine 7E:9D45 SceneFlightTurnGlitter
 * WHAT IT DOES: A frame task: turns the view a step a frame, and lets the ground glitter.
 */
void SceneFlightTurnGlitter(void)
{
    scene_view.angle--;
    SceneFlightGlitter();
}
