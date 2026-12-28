/*
 * btlgfx_effects_tables.h: the art of a battle's effects and what moves it: the tiles of the effect sprites, and for
 * the effects over the whole screen their tiles, pictures, colours and scripts, with the shapes and curves they use.
 */
#ifndef CT_BTLGFX_EFFECTS_TABLES_H
#define CT_BTLGFX_EFFECTS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- sprites ---- */

enum { EFFECT_SPRITE_SETS = 256, EFFECT_SET_TILES = 32 };
extern const Tile (*effect_sprite_tiles)[EFFECT_SET_TILES];     /* by set: two rows of 16 */

/* ---- effects over the whole screen ---- */

enum { SCREEN_EFFECTS = 139, EFFECT_SCREEN_SETS = 128, EFFECT_COLOUR_SETS = 71, EFFECT_NONE = 0xFF };
extern const Tile (*effect_screen_tiles)[EFFECT_SET_TILES];     /* two rows of 16, of 4 colours */

typedef struct EffectRecord {
    u8 scripts[2];                      /* EFFECT_NONE */
    u8 colours[2];                      /* sets for colours 25 to 27 and 29 to 31; EFFECT_NONE */
    u16 first_set;                      /* of effect_screen_tiles; it and the seven behind it are the 256 tiles */
    u16 maps;                           /* how many pictures it has */
} EffectRecord;
_Static_assert(sizeof(EffectRecord) == 8, "as the converter writes it");
extern const EffectRecord *effect_records;
extern const u16 (*effect_colours)[3];

/* The pictures of an effect, one behind the other: 16 rows of 16 cells, each cell a square of 16 by 16 dots, which is
   made of the cell's tile, the next one, and those 16 further on. */
enum { EFFECT_PICTURE_SIDE = 16 };
typedef struct EffectPicture { Cell cells[EFFECT_PICTURE_SIDE][EFFECT_PICTURE_SIDE]; } EffectPicture;
extern BlockSet effect_maps;            /* by effect */
static inline const EffectPicture *effect_picture(unsigned effect, unsigned n)
{
    return (const EffectPicture *)(const void *)block(&effect_maps, effect).at + n;
}

/* What some effects have beside each of their pictures, where a window sees more than the original's screen: for the
   quarter on the left and for one or more on the right, all of one picture after those of another. */
extern BlockSet effect_side_maps;       /* by effect; most have none */
static inline unsigned effect_sides(unsigned effect)
{
    unsigned count = effect_records[effect].maps;

    return count == 0 ? 0 : block(&effect_side_maps, effect).size / (unsigned)sizeof(EffectPicture) / count;
}
static inline const EffectPicture *effect_side_picture(unsigned effect, unsigned n, unsigned side)
{
    return (const EffectPicture *)(const void *)block(&effect_side_maps, effect).at + n * effect_sides(effect) + side;
}

/* The scripts (screen_script.c). A place in the code, for a jump or a call, is counted from its beginning. */
enum { SCREEN_SCRIPT_COUNT = 148, SCREEN_OPCODES = 122 };
extern const u8 *screen_script_code;
extern const u16 *screen_script_starts;         /* by script: the byte with its pace, and the first step behind it */
extern const u8 *screen_opcode_operands;        /* bytes of operands, by the opcode less 0x80 */

/* ---- curves and shapes ---- */

enum { FALL_STEPS = 124 };
extern const s8 *fall_curve;                    /* a step of a fall or a bounce, frame by frame */
extern const u8 (*screen_edge_points)[2];       /* 256 points round the edge of the screen: across, down */
extern const u8 *battle_sines;                  /* 256 to the circle, without the sign, 255 the highest */
typedef struct ModelCorner { s8 across, down, depth, end; } ModelCorner;
extern const ModelCorner (*triangle_models)[4]; /* 7 models of three corners */

/* ---- changes of the colours: orders for the place's moving colours (field/field_colours.h), without their kind ----
   */

typedef struct ColourChange {           /* as the fields of MovingColours */
    u8 first, count, step, clock, frames;
    u8 parts;                           /* as scripts give it: colour_parts_dark and colour_parts_light */
    u8 level, end_level;
} ColourChange;
_Static_assert(sizeof(ColourChange) == 8, "as the converter writes it");
typedef enum SceneFade { SCENE_FADES_OUT, SCENE_FADES_BACK } SceneFade;
extern const ColourChange (*scene_fades)[2];    /* 0 to 3: by the scene's form (screen_effect_start.c); by SceneFade */
extern const ColourChange (*flash_kinds)[2];    /* 0 to 3: the kind; of the place's colours and of the sprites' */

#endif
