/*
 * btlgfx_figures_tables.h: numbers that the figures of a battle go by: how states show, colours that glow, hops, walks
 * and bounces, what the special enemies ask for. Tiles, poses and animations are in data/field_figures_tables.h.
 */
#ifndef CT_BTLGFX_FIGURES_TABLES_H
#define CT_BTLGFX_FIGURES_TABLES_H

#include "data/btlgfx_effects_tables.h"
#include "data/data.h"

/* ---- states ---- */

/* Which state shows how, the first in this list that a fighter has (fighter_states.c). */
enum { STATE_LOOK_ROWS = 16 };
typedef struct StateLook {
    u8 row;                             /* StateRow of the states; from 5 on GearRow, the row less 5 */
    u8 bits;
    u8 look;                            /* the way it shows: BattleFigure.look_wanted */
    u8 pose;                            /* 0xFF: his own */
} StateLook;
extern const StateLook *state_looks;    /* STATE_LOOK_ROWS */

/* A mark beside a fighter: four pictures, a large sprite each. */
enum { STATE_MARKS = 8 };
typedef struct MarkSprite {
    s8 x, y;                            /* from his place */
    u16 tile;                           /* in COMMON_TILES */
    u8 second_palette;                  /* 0 PALETTE_MARKS, 1 PALETTE_MARKS_2 */
    u8 end;
} MarkSprite;
_Static_assert(sizeof(MarkSprite) == 6, "as the converter writes it");
extern const MarkSprite (*state_marks)[4];     /* by BattleFigure.mark.kind */
extern const u8 *state_mark_frames;     /* 7: frames a picture stays; the ways of a state take them by number */

enum { GLOW_STEPS = 62, GLOWS = 14 };
extern const u16 (*glow_colours)[GLOW_STEPS];   /* by look */
extern const u16 *state_figure_colours; /* 2: what a member's figure takes on in one of the states */

/* ---- colours ---- */

extern const u16 *pointer_colours;      /* GLOW_STEPS */
extern const u16 (*mark_colours)[3];    /* 13 to 15 of PALETTE_MARKS and PALETTE_MARKS_2 */
extern const u16 (*number_colours)[4];  /* 0 to 3 of PALETTE_LOSS and PALETTE_GAIN */
extern const u16 *panel_colours;        /* 13 to 15 of PALETTE_HANDS */

/* ---- moves ---- */

enum { HOPS = 32, HOP_STEPS = 8, BOUNCE_STEPS = 56 };
typedef struct HopStep { s8 x, y; } HopStep;
extern const HopStep (*hop_ways)[HOP_STEPS];    /* by hop: walk_paths.c picks it */
extern const s8 (*number_bounces)[BOUNCE_STEPS];        /* the usual one, and BattleFigure.number_bounces_low */
extern const u8 (*fallen_pictures)[4];  /* by character and Facing */

/* Walks round what stands in the way (walk_paths.c), from square to square. A square's neighbour is so far on in the
   map of 16 by 16. */
typedef struct PathTurn { u8 way_back, facing; } PathTurn;
extern const PathTurn *path_turns;      /* by hop */
typedef struct PathLook { s8 ahead, side, other_side, end, corner_side, corner_other_side; } PathLook;
extern const PathLook *path_looks;      /* by the way he goes, 0 to 3 */
extern const u8 *strikes_from_near;     /* 7, by character: he goes up to the target with any weapon */

typedef struct EnemyMove {
    u8 frames;                          /* which part of his animation: 0 stands, 1 walks, 2 the third one */
    u8 routine;                         /* enemy_wander.c's */
} EnemyMove;
extern const EnemyMove *enemy_moves;    /* 26, by WantedMove */

typedef struct SpeedStep { u8 dots, delay; } SpeedStep;
extern const SpeedStep *speed_steps;    /* 8, by the speed that scripts give */
extern const u8 (*walk_pauses)[4];      /* by half the delay and half the speed of his walk: frames he rests */

/* ---- shakes, flashes, and how an enemy vanishes ---- */

extern const u8 (*shake_frames)[8];     /* frames between two distances, and between two steps of the strength */
extern const u8 (*shake_layers)[4];     /* ShakeLayers across, and down */
typedef struct DissolveFade { u8 kind; ColourChange change; } DissolveFade;
extern const DissolveFade *dissolve_fade;       /* one: the place's colours meanwhile; kind in the upper four bits */
extern const u8 *dissolve_steps;        /* 8: from one dot of a tile to the next that vanishes */
typedef struct FlashTime { u8 clock, frames; } FlashTime;      /* of ColourChange */
extern const FlashTime (*flash_times)[2];       /* 8: of the place's colours and of the sprites' */
extern const u8 (*flash_steps)[2];              /* 8: ColourChange.step of both */

/* ---- enemies ---- */

enum { SPECIAL_ENEMIES = 10, WISH_NO_ESCAPE = 3, WISH_JOINED = 4 };
typedef struct SpecialEnemyWish {
    u16 kind;                           /* the enemy's */
    u8 wish;                            /* WISH_, else SpecialEnemy.kind */
    u8 first_colour;                    /* and .first_colour */
} SpecialEnemyWish;
extern const SpecialEnemyWish *special_enemies;
extern const u8 *enemy_names_hidden;    /* 251, by kind: not 0: the help line does not say which of several he is */

#endif
