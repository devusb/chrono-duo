/* engine_start.c: the picture as a world map has it. */
#include <string.h>

#include "world/world_map.h"

u8 world_shown;

/*
 * @routine C2:0043 WorldSetRegisters
 * @routine C2:012F WorldClearVariables
 *
 * WHAT IT DOES: Gives the picture all that a world map begins with: layers 1 and 2 for the world, layer 3 in front of
 * all, no windows, no mathematics; dark.
 *
 * HOW: The world's own maps go round at their edges, so a window of any shape is full of it.
 */
void WorldSetScreen(void)
{
    enum { MODE_OF_WORLDS = 1, SMALL = 16, LARGE = 32 };

    picture_reset();
    picture.off = false;
    picture.brightness = 0;
    picture.wide = true;
    picture.tall = true;
    picture.mode = MODE_OF_WORLDS;
    picture.layer_3_front = true;
    for (unsigned layer = 0; layer < 2; layer++) {
        picture.layer[layer].tiles = &world_ground_tiles;
        picture.layer[layer].map = &world_layer_maps[layer];
    }
    picture.layer[LAYER_3].tiles = &world_layer_3_tiles;
    picture.layer[LAYER_3].map = &world_layer_3_map;
    picture.sprite_tiles = &world_sprite_tiles;
    picture.sprite_small = SMALL;
    picture.sprite_large = LARGE;
    picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.sub = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    for (unsigned window = 0; window < 2; window++) {
        picture.window[window].left = 1;
        picture.window[window].right = 0;
    }
    world_shown = SHOWS_WORLD;
}
