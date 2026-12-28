/* epoch_dial_graphics.c: the dial's tiles, colours and objects. */
#include <string.h>

#include "world/world_craft.h"
#include "world/world_map.h"

enum { DIAL_SPRITE_TILES = 512 };
TileSet world_dial_sprite_tiles = TILES(16, DIAL_SPRITE_TILES);
TileSet world_dial_ground_tiles = TILES(256, 256);
TileMap world_dial_ground_map = MAP(DIAL_GROUND_SIDE, DIAL_GROUND_SIDE);

/*
 * @routine C2:72D8 WorldSendListedTiles
 */
void WorldEpochLoadDialSprites(void)
{
    u32 count = dial_sprite_tile_count < DIAL_SPRITE_TILES ? dial_sprite_tile_count : DIAL_SPRITE_TILES;

    tiles_write(&world_dial_sprite_tiles, 0, dial_sprite_tiles, count);
}

/*
 * @routine C2:71F9 WorldEpochUnpack
 * @routine C2:722C WorldEpochSendBackground
 * @routine C2:7254 WorldEpochSendTileMap
 * @routine C2:7361 WorldEpochSpreadDots
 * @routine C2:7389 WorldEpochLoadDial
 *
 * WHAT IT DOES: Loads the dial: its tiles, its ground, its colours, and the objects that make it: the needle, the
 * hand, the ground's ripple and the seven signs.
 */
void WorldEpochLoadDial(void)
{
    enum { COLOUR_WHITE_AT_FIRST = 209, WHITE = 0x7FFF };

    tiles_clear(&world_dial_sprite_tiles, 0, DIAL_SPRITE_TILES);
    WorldEpochLoadDialSprites();
    tiles_write(&world_dial_ground_tiles, 0, dial_ground_tiles, DIAL_GROUND_TILES);
    for (unsigned row = 0; row < DIAL_GROUND_SIDE; row++) {
        for (unsigned column = 0; column < DIAL_GROUND_SIDE; column++) {
            *map_at(&world_dial_ground_map, column, row) = (Cell){ .tile = dial_ground[row][column] };
        }
    }
    map_changed(&world_dial_ground_map, 0, DIAL_GROUND_SIDE);
    memcpy(picture.colours, dial_colours, sizeof picture.colours);
    picture.colours[COLOUR_WHITE_AT_FIRST] = WHITE;

    WorldStartObject(OBJECT_NEEDLE);
    WorldStartEngineScript(SCRIPT_DIAL_HAND);
    WorldStartEngineScript(SCRIPT_DIAL_COLOURS);
    WorldStartObject(OBJECT_RIPPLE);
    for (u8 era = 0; era < ERAS; era++) {
        WorldStartObject(OBJECT_SIGN)->numbers[0] = era;
    }
    WorldStartEngineScript(SCRIPT_DIAL_IN);
}
