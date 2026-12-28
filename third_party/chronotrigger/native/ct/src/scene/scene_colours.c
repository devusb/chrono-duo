/* scene_colours.c: the scenes' colours: those that are shown, and runs of them that grow darker or lighter. */
#include <string.h>

#include "data/scene_flight_tables.h"
#include "data/scene_future_tables.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"

ColourFade scene_colour_fades[COLOUR_FADES];

/* The colours on their way to others. */
enum { SHADES = 32 };
static u8 change_goal;                  /* ColourGoal */
static u8 change_steps_left, change_mask;       /* a step when none of these bits is set in the frame's number */

/*
 * @routine 7E:38AF SceneCopyColours
 * WHAT IT DOES: Makes the colours of the scene those that are shown.
 */
void SceneCopyColours(void)
{
    memcpy(shown_colours, screen_colours, sizeof shown_colours);
}

/*
 * @routine 7E:388B SceneSendColours
 * WHAT IT DOES: A blank task: gives the picture all 256 colours.
 */
void SceneSendColours(void)
{
    memcpy(picture.colours, shown_colours, sizeof picture.colours);
}

void SceneNoColourFades(void)
{
    memset(scene_colour_fades, 0, sizeof scene_colour_fades);
    change_steps_left = 0;
}

/* One of a colour's three parts, 0 to 31, at a level. */
static unsigned part_at(const ColourFade *fade, unsigned part)
{
    return fade->kind == FADE_DARK ? part * fade->level >> 8 : part + ((31 - part) * fade->level >> 8);
}

static void show_run(const ColourFade *fade)
{
    for (unsigned i = 0; i < fade->count; i++) {
        unsigned at = (fade->first + i) & 0xFF;
        unsigned colour = screen_colours[at];
        unsigned red = part_at(fade, colour & 31), green = part_at(fade, colour >> 5 & 31);
        unsigned blue = fade->parts == FADES_RED_GREEN ? colour >> 10 & 31 : part_at(fade, colour >> 10 & 31);

        shown_colours[at] = (u16)(red | green << 5 | blue << 10);
    }
}

/* A step of a run. At its end the run stands still; back at the colours themselves they are shown as they are. */
static void step_run(ColourFade *fade)
{
    int level = fade->level + (fade->level < fade->end ? fade->step : -fade->step);
    bool up = fade->level < fade->end;
    bool plain = fade->kind == FADE_DARK ? level > 0xFF : level < 0;
    bool over = up ? level >= fade->end : level < fade->end;

    fade->level = (u8)(over ? fade->end : level);
    if (plain) {
        for (unsigned i = 0; i < fade->count; i++) {
            shown_colours[(fade->first + i) & 0xFF] = screen_colours[(fade->first + i) & 0xFF];
        }
    } else {
        show_run(fade);
    }
    if (over) {
        fade->kind = FADE_NONE;
    }
}

/*
 * @routine 7E:37FA SceneRunSoundSystem
 * WHAT IT DOES: A frame task: takes the runs of colours that fade by themselves a step on.
 * HOW: The original called the field's moving colours for it, of whose kinds the scenes use only the two fades.
 */
void SceneRunSoundSystem(void)
{
    for (unsigned i = 0; i < COLOUR_FADES; i++) {
        ColourFade *fade = &scene_colour_fades[i];

        if (++fade->clock == fade->frames) {
            fade->clock = 0;
            if (fade->kind != FADE_NONE) {
                step_run(fade);
            }
        }
    }
}

/* ---- toward others ---- */

/* 32 steps, which is every shade that a colour has. */
void SceneColoursChange(ColourGoal goal)
{
    change_goal = (u8)goal;
    change_steps_left = SHADES;
    change_mask = 0x0F;
}

void SceneColoursChangeSlowly(ColourGoal goal)
{
    SceneColoursChange(goal);
    change_mask = 0x1F;
}

/*
 * @routine 7E:6439 SceneColoursApproach
 * WHAT IT DOES: A frame task: brings the colours that change one shade nearer to those they are to be, until all steps
 * are done.
 * HOW: Red, green and blue each go up or down by one if they differ.
 */
void SceneColoursApproach(void)
{
    enum { PARTS = 3, PART_BITS = 5, PLANET_FIRST = 32, PLANET_END = 224, LAND_END = 112 };
    bool land = change_goal >= GOAL_LAND;
    const u16 *goal = land ? flight_day_colours[change_goal - GOAL_LAND] : future_goals[change_goal];

    if ((scene_frame & change_mask) != 0 || change_steps_left == 0) {
        return;
    }
    change_steps_left--;
    for (unsigned at = land ? 0 : PLANET_FIRST; at < (land ? LAND_END : PLANET_END); at++) {
        unsigned colour = 0;

        for (unsigned part = 0; part < PARTS; part++) {
            s16 shade = shown_colours[at] >> part * PART_BITS & 31;

            (void)SceneStepTo(&shade, goal[at] >> part * PART_BITS & 31);
            colour |= (unsigned)shade << part * PART_BITS;
        }
        shown_colours[at] = (u16)colour;
    }
}

/*
 * @routine 7E:8772 SceneSetLetterColors
 * WHAT IT DOES: Sets the three colours of the letters made of sprites, light to dark, and a black background.
 */
void SceneSetLetterColors(void)
{
    enum { LETTERS_COLOUR = 241 };

    screen_colours[LETTERS_COLOUR] = 0x77BD;
    screen_colours[LETTERS_COLOUR + 1] = 0x4631;
    screen_colours[LETTERS_COLOUR + 2] = 0x1CE7;
    screen_colours[0] = 0;
}
