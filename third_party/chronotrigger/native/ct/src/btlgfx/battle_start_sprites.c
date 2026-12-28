/* battle_start_sprites.c: the battle's sprites as it starts: their tiles and the palettes that are the battle's own. */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_figures_tables.h"

/* The palettes that no effect touches: the hands', the digits', the marks'. */
static void make_own_palettes(void)
{
    enum { LAST_THREE = 13 };

    memset(battle_palette(PALETTE_HANDS), 0, BATTLE_MORE_COLOURS * sizeof(u16));
    memcpy(&battle_palette(PALETTE_HANDS)[LAST_THREE], panel_colours, 3 * sizeof *panel_colours);
    memcpy(battle_palette(PALETTE_LOSS), number_colours[0], sizeof number_colours[0]);
    memcpy(battle_palette(PALETTE_GAIN), number_colours[1], sizeof number_colours[1]);
    memcpy(&battle_palette(PALETTE_MARKS)[LAST_THREE], mark_colours[0], sizeof mark_colours[0]);
    memcpy(&battle_palette(PALETTE_MARKS_2)[LAST_THREE], mark_colours[1], sizeof mark_colours[1]);
}

/* Whoever wears one of these makes the enemies' hit points visible to the party. */
static bool shows_enemy_life(u8 accessory)
{
    enum { SIGHT_SCOPE = 0xA4, RELIC = 0xB8 };

    return accessory == SIGHT_SCOPE || accessory == RELIC;
}

/*
 * @routine CC:ED87 BattleGfxStartSprites
 * WHAT IT DOES: Prepares the sprites of the battle: the art they all need and the palettes that are the battle's own.
 *   It also notes whether a member wears what shows the enemies' hit points.
 * HOW: Each figure has room for its largest picture and draws it with as many sprites as that has, so nothing of it is
 *   given out here.
 */
void BattleGfxStartSprites(void)
{
    BattleGfxStartVram();
    make_own_palettes();
    menu_sprite_count = 0;
    enemy_life_shown = false;
    for (unsigned member = 0; member < MEMBERS; member++) {
        if (figures[member].present && shows_enemy_life(fighters[member].accessory)) {
            enemy_life_shown = true;
        }
    }
    picture.sprite_tiles = &battle_sprite_tiles;
    picture.sprite_small = 8;
    picture.sprite_large = 16;
}
