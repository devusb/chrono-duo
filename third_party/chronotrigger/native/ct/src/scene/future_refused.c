/*
 * future_refused.c: the scene in which the future refused to change: a planet before the dark, the lights that glimmer
 * on it and go out, the slow change of its colours, the words, and how a button leaves it.
 */
#include <string.h>

#include "data/scene_future_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"
#include "sound/sound.h"
#include "system/system.h"
#include "system/window_shapes.h"

enum { LIGHTS = 24, STAGES = 10, FRAMES_A_STAGE = 4, LIGHT_TILE = 0x80, FRAMES_TO_RESTART = 0x80 };

bool future_is_dark;

typedef struct Light {
    u8 x, y;
    u8 wait;
    u8 stage, frames_left;              /* of its ten pictures; and of the one that shows */
} Light;
static Light lights[LIGHTS];

static s16 frames_until_restart;

/*
 * @routine 7E:65AE SceneLightPlace
 * WHAT IT DOES: Gives one light a new place by chance, and a wait of 1 to 64 frames before it glimmers. In the dark
 * none is seen again.
 */
static void place_light(Light *light)
{
    enum { OUT_OF_SIGHT = 0xE0 };

    light->x = (u8)((SystemRandom() & 0x7F) + 0x40);
    light->y = OUT_OF_SIGHT;
    if (!future_is_dark) {
        light->y = (u8)((SystemRandom() & 0x7F) + 0x30);
    }
    light->wait = (u8)((SystemRandom() & 0x3F) + 1);
    light->stage = STAGES;
    light->frames_left = FRAMES_A_STAGE;
}

/*
 * @routine 7E:6248 SceneFutureSetUp
 * @routine 7E:6598 SceneLightsStart
 * @routine 7E:66B0 SceneSendWidenedTiles
 * WHAT IT DOES: Sets up the scene of the lost future: pictures, map, colours, the object's script, the lights and the
 * screen.
 * HOW: Two scene numbers have it, each with a script of its own.
 */
void SceneFutureSetUp(void)
{
    enum { COLOURS_FIRST = 16, LETTER_COLOURS_FIRST = 224 };

    tiles_write(&scene_sprite_tiles, 0, scene_letter_pictures, LETTER_PICTURES);
    tiles_write(&scene_sprite_tiles, LIGHT_TILE, future_light_tiles, future_light_tile_count);
    tiles_write(&scene_fine_tiles, 0, future_tiles, future_tile_count);
    SceneMapPut(&scene_maps[LAYER_1], 0, 0, FUTURE_MAP_CELLS, FUTURE_MAP_CELLS, future_map);
    memcpy(&screen_colours[COLOURS_FIRST], future_colours, FUTURE_COLOURS * sizeof *future_colours);
    SceneSetLetterColors();
    memcpy(&screen_colours[LETTER_COLOURS_FIRST], future_letter_colours,
           FUTURE_LETTER_COLOURS * sizeof *future_letter_colours);
    SceneCopyColours();

    future_is_dark = false;
    frames_until_restart = FRAMES_TO_RESTART;
    SceneScriptStart(VIEW_OBJECT,
                     (scene_number & SCENE_MASK) == SCENE_FUTURE_OTHER ? SCRIPT_FUTURE_OTHER : SCRIPT_FUTURE);
    SceneScriptRun(VIEW_OBJECT);
    for (unsigned i = 0; i < LIGHTS; i++) {
        place_light(&lights[i]);
    }

    picture.mode = 3;
    SceneLayerShows(LAYER_1, &scene_fine_tiles);
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.layer[LAYER_1].scroll_x = -0x48;
    picture.layer[LAYER_1].scroll_y = -0x34;
    picture.main = SHOW_1;
    picture.sub = SHOW_SPRITES;
    picture.math_with_sub = true;
    picture.math_layers = SHOW_1;
    picture.wide = true;
    picture.tall = true;
}

/*
 * @routine 7E:63D5 SceneFutureWaitForButton
 * @routine 7E:63F4 SceneFutureNothing
 * WHAT IT DOES: A frame task: any button ends the scene of the lost future.
 * HOW: The music fades, the picture's fade starts as a task of its own, and this task becomes the one that counts down
 * to the game's restart.
 */
void SceneFutureWaitForButton(void)
{
    if (scene_buttons != 0) {
        SoundSendDirect(SOUND_SONG_VOLUME, 0x40, 0, 0);
        SceneAddFrameTask(RUN_FADE_OUT);
        SceneReplaceTask(RUN_FUTURE_RESTART);
    }
}

/*
 * @routine 7E:63F5 SceneFutureRestart
 * WHAT IT DOES: A frame task: counts down while the scene of the lost future fades, and then starts the game over.
 */
void SceneFutureRestart(void)
{
    if (--frames_until_restart == 0) {
        system_restart();
        SceneEndTask();
    }
}

/*
 * @routine 7E:6406 SceneFutureColoursStart
 * WHAT IT DOES: Starts the slow change of the planet's colours toward others, and sets how fast fades go.
 */
static void change_colours(ColourGoal goal)
{
    SceneColoursChange(goal);
    scene_fade_frames = scene_fade_left = 8;
}

/*
 * @routine 7E:63FE SceneFutureColoursOne
 * WHAT IT DOES: Called by the object's script: the planet begins to burn out.
 */
void SceneFutureColoursOne(void)
{
    change_colours(GOAL_FUTURE_BURNT);
}

/*
 * @routine 7E:6403 SceneFutureColoursTwo
 * WHAT IT DOES: Called by the object's script: the planet begins to change to its first other set of colours.
 */
void SceneFutureColoursTwo(void)
{
    change_colours(GOAL_FUTURE_DARK);
}

/*
 * @routine 7E:6422 SceneFutureColoursSlowly
 * WHAT IT DOES: Called by the object's script: on to the first set of colours, at half the speed.
 */
void SceneFutureColoursSlowly(void)
{
    SceneColoursChangeSlowly(GOAL_FUTURE_DARK);
}

/*
 * @routine 7E:64BF SceneFutureDrawText
 * WHAT IT DOES: A frame task: draws the words that say the future refused to change.
 */
void SceneFutureDrawText(void)
{
    enum { TEXT_PALETTE = 7 };
    u8 column = 0, line = 0;

    (void)SceneTextDraw(future_text, &column, &line, 0, TEXT_PALETTE);
}

/* A frame of a light that glimmers; false when it has gone out. */
static bool light_goes_on(Light *light)
{
    if (--light->frames_left == 0) {
        light->frames_left = FRAMES_A_STAGE;
        light->stage--;
    }
    return light->stage != 0;
}

/*
 * @routine 7E:65DD SceneLightsGlimmer
 * WHAT IT DOES: A frame task: lets the scene's lights glimmer and draws them.
 * HOW: A light waits, then goes through ten pictures of four frames each, and then starts at another place.
 */
void SceneLightsGlimmer(void)
{
    for (unsigned i = 0; i < LIGHTS; i++) {
        Light *light = &lights[i];

        if (light->wait != 0) {
            light->wait--;
        } else if (light_goes_on(light)) {
            ScenePart part = *future_light;

            part.tile = (u16)(LIGHT_TILE + STAGES - light->stage);
            SceneDrawPart(&part, light->x, light->y);
        } else {
            place_light(light);
        }
    }
}
