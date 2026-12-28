/* tile_blocks.c: the menus' pages, and rectangles in them: filling, copying, swapping and colouring them, and a
   character's face. */
#include "menu/menu_core.h"

Cell menu_cells[MENU_PAGES * PAGE_CELLS];
MenuPlace menu_base;

static Cell *cell(unsigned at)
{
    return &menu_cells[at % (MENU_PAGES * PAGE_CELLS)];
}

/*
 * @routine C2:EC38 MenuFaceShow
 * WHAT IT DOES: Puts a character's face on a page, six by six cells, and its colours into a palette.
 */
void MenuFaceShow(MenuPlace at, u8 character, u8 palette)
{
    enum { COLOURS = 16 };

    for (unsigned n = 0; n < FACE_TILES; n++) {
        *cell(at + n / FACE_SIDE * MENU_ROW + n % FACE_SIDE) =
            (Cell){ .tile = (u16)(TILES_FACES + character * FACE_TILES + n), .palette = palette };
    }
    MenuColours(palette * COLOURS, menu_face_colours[character], COLOURS);
}

/*
 * @routine C2:EC93 MenuTextRowsColour
 * @routine C2:ECC2 MenuTextRowColour
 * WHAT IT DOES: Gives a rectangle of cells another palette, priority and flips; their tiles stay.
 * HOW: The palettes of the menus' letters go in steps of four here: the lowest two bits of a cell's own stay.
 */
void MenuTextRowsColour(MenuPlace at, u8 width, u8 rows, u8 look)
{
    enum { PALETTE_KEPT = 3 };
    Cell as = menu_cell(0, look);

    for (unsigned row = 0; row < rows; row++) {
        for (unsigned column = 0; column < width; column++) {
            Cell *of = cell(at + row * MENU_ROW + column);

            of->palette = (of->palette & PALETTE_KEPT) | as.palette;
            of->priority = as.priority;
            of->hflip = as.hflip;
            of->vflip = as.vflip;
        }
    }
}

/*
 * @routine C2:ECAC MenuTextLineAttributes
 * WHAT IT DOES: Sets how a line of text looks, which is two rows high, whatever stood there.
 */
void MenuTextLineAttributes(MenuPlace at, u8 width, u8 look)
{
    enum { LINE_ROWS = 2, LETTER = 0xFF };

    for (unsigned row = 0; row < LINE_ROWS; row++) {
        for (unsigned column = 0; column < width; column++) {
            Cell *of = cell(at + row * MENU_ROW + column);

            *of = menu_letter_cell(of->tile & LETTER, look);
        }
    }
}

/*
 * @routine C2:ED77 MenuCommandFill
 * WHAT IT DOES: Fills a stretch of the pages with one cell. Window command 0 does it.
 */
void MenuFill(MenuPlace at, u16 cells, Cell with)
{
    for (unsigned n = 0; n < cells; n++) {
        *cell(at + n) = with;
    }
}

void MenuFillBox(MenuPlace at, u8 width, u8 height, Cell with)
{
    for (unsigned row = 0; row < height; row++) {
        MenuFill((MenuPlace)(at + row * MENU_ROW), width, with);
    }
}

/*
 * @routine C2:EF05 MenuCommandCopy
 * @routine C2:EF2B MenuTileRowsCopy
 * WHAT IT DOES: Copies a rectangle of cells to another place. Window command 2 does it.
 */
void MenuCopy(MenuPlace to, MenuPlace from, u8 width, u8 height)
{
    for (unsigned row = 0; row < height; row++) {
        for (unsigned column = 0; column < width; column++) {
            *cell(to + row * MENU_ROW + column) = *cell(from + row * MENU_ROW + column);
        }
    }
}

/*
 * @routine C2:F378 MenuCommandSwap
 * WHAT IT DOES: Two rectangles of cells change places. Window command 16 does it.
 */
void MenuSwap(MenuPlace one, MenuPlace other, u8 width, u8 height)
{
    for (unsigned row = 0; row < height; row++) {
        for (unsigned column = 0; column < width; column++) {
            unsigned at = row * MENU_ROW + column;
            Cell kept = *cell(one + at);

            *cell(one + at) = *cell(other + at);
            *cell(other + at) = kept;
        }
    }
}
