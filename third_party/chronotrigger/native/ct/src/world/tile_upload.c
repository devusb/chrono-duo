/* tile_upload.c: the tiles and cells that a script has asked for go to where it wants them. */
#include "data/world_figures_tables.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

enum { SQUARE = 32 };                   /* cells: a part of layer 3's map, each way */

/*
 * One scene, that of the gate over the sea, is made for the console's screen alone: its map for layer 3 is one square,
 * and beside that the clouds of before are left; of layer 1 only the corner of the world that the screen shows has the
 * sea. Layer 2 has the same sea there and all round it. So the picture beside the screen: nothing in layer 3, and in
 * layer 1, where it is bare, what layer 2 has. A window without sides stays as it was.
 */
static void fill_beside_screen(Cell none)
{
    map_fill(&world_layer_3_map, SQUARE, 0, SQUARE, SQUARE, none);
    for (unsigned row = 0; row < WORLD_ROWS; row++) {
        for (unsigned column = 0; column < WORLD_COLUMNS; column++) {
            if (world_map.map[0][row / 2][column / 2] == 0) {
                map_put(&world_layer_maps[0], column, row, *map_at(&world_layer_maps[1], column, row));
            }
        }
    }
}

/* The cells of a map for layer 3 come in squares, the left one and then the right one. */
static void put_cells(unsigned first, unsigned from, unsigned count)
{
    Bytes cells = block(&world_layer_3_maps, world_map.asked);
    const Cell *cell = (const Cell *)(const void *)cells.at;
    unsigned there = cells.size / sizeof(Cell);

    if (from == 0) {
        WorldLoadLongLayer3(world_map.asked);
        if (there == SQUARE * SQUARE && view.margin > 0) {
            fill_beside_screen(cell[0]);
        }
    }
    for (unsigned n = from; n < there && n < from + count; n++) {
        unsigned to = first + n - from;

        map_put(&world_layer_3_map, to / (SQUARE * SQUARE) * SQUARE + to % SQUARE, to / SQUARE % SQUARE, cell[n]);
    }
}

/* Ten tiles: four patterns of dots, ever thicker, each twice, and two that are full. */
static void put_pattern(TileSet *set, unsigned first, unsigned from, unsigned count)
{
    enum { PATTERN_COPIES = 2, FULL = DOT_PATTERNS * PATTERN_COPIES, ALL = FULL + PATTERN_COPIES };
    enum { DOT_COLOUR = 1, FULL_COLOUR = 15 };

    for (unsigned n = from; n < ALL && n < from + count; n++) {
        Tile tile;

        for (unsigned y = 0; y < 8; y++) {
            for (unsigned x = 0; x < 8; x++) {
                bool dot = n < FULL && (world_dot_patterns[n / PATTERN_COPIES][y] << x & 0x80) != 0;

                tile.dots[y][x] = n >= FULL ? FULL_COLOUR : dot ? DOT_COLOUR : 0;
            }
        }
        tiles_write(set, first + n - from, &tile, 1);
    }
}

/*
 * @routine C2:17D2 WorldScriptSendTiles
 * @routine C2:10BF WorldScriptUpload
 * @routine C2:1CF5 WorldUploadRun
 * @routine C2:1D06 WorldUploadStart
 * @routine C2:1D4C WorldUploadPart
 *
 * WHAT IT DOES: Puts tiles of the block that was asked for among the sprites' or layer 3's, or cells into layer 3's
 * map: as many as wanted, or as there are.
 */
WorldScriptGoes WorldStepPutTiles(WorldObject *object, const WorldStep *step)
{
    TileSet *set = step->what == TILES_TO_LAYER_3 ? &world_layer_3_tiles : &world_sprite_tiles;
    const BlockSet *blocks = world_map.asked_kind == ASKED_TILES ? &world_tile_blocks : &world_sprite_blocks;
    unsigned first = (unsigned)step->x, count = (unsigned)step->y;
    Bytes tiles;
    unsigned there;

    (void)object;
    switch ((AskedKind)world_map.asked_kind) {
    case ASKED_LAYER_3:
        put_cells(first, step->to, count);
        break;
    case ASKED_BLOCK_PATTERN:
        put_pattern(set, first, step->to, count);
        break;
    case ASKED_TILES:
    case ASKED_SPRITES:
        tiles = block(blocks, world_map.asked);
        there = tiles.size / sizeof(Tile);
        if (step->to < there && first < set->count) {
            count = count < there - step->to ? count : there - step->to;
            count = count < set->count - first ? count : set->count - first;
            tiles_write(set, first, (const Tile *)(const void *)tiles.at + step->to, count);
        }
        break;
    case ASKED_NOTHING:
        break;
    }
    return SCRIPT_GOES_ON;
}
