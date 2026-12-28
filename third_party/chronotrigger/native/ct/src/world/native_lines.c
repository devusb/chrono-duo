/* native_lines.c: more of what differs from line to line: the windows that shapes are cut out by, light that falls, the
   wipe, and the heaving of layer 1. */
#include "world/world_effects.h"
#include "world/world_scripts.h"

/* ---- windows ---- */

/*
 * @routine C6:E000 WorldStartWindow1
 * @routine C6:E318 WorldStartWindow1Again
 * @routine C6:E448 WorldStartWindow1ForPill
 *
 * WHAT IT DOES: Makes the first window ready to be cut to a shape.
 */
void WorldStartWindow1(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    (void)WorldStartLines(LINE_CHANNEL_1, LINES_WINDOW_1);
}

/*
 * @routine C6:E340 WorldStartWindow2
 * @routine C6:E470 WorldStartWindow2ForPill
 * @routine C2:7957 WorldSecondCircleStart
 *
 * WHAT IT DOES: Makes the second window ready to be cut to a shape.
 */
void WorldStartWindow2(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    (void)WorldStartLines(LINE_CHANNEL_2, LINES_WINDOW_2);
}

/* ---- light ---- */

enum { WHITE_SHADE = 0x0421, FULL_LIGHT = 31 };         /* a shade of white, to be taken so many times */

/*
 * @routine C6:E072 WorldLightListStart
 *
 * WHAT IT DOES: Lights up the whole picture, with a light whose end can then come up from below.
 */
void WorldLightListStart(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    (void)WorldStartLines(LINE_CHANNEL_1, LINES_LIGHT_LIST);
}

/*
 * @routine C6:E568 WorldLightListMove
 *
 * WHAT IT DOES: The light goes up by eight lines.
 */
void WorldLightListMove(WorldObject *object, s32 given)
{
    enum { LINES_A_MOVE = 8 };

    (void)object;
    (void)given;
    world_line_channels[LINE_CHANNEL_1].phase += LINES_A_MOVE;
}

/* The light is as long as the picture is high. Behind it come 240 lines in which it falls off a shade in eight lines,
   and then darkness. In a picture that is higher than the screen it goes up faster, and is gone in the same time. */
void WorldDrawLightList(const WorldLineChannel *channel)
{
    enum { SHADE_LINES = 8, FALL = (FULL_LIGHT - 1) * SHADE_LINES, WHOLE_WAY = SCREEN_LINES + FALL };
    s32 *light = picture_lines_tall(NSHVC_LINE_FIXED);
    int first = picture_first_line(), height = picture_last_line() + 1 - first;
    int gone = channel->phase * (height + FALL) / WHOLE_WAY;

    for (int line = first; line < first + height; line++) {
        int into_fall = line - first + gone - height;
        int shades = FULL_LIGHT;

        if (into_fall >= FALL) {
            shades = 0;
        } else if (into_fall >= 0) {
            shades = FULL_LIGHT - 1 - into_fall / SHADE_LINES;
        }
        light[line] = shades * WHITE_SHADE;
    }
}

/*
 * @routine C6:E170 WorldGroundLightStart
 *
 * WHAT IT DOES: Lights up the upper half of the picture; the light falls off below the middle.
 */
void WorldGroundLightStart(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    WorldStartLines(LINE_CHANNEL_2, LINES_GROUND_LIGHT)->phase = SCREEN_LINES / 2;
}

/*
 * @routine C6:E1FF WorldGroundLightMove
 *
 * WHAT IT DOES: The light falls off from the line that the object's first two numbers name.
 */
void WorldGroundLightMove(WorldObject *object, s32 given)
{
    (void)given;
    world_line_channels[LINE_CHANNEL_2].phase = world_number_pair(object, 0);
}

/* From the line where it falls off, 48 lines: from half the light down eight shades in two lines each, then the last
   ones in four. */
void WorldDrawGroundLight(const WorldLineChannel *channel)
{
    enum { STEEP = 16, FALL = 48, STEEP_SHADE = 2, GENTLE_SHADE = 4, HALF_LIGHT = 16, LAST_SHADES = 8 };
    s32 *light = picture_lines_tall(NSHVC_LINE_FIXED);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        int into_fall = line - channel->phase;
        int shades = 0;

        if (into_fall < 0) {
            shades = FULL_LIGHT;
        } else if (into_fall < STEEP) {
            shades = HALF_LIGHT - into_fall / STEEP_SHADE;
        } else if (into_fall < FALL) {
            shades = LAST_SHADES - (into_fall - STEEP) / GENTLE_SHADE;
        }
        light[line] = shades * WHITE_SHADE;
    }
}

/* ---- the wipe ---- */

/*
 * @routine C6:E241 WorldLineWipeStart
 *
 * WHAT IT DOES: Begins the ragged wipe, with its first step. The object's first number says whether it covers the
 * picture or uncovers it.
 */
void WorldLineWipeStart(WorldObject *object, s32 given)
{
    (void)WorldStartLines(LINE_CHANNEL_2, LINES_WIPE);
    WindowWipeStart((WipeWay)object->numbers[0]);
    WorldLineWipeStep(object, given);
}

/*
 * @routine C6:E27E WorldLineWipeStep
 *
 * WHAT IT DOES: A step of the wipe.
 */
void WorldLineWipeStep(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    (void)WindowWipeStep();
}

/* ---- layer 1 ---- */

enum { HEAVE_OF_LINE = 8 };             /* of a turn's FINE_TURN steps: for each line, and for each frame */

/*
 * @routine C6:E595 WorldLayer1HeaveStart
 *
 * WHAT IT DOES: Makes layer 1 ready to heave up and down line by line. It begins at rest with the first move.
 */
void WorldLayer1HeaveStart(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    WorldStartLines(LINE_CHANNEL_LAYER_1, LINES_HEAVE_1)->phase = -HEAVE_OF_LINE;
}

/*
 * @routine C6:E5C5 WorldLayer1HeaveMove
 *
 * WHAT IT DOES: The wave through layer 1 goes up by a line.
 */
void WorldLayer1HeaveMove(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    world_line_channels[LINE_CHANNEL_LAYER_1].phase += HEAVE_OF_LINE;
}

/* Four dots up and four down, a wave in 128 lines. */
void WorldDrawLayer1Heave(const WorldLineChannel *channel)
{
    enum { DOTS = 4 };
    WorldScrollLines lines = WorldLinesOfLayer(LAYER_1, true);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        world_scroll_line(lines, line, WorldSineFine(channel->phase + HEAVE_OF_LINE * line) * DOTS);
    }
}
