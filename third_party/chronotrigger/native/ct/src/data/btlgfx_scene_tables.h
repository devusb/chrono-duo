/* btlgfx_scene_tables.h: the living background of the last battle: its pictures, the colours that run through it. */
#ifndef CT_BTLGFX_SCENE_TABLES_H
#define CT_BTLGFX_SCENE_TABLES_H

#include "data/data.h"
#include "video/picture.h"

enum { SCENE_PICTURES = 5, SCENE_SHEETS = 4, SCENE_SHEET_TILES = 128, SCENE_FIRST_TILE = 0x100, SCENE_MAP_CELLS = 32,
       SCENE_COLOUR_SETS = 9, SCENE_WAVE_LINES = 32,
       SCENE_AROUND = 28, SCENE_WIDE_CELLS = SCENE_MAP_CELLS + 2 * SCENE_AROUND };
/* The numbers of a picture's sheets in ground_sheets (data/field_places_tables.h), which are the ground's tiles from
   SCENE_FIRST_TILE on. */
extern const u8 (*scene_pictures)[SCENE_SHEETS];
extern const Cell (*last_battle_maps)[SCENE_MAP_CELLS][SCENE_MAP_CELLS];      /* of layer 2, over and over */
/* The same for a wide picture: SCENE_AROUND cells more on the left and on the right, with other things of its time. Their
   tiles go to SCENE_SIDE_TILES (last_battle_scene.c). */
extern const Cell (*scene_wide_maps)[SCENE_MAP_CELLS][SCENE_WIDE_CELLS];
extern BlockSet scene_side_art;
extern const u16 (*scene_colours)[3][16];       /* palettes 2 to 4 of each picture */
extern const u16 (*scene_other_colours)[16];    /* the same three of the other picture (BattleGfxLoadScenePalettes) */

/* The fourteen colours that run through the palettes 5 to 7, by the eighths of life that the first enemy has left;
   in 8, the first to be seen, the place itself has them. And where in a set each of the three palettes begins, by
   LivingScene.count. */
extern const u16 (*scene_colour_sets)[14];
extern const u8 (*scene_starts)[14];
extern const s8 (*scene_waves)[2];      /* 32 lines: across, down; the wave goes on by a line every fourth frame */

#endif
