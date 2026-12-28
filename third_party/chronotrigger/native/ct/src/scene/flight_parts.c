/*
 * flight_parts.c: the later parts of the ending flight, each with art, layers and tasks of its own: the moon, the moon
 * over the clouds, the stars, the planet that comes nearer, and the staff roll before it. The scripts call them while
 * the light is off.
 */
#include <string.h>

#include "data/scene_flight_tables.h"
#include "data/scene_future_tables.h"
#include "data/scene_staff_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"

/* A band of clouds across the whole map: what was drawn comes round in itself. The first tile is where its art lies. */
static void lay_clouds(unsigned layer, const Cell *cells, u32 columns, u32 rows, u32 first)
{
    map_fill(&scene_maps[layer], 0, 0, SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT, (Cell){ 0 });
    for (u32 row = 0; row < rows; row++) {
        for (u32 column = 0; column < SCENE_MAP_WIDTH; column++) {
            Cell cell = cells[row * columns + column % columns];

            cell.tile = (u16)(cell.tile + first);
            map_put(&scene_maps[layer], column, row, cell);
        }
    }
    SceneLayerShows(layer, &scene_tiles);
}

/* A screen of clouds is drawn; a wide window has four that are put together from it (tools/convert/scene_flight.py). */
static void lay_both_clouds(void)
{
    tiles_write(&scene_tiles, 0, cloud_tiles, cloud_tile_count);
    if (view.margin == 0) {
        lay_clouds(LAYER_1, cloud_map, CLOUD_COLUMNS, CLOUD_ROWS, 0);
        lay_clouds(LAYER_2, cloud_far_map, CLOUD_COLUMNS, CLOUD_FAR_ROWS, 0);
        return;
    }
    tiles_write(&scene_tiles, cloud_tile_count, cloud_wide_tiles, cloud_wide_tile_count);
    tiles_write(&scene_tiles, cloud_tile_count + cloud_wide_tile_count, cloud_wide_far_tiles,
                cloud_wide_far_tile_count);
    lay_clouds(LAYER_1, cloud_wide_map, CLOUD_WIDE_COLUMNS, CLOUD_ROWS, cloud_tile_count);
    lay_clouds(LAYER_2, cloud_wide_far_map, CLOUD_WIDE_COLUMNS, CLOUD_FAR_ROWS,
               cloud_tile_count + cloud_wide_tile_count);
}

/*
 * @routine 7E:8A01 SceneFlightPartGround
 * WHAT IT DOES: Called by the script: the part with the moon.
 */
void SceneFlightPartGround(void)
{
    SceneNoTasks();
    FlightViewOff();
    flight.plane = PLANE_MOON;
    flight.large = false;
    tiles_clear(&scene_plane_tiles, 0, scene_plane_tiles.count);
    tiles_write(&scene_plane_tiles, 0, moon_tiles, moon_tile_count);
    map_fill(&scene_plane_map, 0, 0, SCENE_PLANE_CELLS, SCENE_PLANE_CELLS, (Cell){ 0 });
    for (u32 row = 0; row < MOON_CELLS; row++) {
        for (u32 column = 0; column < MOON_CELLS; column++) {
            map_put(&scene_plane_map, column, row, (Cell){ .tile = moon_map[row * MOON_CELLS + column] });
        }
    }
    lay_both_clouds();
    memcpy(screen_colours, cloud_colours, CLOUD_COLOURS * sizeof *cloud_colours);
    SceneCopyColours();
    SceneSendColours();

    ScenePlaneShows(GROUND_ENDS);
    flight.lines |= FLIGHT_BOX;
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.sub = SHOW_SPRITES;
    picture.window_main = SHOW_SPRITES;
    picture.math_with_sub = true;
    picture.math_layers = SHOW_1 | SHOW_BACKDROP;
}

/*
 * @routine 7E:8AF5 SceneFlightPartHorizon
 * WHAT IT DOES: Called by the script: the part in which the moon sinks behind the clouds. The art is that of the part
 * before.
 */
void SceneFlightPartHorizon(void)
{
    SceneNoTasks();
    FlightViewOff();
    picture.mode = 1;
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.sub = 0;
    picture.math_layers = 0;
}

/*
 * @routine 7E:8BAF SceneFlightPartStars
 * WHAT IT DOES: Called by the script: the part among the stars.
 */
void SceneFlightPartStars(void)
{
    enum { STAR_TILE = 0x60, STAR_COLOURS_FIRST = 144 };

    SceneNoTasks();
    FlightViewOff();
    SceneStarsScatter();
    tiles_write(&scene_sprite_tiles, STAR_TILE, star_tiles, STAR_TILES);
    memcpy(&screen_colours[STAR_COLOURS_FIRST], star_colours, 16 * sizeof *star_colours);
    SceneCopyColours();
}

/*
 * @routine 7E:8CB2 SceneSetTextColors
 * WHAT IT DOES: Sets the first four colours for the letters of the staff roll: black and three from light to dark.
 */
static void set_text_colours(void)
{
    static const u16 colours[] = { 0x0000, 0x77BD, 0x4631, 0x1CE7 };

    memcpy(screen_colours, colours, sizeof colours);
}

/*
 * @routine 7E:8C14 SceneFlightPartTurning
 * WHAT IT DOES: Called by the script: the part in which the planet comes nearer.
 */
void SceneFlightPartTurning(void)
{
    enum { PLANET_COLOURS_FIRST = 16 };

    SceneNoTasks();
    FlightViewOff();
    flight.plane = PLANE_PLANET;
    tiles_write(&scene_fine_tiles, 0, future_tiles, future_tile_count);
    map_fill(&scene_maps[LAYER_1], 0, 0, SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT, (Cell){ 0 });
    SceneMapPut(&scene_maps[LAYER_1], 0, 0, FUTURE_MAP_CELLS, FUTURE_MAP_CELLS, future_map);
    memcpy(&screen_colours[PLANET_COLOURS_FIRST], future_colours, FUTURE_COLOURS * sizeof *future_colours);
    set_text_colours();
    SceneCopyColours();
    SceneSendColours();

    ScenePlaneShows(GROUND_ENDS);
    picture.main = SHOW_1;
    picture.sub = SHOW_SPRITES;
    picture.math_with_sub = true;
}

/*
 * @routine 7E:8CD0 SceneFlightPartRoll
 * WHAT IT DOES: Called by the script: gets the staff roll ready. The scene that has none goes to its last fade instead.
 */
void SceneFlightPartRoll(void)
{
    SceneFrameTasks(NULL, 0);
    if (flight.scene == SCENE_FLIGHT_THIRD) {
        SceneScriptStart(VIEW_OBJECT, SCRIPT_FLIGHT_LAST);
    }
}

/*
 * @routine 7E:8D56 SceneRollStartInFlight
 * WHAT IT DOES: A blank task for once: the full staff roll begins, on the second layer, before the planet.
 */
void SceneRollStartInFlight(void)
{
    RollBegin(true);
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.sub = 0;
    SceneEndTask();
}
