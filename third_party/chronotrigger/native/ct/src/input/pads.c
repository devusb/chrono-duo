/* pads.c: the game's pad, from what the player does (controls.h). */
#include "input/controls.h"
#include "input/pads.h"
#include "input/touch.h"
#include "input/typing.h"
#include "ct_duo_hooks.h"

/* The pad's button for each action. The pause screen's is not the game's. */
static const Buttons action_buttons[ACTIONS] = {
    [ACTION_UP] = BUTTON_UP, [ACTION_DOWN] = BUTTON_DOWN, [ACTION_LEFT] = BUTTON_LEFT, [ACTION_RIGHT] = BUTTON_RIGHT,
    [ACTION_CONFIRM] = BUTTON_A, [ACTION_CANCEL] = BUTTON_B, [ACTION_MENU] = BUTTON_X, [ACTION_EXCHANGE] = BUTTON_Y,
    [ACTION_PREVIOUS] = BUTTON_L, [ACTION_NEXT] = BUTTON_R, [ACTION_MAP] = BUTTON_SELECT
};

PadButtons buttons;
static Buttons held, touched;

/* A pad's cross cannot be pressed both ways at once, and the game counts on it. */
static Buttons one_way(Buttons both)
{
    if ((both & (BUTTON_LEFT | BUTTON_RIGHT)) == (BUTTON_LEFT | BUTTON_RIGHT)) {
        both &= (Buttons)~(BUTTON_LEFT | BUTTON_RIGHT);
    }
    if ((both & (BUTTON_UP | BUTTON_DOWN)) == (BUTTON_UP | BUTTON_DOWN)) {
        both &= (Buttons)~(BUTTON_UP | BUTTON_DOWN);
    }
    return both;
}

/* The game asks for Start, beside its pause, in two places: at the end of a name, where a controller's pause button ends
   the name as the game's own text says, and held with the one that leads back to leave the whole menu. The map's action,
   which does nothing there, is that too. */
static Buttons buttons_of(u16 actions)
{
    Buttons of = 0;

    for (unsigned action = 0; action < ACTIONS; action++) {
        if (actions >> action & 1) {
            of |= action_buttons[action];
        }
    }
    if ((typing_on() && (actions >> ACTION_PAUSE & 1) != 0)
        || ((of & BUTTON_SELECT) != 0 && (typing_on() || (of & BUTTON_B) != 0))) {
        of |= BUTTON_START;
    }
    return one_way(of);
}

void pads_read(void)
{
    Buttons duo = (Buttons)duo_get_pad_mask();
    held = one_way(buttons_of(controls_held()) | duo);
    touched = 0;
}

Buttons pad_buttons(unsigned pad)
{
    return pad == 0 ? held : 0;
}

Buttons pad_touched(unsigned pad)
{
    return pad == 0 ? touched : 0;
}

Buttons pad_held(unsigned pad)
{
    return pad_buttons(pad) | pad_touched(pad);
}

Buttons action_button(unsigned action)
{
    return action_buttons[action];
}
