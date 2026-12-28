/*
 * choice_pointer.c: the hand beside the answers in the dialogue window. It is two by two tiles at the left end of one
 * of the four lines; the other lines have the letters' tiles there.
 */
#include "field/field_frame.h"

/*
 * @routine C0:F05E FieldShowChoicePointer
 * WHAT IT DOES: Shows the hand at the line where it is now, and takes it away from the others. Any other number than a
 *   line's: there is none.
 */
void FieldChoiceShow(void)
{
    enum { HAND_COLUMN = 2, HAND_CELLS = 2, LETTER_PALETTE = 2, ROWS = DIALOGUE_LINES * 2 };

    for (unsigned row = 0; row < ROWS; row++) {
        bool hand = dialogue.hand_line == row / 2;

        for (unsigned n = 0; n < HAND_CELLS; n++) {
            unsigned column = HAND_COLUMN + n;
            unsigned tile = hand ? FIELD_OVER_POINTER + row % 2 * HAND_CELLS + n
                                 : FIELD_OVER_LETTERS + row * SCREEN_COLUMNS + column;

            if (map_at(&field_maps[LAYER_3], column, FIELD_DIALOGUE_ROWS + row)->tile != tile) {
                map_put(&field_maps[LAYER_3], column, FIELD_DIALOGUE_ROWS + row,
                        (Cell){ .tile = (u16)tile, .palette = LETTER_PALETTE, .priority = 1 });
            }
        }
    }
}
