/*
 * pause_saved.h: the pause screen's page that shows the quick save, as the menu's screen for saving shows a game in
 * one of its slots (MenuSlotDraw, MenuSlotParty), in that game's own window design: the chapter; the era, the time,
 * the money and how often it was saved; and the three of the party with their faces, levels and points. Beside it is
 * the question that the menu asks before it writes over a saved game.
 */
#ifndef CT_PAUSE_SAVED_H
#define CT_PAUSE_SAVED_H

#include "pause/pause_art.h"
#include "pause/pause_panel.h"
#include "system/game.h"

/* Where the two answers stand, in dots. */
enum { SAVED_ANSWERS_X = 200, SAVED_YES_Y = 96, SAVED_NO_Y = 112 };

void saved_draw(ArtScreen *screen, const Game *saved, PausePage page);          /* PAGE_FIRST is none of its own */

#endif
