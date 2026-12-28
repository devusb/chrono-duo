/* field_places_tables.c: the places' data, bound to its sections. */
#include "data/field_places_tables.h"

const PlaceRecord *place_records;
const PlaceLayout *place_layouts;
const u16 *layout_tiles;
const u16 *layout_ground;
const MapGround *ground_kinds;
BlockSet place_tile_sets;
BlockSet place_over_sets;
const u8 (*ground_sheet_sets)[SHEETS_A_SET];
BlockSet ground_sheets;
BlockSet over_sheets;
const u16 (*place_colours)[PLACE_PALETTES][PLACE_PALETTE_COLOURS];
BlockSet place_exits;
BlockSet place_chests;

void data_bind_field_places(void)
{
    DATA_BIND(place_records, "place_records", PLACES);
    DATA_BIND(place_layouts, "place_layouts", PLACE_LAYOUTS);
    DATA_BIND(layout_tiles, "layout_tiles", 0);
    DATA_BIND(layout_ground, "layout_ground", 0);
    DATA_BIND(ground_kinds, "ground_kinds", 0);
    place_tile_sets = data_blocks("place_tile_sets", PLACE_TILE_SETS);
    place_over_sets = data_blocks("place_over_sets", PLACE_OVER_SETS);
    DATA_BIND(ground_sheet_sets, "ground_sheet_sets", PLACE_TILE_SETS);
    ground_sheets = data_blocks("ground_sheets", PLACE_SHEETS);
    over_sheets = data_blocks("over_sheets", PLACE_SHEETS);
    DATA_BIND(place_colours, "place_colours", 0);
    place_exits = data_blocks("place_exits", PLACES);
    place_chests = data_blocks("place_chests", PLACES);
}
