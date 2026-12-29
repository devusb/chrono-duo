/*
 * touch.h: the controls on a touch screen. They lie over the picture, inside what the screen's corners and cameras
 * leave free, and which there are goes by what the game is doing (input/touch_game.h). docs/ct/native/TOUCH.md says how
 * each thing the player can do is done with them. When the screen takes another size they are at once where that has
 * them, and what a finger held meanwhile does not count until it is lifted:
 *
 *   going about   a stick for the left thumb, eight ways on a map and four over a world, and at the right a button for
 *                 each thing that can be done just then; over somebody to speak to, a chest, a place or a craft a
 *                 prompt, which is a button too
 *   a dialogue    an arrow under the right thumb while the text waits to be read, which goes on; so does a touch
 *                 anywhere else, and an answer is chosen by touching it. Where the party may walk on meanwhile the
 *                 stick stays, and a tap on its side goes on as well
 *   a scene       none, and a touch goes on where the scene can be ended
 *   a menu        what is on the picture is touched itself (menu/menu_touch.c); at the left what leads back and makes
 *                 less, and at the right what goes on and makes more
 *   a battle      the same (btlgfx/battle_touch.c): a command, a line of a list, a member and whoever is aimed at are
 *                 touched themselves; beside the windows, or in the ground they leave free, are Run, Back and what else
 *                 there is just then
 *   the dial      an era is touched itself
 *   the race      the stick, and buttons for what the bike can do
 *
 * None of them is a button of a pad, and none is called by one's letter. Each shows what it does in the game's own
 * pictures (touch_art.h), with a word under it where the picture alone might leave a doubt. The only letters are those
 * of a lock in the story, whose word is spelt with them.
 *
 * The stick begins wherever the thumb comes down on its side, and comes along when the thumb goes further than it
 * reaches. It changes its way only when another is clearly meant.
 *
 * A tap is kept in mind for a moment, as the party answers only when it stands square on a tile of a world, or when a
 * script has let go of it. For the menu, the exchange, the dial and the map it stops there meanwhile. Run works for as
 * long as it is held, and a tap switches it on until the next one; like the stick it stays through a door or a scene.
 *
 * On a phone or a tablet they are there from the start, elsewhere from the first touch; a key or a controller's button
 * puts them away until the next one. What a finger holds as the pause screen closes does not count until it is lifted.
 *
 * What the controls do they do whatever the player's own choice of buttons is: input/pads.h keeps them apart.
 */
#ifndef CT_TOUCH_H
#define CT_TOUCH_H

#include "input/pads.h"
#include "input/touch_game.h"
#include "nshvc/nshvc.h"
#include "system/types.h"

/* ---- what the areas use ---- */

/* The finger that is on the picture of a menu or a battle, or was last, on the game's dots; of two the later one. A
   menu and a battle look themselves what lies there. */
typedef struct TouchPoint {
    u8 number;                          /* another one for each finger that comes down */
    bool held;
    bool given_up;                      /* what it was on is gone: it was not lifted there */
    s16 column, line;                   /* where it is, or was lifted */
    s16 moved;                          /* lines further down than where it came down: a list is dragged with it */
} TouchPoint;
TouchPoint touch_point(void);

/* A finger on one of TouchGame's targets: a dialogue's answers, the dial's eras. The hand goes to the one a finger
   is on, and it is taken when the finger is lifted there; one that slides off takes none. Whoever has targets keeps
   the number it saw last, in the game's state, from the moment they are there; a choice is new when the number is
   another and `taken` is not NO_TARGET. */
enum { NO_TARGET = -1 };
typedef struct TouchChoice {
    u8 number;                          /* another one for each that is taken */
    s8 on;                              /* which a finger is on now */
    s8 taken;                           /* the last one taken, for a moment */
} TouchChoice;
TouchChoice touch_choice(void);

/* ---- the stick and the buttons ---- */

/* A place on the screen, in pixels from its upper left corner. */
typedef struct TouchPlace { int x, y, wide, high; } TouchPlace;

/* Sizes in dots: the stick, the ball on it that goes with the thumb, and the prompt, which has no window. */
enum { TOUCH_STICK = 88, TOUCH_KNOB = 40, TOUCH_PROMPT = 24 };
/* A button's window, and whether its word stands under it. */
typedef struct TouchShape { u8 wide, high; bool captioned; } TouchShape;
TouchShape touch_spot_shape(TouchSpot spot);
/* The room it takes with its word, which reaches a little below the window and may be wider. */
int touch_spot_wide(TouchSpot spot);
int touch_spot_high(TouchSpot spot);

typedef struct TouchStick {
    bool there;
    bool held;
    Buttons ways;                       /* where it points: BUTTON_ directions */
    float x, y;                         /* its middle */
    float knob_x, knob_y;               /* and that of the ball */
} TouchStick;

/* What a button says; NULL: its picture is enough. */
const char *touch_spot_word(TouchSpot spot);
unsigned touch_word_letters(TouchSpot spot);

/* Where they are now, and gives back how many pixels a dot of theirs has; 0: there is no room for any. A button that is
   not there has no width. In a scene only the pause's is. */
int touch_spot_places(TouchPlace places[TOUCH_SPOTS], TouchStick *stick);
bool touch_spot_held(TouchSpot spot);
/* The first of the game's columns that the waiting stick leaves free. */
int touch_column_beside_stick(void);

/* ---- all of them ---- */

const TouchGame *touch_doing(void);                     /* what the controls go by now */

void touch_read(const nshvc_input *input);              /* once an update */
void touch_let_go(void);
Buttons touch_held(void);
bool touch_holds_pause(void);
bool touch_shows(void);
void touch_put_away(void);                              /* another device is used */
/* Whether a finger has just come down, and where: a tap on the pause screen. */
bool touch_tapped(float *x, float *y);

void touch_asked_update(void);                          /* once an update (touch_asked.c) */
void touch_draw(bool show);                             /* over the picture (touch_draw.c) */

#endif
