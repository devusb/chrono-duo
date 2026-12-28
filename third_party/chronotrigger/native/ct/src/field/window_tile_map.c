/*
 * window_tile_map.c: the two maps of the dialogue window: its frame on layer 1 and the letters that lie over it on
 * layer 3, in the rows of field_maps that are the windows' own (field_video.h).
 */
#include "field/field_frame.h"

enum { WINDOW_COLUMNS = SCREEN_COLUMNS, INSIDE_ROWS = 8, INSIDE_PAIRS = (WINDOW_COLUMNS - 2) / 2 };

/* Where the pieces of the frame are among its tiles, from FIELD_FRAME_TILES on. The corners and edges are one tile
   each, the lines and the ground two that take turns. */
enum {
    TOP_LEFT = 0, TOP_LINE = 1, TOP_RIGHT = 3, LEFT_EDGE = 4, RIGHT_EDGE = 5, FOOT_LEFT = 8, FOOT_LINE = 9,
    FOOT_RIGHT = 11, GROUND = 12
};

static void put_frame(unsigned column, unsigned row, unsigned tile)
{
    map_put(&field_maps[LAYER_1], column, FIELD_DIALOGUE_ROWS + row,
            (Cell){ .tile = (u16)tile, .palette = 0, .priority = 1 });
}

/* A line along the top or the foot: a corner, fifteen pairs, a corner. */
static void put_line(unsigned row, unsigned left, unsigned line, unsigned right)
{
    put_frame(0, row, FIELD_FRAME_TILES + left);
    for (unsigned column = 1; column < WINDOW_COLUMNS - 1; column++) {
        put_frame(column, row, FIELD_FRAME_TILES + line + (column - 1) % 2);
    }
    put_frame(WINDOW_COLUMNS - 1, row, FIELD_FRAME_TILES + right);
}

/*
 * @routine C0:29F7 FieldMakeWindowFrame
 * WHAT IT DOES: Makes the map of the window's frame and its ground, ten rows of 32 cells.
 * HOW: The ground's pattern is two by two tiles and there are two of it, which change places like the squares of a
 *   chessboard. The edges take turns from row to row.
 */
void FieldMakeWindowFrame(void)
{
    put_line(0, TOP_LEFT, TOP_LINE, TOP_RIGHT);
    for (unsigned row = 0; row < INSIDE_ROWS; row++) {
        unsigned lower = row % 2 * 2;

        put_frame(0, row + 1, FIELD_FRAME_TILES + LEFT_EDGE + lower);
        for (unsigned pair = 0; pair < INSIDE_PAIRS; pair++) {
            bool other = (pair + row / 2) % 2 != 0;
            unsigned first = (other ? FIELD_FRAME_TILES_MORE : FIELD_FRAME_TILES + GROUND) + lower;

            put_frame(1 + pair * 2, row + 1, first);
            put_frame(2 + pair * 2, row + 1, first + 1);
        }
        put_frame(WINDOW_COLUMNS - 1, row + 1, FIELD_FRAME_TILES + RIGHT_EDGE + lower);
    }
    put_line(INSIDE_ROWS + 1, FOOT_LEFT, FOOT_LINE, FOOT_RIGHT);
}

/*
 * @routine C0:2B78 FieldMakeLetterMap, C0:2C32 FieldPutTileRun
 * WHAT IT DOES: Makes the map in which the window's letters appear, eight rows of 32 cells. Each cell has a tile of its
 *   own, so that letters can be drawn anywhere in them.
 */
void FieldMakeLetterMap(void)
{
    enum { LETTER_PALETTE = 2 };

    for (unsigned row = 0; row < INSIDE_ROWS; row++) {
        for (unsigned column = 0; column < WINDOW_COLUMNS; column++) {
            map_put(&field_maps[LAYER_3], column, FIELD_DIALOGUE_ROWS + row, (Cell){
                .tile = (u16)(FIELD_OVER_LETTERS + row * WINDOW_COLUMNS + column), .palette = LETTER_PALETTE,
                .priority = 1
            });
        }
    }
}
