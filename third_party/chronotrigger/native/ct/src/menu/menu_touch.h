/*
 * menu_touch.h: fingers in the menus. Whatever the hand can do is done by touching the thing itself.
 *
 * The core needs one word of it: MenuReadButtons asks MenuTouchHand first. When a finger has done something it gives
 * the same answer as the pad would: the hand's place in menu_cursor, and menu_buttons, pressed_directions or
 * direction_number. So no screen knows of fingers. What is where it takes from hand_places, which has the places of
 * whatever screen is on, and what a list has from list_top and its fellows; which of them slide, which pages there are
 * and what stands beside the picture is a table of its own by screen and step.
 */
#ifndef CT_MENU_TOUCH_H
#define CT_MENU_TOUCH_H

#include "menu/menu_core.h"

/* Once a frame, before the pad counts. True: the finger has moved the hand, pressed or pulled, and the pad does not
   count. */
bool MenuTouchHand(void);
void MenuTouchOpen(bool open);          /* the menus open or close: no finger is on anything */

#endif
