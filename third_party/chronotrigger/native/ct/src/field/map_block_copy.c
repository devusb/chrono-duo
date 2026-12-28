/* map_block_copy.c: copying a block of the map over another place of it, as scripts do to change the map. */
#include "field/field_map.h"

enum { SECOND_SET = 0x100 };            /* a tile's ninth bit: it is of the second half of its set */

static u16 low_bits(u16 to, u16 from) { return (u16)((to & SECOND_SET) | (from & (SECOND_SET - 1))); }
static u16 set_bit(u16 to, u16 from) { return (u16)((to & (SECOND_SET - 1)) | (from & SECOND_SET)); }

static void copy_tiles(TileSpot to, TileSpot from, u8 parts)
{
    static const u8 set_parts[] = { COPY_LAYER_1_SET | COPY_SHAPES, COPY_LAYER_2_SET | COPY_SHAPES, 0 };

    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        u16 *target = &field_map.tiles[layer][to.row][to.column];
        u16 source = field_map.tiles[layer][from.row][from.column];

        if (parts & COPY_LAYER_1 << layer) {
            *target = low_bits(*target, source);
        }
        if (parts & set_parts[layer]) {
            *target = set_bit(*target, source);
        }
    }
}

static void copy_ground(MapGround *to, const MapGround *from, u8 parts)
{
    if (parts & COPY_SHAPES) {
        to->shape = from->shape;
    }
    if (parts & COPY_PROPERTIES) {
        to->push_way = from->push_way;
        to->push_step = from->push_step;
        to->door = from->door;
        to->upper_in_front = from->upper_in_front;
        to->square_closed = from->square_closed;
    }
    if (parts & COPY_HEIGHTS) {
        to->levels[0] = from->levels[0];
        to->levels[1] = from->levels[1];
        to->lower_in_front = from->lower_in_front;
        to->closed_to_objects = from->closed_to_objects;
    }
}

/*
 * @routine C0:AF4E MapCopyBlock, C0:B096 MapCopyBlockPlane
 * WHAT IT DOES: Copies a block of the map's tiles and ground to another place on the same map; `parts` says what of
 *   them. Nothing is drawn.
 * HOW: From the first row down and from left to right, so a block that is copied a little to the right or down over
 *   itself repeats its beginning.
 */
void MapCopyBlock(const MapCopy *copy)
{
    int columns = copy->last_column - copy->first_column + 1, rows = copy->last_row - copy->first_row + 1;

    for (int row = 0; row < rows && copy->first_row + row < MAP_SIDE && copy->to_row + row < MAP_SIDE; row++) {
        for (int column = 0; column < columns; column++) {
            TileSpot from = { (u8)(copy->first_column + column), (u8)(copy->first_row + row) };
            TileSpot to = { (u8)(copy->to_column + column), (u8)(copy->to_row + row) };

            if (from.column < MAP_SIDE && to.column < MAP_SIDE) {
                copy_tiles(to, from, copy->parts);
                copy_ground(MapGroundOf(to), MapGroundOf(from), copy->parts);
            }
        }
    }
}

static int columns_of(const MapCopy *copy) { return copy->last_column - copy->first_column + 1; }
static int rows_of(const MapCopy *copy) { return copy->last_row - copy->first_row + 1; }

/*
 * WHAT IT DOES: Draws the place that a block was copied to, in some of the layers: SHOW_1 to SHOW_3.
 */
void MapDrawCopy(const MapCopy *copy, u8 layers)
{
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        if (layers & SHOW_1 << layer) {
            MapDrawTiles(layer, copy->to_column, copy->to_row, columns_of(copy), rows_of(copy));
        }
    }
    if (layers & SHOW_1) {
        MapSidesFollow(copy);
    }
}

/*
 * WHAT IT DOES: The same, but only as far as the place is not on the game's own screen. What is there now stays as it
 *   was until it has been off the screen, or is drawn for another reason.
 */
void MapDrawCopyUnseen(const MapCopy *copy, u8 layers)
{
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        if (layers & SHOW_1 << layer) {
            MapTilesWait(layer, copy->to_column, copy->to_row, columns_of(copy), rows_of(copy));
        }
    }
    MapDrawWaiting();
}
