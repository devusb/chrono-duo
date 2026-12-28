/*
 * event_conditions.c: event commands that go on or jump by what is so at the moment: whether an object shows, whether
 * it is well on the screen, and which buttons are down or have been pressed. A jump's distance is one byte, counted
 * from that byte itself.
 *
 * Some ask for what a button does by the player's own settings, others for a button by its letter, as the texts of the
 * place name it. Presses are gathered until a script asks for them, and the one that is found is taken away. Each
 * question is told to the touch controls, which have something of their own for some of them.
 */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "input/touch_game.h"
#include "menu/menu.h"

/*
 * @routine C0:662C EventIfShown
 * WHAT IT DOES: Event command $27: goes on if an object shows on the original's screen; jumps if not. Object, distance.
 */
EventNext EventIfShown(u16 at)
{
    return event_if(field_objects[EventObjectAt((u16)(at + 1))].on_screen, (u16)(at + 2));
}

/*
 * @routine C0:6655 EventIfOnScreen
 * WHAT IT DOES: Event command $28: goes on if an object stands well inside the original's screen, where a battle
 *   could be fought with it: 2 to 13 columns and 2 to 12 rows from its corner; jumps if not. Object, distance.
 */
EventNext EventIfOnScreen(u16 at)
{
    enum { FIRST = 2, COLUMNS_END = 14, ROWS_END = 13 };
    const FieldObject *object = &field_objects[EventObjectAt((u16)(at + 1))];
    u8 column = (u8)(object_column(object) - (MapViewLeft() >> 1));
    u8 row = (u8)(object_row(object) - (MapViewTop() >> 1));

    return event_if(column >= FIRST && column < COLUMNS_END && row >= FIRST && row < ROWS_END, (u16)(at + 2));
}

/* ---- held down now ---- */

/*
 * @routine C0:66A5 EventIfAnyButton
 * WHAT IT DOES: Event command $2D: goes on if any button is held down; jumps if none is.
 */
EventNext EventIfAnyButton(u16 at)
{
    touch_script_asks(game.arrival.place, SCRIPT_ASKS_ANY);
    return event_if(buttons.held != 0, (u16)(at + 1));
}

/*
 * @routine C0:66B2 EventIfDashHeld
 * WHAT IT DOES: Event command $30: goes on if the button for running is held down; jumps if not.
 */
EventNext EventIfDashHeld(u16 at)
{
    touch_script_asks(game.arrival.place, SCRIPT_ASKS_DASH);
    return event_if((buttons.held & WORK_DASH) != 0, (u16)(at + 1));
}

/* What confirm is wanted for: on a save point the save page's command comes next. */
static Buttons confirm_wanted(u16 at)
{
    enum { COMMAND_WINDOW = 0xC8, WINDOW_SAVE = 0x40 };
    bool saves = EventByte((u16)(at + 2)) == COMMAND_WINDOW && EventByte((u16)(at + 3)) == WINDOW_SAVE;

    return saves ? SCRIPT_ASKS_TO_SAVE : SCRIPT_ASKS_CONFIRM;
}

/*
 * @routine C0:66BC EventIfConfirmHeld
 * WHAT IT DOES: Event command $31: goes on if the button for confirming is held down; jumps if not.
 */
EventNext EventIfConfirmHeld(u16 at)
{
    touch_script_asks(game.arrival.place, confirm_wanted(at));
    return event_if((buttons.held & WORK_CONFIRM) != 0, (u16)(at + 1));
}

/* The commands that go on if a button of the pad as it is, by its letter, is held down, and jump if not. */
static EventNext if_held(Buttons button, u16 at)
{
    touch_script_asks(game.arrival.place, button);
    return event_if((pad_held(0) & button) != 0, (u16)(at + 1));
}

/*
 * @routine C0:66C6 EventIfAHeld
 * WHAT IT DOES: Event command $34: goes on if the A button is held down.
 */
EventNext EventIfAHeld(u16 at)
{
    return if_held(BUTTON_A, at);
}

/*
 * @routine C0:66E5 EventIfBHeld
 * WHAT IT DOES: Event command $35: goes on if the B button is held down.
 */
EventNext EventIfBHeld(u16 at)
{
    return if_held(BUTTON_B, at);
}

/*
 * @routine C0:66EF EventIfXHeld
 * WHAT IT DOES: Event command $36: goes on if the X button is held down.
 */
EventNext EventIfXHeld(u16 at)
{
    return if_held(BUTTON_X, at);
}

/*
 * @routine C0:66F9 EventIfYHeld
 * WHAT IT DOES: Event command $37: goes on if the Y button is held down.
 */
EventNext EventIfYHeld(u16 at)
{
    return if_held(BUTTON_Y, at);
}

/*
 * @routine C0:6705 EventIfLHeld
 * WHAT IT DOES: Event command $38: goes on if the L button is held down.
 */
EventNext EventIfLHeld(u16 at)
{
    return if_held(BUTTON_L, at);
}

/*
 * @routine C0:670F EventIfRHeld
 * WHAT IT DOES: Event command $39: goes on if the R button is held down.
 */
EventNext EventIfRHeld(u16 at)
{
    return if_held(BUTTON_R, at);
}

/* ---- pressed since a script last asked ---- */

/* Whether the button is among those pressed; it is taken away from them. */
static bool take_press(Buttons *pressed, Buttons button)
{
    bool found = (*pressed & button) != 0;

    *pressed &= (Buttons)~button;
    return found;
}

/*
 * @routine C0:6719 EventIfDashPressed
 * WHAT IT DOES: Event command $3B: goes on if the button for running has been pressed since a script last asked;
 *   jumps if not.
 */
EventNext EventIfDashPressed(u16 at)
{
    touch_script_asks(game.arrival.place, SCRIPT_ASKS_DASH);
    return event_if(take_press(&script_action_pressed, WORK_DASH), (u16)(at + 1));
}

/*
 * @routine C0:6724 EventIfConfirmPressed
 * WHAT IT DOES: Event command $3C: goes on if the button for confirming has been pressed since a script last asked;
 *   jumps if not.
 */
EventNext EventIfConfirmPressed(u16 at)
{
    touch_script_asks(game.arrival.place, confirm_wanted(at));
    return event_if(take_press(&script_action_pressed, WORK_CONFIRM), (u16)(at + 1));
}

/* The commands that go on if a button of the pad as it is, by its letter, has been pressed since a script last asked,
   and jump if not. */
static EventNext if_pressed(Buttons button, u16 at)
{
    touch_script_asks(game.arrival.place, button);
    return event_if(take_press(&script_pad_pressed, button), (u16)(at + 1));
}

/*
 * @routine C0:6732 EventIfAPressed
 * WHAT IT DOES: Event command $3F: goes on if the A button has been pressed.
 */
EventNext EventIfAPressed(u16 at)
{
    return if_pressed(BUTTON_A, at);
}

/*
 * @routine C0:6740 EventIfBPressed
 * WHAT IT DOES: Event command $40: goes on if the B button has been pressed.
 */
EventNext EventIfBPressed(u16 at)
{
    return if_pressed(BUTTON_B, at);
}

/*
 * @routine C0:674E EventIfXPressed
 * WHAT IT DOES: Event command $41: goes on if the X button has been pressed.
 */
EventNext EventIfXPressed(u16 at)
{
    return if_pressed(BUTTON_X, at);
}

/*
 * @routine C0:675C EventIfYPressed
 * WHAT IT DOES: Event command $42: goes on if the Y button has been pressed.
 */
EventNext EventIfYPressed(u16 at)
{
    return if_pressed(BUTTON_Y, at);
}

/*
 * @routine C0:676A EventIfLPressed
 * WHAT IT DOES: Event command $43: goes on if the L button has been pressed.
 */
EventNext EventIfLPressed(u16 at)
{
    return if_pressed(BUTTON_L, at);
}

/*
 * @routine C0:6778 EventIfRPressed
 * WHAT IT DOES: Event command $44: goes on if the R button has been pressed.
 */
EventNext EventIfRPressed(u16 at)
{
    return if_pressed(BUTTON_R, at);
}
