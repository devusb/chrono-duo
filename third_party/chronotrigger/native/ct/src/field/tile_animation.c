/*
 * tile_animation.c: the moving tiles of a place. There are up to twelve such places in its tile set. Each goes through
 * eight pictures of four tiles, and each picture has its own time to stand.
 */
#include <string.h>

#include "field/field.h"
#include "field/field_frame.h"

static bool latter_half;                /* which half of the slots has its turn */

static unsigned tile_set(void)
{
    enum { SETS = 64 };

    return place_record->tile_set % SETS;
}

/*
 * @routine FD:DE98 FieldLoadTileAnimations, FD:FFFA FieldLoadTileAnimationsEntry
 * WHAT IT DOES: Gets the moving tiles of the place that was just entered ready: their clocks begin, and their speeds
 *   are those of the place's tile set until a script changes them.
 */
void FieldLoadTileAnimations(void)
{
    const MovingTile *own = place_moving_tiles[tile_set()];

    for (unsigned slot = 0; slot < MOVING_TILES; slot++) {
        moving_tiles[slot].clock = 0;
        memcpy(moving_tiles[slot].speeds, own[slot].speeds, sizeof moving_tiles[slot].speeds);
    }
}

/*
 * @routine FD:E022 FieldMoveTiles, FD:FFFD FieldMoveTilesEntry
 * WHAT IT DOES: Shows the present pictures of half of the moving tiles, the other half at the next call, and lets their
 *   clocks go on. Three bits of a clock are the step.
 */
void FieldMoveTiles(void)
{
    enum { HALF = MOVING_TILES / 2, STEP_SHIFT = 9 };
    const Tile *sheet = (const Tile *)(const void *)block(&moving_tile_sheets, tile_set()).at;
    const MovingTile *own = place_moving_tiles[tile_set()];
    unsigned first;

    latter_half = !latter_half;
    first = latter_half ? HALF : 0;
    for (unsigned slot = first; slot < first + HALF; slot++) {
        MovingTileState *state = &moving_tiles[slot];
        unsigned step = state->clock >> STEP_SHIFT & (MOVING_TILE_STEPS - 1);
        const Tile *shown;

        if (own[slot].tile == NO_MOVING_TILE) {
            continue;
        }
        shown = sheet + own[slot].pictures[step];
        state->clock = (u16)(state->clock + state->speeds[step]);
        if (memcmp(tile_at(&field_ground_tiles, own[slot].tile), shown, MOVING_TILE_GROUP * sizeof *shown) != 0) {
            tiles_write(&field_ground_tiles, own[slot].tile, shown, MOVING_TILE_GROUP);
        }
    }
}
