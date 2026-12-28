/* battle_start_vram.c: the art that every battle has, and its windows as they are at first. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_windows_tables.h"

void BattleGfxLoadLetters(void)
{
    tiles_write(&field_over_tiles, FIELD_OVER_LETTERS, battle_font, BATTLE_LETTERS);
    tiles_write(&effect_layer_tiles, EFFECT_LAYER_LETTERS, battle_font, BATTLE_LETTERS);
}

/* The band's letters are tiles of their own, which the text program draws: these cells show them. */
static void make_band(void)
{
    enum { UPPER_ROW = MAP_ROW_MESSAGE - FIELD_BATTLE_ROWS + 1, LOWER_ROW };

    for (unsigned column = 0; column < MESSAGE_COLUMNS; column++) {
        battle_text_put(UPPER_ROW, column, text_cell((u8)(MESSAGE_UPPER - FIELD_OVER_LETTERS + column), TEXT_WHITE));
        battle_text_put(LOWER_ROW, column, text_cell((u8)(MESSAGE_LOWER - FIELD_OVER_LETTERS + column), TEXT_WHITE));
        for (unsigned row = 0; row < 3; row++) {
            map_put(&field_maps[LAYER_1], column, MAP_ROW_MESSAGE_FRAME + row, message_frame[row][column]);
        }
    }
}

void BattleGfxClearWindows(void)
{
    enum { ROWS = 32 };
    Cell blank = text_cell(LETTER_BLANK, TEXT_WHITE);

    for (unsigned column = 0; column < WINDOW_COLUMNS; column++) {
        for (unsigned row = 0; row < ROWS; row++) {
            battle_text_put(row, column, blank);
            map_put(&field_maps[LAYER_1], column, FIELD_BATTLE_ROWS + row, (Cell){ 0 });
        }
        for (unsigned row = 0; row < WINDOW_ROWS; row++) {
            for (WindowPage page = PAGE_PANEL; page < WINDOW_PAGES; page++) {
                window_text[page][row][column] = blank;
            }
            window_frame[row][column] = window_frames[FRAME_PANEL][row][column];
        }
    }
    make_band();
    BattleGfxShowWindowFrame();
}

/*
 * @routine CC:E000 BattleGfxStartVramStep, CC:E22E BattleGfxSendMarkerTiles
 * WHAT IT DOES: Loads the art that every battle needs: the font for both sets of layer 3, and the sprites' common
 *   tiles: the hand and the marker, the shadow, the digits and the marks of the states. The effect sprites have those
 *   tiles again among their own.
 */
void BattleGfxStartVram(void)
{
    tiles_clear(&battle_sprite_tiles, 0, BATTLE_SPRITE_TILES);
    tiles_write(&battle_sprite_tiles, COMMON_TILES, battle_common_tiles, BATTLE_COMMON_TILES);
    tiles_write(&battle_sprite_tiles, EFFECT_TILES, battle_common_tiles, BATTLE_COMMON_TILES);
    tiles_clear(&effect_layer_tiles, 0, EFFECT_LAYER_TILES_COUNT);
    BattleGfxLoadLetters();
}
