/* map_layers_load.c: a place's layout: its layers' tiles, the ground, its settings, and the exits and chests entered
   on it. */
#include <string.h>

#include "field/field_map.h"
#include "system/game.h"

/* The sizes, and what moves how. A drift of 0 leaves the layer as it was: after a battle a script's own still holds. */
static void take_settings(const PlaceLayout *layout)
{
    MapLayer *layers = field_map.layers;

    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        layers[layer].columns = layout->sizes[layer].columns;
        layers[layer].rows = layout->sizes[layer].rows;
        layers[layer].there = layer != LAYER_3 || layout->has_layer_3;
    }
    layers[LAYER_2].on_its_own = layout->own_2;
    layers[LAYER_3].on_its_own = layout->own_3;
    layers[LAYER_2].half_speed = layout->half_speed_2;
    layers[LAYER_2].goes_round = layout->own_2 || layout->drift_2_x != 0 || layout->drift_2_y != 0;
    layers[LAYER_3].goes_round = layout->own_3 || layout->drift_3_x != 0 || layout->drift_3_y != 0;
    if (layout->drift_2_x != 0) {
        layers[LAYER_2].drift_x = layout->drift_2_x;
    }
    if (layout->drift_2_y != 0) {
        layers[LAYER_2].drift_y = layout->drift_2_y;
    }
    if (layout->drift_3_x != 0) {
        layers[LAYER_3].drift_x = layout->drift_3_x;
    }
    if (layout->drift_3_y != 0) {
        layers[LAYER_3].drift_y = layout->drift_3_y;
    }

    field_map.mixing = field_screen.mixing = FieldMixingOf(layout->mixing);
    field_map.main = layout->main;
    field_map.sub = layout->sub;
    if (field_map.layer_3_given_up) {
        field_map.main &= SHOW_1 | SHOW_2 | SHOW_SPRITES;
        field_map.sub &= SHOW_1 | SHOW_2 | SHOW_SPRITES;
    }
}

/* What is right of a layer of 48 tiles, or below one, in the 64 there is room for, is empty and closed. */
static void take_tiles(const PlaceLayout *layout)
{
    memset(field_map.tiles, 0, sizeof field_map.tiles);
    memset(field_map.ground, 0, sizeof field_map.ground);
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        const MapLayer *of = &field_map.layers[layer];
        const u16 *tiles = &layout_tiles[layout->tiles[layer]];

        for (unsigned row = 0; of->there && row < of->rows; row++) {
            memcpy(field_map.tiles[layer][row], &tiles[row * of->columns], of->columns * sizeof *tiles);
        }
    }
    for (unsigned row = 0; row < field_map.layers[LAYER_1].rows; row++) {
        unsigned columns = field_map.layers[LAYER_1].columns;

        for (unsigned column = 0; column < columns; column++) {
            field_map.ground[row][column] = ground_kinds[layout_ground[layout->ground + row * columns + column]];
        }
    }
}

/*
 * @routine C0:A66B MapExitsPlane
 * WHAT IT DOES: Enters the place's exits on the map: each tile has the number of the exit on it. One that goes over the
 *   map's edge goes on at the other one.
 */
static void take_exits(void)
{
    unsigned count;
    const PlaceExit *exits = exits_of(game.arrival.place % PLACES, &count);

    memset(field_map.exits, NO_EXIT, sizeof field_map.exits);
    for (unsigned number = 0; number < count; number++) {
        const PlaceExit *exit = &exits[number];

        for (unsigned n = 0; n < exit->length; n++) {
            TileSpot tile = exit->down ? MapInside(exit->column, exit->row + (int)n) : MapInside(exit->column + (int)n,
            exit->row);

            field_map.exits[tile.row][tile.column] = (u8)number;
        }
    }
}

/*
 * @routine C0:A33B MapLayersLoad, C0:A521 MapPlanesFromUnpacked
 * WHAT IT DOES: Loads the place's map: its settings, the tiles of its layers, the ground, and the exits. Nothing is
 *   drawn.
 */
void MapLayersLoad(void)
{
    const PlaceLayout *layout = &place_layouts[place_record->layout];

    take_settings(layout);
    MapSetSizes();
    take_tiles(layout);
    take_exits();
}

/*
 * @routine C0:A7BC MapTreasureTaken
 * WHAT IT DOES: Tells whether a chest is empty already, by its number among all of the game.
 */
bool MapChestTaken(u16 number)
{
    return (game.story[STORY_CHESTS + number / 8] >> number % 8 & 1) != 0;
}

void MapTakeChest(u16 number)
{
    game.story[STORY_CHESTS + number / 8] |= (u8)(1 << number % 8);
}

/*
 * @routine C0:A712 MapTreasuresPlane
 * WHAT IT DOES: Enters the place's chests on the map, and puts the picture of an open one where it has been emptied.
 */
void MapTreasuresPlane(void)
{
    enum { CHEST_CLOSED = 0x1FE, POT_CLOSED = 0x1E0 };          /* the next tile is the open one */
    unsigned count;
    const PlaceChest *chests = chests_of(game.arrival.place % PLACES, &count);

    memset(field_map.chests, NO_CHEST, sizeof field_map.chests);
    for (unsigned number = 0; number < count; number++) {
        TileSpot tile = MapInside(chests[number].column, chests[number].row);
        u16 *picture = &field_map.tiles[LAYER_1][tile.row][tile.column];

        field_map.chests[tile.row][tile.column] = (u8)number;
        if (MapChestTaken(chests[number].number) && (*picture == CHEST_CLOSED || *picture == POT_CLOSED)) {
            ++*picture;
        }
    }
}
