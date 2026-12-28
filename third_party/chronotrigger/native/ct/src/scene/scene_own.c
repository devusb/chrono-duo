/* scene_own.c: the numbers of single scenes that their scripts change. The original's commands wrote to the place in
   memory; what lay there was another thing in every scene. */
#include "scene/scene_own.h"
#include "scene/scene_state.h"

/* $4A: another number in each of the scenes that write it. */
static void set_work(s16 value)
{
    if ((scene_number & SCENE_MASK) == SCENE_WHIRL) {
        whirl.frames_left = (u8)value;
    } else {
        craft.sway = (u16)value;
    }
}

void SceneOwnNumber(SceneNumber number, s16 value)
{
    switch (number) {
    case NUMBER_LIGHTS_STAY:
        future_is_dark = value != 0;
        break;
    case NUMBER_MOSAIC_FRAMES:
        whirl.step_frames = (u8)value;
        break;
    case NUMBER_WORK:
        set_work(value);
        break;
    case NUMBER_WHIRL_MOVES:
        whirl.moves = value != 0;
        break;
    case NUMBER_MOSAIC:
        whirl.mosaic = (u8)value;
        break;
    case NUMBER_NAMES_PLACE:
        flight.names_place_column = (u8)value;
        flight.names_place_line = (u8)(value >> 8);
        break;
    case NUMBER_SWAY:
        flight.sway = (u8)value;
        break;
    case NUMBER_LEAVING:
        title.closes = value != 0;
        break;
    case NUMBER_LATE_LINE_FRAMES:
        title.late_line_frames = value;
        break;
    case NUMBER_LARGE_FLYER:
        flight.large = value != 0;
        break;
    case NUMBER_NAMES_PAUSE:
        flight.names_pause = (u16)value;
        break;
    case NUMBER_NAMES_TIME:
        flight.names_time = (u16)value;
        break;
    case NUMBER_NAMES_FRAMES_LEFT:
        flight.names_frames_left = (u16)value;
        break;
    case NUMBER_NAMES_TO_COME:
        flight.names_to_come = (u16)value;
        break;
    case NUMBER_COMPANIONS_LEAVE:
        flight.fireworks_end = value != 0;
        break;
    case NUMBER_READY_PICTURE:
        flight.ready = (u8)value;
        break;
    case NUMBER_LINES:
        flight.lines = (u8)value;
        break;
    case NUMBER_COLOURS_FIRST:
        scene_colour_fades[0].first = (u8)value;
        break;
    case NUMBER_COLOURS_SPEED:
        scene_colour_fades[0].step = (u8)value;
        break;
    default:                            /* the scaler's, which is gone, or scene_script.c's */
        break;
    }
}
