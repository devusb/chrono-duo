/* btlgfx_actions_tables.c: what a battle's actions look like, bound to its sections. */
#include "data/btlgfx_actions_tables.h"

const ActionArt (*weapon_looks)[BLOW_LOOKS];
const u8 (*character_attack_scripts)[7];
const ActionArt *party_technique_looks;
const ActionArt *item_looks;
const ActionArt (*enemy_attack_looks)[2];
const ActionArt *enemy_technique_looks;
const u8 (*weapon_sounds)[2];
const u16 (*weapon_colours)[3];
const u8 *action_scripts;
const ActionScriptHead *action_script_heads;
const u32 *script_common_pieces;
const ActionFrame *action_frames;
const ActionFrameSet *action_frame_sets;
const ActionColour *action_colours;
const u16 (*effect_small_colours)[3];
const u16 (*effect_large_colours)[7];
const u16 (*fighter_effect_colours)[12];
const EffectPiece *effect_pieces;
const EffectLayout *effect_layouts;

void data_bind_btlgfx_actions(void)
{
    DATA_BIND(weapon_looks, "weapon_looks", WEAPON_LOOKS);
    DATA_BIND(character_attack_scripts, "character_attack_scripts", BLOW_LOOKS);
    DATA_BIND(party_technique_looks, "party_technique_looks", PARTY_TECHNIQUE_LOOKS);
    DATA_BIND(item_looks, "item_looks", ITEM_LOOKS);
    DATA_BIND(enemy_attack_looks, "enemy_attack_looks", ENEMY_ATTACK_LOOKS);
    DATA_BIND(enemy_technique_looks, "enemy_technique_looks", ENEMY_TECHNIQUE_LOOKS);
    DATA_BIND(weapon_sounds, "weapon_sounds", WEAPON_LOOKS);
    DATA_BIND(weapon_colours, "weapon_colours", WEAPON_LOOKS);
    DATA_BIND(action_scripts, "action_scripts", 0);
    DATA_BIND(action_script_heads, "action_script_heads", 0);
    DATA_BIND(script_common_pieces, "script_common_pieces", COMMON_PIECES);
    DATA_BIND(action_frames, "action_frames", 0);
    DATA_BIND(action_frame_sets, "action_frame_sets", 0);
    DATA_BIND(action_colours, "action_colours", 0);
    DATA_BIND(effect_small_colours, "effect_small_colours", 128);
    DATA_BIND(effect_large_colours, "effect_large_colours", 128);
    DATA_BIND(fighter_effect_colours, "fighter_effect_colours", FIGHTER_COLOUR_SETS);
    DATA_BIND(effect_pieces, "effect_pieces", 0);
    DATA_BIND(effect_layouts, "effect_layouts", 0);
}
