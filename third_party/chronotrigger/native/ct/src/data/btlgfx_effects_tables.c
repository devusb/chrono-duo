/* btlgfx_effects_tables.c: the art and the scripts of a battle's effects, bound to their sections. */
#include "data/btlgfx_effects_tables.h"

const Tile (*effect_sprite_tiles)[EFFECT_SET_TILES];
const Tile (*effect_screen_tiles)[EFFECT_SET_TILES];
const EffectRecord *effect_records;
const u16 (*effect_colours)[3];
BlockSet effect_maps, effect_side_maps;
const u8 *screen_script_code;
const u16 *screen_script_starts;
const u8 *screen_opcode_operands;
const s8 *fall_curve;
const u8 (*screen_edge_points)[2];
const u8 *battle_sines;
const ModelCorner (*triangle_models)[4];
const ColourChange (*scene_fades)[2];
const ColourChange (*flash_kinds)[2];

void data_bind_btlgfx_effects(void)
{
    DATA_BIND(effect_sprite_tiles, "effect_sprite_tiles", EFFECT_SPRITE_SETS);
    DATA_BIND(effect_screen_tiles, "effect_screen_tiles", EFFECT_SCREEN_SETS);
    DATA_BIND(effect_records, "effect_records", SCREEN_EFFECTS);
    DATA_BIND(effect_colours, "effect_colours", EFFECT_COLOUR_SETS);
    effect_maps = data_blocks("effect_maps", SCREEN_EFFECTS);
    effect_side_maps = data_blocks("effect_side_maps", SCREEN_EFFECTS);
    DATA_BIND(screen_script_code, "screen_script_code", 0);
    DATA_BIND(screen_script_starts, "screen_script_starts", SCREEN_SCRIPT_COUNT);
    DATA_BIND(screen_opcode_operands, "screen_opcode_operands", SCREEN_OPCODES);
    DATA_BIND(fall_curve, "fall_curve", FALL_STEPS);
    DATA_BIND(screen_edge_points, "screen_edge_points", 256);
    DATA_BIND(battle_sines, "battle_sines", 256);
    DATA_BIND(triangle_models, "triangle_models", 7);
    DATA_BIND(scene_fades, "scene_fades", 4);
    DATA_BIND(flash_kinds, "flash_kinds", 4);
}
