/* window_commands.c: the lists of commands that lay out a menu screen, and the windows with their frames. */
#include <string.h>

#include "menu/menu_core.h"

/* The four tiles of each row of a window's pattern. */
enum { PATTERN_SIDE = 4 };
static const u8 window_pattern[PATTERN_SIDE][PATTERN_SIDE] = {
    { 0x0C, 0x0D, 0x10, 0x11 }, { 0x0E, 0x0F, 0x12, 0x13 }, { 0x10, 0x11, 0x0C, 0x0D }, { 0x12, 0x13, 0x0E, 0x0F }
};

/*
 * @routine C2:EDD3 MenuWindowPrepare
 * WHAT IT DOES: Finds the first tile of a window's design: each has 20 of them.
 * HOW: A design without DESIGN_SET stands for the one the player has chosen.
 */
static u8 first_tile(u8 design)
{
    unsigned number = (design & DESIGN_SET) != 0 ? design & ~DESIGN_SET : game.settings.window_design;

    return (u8)(number * DESIGN_TILES);
}

/*
 * @routine C2:EE23 MenuFrameRow
 * WHAT IT DOES: Draws the top or the bottom row of a window's frame: a corner, two edge tiles in turn, a corner.
 */
static void MenuFrameRow(MenuPlace at, u8 width, u8 tile, u8 look)
{
    enum { LEFT, EDGE, RIGHT = 3 };

    menu_cells[at] = menu_letter_cell(tile + LEFT, look);
    for (unsigned column = 1; column + 1 < width; column++) {
        menu_cells[at + column] = menu_letter_cell((u8)(tile + EDGE + (column - 1) % 2), look);
    }
    menu_cells[at + width - 1] = menu_letter_cell(tile + RIGHT, look);
}

/*
 * @routine C2:EDB0 MenuCommandFrame
 * @routine C2:EDF6 MenuFrameDraw
 * @routine C2:EE58 MenuFrameSides
 * WHAT IT DOES: Draws the frame of a window. Window command 18 does it.
 * HOW: Twelve tiles: four for the top row, two pairs that take turns downwards for the sides, four for the bottom row.
 */
void MenuFrame(MenuPlace at, u8 width, u8 height, u8 design, u8 look)
{
    enum { SIDES = 4, BOTTOM = 8 };
    u8 tile = first_tile(design);

    MenuFrameRow(at, width, tile, look);
    for (unsigned row = 1; row + 1 < height; row++) {
        MenuPlace side = (MenuPlace)(at + row * MENU_ROW);
        u8 pair = (u8)(tile + SIDES + (row - 1) % 2 * 2);

        menu_cells[side] = menu_letter_cell(pair, look);
        menu_cells[side + width - 1] = menu_letter_cell(pair + 1, look);
    }
    MenuFrameRow((MenuPlace)(at + (height - 1) * MENU_ROW), width, tile + BOTTOM, look);
}

/*
 * @routine C2:EDB6 MenuCommandInside
 * @routine C2:EE7F MenuInsideDraw
 * WHAT IT DOES: Fills the inside of a window with its pattern, four by four cells over and over. Window command 20 does
 * it.
 */
void MenuInside(MenuPlace at, u8 width, u8 height, u8 design, u8 look)
{
    u8 tile = first_tile(design);

    for (unsigned row = 0; row + 2 < height; row++) {
        for (unsigned column = 0; column + 2 < width; column++) {
            u8 of = window_pattern[row % PATTERN_SIDE][column % PATTERN_SIDE];

            menu_cells[at + (row + 1) * MENU_ROW + column + 1] = menu_letter_cell((u8)(tile + of), look);
        }
    }
}

/*
 * @routine C2:EDAA MenuCommandWindow
 * @routine C2:ECDB MenuWindowDesignShow
 * WHAT IT DOES: Draws a window, frame and inside. Window command 4 does it, and a saved game's window is drawn so in
 * the design that was chosen in that game, with MenuWindowColours.
 */
void MenuWindow(MenuPlace at, u8 width, u8 height, u8 design, u8 look)
{
    MenuFrame(at, width, height, design, look);
    MenuInside(at, width, height, design, look);
}

/*
 * @routine C2:ED08 MenuWindowDesignColours
 * WHAT IT DOES: Puts a window design's eight colours into the upper half of a palette.
 */
void MenuWindowColours(u8 design, u8 palette)
{
    enum { COLOURS = 16, UPPER_HALF = 8 };

    MenuColours(palette * COLOURS + UPPER_HALF, menu_window_colours[design % WINDOW_DESIGNS], DESIGN_COLOURS);
}

/*
 * @routine C2:F337 MenuCommandLineTable
 * @routine C2:F364 MenuCommandBytes
 * @routine C2:F332 MenuCommandMap
 * WHAT IT DOES: The window commands that draw nothing: 8 sets the place that the next ones count from; 12 with 10 and
 * 14 set up what changes from line to line, the places of the hand, the mixing of the layers and the shading.
 */
static void set_up(const MenuCommand *command)
{
    const RunList *runs = &menu_run_lists[command->number];

    switch (command->kind) {
    case COMMAND_PLACE:
        menu_base = command->number;
        break;
    case COMMAND_LINES:
        menu_lines[command->column] = (MenuLines){ .kind = command->row, .runs = *runs };
        break;
    case COMMAND_KEPT:
        slide_table = *runs;
        break;
    case COMMAND_KEPT_BEFORE:
        slide_table_before = *runs;
        break;
    case COMMAND_KEPT_EDGES:
        edge_table = *runs;
        break;
    case COMMAND_HANDS:
        hand_place_count = command->width;
        memset(hand_places, 0, sizeof hand_places);
        memcpy(hand_places, &menu_hand_places[command->number], command->width * sizeof hand_places[0]);
        break;
    case COMMAND_MIX:
        menu_mix = menu_mixes[command->number];
        break;
    case COMMAND_SHADING:
        shading_plan = menu_shadings[command->number];
        MenuBuildWindowShading();
        break;
    default:
        break;
    }
}

/*
 * @routine C2:ED31 MenuCommandsRun
 * @routine C2:ED90 MenuTilePlace
 * WHAT IT DOES: Runs a list of window commands: the way every menu screen's fixed parts are drawn.
 */
void MenuCommandsRun(MenuList list)
{
    for (unsigned n = menu_list_starts[list]; n < menu_list_starts[list + 1]; n++) {
        const MenuCommand *command = &menu_commands[n];
        MenuPlace at = (MenuPlace)(menu_base + command->row * MENU_ROW + command->column);
        MenuPlace from = (MenuPlace)(menu_base + command->from_row * MENU_ROW + command->from_column);

        switch (command->kind) {
        case COMMAND_FILL:
            MenuFill(menu_base, command->number, menu_cell(command->tile, command->look));
            break;
        case COMMAND_COPY:
            MenuCopy(at, from, command->width, command->height);
            break;
        case COMMAND_WINDOW:
            MenuWindow(at, command->width, command->height, command->design, command->look);
            break;
        case COMMAND_FRAME:
            MenuFrame(at, command->width, command->height, command->design, command->look);
            break;
        case COMMAND_INSIDE:
            MenuInside(at, command->width, command->height, command->design, command->look);
            break;
        case COMMAND_SWAP:
            MenuSwap(at, from, command->width, command->height);
            break;
        case COMMAND_TEXT:
            MenuTextShow((u8)command->number, command->column, command->row, command->how);
            break;
        default:
            set_up(command);
        }
    }
}
