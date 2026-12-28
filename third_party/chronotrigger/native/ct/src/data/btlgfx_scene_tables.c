/* btlgfx_scene_tables.c: the living background of the last battle, bound to its sections. */
#include "data/btlgfx_scene_tables.h"

const u8 (*scene_pictures)[SCENE_SHEETS];
const Cell (*last_battle_maps)[SCENE_MAP_CELLS][SCENE_MAP_CELLS];
const Cell (*scene_wide_maps)[SCENE_MAP_CELLS][SCENE_WIDE_CELLS];
BlockSet scene_side_art;
const u16 (*scene_colours)[3][16];
const u16 (*scene_other_colours)[16];
const u16 (*scene_colour_sets)[14];
const u8 (*scene_starts)[14];
const s8 (*scene_waves)[2];

void data_bind_btlgfx_scene(void)
{
    DATA_BIND(scene_pictures, "scene_pictures", SCENE_PICTURES);
    DATA_BIND(last_battle_maps, "last_battle_maps", SCENE_PICTURES);
    DATA_BIND(scene_wide_maps, "scene_wide_maps", SCENE_PICTURES);
    scene_side_art = data_blocks("scene_side_art", SCENE_PICTURES);
    DATA_BIND(scene_colours, "scene_colours", SCENE_PICTURES);
    DATA_BIND(scene_other_colours, "scene_other_colours", 3);
    DATA_BIND(scene_colour_sets, "scene_colour_sets", SCENE_COLOUR_SETS);
    DATA_BIND(scene_starts, "scene_starts", 3);
    DATA_BIND(scene_waves, "scene_waves", SCENE_WAVE_LINES);
}
