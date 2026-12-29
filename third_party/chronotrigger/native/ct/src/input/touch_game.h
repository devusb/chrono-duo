/*
 * touch_game.h: what the game is doing, as far as the controls on a touch screen go by it (input/touch.h): which of
 * them there are, what they can do now, and where on the picture the things stand that are touched themselves. Each
 * area answers for itself (FieldTouchGame, WorldTouchGame, BattleTouchGame, MenuTouchGame, SceneTouchGame), once in an
 * update, by what is so at that moment. It changes nothing.
 *
 * Every place is in the game's own columns and lines: 0 to 255 across and 0 to 223 down in the middle of the picture,
 * less and more in the ground that a wide screen shows beside them.
 *
 * What an area says                                       What the controls make of it
 *   TOUCH_WALK, spots, `deed`, `prompt`, `leader`           the stick, the buttons, the prompt over what is meant
 *   TOUCH_TALK, SPOT_NEXT, or `targets` for the answers     a touch anywhere goes on; an answer is touched
 *                                                           (touch_choice). With `walks` the stick stays too
 *   TOUCH_DIAL, a target for each era, `chosen`             an era is touched (touch_choice)
 *   TOUCH_MENU, TOUCH_BATTLE, spots, `free_from`            buttons beside the windows; the windows' own lines and the
 *                                                           fighters the area looks after itself with touch_point().
 *                                                           In a battle `leader` too, who is seen running on SPOT_RUN
 *   TOUCH_RACE, spots                                       the stick and the race's buttons
 *   TOUCH_LOOK, TOUCH_WATCH                                 a touch anywhere leaves, or goes on
 */
#ifndef CT_TOUCH_GAME_H
#define CT_TOUCH_GAME_H

#include "input/pads.h"
#include "system/types.h"

typedef enum TouchLayout {
    TOUCH_WATCH,                        /* a scene goes on by itself: a touch anywhere is ACTION_CONFIRM */
    TOUCH_TALK,                         /* a dialogue: so it is here while the text waits */
    TOUCH_WALK,                         /* the party goes about, on foot, in the Epoch or on the Dactyls */
    TOUCH_MENU,                         /* a menu: what is on the picture is touched itself (menu/menu_touch.c), and
                                           beside it are buttons for what the picture has no place for */
    TOUCH_BATTLE,                       /* a battle: its commands, its lists and whoever is aimed at are touched
                                           themselves (btlgfx/battle_touch.c), and beside the windows are
                                           buttons as in a menu */
    TOUCH_DIAL,                         /* the Epoch's dial of time: the eras on it are touched */
    TOUCH_RACE,                         /* the race on the jet bikes: the stick, and what the bike can do */
    TOUCH_LOOK                          /* a picture to look at, as an era's map: a touch anywhere is ACTION_CANCEL */
} TouchLayout;

/* The buttons, each there only while it does something. */
typedef enum TouchSpot {
    /* going about */
    SPOT_HAND,                          /* ACTION_CONFIRM: what `deed` says, under the right thumb */
    SPOT_PROMPT,                        /* the same on the picture, over the very person, chest or place (`prompt`) */
    SPOT_MENU,
    SPOT_PARTY,                         /* ACTION_EXCHANGE on foot: who goes along */
    SPOT_TIME,                          /* ACTION_EXCHANGE in the Epoch: the dial of time */
    SPOT_MAP,                           /* the map of the era */
    SPOT_DASH,                          /* ACTION_DASH, held or switched on by a tap */
    SPOT_PAUSE,                         /* always there, and not asked for */
    /* a dialogue */
    SPOT_NEXT,                          /* a text waits to be read: on to the next one; so too a battle's message and a
                                           menu's notice */
    SPOT_MOVE,                          /* ACTION_EXCHANGE: the dialogue's window, or a battle's, to the other place */
    /* what a script asks for: touch_asked_spots() says which */
    SPOT_STOP,                          /* before the bell */
    SPOT_DRINK,
    SPOT_DANCE_1, SPOT_DANCE_2, SPOT_DANCE_3, SPOT_DANCE_4, SPOT_DANCE_5,
    SPOT_LEFT_ARM, SPOT_RIGHT_ARM, SPOT_LAUGH, SPOT_STARTLE,
    SPOT_LETTER_A, SPOT_LETTER_B, SPOT_LETTER_L, SPOT_LETTER_R, SPOT_LETTER_X, SPOT_LETTER_Y,   /* a lock's letters */
    SPOT_CODE,                          /* the code that the console before the leader wants, all of it at once */
    /* menus, and a battle's windows */
    SPOT_BACK,                          /* ACTION_CANCEL */
    SPOT_DONE,                          /* the end of naming; what else, `done_confirms` says */
    SPOT_ERASE,                         /* the last letter of a name */
    SPOT_TYPE,                          /* the system's keyboard, for a name; and away with it */
    SPOT_DELETE,                        /* a saved game, in the choice of files; the game asks whether it is meant */
    SPOT_RESET,                         /* the player's own buttons, back to the standard ones */
    SPOT_LEAVE,                         /* out of all of the menu at once, from deeper than its first screen */
    SPOT_LESS, SPOT_MORE, SPOT_LESS_TEN, SPOT_MORE_TEN,
    SPOT_PAGE_UP, SPOT_PAGE_DOWN,       /* a list longer than its window; it can be dragged as well */
    SPOT_BEFORE, SPOT_AFTER,            /* the member before and the next one */
    SPOT_RUN,                           /* held: to run from a battle */
    /* the race */
    SPOT_BOOST,
    SPOT_TURN_LEFT, SPOT_TURN_RIGHT,    /* the view, where the race lets it be turned */
    SPOT_NEARER, SPOT_FARTHER,
    TOUCH_SPOTS
} TouchSpot;
#define SPOT_BIT(spot) ((u64)1 << (spot))
_Static_assert(TOUCH_SPOTS <= 64, "a bit for each");

/* What ACTION_CONFIRM does where the party is now. SPOT_HAND shows it, and SPOT_PROMPT. */
typedef enum TouchDeed {
    DEED_NONE,
    DEED_TALK,                          /* somebody stands there */
    DEED_LOOK,                          /* a thing, a sign, a machine: whatever answers and is nobody */
    DEED_OPEN,                          /* a chest that is shut */
    DEED_SAVE,                          /* the leader stands on a save point */
    DEED_ENTER,                         /* a place on the world, underfoot or below the Epoch */
    DEED_BOARD_EPOCH, DEED_BOARD_DACTYLS,
    DEED_LAND,
    DEED_GO,                            /* to the era the dial's needle is on */
    TOUCH_DEEDS
} TouchDeed;

/* Where the prompt is: its middle, and the line it stands on, or hangs from where it would cover the leader. */
typedef struct TouchPrompt { s16 x, y; bool hangs; } TouchPrompt;

/* Something on the picture that is touched itself. What a finger comes down on is the target it is nearest to, up to
   a few dots outside, so each is no larger than it looks. */
typedef struct TouchTarget { s16 x, y, wide, high; } TouchTarget;
enum { TOUCH_TARGETS = 8 };
/* On line `n` of a list whose first line is there: a dialogue's answers are 16 lines apart. */
static inline TouchTarget touch_line_target(int x, int y, int wide, int high, int n)
{
    return (TouchTarget){ (s16)x, (s16)(y + n * high), (s16)wide, (s16)high };
}

typedef struct TouchGame {
    TouchLayout layout;
    bool may_pass;                      /* it may be over in a few frames: the controls do not change for that */
    bool new_presses_only;              /* the menu and the exchange answer only to a button that has just gone down */
    bool walks;                         /* TOUCH_TALK: the party can go on walking while the text is there */
    bool eight_ways;                    /* where there is the stick: slantwise too, as on a map; the world has four ways */
    bool done_confirms;                 /* SPOT_DONE is ACTION_CONFIRM, not the end of naming */
    TouchDeed deed;                     /* with SPOT_HAND; SPOT_PROMPT is there when `prompt_shown` */
    bool prompt_shown;
    TouchPrompt prompt;
    u64 spots;                          /* a bit for each TouchSpot there is a use for, with touch_asked_spots() */
    u8 leader;                          /* the member who leads, 0 to 6: TOUCH_WALK and TOUCH_BATTLE */
    u8 era;                             /* on the world: which; TOUCH_DIAL: the one the party is in */
    /* TOUCH_TALK: the answers, from the first; TOUCH_DIAL: the eras, in the needle's order. 0: there is nothing to
       choose. */
    u8 target_count;
    u8 chosen;                          /* where the hand or the needle is now */
    TouchTarget targets[TOUCH_TARGETS];
    /* TOUCH_BATTLE and TOUCH_MENU: the lines that the windows leave free, for buttons that find no room beside the
       picture. TOUCH_RACE: those over its gauges. TOUCH_TALK: those over a window at the foot, for the stick. Both 0:
       none. */
    s16 free_from, free_to;
} TouchGame;

/* What the game's own program that has the screen says (input/touch_game.c). */
TouchGame touch_game(void);

/* ---- what a script asks for ---- */

/* An event script that asks whether a button is held or has been pressed (event commands $2D, $30, $31, $34 to $39,
   $3B, $3C and $3F to $44) tells it here each time, whatever the answer is. `button` is a BUTTON_ of the pad as it
   is, or one of these for the player's own settings. */
enum { SCRIPT_ASKS_ANY = 0x0001, SCRIPT_ASKS_CONFIRM = 0x0002, SCRIPT_ASKS_DASH = 0x0004,
       SCRIPT_ASKS_TO_SAVE = 0x0008 };
void touch_script_asks(u16 place, Buttons button);

/* The controls for that, for FieldTouchGame's `spots`, by the place and what its scripts have asked for in the last
   moments. Where there are any a touch elsewhere is nothing: it would be a wrong letter, or a wrong step. */
u64 touch_asked_spots(void);
/* A script asks for confirm: the leader stands on a save point (DEED_SAVE), or on a way that is gone only when one
   wants to, as a pillar of light (DEED_ENTER). DEED_NONE: none does. */
TouchDeed touch_script_deed(void);

#endif
