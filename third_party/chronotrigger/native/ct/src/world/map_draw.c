/* map_draw.c: the layers of a world: big tiles into their maps, and the whole world as one plane. */
#include <string.h>

#include "world/world_map.h"
#include "world/world_objects.h"

TileSet world_plane_tiles = TILES(256, 4096);           /* more than twice as many as any world has different ones */
TileMap world_plane_map = MAP(WORLD_COLUMNS, WORLD_ROWS);

/*
 * @routine C2:0AAE WorldBuildBigTile
 *
 * WHAT IT DOES: Puts a big tile into the world: into the stored map and, as four small ones, into the layer's.
 */
void WorldPutBigTile(unsigned layer, unsigned column, unsigned row, u8 big_tile)
{
    const Cell *cells = world_big_tiles[world_record()->big_tiles][layer][big_tile];

    column %= WORLD_BIG_COLUMNS;
    row %= WORLD_BIG_ROWS;
    world_map.map[layer][row][column] = big_tile;
    for (unsigned quarter = 0; quarter < 4; quarter++) {
        map_put(&world_layer_maps[layer], 2 * column + quarter % 2, 2 * row + quarter / 2, cells[quarter]);
    }
}

/*
 * @routine C2:09C5 WorldDrawLayer
 *
 * WHAT IT DOES: Shows a layer from a whole small tile on, as scripts want it that have put the picture somewhere else.
 *
 * HOW: The tiles themselves are always there, all of the world's.
 */
void WorldDrawLayer(unsigned layer)
{
    world_map.layers[layer].x &= ~7;
    world_map.layers[layer].y &= ~7;
}

/* ---- the plane ---- */

/* A cell as a number, 0 for none. */
static u32 cell_key(const Cell *cell)
{
    return cell == NULL ? 0 : 0x8000u | cell->tile | (u32)cell->palette << 10 | (u32)cell->hflip << 13
        | (u32)cell->vflip << 14;
}

/* What a cell has at a dot, as one of the world's 256 colours; 0: nothing. */
static u8 dot_of(const Cell *cell, unsigned x, unsigned y)
{
    u8 dot;

    if (cell == NULL) {
        return 0;
    }
    dot = tile_at(&world_ground_tiles, cell->tile)->dots[cell->vflip ? 7 - y : y][cell->hflip ? 7 - x : x];
    return dot == 0 ? 0 : (u8)(cell->palette << 4 | dot);
}

/*
 * @routine C2:63DF WorldBuildEraPicture
 * @routine C2:6400 WorldSampleTiles
 * @routine C2:6453 WorldSampleBit
 * @routine C2:645C WorldDrawEraPicture
 * @routine C2:653E WorldDrawEraBlock
 * @routine C2:658E WorldFilterEraColour
 * @routine C2:65B2 WorldSendEraTileMap
 * @routine C6:E8C7 WorldDrawSmallBlock
 *
 * WHAT IT DOES: Makes one plane of the whole world: every dot of both layers, the one over the other.
 *
 * HOW: Two cells that lie over each other make a tile of 256 colours. The same two make the same tile, which is drawn
 * once.
 */
void WorldDrawPlane(WorldPlaneLayers layers)
{
    enum { PLACES = 16384 };
    u16 found[PLACES] = { 0 };          /* by a pair's number: the tile it has, 0 none yet */
    u32 pairs[4096] = { 0 };            /* by tile */
    u32 count = 1;

    tiles_clear(&world_plane_tiles, 0, 1);
    for (unsigned row = 0; row < WORLD_ROWS; row++) {
        for (unsigned column = 0; column < WORLD_COLUMNS; column++) {
            const Cell *front = layers == PLANE_LAYER_2_ALONE ? NULL : map_at(&world_layer_maps[0], column, row);
            const Cell *behind = map_at(&world_layer_maps[1], column, row);
            u32 pair = cell_key(front) << 16 | cell_key(behind);
            u32 place = (pair * 2654435761u) >> 18;

            while (found[place] != 0 && pairs[found[place]] != pair) {
                place = (place + 1) % PLACES;
            }
            if (found[place] == 0 && count < world_plane_tiles.count) {
                Tile *tile = tile_at(&world_plane_tiles, count);

                for (unsigned y = 0; y < 8; y++) {
                    for (unsigned x = 0; x < 8; x++) {
                        u8 dot = dot_of(front, x, y);

                        tile->dots[y][x] = dot != 0 ? dot : dot_of(behind, x, y);
                    }
                }
                pairs[count] = pair;
                found[place] = (u16)count++;
            }
            map_at(&world_plane_map, column, row)->tile = found[place];
        }
    }
    tiles_changed(&world_plane_tiles, 0, count);
    map_changed(&world_plane_map, 0, WORLD_ROWS);
}
