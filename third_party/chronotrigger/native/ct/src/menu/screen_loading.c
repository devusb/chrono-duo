/* screen_loading.c: the menus' tiles and colours. */
#include <string.h>

#include "menu/menu_core.h"
#include "menu/menu_settings.h"

TileSet menu_tiles = TILES(16, MENU_TILES);
TileSet menu_front_tiles = TILES(4, MENU_FRONT_TILES);
TileSet menu_sprite_tiles = TILES(16, MENU_SPRITE_TILES);

void MenuColours(unsigned first, const u16 *colours, unsigned count)
{
    memcpy(&picture.colours[first], colours, count * sizeof *colours);
}

/*
 * @routine C2:968D MenuLoadPictures
 * WHAT IT DOES: Loads what is there when the menus open: letters, windows, small pictures, faces, the numbers of the
 * shops and the hand, and the colours that are the same for all screens. Every kind has tiles of its own, so that no
 * screen has to load any. Last come the tiles and colours of the player's window design.
 */
void MenuLoadPictures(void)
{
    tiles_write(&menu_tiles, TILES_LOADED, menu_loaded_tiles, LOADED_TILES);
    for (unsigned face = 0; face < FACES; face++) {
        tiles_write(&menu_tiles, TILES_FACES + face * FACE_TILES, menu_face_tiles[face], FACE_TILES);
    }
    tiles_write(&menu_tiles, TILES_SHOP_NUMBERS, menu_shop_number_tiles, SHOP_NUMBER_TILES);
    tiles_write(&menu_tiles, TILES_MODE, menu_mode_tiles, MODE_TILES);
    tiles_write(&menu_front_tiles, FRONT_LOADED, menu_loaded_front_tiles, LOADED_FRONT_TILES);
    tiles_write(&menu_front_tiles, FRONT_EXCHANGE, menu_exchange_tiles, EXCHANGE_TILES);
    tiles_write(&menu_sprite_tiles, 0, menu_loaded_sprite_tiles, LOADED_SPRITE_TILES);
    MenuColours(0, menu_first_colours, COUNT(picture.colours));
    MenuSettingsLoadWindow();
}
