/* world_dial_tables.h: the dial on which the Epoch's time is chosen, and the map of the whole era. */
#ifndef CT_WORLD_DIAL_TABLES_H
#define CT_WORLD_DIAL_TABLES_H

#include "data/data.h"
#include "data/world_script_tables.h"
#include "video/picture.h"

enum { ERAS = 7, DIAL_GROUND_SIDE = 32, DIAL_GROUND_TILES = 32, DIAL_LISTED_TILES = 64, NEEDLE_CORNERS = 3 };

typedef struct DialCorner { s8 x, y; } DialCorner;
typedef struct DialSign { u8 x, y; u8 lighting, darkening; } DialSign;  /* where it is; its picture scripts */

extern const Tile *dial_sprite_tiles;           /* for the sprite tiles from 0 on */
extern u32 dial_sprite_tile_count;
extern const u16 *dial_colours;                 /* 256 */
extern const u8 (*dial_ground)[DIAL_GROUND_SIDE];       /* the tile of each place, by row; over and over */
extern const Tile *dial_ground_tiles;
extern const u16 (*dial_places)[ERAS];          /* the place each era leads to; [1]: from late in the story on */
extern const s16 *dial_angles;                  /* by era: the needle's, 1024 to a turn */
extern const DialCorner *dial_needle;           /* its corners, before it is turned */
extern const DialSign *dial_signs;              /* by era */

enum { ERA_MAP_TURN_STEPS = 32 };
typedef struct EraMapSize { s16 across, down; } EraMapSize;
extern const Tile *era_map_sprite_tiles;        /* the party's mark, and the craft's: sprite tiles 0 and 2 */
extern const u16 *era_map_colours;              /* the first line of the sprites' */
extern const EraMapSize *era_map_sizes;         /* by step, for the matrix */
extern const u16 *era_map_name_places;          /* by world: the column where the era's name begins */
extern const u8 *era_map_names;                 /* by world: number in world_place_names */

#endif
