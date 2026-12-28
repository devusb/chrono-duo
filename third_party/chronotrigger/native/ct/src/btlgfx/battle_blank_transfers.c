/* battle_blank_transfers.c: the battle's windows into the maps that the picture shows. */
#include "btlgfx/btlgfx_menus.h"

/*
 * @routine CF:FD02 BattleGfxAskPanelMap, CF:FD36 BattleGfxAskSpareMap, CF:FD6A BattleGfxAskCommandMap
 * WHAT IT DOES: Shows one of the windows' three pages of text: the panel, the techniques or the items.
 */
void BattleGfxShowWindowText(WindowPage page)
{
    for (unsigned row = 0; row < WINDOW_ROWS; row++) {
        for (unsigned column = 0; column < WINDOW_COLUMNS; column++) {
            battle_text_put(MAP_ROW_TEXT - FIELD_BATTLE_ROWS + row, column, window_text[page][row][column]);
        }
    }
}

/*
 * @routine CF:E300 BattleGfxBlankTransfers
 * WHAT IT DOES: Shows the windows' frame as it is now.
 */
void BattleGfxShowWindowFrame(void)
{
    for (unsigned row = 0; row < WINDOW_ROWS; row++) {
        for (unsigned column = 0; column < WINDOW_COLUMNS; column++) {
            map_put(&field_maps[LAYER_1], column, MAP_ROW_FRAME + row, window_frame[row][column]);
        }
    }
}
