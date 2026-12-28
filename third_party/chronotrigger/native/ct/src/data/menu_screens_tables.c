/* menu_screens_tables.c: what the menus' screens are laid out by, bound to its sections. */
#include "data/menu_screens_tables.h"

_Static_assert(sizeof(MenuCommand) == 14 && sizeof(LineRun) == 10 && sizeof(RunList) == 242 && sizeof(HandPlace) == 6 &&
                   sizeof(MenuMix) == 18 && sizeof(MenuShading) == 25,
               "not as tools/convert/menu_screens.py makes them");

const MenuCommand *menu_commands;
const u16 *menu_list_starts;
const RunList *menu_run_lists;
const HandPlace *menu_hand_places;
const MenuMix *menu_mixes;
const MenuShading *menu_shadings;
BlockSet menu_texts;

void data_bind_menu_screens(void)
{
    DATA_BIND(menu_list_starts, "menu_list_starts", MENU_LISTS + 1);
    DATA_BIND(menu_commands, "menu_commands", menu_list_starts[MENU_LISTS]);
    DATA_BIND(menu_run_lists, "menu_run_lists", 0);
    DATA_BIND(menu_hand_places, "menu_hand_places", 0);
    DATA_BIND(menu_mixes, "menu_mixes", 0);
    DATA_BIND(menu_shadings, "menu_shadings", 0);
    menu_texts = data_blocks("menu_texts", MENU_TEXTS);
}
