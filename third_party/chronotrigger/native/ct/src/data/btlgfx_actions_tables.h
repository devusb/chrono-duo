/*
 * btlgfx_actions_tables.h: what a battle's actions look like: the look of each weapon, technique, item and enemy's
 * attack, the animation scripts, the lists of frames that the effect sprites play, the lists of colours, and how a
 * picture of an effect sprite is made of large sprites.
 */
#ifndef CT_BTLGFX_ACTIONS_TABLES_H
#define CT_BTLGFX_ACTIONS_TABLES_H

#include "data/data.h"

enum { NO_LAYER_EFFECT = 0xFF };

typedef struct ActionArt {
    u16 script;                         /* action_script_heads; of a weapon the bearer's, character_attack_scripts */
    u16 layouts;                        /* the set of effect_layouts */
    u16 colours;                        /* the first step of its list in action_colours */
    u16 frames;                         /* action_frame_sets */
    u8 pictures, pictures_2;            /* the first of the four and of the two sets of sprite tiles
                                           (effect_sprite_tiles) */
    u8 layer_effect;                    /* the screen's (effect_records), or NO_LAYER_EFFECT */
} ActionArt;
_Static_assert(sizeof(ActionArt) == 12, "as the converter writes it");

/* The three looks of a blow with a weapon, and the characters' three scripts for them. */
typedef enum BlowLook { BLOW_FROM_AFAR, BLOW_NEAR, BLOW_CRITICAL, BLOW_LOOKS } BlowLook;
enum { WEAPON_LOOKS = 95, PARTY_TECHNIQUE_LOOKS = 128, ITEM_LOOKS = 32, FIRST_ITEM_LOOK = 0xBC,
       ENEMY_ATTACK_LOOKS = 256, ENEMY_TECHNIQUE_LOOKS = 256 };
extern const ActionArt (*weapon_looks)[BLOW_LOOKS];     /* by weapon */
extern const u8 (*character_attack_scripts)[7];         /* by BlowLook and character */
extern const ActionArt *party_technique_looks;
extern const ActionArt *item_looks;                     /* by the item's number less FIRST_ITEM_LOOK */
extern const ActionArt (*enemy_attack_looks)[2];        /* by the enemy's kind: its first attack and its second */
extern const ActionArt *enemy_technique_looks;
extern const u8 (*weapon_sounds)[2];                    /* the two sounds of each, SOUND_NO_EFFECT for none */
extern const u16 (*weapon_colours)[3];                  /* colours 13 to 15 of its bearer's palette */

/* ---- scripts ---- */

/* Where each of a script's parts begins in action_scripts: its first set, and the set that is played when the action
   goes another way (battle_action.second_look). */
enum { SCRIPT_NO_PART = 0xFFFFFFFF, COMMON_PIECES = 78 };
typedef struct ActionScriptHead { u32 parts[2][16]; } ActionScriptHead;
extern const u8 *action_scripts;
extern const ActionScriptHead *action_script_heads;
extern const u32 *script_common_pieces;                 /* places in action_scripts */

/* ---- frames ---- */

enum { FRAME_LIST_ENDS = 0x80 | 0x20, FRAME_LIST_MIDDLE = 0x40 };
typedef struct ActionFrame {
    u8 picture;                         /* a layout: 0 to 31 of the action's set, or with `single` one of the
                                           SINGLE_PIECES */
    s8 x, y;                            /* from the sprite's place */
    u8 frames;                          /* it stays */
    bool single;
    u8 mark;                            /* not 0: the last of the list, or of the part of the list for one facing */
} ActionFrame;
_Static_assert(sizeof(ActionFrame) == 6, "as the converter writes it");
typedef struct ActionFrameSet {
    u32 first[16];                      /* of each list, in action_frames */
    u8 steps_a_facing[16];              /* of a list that is there for all four facings, else 0 */
} ActionFrameSet;
extern const ActionFrame *action_frames;
extern const ActionFrameSet *action_frame_sets;

/* ---- colours ---- */

typedef struct ActionColour {
    u8 set;                             /* of effect_large_colours or effect_small_colours */
    u8 quarter;                         /* the first colour, 0, 4, 8 or 12, before the first one that is written: always in
                                           the line of the action itself */
    bool large;
    u8 unused;
} ActionColour;
extern const ActionColour *action_colours;
extern const u16 (*effect_small_colours)[3];            /* 128 */
extern const u16 (*effect_large_colours)[7];            /* 128 */
enum { FIGHTER_COLOUR_SETS = 32 };
extern const u16 (*fighter_effect_colours)[12];         /* those a figure takes on: colours 1 to 12 */

/* ---- the pictures of effect sprites ---- */

enum { SINGLE_PIECES = 16, LAYOUTS_IN_SET = 32 };
typedef struct EffectPiece {            /* a large sprite */
    u8 x, y;                            /* from the sprite's place, moved by ActionFrame.x and y */
    u16 tile;                           /* as the original's sprites: 0x100 the first of the action's own */
    u8 palette, priority;               /* the battle's sprites' own priority is added */
    bool hflip, vflip;
} EffectPiece;
_Static_assert(sizeof(EffectPiece) == 8, "as the converter writes it");
typedef struct EffectLayout { u16 first, count; } EffectLayout;         /* in effect_pieces */
extern const EffectPiece *effect_pieces;
extern const EffectLayout *effect_layouts;              /* first the single ones, then by sets */

/* The layout of an effect sprite's picture: 0 to 31 of the action's set, from 32 on the single ones. */
static inline const EffectLayout *effect_layout(unsigned set, unsigned picture)
{
    return picture >= LAYOUTS_IN_SET ? &effect_layouts[picture - LAYOUTS_IN_SET]
                                     : &effect_layouts[SINGLE_PIECES + set * LAYOUTS_IN_SET + picture];
}

void data_bind_btlgfx_actions(void);

#endif
