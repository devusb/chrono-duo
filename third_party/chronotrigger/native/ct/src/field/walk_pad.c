/* walk_pad.c: walking by the pad: what each of its ways adds to the frame's step, for walking and for running. */
#include "field/field_objects.h"
#include "input/pads.h"
#include "menu/menu.h"

/*
 * @routine C0:88EE MapWalkByPad, C0:8924 MapWalkNone, C0:8925 MapWalkRight, C0:8944 MapWalkLeft, C0:8963 MapWalkUp,
 *   C0:8982 MapWalkDown, C0:89A1 MapWalkDownRight, C0:89D2 MapWalkDownLeft, C0:8A07 MapWalkUpRight, C0:8A3C
 *   MapWalkUpLeft
 * WHAT IT DOES: Turns the pad into the leader's walking: a dot a frame, or two with the button for running held. The
 *   full speed counts in both directions, so a slanting way is faster than a straight one.
 * HOW: The speed is kept by itself, for the walker's picture, and added to the step. Two opposite ways held together
 *   are no way at all, and nothing happens while the view is being brought to a whole tile.
 */
void MapWalkByPad(void)
{
    bool right = (buttons.held & BUTTON_RIGHT) != 0, left = (buttons.held & BUTTON_LEFT) != 0;
    bool down = (buttons.held & BUTTON_DOWN) != 0, up = (buttons.held & BUTTON_UP) != 0;
    int pace = (buttons.held & WORK_DASH) != 0 ? 2 * STEP_DOT : STEP_DOT;

    if (field_view_align != 0 || party_object(0) == NULL || (right && left) || (down && up)) {
        return;
    }
    walk_step.pad_x = (s8)((right - left) * pace);
    walk_step.pad_y = (s8)((down - up) * pace);
    walk_step.x = (s16)(walk_step.x + walk_step.pad_x);
    walk_step.y = (s16)(walk_step.y + walk_step.pad_y);
}
