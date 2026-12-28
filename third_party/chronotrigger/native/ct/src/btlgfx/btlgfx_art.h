/*
 * btlgfx_art.h: what a battle's picture is made of: the tiles and the palettes of its sprites, and the set and the map
 * that a screen effect has.
 *
 * Nobody shares. Each fighter has room for the whole of the largest picture, an action's sprites have a room and so
 * have the digits, marks and hands that every battle needs, so no picture waits for its turn and nothing that begins
 * writes over what is still seen. The same goes for palettes: the first eight are what scripts and fades know by their
 * numbers, those behind them (picture.more_colours) are the battle's own, which no effect touches.
 */
#ifndef CT_BTLGFX_ART_H
#define CT_BTLGFX_ART_H

#include "battle/fighters.h"
#include "data/field_figures_tables.h"
#include "field/field_video.h"
#include "video/picture.h"

/* ---- the sprites' tiles ---- */

enum {
    /* What every battle has, by the original's numbers: marks, digits, hands, the shadow. BattleGfxStartVram fills it,
       and nothing after that writes to it. */
    COMMON_TILES = 0,
    /* An action's sprites, by the numbers that EffectPiece.tile has: the common ones again, and its own six sets. */
    EFFECT_TILES = 0x200, OWN_EFFECT_TILES = 0xC0,
    /* Each figure's picture: four rows of up to eight large sprites. There are two rooms for it, as for an object of
       the field: a new picture goes into the one that the list of sprites does not show. */
    FIGURE_TILES = 0x400, FIGURE_ROOM = 0x80,
    BATTLE_SPRITE_TILES = FIGURE_TILES + FIGHTERS * FIGURE_ROOMS * FIGURE_ROOM
};
_Static_assert(LOOK_SPRITES_MOST <= FIGURE_ROOM / 4, "a figure's whole picture fits");
extern TileSet battle_sprite_tiles;     /* picture.sprite_tiles for as long as the battle has the screen */

/* The large sprite `n` of a figure's picture in one of its rooms has these tiles: its first, the next, and the two
   sixteen further on. */
static inline u16 figure_tile(unsigned figure, unsigned room, unsigned n)
{
    return (u16)(FIGURE_TILES + (figure * FIGURE_ROOMS + room) * FIGURE_ROOM + n / 8 * 32 + n % 8 * 2);
}

/* ---- the sprites' palettes ---- */

enum {
    PALETTE_ACTION = 0,                 /* the action's own colours: colour loops and script_palettes.c */
    PALETTE_ENEMIES = 1,                /* 1 to 3, as the place loaded them for its enemies */
    PALETTE_ROUND = 4,                  /* a figure that takes on an effect's colours is drawn in this one */
    PALETTE_MEMBERS = 5,                /* 5 to 7. Scripts exchange 1 to 3 with these (BattleGfxSwapSpritePalettes) */
    /* From here on nobody's but theirs. No fade, flash or exchange goes over them. */
    PALETTE_HANDS = 8,                  /* 13 to 15 from panel_colours; 14 runs (pointer_colours) */
    PALETTE_LOSS, PALETTE_GAIN,         /* the digits over the figures, 1 to 3: number_colours */
    PALETTE_MARKS, PALETTE_MARKS_2,     /* the marks of states, 13 to 15: mark_colours */
    PALETTE_OWN,                        /* eight: an enemy for whom the place had no line left (its BattleFigure.palette
                                           is 0) has its colours here. They change as those of the first enemies' line
                                           do (BattleGfxOwnColours) */
    BATTLE_PALETTES = PALETTE_OWN + ENEMIES,
    BATTLE_MORE_COLOURS = (BATTLE_PALETTES - 8) * 16
};
static inline u16 *battle_palette(unsigned palette) { return &picture.more_colours[(palette - 8) * 16]; }

/* ---- an effect of the whole screen ---- */

/* While an effect has layer 3 (screen_effect.layers_taken) the layer has this set and this map in place of the
   place's, which stay as they are. The battle's letters and windows are in both. */
enum {
    EFFECT_LAYER_TILES = 0,             /* 256, by the numbers of effect_maps */
    EFFECT_LAYER_LETTERS = FIELD_OVER_LETTERS,      /* the font again, by the numbers it has in field_over_tiles */
    EFFECT_LAYER_TILES_COUNT = 512,
    EFFECT_MAP_CELLS = 256,             /* across: 2048 dots, laid out about the middle of the screen, so that it goes
                                           on for 896 dots beside the screen at each side. An effect's own picture is
                                           64 cells wide and as high, its four quarters 32 */
    EFFECT_PICTURE_ROWS = 64,           /* more than the tallest picture has with its margins */
    EFFECT_WINDOW_ROWS = 64,            /* the windows' rows, as those from FIELD_BATTLE_ROWS on in the field's maps */
    EFFECT_ROUND_ROWS = 128,            /* the picture again, for lines that come round */
    EFFECT_MAP_ROWS = 192
};
extern TileSet effect_layer_tiles;
extern TileMap effect_layer_map;

/* A cell of the windows' text, in both maps; `row` counts from FIELD_BATTLE_ROWS. */
void battle_text_put(unsigned row, unsigned column, Cell cell);

#endif
