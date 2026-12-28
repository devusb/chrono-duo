/* flight_names.c: the names that are shown over the ending flight, one after the other, and the slow changes of its
   colours. */
#include "data/scene_flight_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"

enum { FULL_LIGHT = 15, NAMES_PALETTE = 7 };

/*
 * @routine 7E:9919 SceneNamesSetPlace
 * WHAT IT DOES: Called by the script: where on the screen the next names begin.
 */
void SceneNamesSetPlace(void)
{
    flight.names_column = flight.names_place_column;
    flight.names_line = flight.names_place_line;
}

static void fade_names(bool in)
{
    scene_colour_fades[0] = (ColourFade){
        .kind = FADE_DARK, .first = 0xF0, .count = 4, .step = 8, .frames = 1,
        .level = in ? 0 : 0xFF, .end = in ? 0xFF : 0
    };
}

/*
 * @routine 7E:9B4F SceneNamesStep
 * WHAT IT DOES: A frame task: shows the names one after the other: each is faded in, stands for a while and is faded
 * out, then the screen is free of names for a while.
 * HOW: The script says how many are to come. The time that a name stands only runs while the picture has all its light,
 * and the fade out begins 32 frames before its end. When the text is at its end the task ends itself.
 */
void SceneNamesStep(void)
{
    enum { FADES_BEFORE_END = 0x20 };
    const u8 *next;

    if (flight.names_to_come == 0) {
        return;
    }
    if (!flight.names_show) {
        if (--flight.names_frames_left == 0) {
            flight.names_frames_left = flight.names_time;
            flight.names_show = true;
            fade_names(true);
        }
        return;
    }
    next = SceneTextDraw(&flight_names[flight.names_at], &flight.names_column, &flight.names_line, FLIGHT_LETTERS_TILE,
                         NAMES_PALETTE);
    if (scene_light != FULL_LIGHT) {
        return;
    }
    if (--flight.names_frames_left == 0) {
        flight.names_to_come--;
        flight.names_show = false;
        flight.names_frames_left = flight.names_pause;
        flight.names_at = (u16)(next - flight_names);
        if (flight.names_at >= flight_names_size) {
            SceneEndTask();
        }
    } else if (flight.names_frames_left == FADES_BEFORE_END) {
        fade_names(false);
    }
}

/* ---- the colours ---- */

/*
 * @routine 7E:9F8A SceneFlightFadeText
 * WHAT IT DOES: Called by the script: the last words come up out of the dark.
 */
void SceneFlightFadeText(void)
{
    scene_colour_fades[0] = (ColourFade){
        .kind = FADE_DARK, .first = 0xE1, .count = 15, .step = 1, .frames = 1, .level = 0, .end = 0xFF
    };
}

/*
 * @routine 7E:9FA9 SceneRollFadePicture
 * WHAT IT DOES: Called by the script: the last words after the staff roll over the stars come out of white.
 */
void SceneRollFadePicture(void)
{
    scene_colour_fades[0] = (ColourFade){
        .kind = FADE_LIGHT, .first = 0x11, .count = 15, .step = 1, .frames = 1, .level = 0xE0, .end = 0
    };
}

/*
 * @routine 7E:9FC8 SceneFlightFadeGround
 * WHAT IT DOES: Called by the script: the first half of the ground's colours comes up out of the dark.
 */
void SceneFlightFadeGround(void)
{
    scene_colour_fades[1] = (ColourFade){
        .kind = FADE_DARK, .first = 1, .count = 0x40, .step = 1, .frames = 2, .level = 0, .end = 0xFF
    };
}

/*
 * @routine 7E:9FEA SceneFlightFadeGroundRest
 * WHAT IT DOES: Called by the script: the second half.
 */
void SceneFlightFadeGroundRest(void)
{
    scene_colour_fades[2] = (ColourFade){
        .kind = FADE_DARK, .first = 0x41, .count = 0x3F, .step = 1, .frames = 2, .level = 0, .end = 0xFF
    };
}
