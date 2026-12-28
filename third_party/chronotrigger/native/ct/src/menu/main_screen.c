/* main_screen.c: the first screen of the menu: its six choices, and the panel of each before it is opened. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_saves.h"
#include "menu/menu_settings.h"
#include "menu/menu_tech.h"

u8 main_choice;

/* The tasks that the panels and the screens behind them may have started. */
enum { PANEL_TASKS = SLOT_BIT(SLOT_TEXT) | SLOT_BIT(SLOT_BAR) | SLOT_BIT(SLOT_FIGURES) | SLOT_BIT(SLOT_SECOND_HAND) };

/* The choices' pictures are in a row, a finger's width apart. */
enum { PICTURE_DOTS = 16, PICTURES_LEFT = 0x50, PICTURES_TOP = 0x70 };
/* They have a palette of their own beside the hand's: the dull colours, then the bright ones of the chosen picture. */
enum { PICTURE_PALETTE = 1, HALF_PALETTE = 8, MARK_PALETTE = 7, PALETTE_COLOURS = 16 };

/* ---- the panels ---- */

/*
 * @routine C2:9BDE MenuPlaceChoices
 * WHAT IT DOES: Puts the pictures of the six choices on the screen, the chosen one in the bright colours, and a mark
 * below and above that one.
 */
static void MenuPlaceChoices(void)
{
    enum { FIRST_TILE = 4, TILES_WIDE = 2, BRIGHT = 0x20, BELOW = MAIN_CHOICES, ABOVE, EDGES = 3 };
    int x = PICTURES_LEFT + main_choice * PICTURE_DOTS + 1;
    u8 look = LOOK_IN_FRONT | MARK_PALETTE * LOOK_FIRST_PALETTE;

    for (unsigned choice = 0; choice < MAIN_CHOICES; choice++) {
        MenuSpriteShow(SPRITES_CHOICES + choice, PICTURES_LEFT + (int)choice * PICTURE_DOTS, PICTURES_TOP,
                       (u16)(FIRST_TILE + choice * TILES_WIDE + (choice == main_choice ? BRIGHT : 0)),
                       LOOK_IN_FRONT | PICTURE_PALETTE * LOOK_FIRST_PALETTE);
    }
    MenuSpriteShow(SPRITES_CHOICES + BELOW, x, PICTURES_TOP + PICTURE_DOTS, SPRITE_TILE_ARROW, look);
    MenuSpriteShow(SPRITES_CHOICES + ABOVE, x, PICTURES_TOP - PICTURE_DOTS, SPRITE_TILE_ARROW, look | LOOK_VFLIP);
    MenuColours(SPRITE_COLOURS + (MARK_PALETTE + 1) * PALETTE_COLOURS - EDGES, menu_choice_edge_colours, EDGES);
}

/*
 * @routine C2:9B8F MenuDrawChoices
 * WHAT IT DOES: Draws the row of choices over the present panel, with their pictures.
 */
static void MenuDrawChoices(void)
{
    enum { COLOURS = SPRITE_COLOURS + PICTURE_PALETTE * PALETTE_COLOURS, EDGES = 1 };

    MenuCommandsRun(LIST_MAIN_CHOICES);
    menu_lines_on |= 1u << LINES_SHADING | 1u << EDGES;
    menu_cursor = main_choice;
    MenuLinesPut(EDGES, 0, &edge_table, edge_table.count);
    MenuColours(COLOURS, menu_dull_choice_colours, HALF_PALETTE);
    MenuColours(COLOURS + HALF_PALETTE, menu_choice_colours[main_choice], HALF_PALETTE);
    MenuPlaceChoices();
}

/*
 * @routine C2:9B54 MenuShowPanel
 * WHAT IT DOES: Draws the panel of the choice under the hand, and the row of choices over it.
 */
static void MenuShowPanel(void)
{
    static void (*const panels[MAIN_CHOICES])(void) = {
        [CHOICE_EQUIPMENT] = MenuEquipShowPanel, [CHOICE_ITEMS] = MenuItemsShowPanel,
        [CHOICE_TECHNIQUES] = MenuTechDraw, [CHOICE_SETTINGS] = MenuSettingsDraw, [CHOICE_ORDER] = MenuOrderDraw,
        [CHOICE_SAVING] = MenuSaveDraw
    };

    panels[main_choice]();
    MenuDrawChoices();
    MenuShow(SHOW_LAYER_2_SCREEN);
}

/*
 * @routine C2:9B71 MenuReturnToPanel
 * WHAT IT DOES: Makes a panel out of a screen that is left.
 */
static void MenuReturnToPanel(void)
{
    static void (*const panels[MAIN_CHOICES])(void) = {
        [CHOICE_EQUIPMENT] = MenuEquipReturnToPanel, [CHOICE_ITEMS] = MenuItemsReturnToPanel,
        [CHOICE_TECHNIQUES] = MenuTechClose, [CHOICE_SETTINGS] = MenuSettingsClose, [CHOICE_ORDER] = MenuOrderClose,
        [CHOICE_SAVING] = MenuSaveClose
    };

    panels[main_choice]();
    MenuDrawChoices();
    MenuShow(SHOW_LAYER_2_SCREEN);
}

/*
 * @routine C2:9AAD MenuDrawBackground
 * WHAT IT DOES: Draws the box of the six choices, which stands ready below the page that is seen, and the pattern
 * behind everything: four tiles over and over. It goes on round the screen. The screens that do not come from the menu
 * have no pattern: they stand on black, and so does what is round them.
 */
void MenuDrawBackground(void)
{
    enum { ROWS = 6, COLUMNS = 16, STANDS_READY = 38, CORNERS = 3 };
    enum { PATTERN = 0x3A0, PATTERN_SIDE = 2, PATTERN_ROWS = 32 };
    static const u16 tiles[CORNERS][CORNERS] = {
        { 0x3A4, 0x3A5, 0x3A6 }, { 0x3A7, 0x3AC, 0x3A8 }, { 0x3A9, 0x3AA, 0x3AB }
    };
    const u8 look = 7 * LOOK_FIRST_PALETTE;

    for (int row = 0; row < ROWS; row++) {
        const u16 *of = tiles[row == 0 ? 0 : row < ROWS - 1 ? 1 : 2];
        MenuPlace at = menu_at(LAYER_3, 0, STANDS_READY + row);

        menu_cells[at] = menu_cell(of[0], LOOK_IN_FRONT | look);
        MenuFill(at + 1, COLUMNS - 2, menu_cell(of[1], LOOK_IN_FRONT | look));
        menu_cells[at + COLUMNS - 1] = menu_cell(of[2], LOOK_IN_FRONT | look);
    }
    for (int row = 0; row < PATTERN_ROWS; row++) {
        for (int column = 0; column < MENU_ROW; column++) {
            u16 tile = (u16)(PATTERN + row % PATTERN_SIDE * PATTERN_SIDE + column % PATTERN_SIDE);

            menu_cells[menu_at(LAYER_2, column, row)] = menu_cell(tile, look);
        }
    }
    picture.side_ground_on = true;
    picture.side_ground_line = 0;
    for (unsigned row = 0; row < SIDE_GROUND_CELLS; row++) {
        for (unsigned column = 0; column < SIDE_GROUND_CELLS; column++) {
            u16 tile = (u16)(PATTERN + row % PATTERN_SIDE * PATTERN_SIDE + column % PATTERN_SIDE);

            picture.side_ground[row][column] = menu_cell(tile, look);
        }
    }
    MenuShow(SHOW_LAYER_2);
}

/* ---- the steps ---- */

/* A list's row and its scroll added up; past what is seen it is the first row. */
static void join_scroll(u8 *row, u8 *scroll)
{
    *row = *row + *scroll < MEMBERS_IN_SIGHT ? *row + *scroll : 0;
    *scroll = 0;
}

/* The hands of all screens go to their first places, unless the player wants them kept. */
static void forget_hands(void)
{
    if (!game.settings.menu_cursor_kept) {
        bag_cursor = bag_scroll = 0;
        member_cursor = member_scroll = 0;
        settings_line = 0;
        tech_kind = 0;
        tech_member_cursor = tech_member_scroll = 0;
    }
    order_cursor = order_list_scroll = 0;
}

/*
 * @routine C2:99CE MenuMainBegin
 * WHAT IT DOES: Step 0 of the first screen: draws it and has it come up out of the dark. With nobody in the party the
 * menu closes at once.
 */
Flow MenuMainBegin(void)
{
    if (members_count == 0) {
        menu_screen = SCREEN_LEAVE;
        menu_step = 0;
        return FLOW_DONE;
    }
    if (!game.settings.menu_cursor_kept) {
        main_choice = 0;
    }
    forget_hands();
    join_scroll(&member_cursor, &member_scroll);
    join_scroll(&tech_member_cursor, &tech_member_scroll);
    MenuDrawBackground();
    MenuShowPanel();
    menu_step++;
    MenuStartFadeIn();
    return FLOW_DONE;
}

/* Another choice is under the hand. */
static void show_other_panel(u8 choice)
{
    main_choice = choice;
    forget_hands();
    MenuTasksStop(PANEL_TASKS);
    MenuShowPanel();
    MenuCursorSound();
}

/* The hand has its places on the pictures, so that these can be touched, but the marks stand there in its stead. When
   a screen is opened the places go below the picture again, where no hand is seen until that screen has its own. */
static void places_on_pictures(bool open)
{
    enum { BELOW_PICTURE = 227 };

    for (unsigned choice = 0; choice < MAIN_CHOICES; choice++) {
        hand_places[choice].x = (u8)(PICTURES_LEFT + choice * PICTURE_DOTS);
        hand_places[choice].y = open ? PICTURES_TOP : BELOW_PICTURE;
    }
    cursor_hidden = true;
}

/*
 * @routine C2:9A1B MenuMainChoose
 * WHAT IT DOES: Step 1 of the first screen: the player goes along the choices, opens one, or leaves the menu. The
 * number of a choice's screen is one more than its own. On the first panel the time goes on.
 */
Flow MenuMainChoose(void)
{
    enum { TIME_COLUMN = 8, TIME_ROW = 22 };

    places_on_pictures(true);
    menu_cursor = main_choice;
    MenuReadButtons();
    if ((menu_buttons & MENU_CONFIRM) != 0) {
        if (menu_cursor != main_choice) {       /* a finger goes to a choice and opens it at once */
            show_other_panel(menu_cursor);
        }
        places_on_pictures(false);
        MenuCommandsRun(LIST_MAIN_CHOSEN);
        menu_screen = main_choice + 1;
        menu_step = 0;
    } else if ((menu_buttons & MENU_CANCEL) != 0) {
        menu_screen = SCREEN_LEAVE;
        menu_step = 0;
    } else if (menu_cursor != main_choice) {
        show_other_panel(menu_cursor);
    } else if (main_choice == CHOICE_EQUIPMENT) {
        (void)MenuTimeWrite(menu_at(LAYER_1, TIME_COLUMN, TIME_ROW), &game.time);
        MenuShow(SHOW_LAYER_1_TEXT);
    }
    return FLOW_DONE;
}

/*
 * @routine C2:9A98 MenuBackToMain
 * WHAT IT DOES: Goes back from one of the screens to the first one.
 */
void MenuBackToMain(void)
{
    menu_screen = SCREEN_MAIN;
    menu_step = 1;
    MenuTasksStop(PANEL_TASKS);
    MenuReturnToPanel();
    MenuCursorSound();
}
