/*
 * pads.h: the pad, as the player's controls have it (input/controls.h), in the buttons that the game's own data and
 * settings know: which of them does which of the game's works is the player's to choose (game.settings.buttons), and
 * MenuReadPad works it out into `buttons`. The game has a second pad for a single thing, deleting a saved game, and
 * here that is on the first: pad 1 holds nothing.
 */
#ifndef CT_PADS_H
#define CT_PADS_H

#include "system/types.h"

/* A set of buttons. The numbers are also the ones the game's data uses (the buttons of the settings, in their low
   byte or their high one). */
typedef u16 Buttons;
enum {
    BUTTON_R = 0x0010, BUTTON_L = 0x0020, BUTTON_X = 0x0040, BUTTON_A = 0x0080,
    BUTTON_RIGHT = 0x0100, BUTTON_LEFT = 0x0200, BUTTON_DOWN = 0x0400, BUTTON_UP = 0x0800,
    BUTTON_START = 0x1000, BUTTON_SELECT = 0x2000, BUTTON_Y = 0x4000, BUTTON_B = 0x8000,
    BUTTONS_DIRECTIONS = 0x0F00, BUTTONS_ALL = 0xFFF0
};

void pads_read(void);                           /* once an update of the game, by the loop */
/* What is held in this frame, as the pad is. An event script that asks for one of its buttons by the letter goes by
   this. */
Buttons pad_held(unsigned pad);
/* The same in two parts. The player's own choice of buttons is for those of a pad or a keyboard. What the touch
   controls hold is the work itself ("the menu", not "the button at the top"): it stands for what the button does as
   the game is delivered, and is not changed by the settings. MenuReadPad adds the two up behind its table. */
Buttons pad_buttons(unsigned pad);
Buttons pad_touched(unsigned pad);
Buttons action_button(unsigned action);         /* the pad's button for an Action; 0 for the pause screen's */

/* The buttons as MenuReadPad and the menus' own reading have them, for the field, the world map, the battle and the
   menu. */
typedef struct PadButtons {
    Buttons held;                       /* by the player's settings */
    Buttons pressed;                    /* held now and not at the reading before */
    Buttons repeating;                  /* pressed, and again while held; only the menus' reading changes it */
    Buttons before;                     /* held at the reading before */
    Buttons bare;                       /* held, as the pad is */
} PadButtons;
extern PadButtons buttons;

#endif
