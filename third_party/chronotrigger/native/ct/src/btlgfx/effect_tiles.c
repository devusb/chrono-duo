/* effect_tiles.c: brings the tiles of a screen effect and of an action's sprites to where they are shown from. */
#include "btlgfx/btlgfx_screen.h"

/*
 * @routine CD:11B8 BattleGfxLoadEffectRecord, CD:11E4 BattleGfxBuildTileSet
 * WHAT IT DOES: Loads the 256 tiles of a screen effect: eight sets, one behind the other from the one its record names.
 * HOW: Four of them, which stand for an empty cell, are cleared whatever the sets have there.
 */
void BattleGfxLoadEffectTiles(unsigned number)
{
    enum { SETS = 8, ROW = 16, EMPTY = 0xEE, EMPTY_TILES = 2 };
    unsigned first = effect_records[number].first_set;

    for (unsigned n = 0; n < SETS; n++) {
        tiles_write(&effect_layer_tiles, EFFECT_LAYER_TILES + n * EFFECT_SET_TILES,
                    effect_screen_tiles[(first + n) % EFFECT_SCREEN_SETS], EFFECT_SET_TILES);
    }
    tiles_clear(&effect_layer_tiles, EFFECT_LAYER_TILES + EMPTY, EMPTY_TILES);
    tiles_clear(&effect_layer_tiles, EFFECT_LAYER_TILES + EMPTY + ROW, EMPTY_TILES);
}

/*
 * @routine CD:132E BattleGfxLoadSpriteSets, CD:1368 BattleGfxBuildSpriteSet
 * WHAT IT DOES: Loads sets of 32 sprite tiles, one behind the other, into some of the six places that an action has.
 *   They are behind the tiles that all battles have.
 */
static void BattleGfxLoadSpriteSets(u8 set, unsigned place, unsigned end)
{
    for (; place < end; place++, set++) {
        tiles_write(&battle_sprite_tiles, EFFECT_TILES + OWN_EFFECT_TILES + place * EFFECT_SET_TILES, effect_sprite_tiles[set],
                    EFFECT_SET_TILES);
    }
}

enum { FIRST_PLACES = 4, SPRITE_PLACES = 6 };

/*
 * @routine CD:1323 BattleGfxLoadFourSpriteSets
 * WHAT IT DOES: Loads four sets of sprite tiles into the first four places.
 */
void BattleGfxLoadFourSpriteSets(u8 set)
{
    BattleGfxLoadSpriteSets(set, 0, FIRST_PLACES);
}

/*
 * @routine CD:1314 BattleGfxLoadTwoSpriteSets
 * WHAT IT DOES: Loads two sets of sprite tiles into the last two places.
 */
void BattleGfxLoadTwoSpriteSets(u8 set)
{
    BattleGfxLoadSpriteSets(set, FIRST_PLACES, SPRITE_PLACES);
}
