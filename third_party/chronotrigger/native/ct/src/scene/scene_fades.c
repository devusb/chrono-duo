/* scene_fades.c: tasks that take the scene's light up or down, a step at a time, and then end themselves. */
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "sound/sound.h"

enum { FULL_LIGHT = 15 };

/* True once every few frames, when the light is to take its next step. */
static bool step_due(void)
{
    if (--scene_fade_left != 0) {
        return false;
    }
    scene_fade_left = scene_fade_frames;
    return true;
}

/* A step down; true at black. */
static bool darker(void)
{
    if (!step_due()) {
        return false;
    }
    if (scene_light != 0) {
        scene_light--;
    }
    return scene_light == 0;
}

/*
 * @routine 7E:347A SceneFadeIn
 * WHAT IT DOES: A frame task: brings the light up from black to full.
 */
void SceneFadeIn(void)
{
    if (step_due()) {
        if (scene_light < FULL_LIGHT) {
            scene_light++;
        }
        if (scene_light == FULL_LIGHT) {
            SceneEndTask();
        }
    }
}

/*
 * @routine 7E:3495 SceneFadeOut
 * WHAT IT DOES: A frame task: takes the light down to black.
 */
void SceneFadeOut(void)
{
    if (darker()) {
        SceneEndTask();
    }
}

/*
 * @routine 7E:34AB SceneFadeOutWithSound
 * WHAT IT DOES: A frame task: begins the last fade of a scene, picture and music together.
 */
void SceneFadeOutWithSound(void)
{
    SoundRequest(SOUND_SONG_VOLUME, 0x40, 0, 0);
    SceneReplaceTask(RUN_FADE_OUT_SILENCE);
}

/*
 * @routine 7E:34C2 SceneFadeOutSilence
 * WHAT IT DOES: A frame task: takes the light down to black, stops the music and ends the scene.
 */
void SceneFadeOutSilence(void)
{
    if (darker()) {
        SoundRequest(SOUND_STOP_ALL, 0, 0, 0);
        scene_over = true;
        SceneEndTask();
    }
}

/*
 * @routine 7E:34E3 SceneFadeOutAndEnd
 * WHAT IT DOES: A frame task: takes the light down to black and ends the scene; the music goes on.
 */
void SceneFadeOutAndEnd(void)
{
    if (darker()) {
        scene_over = true;
        SceneEndTask();
    }
}
