/*
 * race_load.c: the bike race's start, and what is of the race that is only watched: its wipe and its end.
 *
 * The road goes on for 32768 dots. The original had a square of 512 dots of it, which was there again and again, up to
 * the horizon. Here the land is 4096 dots wide and as deep (tools/convert/scene_planes.py), and the road is in it once.
 *
 * On that land the same heap of rubble lies again and again, in rows. A window larger than the console's screen shows
 * many of them at once, and has a land of its own, in which nothing is there twice (tools/convert/scene_race_land.py).
 *
 * Sky, mountains and city come round again after a few hundred dots, which a wide window would show. It has a horizon
 * of its own, 2048 dots long, that is put together from the same art (tools/convert/scene_race.py).
 */
#include <string.h>

#include "data/scene_race_tables.h"
#include "scene/race.h"
#include "scene/scene_routines.h"
#include "scene/scene_video.h"
#include "sound/sound.h"
#include "system/window_shapes.h"

enum {
    WIPE_WINDOW = 0,
    LINE_FIRST_ROW = 22, LINE_ROWS = 19,        /* cells of the land's first column: the white line */
    SPRITE_TILES_FIRST = 0x100
};

RaceState race;

static TileMap land_map = MAP(RACE_LAND_CELLS, RACE_LAND_CELLS);
static TileSet wide_city_tiles = TILES(256, RACE_CITY_BLOCKS * RACE_CITY_WIDE * RACE_CITY_HIGH);
static TileSet wide_sky_tiles = TILES(256, 2048);
static TileSet wide_mountain_tiles = TILES(4, 1024);
static TileMap wide_sky_map = MAP(SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT);
static TileMap wide_mountain_map = MAP(SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT);
static TileMap wide_land_map = MAP(RACE_LAND_CELLS, RACE_LAND_CELLS);
static TileSet wide_land_tiles = TILES(256, 2048);
static bool land_is_laid;
static u16 watched_count;               /* $0397: the two scripts take turns */

static void lay_land(void)
{
    if (land_is_laid) {
        return;
    }
    for (u32 row = 0; row < RACE_LAND_CELLS; row++) {
        for (u32 column = 0; column < RACE_LAND_CELLS; column++) {
            map_put(&land_map, column, row, (Cell){ .tile = race_land[row * RACE_LAND_CELLS + column] });
            map_put(&wide_land_map, column, row, (Cell){ .tile = race_wide_land[row * RACE_LAND_CELLS + column] });
        }
    }
    tiles_write(&wide_land_tiles, 0, race_wide_land_tiles, race_wide_land_tile_count);
    land_is_laid = true;
}

static void lay_wide_horizon(void)
{
    tiles_write(&wide_city_tiles, 0, race_wide_city_tiles, wide_city_tiles.count);
    tiles_write(&wide_sky_tiles, 0, race_wide_sky_tiles, race_wide_sky_tile_count);
    tiles_write(&wide_mountain_tiles, 0, race_wide_mountain_tiles, race_wide_mountain_tile_count);
    SceneMapPut(&wide_sky_map, 0, 0, RACE_HORIZON_CELLS, RACE_SKY_ROWS, race_wide_sky);
    SceneMapPut(&wide_mountain_map, 0, 0, RACE_HORIZON_CELLS, RACE_MOUNTAIN_ROWS, race_wide_mountains);
}

TileSet *RaceShowHorizon(void)
{
    bool wide = picture.wide && view.margin > 0;

    picture.layer[LAYER_2].tiles = wide ? &wide_sky_tiles : &scene_tiles;
    picture.layer[LAYER_2].map = wide ? &wide_sky_map : &scene_maps[LAYER_2];
    picture.layer[LAYER_3].tiles = wide ? &wide_mountain_tiles : &scene_over_tiles;
    picture.layer[LAYER_3].map = wide ? &wide_mountain_map : &scene_maps[LAYER_3];
    return wide ? &wide_city_tiles : &scene_fine_tiles;
}

/*
 * @routine 7E:3D8C SceneRaceLoadPictures
 * WHAT IT DOES: Puts the race's art in place: the land, the layers on the horizon, the bikes and the gauges.
 */
static void lay_art(void)
{
    memcpy(screen_colours, race_colours, sizeof screen_colours);
    SceneCopyColours();
    tiles_write(&scene_plane_tiles, 0, race_land_tiles, RACE_LAND_TILES);
    lay_land();
    tiles_write(&scene_tiles, 0, race_sky_tiles, race_sky_tile_count);
    tiles_write(&scene_tiles, RACE_BIKE_TILES_FIRST, race_bike_tiles, race_bike_tile_count);
    tiles_write(&scene_over_tiles, 0, race_mountain_tiles, race_mountain_tile_count);
    tiles_write(&scene_fine_tiles, 0, race_city_tiles, RACE_CITY_BLOCKS * RACE_CITY_WIDE * RACE_CITY_HIGH);
    tiles_write(&scene_sprite_tiles, SPRITE_TILES_FIRST, race_sprite_tiles, race_sprite_tile_count);
    SceneMapPut(&scene_maps[LAYER_2], 0, 0, RACE_HORIZON_CELLS, RACE_SKY_ROWS, race_sky);
    SceneMapPut(&scene_maps[LAYER_3], 0, 0, RACE_HORIZON_CELLS, RACE_MOUNTAIN_ROWS, race_mountains);
    lay_wide_horizon();
}

/* The white line in the land's first column, where the course begins and where it ends. */
static void lay_line(bool there)
{
    race.line_lies = there;
    for (u32 row = LINE_FIRST_ROW; row < LINE_FIRST_ROW + LINE_ROWS; row++) {
        u32 at = row * RACE_LAND_CELLS;

        map_put(&land_map, 0, row, (Cell){ .tile = there ? RACE_START_TILE : race_land[at] });
        map_put(&wide_land_map, 0, row, (Cell){ .tile = there ? RACE_START_TILE : race_wide_land[at] });
    }
}

/*
 * @routine 7E:4643 SceneRaceStripBlank
 * WHAT IT DOES: A blank task that ends itself: lays the white line across the road.
 */
void SceneRaceStripBlank(void)
{
    lay_line(true);
    SceneEndTask();
}

/*
 * @routine 7E:464D SceneRaceStripRestore
 * @routine 7E:4655 SceneRaceSendStrip
 * WHAT IT DOES: A blank task that ends itself: takes the white line away again.
 */
void SceneRaceStripRestore(void)
{
    lay_line(false);
    SceneEndTask();
}

/*
 * @routine 7E:45D6 SceneRaceSetUp
 * WHAT IT DOES: Gives the race its first values: speeds, places across the road, boosts.
 */
static void set_up(void)
{
    enum { BOOSTS = 3, BOOST_WAIT = 0x80, NOT_TOUCHING = 0x20, WAY_LESS = 24 };

    race = (RaceState){
        .watched = (scene_number & SCENE_SHORT) != 0, .other_form = (scene_number & SCENE_MASK) == SCENE_RACE_OTHER,
        .player = { .side = 0x6000, .limit_ahead = 0x4000, .limit_behind = 0x4000 },
        .rival = { .side = 0x2000, .limit_ahead = 0x3000, .limit_behind = 0x5000 },
        .apart_before = NOT_TOUCHING, .boost_held = true, .way_less = WAY_LESS
    };
    if (!race.other_form) {
        race.boost_wait = BOOST_WAIT;
        race.boosts = BOOSTS;
    }
}

/*
 * @routine 7E:3B48 SceneRaceLoad
 * WHAT IT DOES: Sets up the bike race, the one that is ridden and the one that is only watched.
 * HOW: The watched one opens and closes with a wipe, and has two scripts that take turns.
 */
void SceneRaceLoad(void)
{
    enum { RACE_MUSIC = 0x2C, FADE_FRAMES = 8, CUT = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES };

    if (!(scene_number & SCENE_KEEPS_MUSIC)) {
        SceneStartMusic(RACE_MUSIC);
    }
    set_up();
    lay_art();
    lay_line(false);
    scene_fade_frames = scene_fade_left = FADE_FRAMES;

    picture.mode = 1;
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.ground.layer = LAYER_1;
    picture.ground.outside = GROUND_REPEATS;
    SceneLayerShows(LAYER_2, &scene_tiles);
    SceneLayerShows(LAYER_3, &scene_over_tiles);
    picture.math_with_sub = true;
    picture.wide = true;
    picture.tall = true;
    picture.at_head = true;             /* the horizon stays where it is, and a tall window shows more of the land */

    if (race.watched) {
        scene_wipe_out = WIPE_UNCOVERS;
        WindowWipeStart(WIPE_RESTS);
        WindowWipeDraw(WIPE_WINDOW);
        for (unsigned i = LAYER_1; i <= LAYER_SPRITES; i++) {
            picture.window_use[i] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
        }
        picture.window_main = CUT;
        picture.window_sub = SHOW_3;
        watched_count++;
        SceneScriptStart(VIEW_OBJECT, watched_count & 1 ? SCRIPT_RACE_WATCHED_TWO : SCRIPT_RACE_WATCHED_ONE);
        SceneScriptStart(MOVING_OBJECT, SCRIPT_RACE_WATCHED_ROAD);
    } else {
        SceneScriptStart(VIEW_OBJECT, SCRIPT_RACE_VIEW);
        SceneScriptStart(MOVING_OBJECT, SCRIPT_RACE_START);
    }
    SceneScriptRun(VIEW_OBJECT);
}

RaceLand RaceLandForWindow(void)
{
    if (view.margin > 0 || view.margin_rows > 0) {
        return (RaceLand){ &wide_land_tiles, &wide_land_map };
    }
    return (RaceLand){ &scene_plane_tiles, &land_map };
}

/*
 * @routine 7E:3F59 SceneRacePickScript
 * WHAT IT DOES: Called by the script: lets chance choose between two ways for it to go on.
 */
void SceneRacePickScript(void)
{
    SceneScriptStart(VIEW_OBJECT, SystemRandom() & 2 ? SCRIPT_RACE_OPENING_TWO : SCRIPT_RACE_OPENING_ONE);
}

/* ---- the race that is only watched ---- */

/*
 * @routine 7E:3D72 SceneRaceWipe
 * WHAT IT DOES: A frame task: moves the wipe that opens and closes the watched race on by a step.
 */
void SceneRaceWipe(void)
{
    if (WindowWipeStep()) {
        WindowWipeDraw(WIPE_WINDOW);
    }
}

/*
 * @routine 7E:424D SceneRaceStopWatching
 * WHAT IT DOES: A frame task: any button ends the race that is only watched.
 * HOW: Starts the closing wipe with a sound, and gives its place to the task that ends the scene 32 frames later.
 */
void SceneRaceStopWatching(void)
{
    enum { WIPE_SOUND = 0xBA, FRAMES = 32 };

    if (scene_buttons == 0 || WindowWipeGoing() != WIPE_RESTS) {
        return;
    }
    WindowWipeStart((WipeWay)scene_wipe_out);
    SceneSound(SOUND_EFFECT, WIPE_SOUND, SOUND_MIDDLE, 0);
    race.frames_left = FRAMES;
    SceneReplaceTask(RUN_RACE_COUNT_DOWN);
}

/*
 * @routine 7E:4283 SceneRaceCountDown
 * WHAT IT DOES: A frame task: ends the scene when the frames given have gone by.
 */
void SceneRaceCountDown(void)
{
    if (--race.frames_left == 0) {
        scene_over = true;
    }
}
