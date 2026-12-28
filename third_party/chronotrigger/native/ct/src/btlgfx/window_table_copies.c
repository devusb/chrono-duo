/* window_table_copies.c: a window that stays as it was. */
#include "btlgfx/btlgfx_screen.h"

/*
 * @routine CE:E000 BattleGfxRepeatWindow
 * WHAT IT DOES: Gives one window the shape it had in the frame before.
 */
void BattleGfxRepeatWindow(unsigned window)
{
    for (int line = battle_first_line(); line <= battle_last_line(); line++) {
        *window_row(window, line) = *window_row_before(window, line);
    }
}
