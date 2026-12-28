/* palette_fade.c: changing a line of 16 colours of a world, at once or bit by bit. */
#include <string.h>

#include "data/world_dial_tables.h"
#include "world/world_effects.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

WorldFade world_fades[COLOUR_LINES];

/*
 * @routine C2:1DB5 WorldClearColours
 *
 * WHAT IT DOES: Makes all colours black, and nothing changes them any more.
 */
void WorldClearColours(void)
{
    memset(picture.colours, 0, sizeof picture.colours);
    memset(world_fades, 0, sizeof world_fades);
}

/*
 * @routine C2:1DD4 WorldColoursRun
 * @routine C2:1E47 WorldFadeStart
 *
 * WHAT IT DOES: Changes a line of colours at once, or begins to. What else was changing the line stops where it is.
 */
void WorldChangeColours(unsigned line, const u16 to[LINE_COLOURS], u8 frames_a_step)
{
    WorldFade *fade = &world_fades[line];
    u16 *colours = &picture.colours[line * LINE_COLOURS];

    if (frames_a_step == 0) {
        fade->on = false;
        memcpy(colours, to, LINE_COLOURS * sizeof(u16));
        return;
    }
    *fade = (WorldFade){ .on = true, .frames_a_step = frames_a_step };
    memcpy(fade->from, colours, sizeof fade->from);
    memcpy(fade->to, to, sizeof fade->to);
}

/*
 * @routine C2:1EC0 WorldFadeCounts
 * @routine C2:1F11 WorldFadeCountColour
 * @routine C2:1F85 WorldFadeColours
 * @routine C2:1FCC WorldFadeColour
 *
 * WHAT IT DOES: A colour after so many of the 32 steps.
 *
 * HOW: Red, green and blue go by one a step, those that get darker in the first steps, those that get brighter in the
 * last ones.
 */
static u16 colour_after(u16 from, u16 to, int steps)
{
    enum { PART_BITS = 5, PARTS = 3, PART = 31 };
    u16 colour = 0;

    for (unsigned at = 0; at < PARTS * PART_BITS; at += PART_BITS) {
        int part = from >> at & PART;
        int way = (to >> at & PART) - part;

        if (way < 0) {
            part -= steps < -way ? steps : -way;
        } else if (steps > FADE_STEPS - way) {
            part += steps - (FADE_STEPS - way);
        }
        colour |= (u16)(part << at);
    }
    return colour;
}

/*
 * @routine C2:1E38 WorldFadeRun
 * @routine C2:1E86 WorldFadeStep
 * @routine C2:1EB5 WorldFadeEnd
 *
 * WHAT IT DOES: A frame of all changes that are under way.
 */
void WorldRunFades(void)
{
    for (unsigned line = 0; line < COLOUR_LINES; line++) {
        WorldFade *fade = &world_fades[line];

        if (!fade->on) {
            continue;
        }
        if (fade->frames >= fade->frames_a_step) {
            fade->frames = 0;
            fade->step++;
            for (unsigned n = 0; n < LINE_COLOURS; n++) {
                picture.colours[line * LINE_COLOURS + n] = colour_after(fade->from[n], fade->to[n], fade->step);
            }
            fade->on = fade->step < FADE_STEPS;
        }
        fade->frames++;
    }
}

/* ---- the command ---- */

static const u16 *line_of_block(unsigned number, unsigned line)
{
    return (const u16 *)(const void *)block(&world_colour_blocks, number).at + line * LINE_COLOURS;
}

/*
 * @routine C2:10CD WorldScriptColours
 *
 * WHAT IT DOES: Changes a line of the colours to one of the sets that a script can name.
 */
WorldScriptGoes WorldStepColours(WorldObject *object, const WorldStep *step)
{
    const u16 *colours = world_map.colours + step->to * LINE_COLOURS;

    (void)object;
    switch ((WorldColours)step->x) {
    case COLOURS_OF_WORLD:
        break;
    case COLOURS_BESIDE:
        colours = line_of_block(world_record()->second_colours, step->to);
        break;
    case COLOURS_OF_ALL:
        colours = line_of_block(COLOURS_SHARED, step->to);
        break;
    case COLOURS_ASKED_FOR:
        colours = line_of_block(world_map.asked_colours, step->to);
        break;
    case COLOURS_FIXED:
        colours = world_fixed_colours[step->to];
        break;
    case COLOURS_OF_DIAL:
        colours = dial_colours + step->to * LINE_COLOURS;
        break;
    }
    WorldChangeColours(step->what, colours, (u8)step->y);
    return SCRIPT_GOES_ON;
}
