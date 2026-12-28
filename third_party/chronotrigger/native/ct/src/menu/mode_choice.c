/* mode_choice.c: the choice of the battle mode at the beginning of a new game, active or waiting: its screen, the hand
   and the text about each mode. It comes before the screen for the first name. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"

enum { CHOICE_ACTIVE, CHOICE_WAIT };    /* the hand's places */

/* The pictures of the heading have tiles of their own, which the text asks for by these. */
static void own_tiles(void)
{
    enum { FIRST_ASKED_FOR = 0x180, ROWS = 8 };

    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < MENU_ROW; column++) {
            Cell *cell = &menu_cells[menu_at(LAYER_1, column, row)];

            if (cell->tile >= FIRST_ASKED_FOR && cell->tile < FIRST_ASKED_FOR + MODE_TILES) {
                cell->tile = (u16)(TILES_MODE + cell->tile - FIRST_ASKED_FOR);
            }
        }
    }
}

/*
 * @routine C2:E576 MenuModeDraw
 * WHAT IT DOES: Draws the screen of a new game in which the battle mode is chosen.
 */
void MenuModeDraw(void)
{
    enum { COLOURS = 64, COLOUR_COUNT = 16, HELP_SCROLL = 1, LINES_LETTERS = 2 };

    menu_cursor = CHOICE_ACTIVE;
    help_text_shown = 0;
    MenuCommandsRun(LIST_MODE);
    own_tiles();
    MenuBuildWindowShading();
    MenuColours(COLOURS, menu_mode_colours, COLOUR_COUNT);
    picture.layer[LAYER_3].scroll_y = HELP_SCROLL;
    menu_lines_on = 1u << LINES_SHADING | 1u << LINES_LETTERS;
    MenuShow(SHOW_LAYER_1);
    MenuShow(SHOW_LAYER_2);
}

/*
 * @routine C2:E5D3 MenuModeExplain
 * WHAT IT DOES: Has the text about the mode under the hand written, unless it is there already.
 */
static void MenuModeExplain(void)
{
    enum { COLUMN = 4, ROWS = 8, SEEN_ROW = 17, LETTERS_A_FRAME = 2 };
    u8 text = NOTICE_FIRST_MODE + menu_cursor;

    if (text != help_text_shown) {
        help_text_shown = text;
        help_speed = LETTERS_A_FRAME;
        MenuHelpStart(&menu_notices, text, menu_at(LAYER_3, COLUMN, 0), ROWS, SEEN_ROW);
        help_speed = 1;
    }
}

/*
 * @routine C2:E236 MenuModeStep
 * WHAT IT DOES: The step of a new game in which the battle mode is chosen: active or waiting. Confirming keeps it in
 * the settings and lets the screen go dark; the screen for the name comes next.
 */
Flow MenuModeStep(void)
{
    enum { CHOOSE, DARKER };
    enum { STEP_NAME = 3 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSE) {
        MenuReadButtons();
        MenuModeExplain();
        if ((menu_buttons & MENU_CONFIRM) == 0) {
            if (cursor_before != menu_cursor) {
                MenuCursorSound();
            }
            return flow_done();
        }
        game.settings.active_mode = menu_cursor == CHOICE_ACTIVE;
        menu_step = STEP_NAME;
        MenuTasksStop(SLOT_BIT(SLOT_TEXT) | SLOT_BIT(SLOT_BAR) | SLOT_BIT(SLOT_FIGURES) | SLOT_BIT(SLOT_SECOND_HAND));
        step->at = DARKER;
    }
    return MenuFadeOut() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}
