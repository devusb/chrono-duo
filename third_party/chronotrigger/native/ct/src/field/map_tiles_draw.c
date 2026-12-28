/*
 * map_tiles_draw.c: a place's layers drawn into field_maps: from the numbers of the 16-dot map tiles to the four cells
 * that each is made of.
 *
 * A layer is drawn whole, and as many times over as it takes to fill the map's 128 by 128 cells of a place. So it goes
 * round in the picture just as its tiles go round.
 */
#include "field/field_map.h"

enum { SIDE = FIELD_MAP_CELLS / 2 };    /* map tiles that a map has room for each way */

/* Which of the layer's tiles stands at a place of the map. A layer that drifts or is on its own goes round after as
   much of it as the original had drawn. */
static TileSpot tile_there(const MapLayer *layer, unsigned column, unsigned row)
{
    if (layer->goes_round) {
        column %= layer->loop_columns / 2u;
        row %= layer->loop_rows / 2u;
    }
    return (TileSpot){ (u8)(column & layer->column_mask), (u8)(row & layer->row_mask) };
}

/* What the tile is made of; NULL: the place has no set for the layer. */
static const MapTile *looks(unsigned layer, u16 number)
{
    if (number >= SET_TILES) {
        return MapSideLook(number - SET_TILES);
    }
    if (layer == LAYER_3) {
        return place_record->over_set == PLACE_HAS_NONE ? NULL
            : &map_over_set(place_record->over_set)[number % OVER_SET_TILES];
    }
    return place_record->tile_set == PLACE_HAS_NONE ? NULL : &map_tile_set(place_record->tile_set)[number];
}

void MapDrawNumber(unsigned layer, unsigned column, unsigned row, u16 number)
{
    static const MapTile empty;
    const MapTile *look = looks(layer, number);
    Cell *upper = map_at(&field_maps[layer], column * 2, row * 2);
    Cell *lower = map_at(&field_maps[layer], column * 2, row * 2 + 1);

    if (look == NULL) {
        look = &empty;
    }
    upper[0] = look->cells[0];
    upper[1] = look->cells[1];
    lower[0] = look->cells[2];
    lower[1] = look->cells[3];
    map_changed(&field_maps[layer], row * 2, 2);
}

void MapDrawOwn(unsigned layer, unsigned column, unsigned row)
{
    TileSpot tile = tile_there(&field_map.layers[layer], column, row);

    MapDrawNumber(layer, column, row, field_map.tiles[layer][tile.row][tile.column]);
}

/*
 * @routine C0:7612 MapDrawLayer1Row, C0:77E4 MapDrawLayer1Column, C0:79CF MapDrawLayer2Row, C0:7BA9
 *   MapDrawLayer2Column, C0:7D66 MapDrawLayer3Row, C0:7E60 MapDrawLayer3Column
 * WHAT IT DOES: Draws some tiles of a layer, wherever they stand in the map. The rectangle does not go over the layer's
 *   edges.
 */
void MapDrawTiles(unsigned layer, int column, int row, int columns, int rows)
{
    const MapLayer *of = &field_map.layers[layer];

    if (layer == LAYER_3 && (!of->there || field_map.layer_3_given_up)) {
        return;
    }
    for (unsigned to_row = 0; to_row < SIDE; to_row++) {
        for (unsigned to_column = 0; to_column < SIDE; to_column++) {
            TileSpot tile = tile_there(of, to_column, to_row);

            if (tile.column >= column && tile.column < column + columns && tile.row >= row && tile.row < row + rows
                && !MapSideCovers(layer, to_column, to_row) && !MapRoomCovers(layer, to_column, to_row)) {
                MapDrawOwn(layer, to_column, to_row);
            }
        }
    }
}

/*
 * @routine C0:75A0 MapClearLayerBuffer
 * WHAT IT DOES: Empties a layer's part of the map that shows the place.
 */
void MapClearLayerPicture(unsigned layer)
{
    MapSidesForget(layer);
    MapRoomsForget(layer);
    map_fill(&field_maps[layer], 0, 0, FIELD_MAP_CELLS, FIELD_MAP_CELLS, (Cell){ 0 });
}

/*
 * @routine C0:75E9 MapDrawLayer1, C0:78EC MapDrawLayer2, C0:7CB5 MapDrawLayer3
 * WHAT IT DOES: Draws all of a layer. A place without layer 3 has nothing there.
 */
void MapDrawLayer(unsigned layer)
{
    if (layer == LAYER_3) {
        MapClearLayerPicture(layer);
    }
    MapSidesForget(layer);
    MapRoomsForget(layer);
    MapDrawTiles(layer, 0, 0, MAP_SIDE, MAP_SIDE);
}

void MapDrawAll(void)
{
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        MapDrawLayer(layer);
    }
}

void MapSetTile(unsigned layer, TileSpot tile, u16 number)
{
    field_map.tiles[layer][tile.row][tile.column] = number;
    MapDrawTiles(layer, tile.column, tile.row, 1, 1);
}
