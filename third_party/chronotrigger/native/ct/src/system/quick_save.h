/*
 * quick_save.h: the one quick save, which the pause screen makes and loads (pause/pause.h).
 *
 * It is made anywhere, in a battle, a menu or the middle of a scene too, and loading it goes on from that very frame:
 * it has the whole state of the game (system/state.h) and of the sound program (sound/sound_state.h).
 *
 * That state is of use to the same build of the game alone, with the same data. So the file (quick.sav, beside the
 * saved games) begins with a saved game like the three of the menu. Those are made only where the game allows it, and
 * this one wherever the party stands free on a map or on a world: any build can load it then. The game starts anew, as
 * from power on, and goes to the place at once, without the title, as when a saved game is chosen.
 */
#ifndef CT_QUICK_SAVE_H
#define CT_QUICK_SAVE_H

#include "system/game.h"

void quick_save_start(void);            /* once: reads the file */
const Game *quick_save_game(void);      /* the game in it; NULL for none */

/* ---- for the pause screen, while the sound is paused and before anything of the frame ---- */

bool quick_save_make(void);             /* over the one there is. False if it could not be written */
bool quick_save_can_load(void);         /* false: there is none, or it is another build's and has no place */
/* The game is that one from the next frame on. False if the file is not good, and then nothing has changed. */
bool quick_save_load(void);

/* ---- for the start of the game (GameMain) ---- */

/* Whether the game goes on from the quick save's place, not with the title: `game` is then as it was, and what
   follows is what follows MENU_GAME_BEGINS (menu/menu.h). Only once for each load. */
bool quick_save_return(void);

/* ---- what the field and the world write of themselves ---- */

/* Where the party is, as a saved game has it: `of` is a copy of the game, and what is put into its `arrival` (and
   of the world its `travel`) brings the party back to where it stands now. Called only while the area says that it
   may be. */
void FieldQuickNote(Game *of);
void WorldQuickNote(Game *of);

#endif
