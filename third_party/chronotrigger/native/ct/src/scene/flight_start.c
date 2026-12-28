/*
 * flight_start.c: how the ending flight begins: its art, its colours and its scripts, for each of the four scenes that
 * have it, and the change to the land by day.
 *
 *   SCENE_FLIGHT          the island by night with fireworks, balloons, the moon over the clouds
 *   SCENE_FLIGHT_READY    the flyer comes round over the island, and goes on over the land
 *   SCENE_FLIGHT_SECOND   the flyer over the land, from morning on; then the stars, the planet, the staff
 *                         roll, the light
 *   SCENE_FLIGHT_THIRD    the same without the roll
 */
#include <string.h>

#include "data/scene_flight_tables.h"
#include "data/scene_future_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"

enum { SPRITE_COLOURS_FIRST = 128, MORE_COLOURS_FIRST = 192, BLACK_AT_FIRST = 120 };

FlightState flight;

/* The island lies in the middle of a sea that has no end. */
static void lay_night(void)
{
    tiles_write(&scene_plane_tiles, 0, flight_land_tiles, FLIGHT_LAND_TILES);
    for (u32 row = 0; row < FLIGHT_NIGHT_ROWS; row++) {
        for (u32 column = 0; column < FLIGHT_NIGHT_CELLS; column++) {
            Cell cell = { .tile = flight_night_map[row * FLIGHT_NIGHT_CELLS + column] };

            map_put(&scene_plane_map, column, row, cell);
        }
    }
}

static void lay_ready_pictures(void)
{
    enum { APART = 256 };

    for (unsigned i = 0; i < READY_PICTURES; i++) {
        tiles_write(&scene_sprite_tiles, FLIGHT_READY_TILE + APART * i, &ready_tiles[ready_tile_starts[i]],
                    (u32)(ready_tile_starts[i + 1] - ready_tile_starts[i]));
    }
}

static void take_colours(void)
{
    memcpy(screen_colours, flight_night_colours, FLIGHT_NIGHT_COLOURS * sizeof *flight_night_colours);
    memcpy(&screen_colours[SPRITE_COLOURS_FIRST], flight_sprite_colours,
           FLIGHT_SPRITE_COLOURS * sizeof *flight_sprite_colours);
    SceneSetLetterColors();
    memcpy(&screen_colours[MORE_COLOURS_FIRST], flight_more_colours, FLIGHT_MORE_COLOURS * sizeof *flight_more_colours);
    SceneCopyColours();
    memset(shown_colours, 0, BLACK_AT_FIRST * sizeof *shown_colours);
}

/*
 * @routine 7E:8538 SceneFlightStart
 * @routine 7E:8752 SceneUploadMode7Map
 * WHAT IT DOES: Sets up the ending flight for the four scenes that use it: the ground, the fireworks, the letters, the
 * colours, and the scripts of the two objects.
 * HOW: The ground's colours are black at first. The original wrote the 0 for that with the wrong bank, and they all got
 * whatever byte was there.
 */
void SceneFlightStart(void)
{
    enum { PAUSE = 0x40, TIME = 0x140 };
    SceneScript view_script = SCRIPT_FLIGHT, moving_script = SCRIPT_FLIGHT_FLYER;

    flight = (FlightState){
        .scene = scene_number & SCENE_MASK, .plane = PLANE_NIGHT,
        .names_frames_left = 1, .names_pause = PAUSE, .names_time = TIME
    };
    if (flight.scene == SCENE_FLIGHT) {
        view_script = SCRIPT_FLIGHT_READY;
        moving_script = SCRIPT_FLIGHT_READY_FLYER;
    } else if (flight.scene == SCENE_FLIGHT_READY) {
        view_script = SCRIPT_FLIGHT_CIRCLE;
        moving_script = SCRIPT_FLIGHT_CIRCLE_FLYER;
    }
    lay_night();
    tiles_write(&scene_sprite_tiles, 0, firework_tiles, FIREWORK_TILES);
    tiles_write(&scene_sprite_tiles, FLIGHT_LETTERS_TILE, scene_letter_pictures, LETTER_PICTURES);
    lay_ready_pictures();
    take_colours();
    SceneNoColourFades();
    FlightFireworksStart();
    scene_no_restart = true;
    scene_fade_frames = scene_fade_left = 1;

    ScenePlaneShows(GROUND_TILE_0);
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.sub = SHOW_SPRITES;
    picture.math_with_sub = true;
    picture.math_layers = SHOW_1;
    picture.window_use[LAYER_SPRITES] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
    picture.window_main = SHOW_SPRITES;
    picture.wide = true;
    picture.tall = true;

    SceneScriptStart(VIEW_OBJECT, view_script);
    SceneScriptStart(MOVING_OBJECT, moving_script);
    SceneScriptRun(VIEW_OBJECT);
}

/*
 * @routine 7E:87CC SceneFlightLoadFlyer
 * @routine 7E:87DD SceneFlightUnpackFlyer
 * WHAT IT DOES: Called by the script: the flyer that is seen near and far, and its colours.
 */
void SceneFlightLoadFlyer(void)
{
    tiles_write(&scene_sprite_tiles, FLIGHT_FLYER_TILE, flyer_tiles, FLYER_TILES);
    memcpy(&screen_colours[SPRITE_COLOURS_FIRST], flyer_colours, FLYER_COLOURS * sizeof *flyer_colours);
    memcpy(&shown_colours[SPRITE_COLOURS_FIRST], flyer_colours, FLYER_COLOURS * sizeof *flyer_colours);
}

/*
 * @routine 7E:8790 SceneFlightLoadLandscape
 * WHAT IT DOES: Called by the script: the land by day under the flight, and the flyer.
 */
void SceneFlightLoadLandscape(void)
{
    SceneCopyColours();
    flight.plane = PLANE_DAY;
    SceneFlightLoadFlyer();
}
