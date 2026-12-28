/* map_tile_changes.c: single map tiles that change while the map is shown: doors and chests. */
#include "field/field_map.h"

enum { DOOR_ROWS = 3 };

/* A kind of door, known by the closed tile at its foot. Its open tiles, from the foot up: the column it was asked for
   by, and the one beside that. */
typedef struct DoorKind {
    u16 closed;
    s8 beside;                          /* where its other column is; 0: it has none */
    u8 rows;
    u16 open[DOOR_ROWS][2];
} DoorKind;

static const DoorKind door_kinds[] = {
    { 0x1E6, 0, 2, { { 0x1E7 }, { 0x1E5 } } },
    { 0x1EC, 1, 2, { { 0x1ED, 0x1EF }, { 0x1E9, 0x1EB } } },
    { 0x1EE, -1, 2, { { 0x1EF, 0x1ED }, { 0x1EB, 0x1E9 } } },
    { 0x1FA, 1, 3, { { 0x1FB, 0x1FD }, { 0x1F7, 0x1F9 }, { 0x1F3, 0x1F5 } } },
    { 0x1FC, -1, 3, { { 0x1FD, 0x1FB }, { 0x1F9, 0x1F7 }, { 0x1F5, 0x1F3 } } }
};

/*
 * @routine C0:28C0 FieldRememberDoor
 * WHAT IT DOES: Notes a door as opened, so that it is open again when the map is loaded after a menu or a battle.
 */
static void remember_door(TileSpot door)
{
    for (unsigned n = 0; n < field_doors.opened_count; n++) {
        if (field_doors.opened[n].column == door.column && field_doors.opened[n].row == door.row) {
            return;
        }
    }
    if (field_doors.opened_count < DOORS_REMEMBERED) {
        field_doors.opened[field_doors.opened_count++] = door;
    }
}

/*
 * @routine C0:28F9 FieldReopenDoor, C0:ED15 FieldSendTileChanges
 * WHAT IT DOES: Opens the door whose foot is on that tile, and draws it so. The tile says which kind it is; any other
 *   tile is left alone, an open door too.
 */
void MapOpenDoor(TileSpot door)
{
    u16 foot = field_map.tiles[LAYER_1][door.row][door.column];

    remember_door(door);
    for (size_t n = 0; n < COUNT(door_kinds); n++) {
        const DoorKind *kind = &door_kinds[n];

        if (kind->closed != foot) {
            continue;
        }
        for (int row = 0; row < kind->rows; row++) {
            MapSetTile(LAYER_1, MapInside(door.column, door.row - row), kind->open[row][0]);
            if (kind->beside != 0) {
                MapSetTile(LAYER_1, MapInside(door.column + kind->beside, door.row - row), kind->open[row][1]);
            }
        }
        return;
    }
}

/*
 * WHAT IT DOES: Draws the chest or the pot on a tile open, if the map has the picture of one there.
 */
void MapOpenChest(TileSpot chest)
{
    enum { CHEST_CLOSED = 0x1FE, POT_CLOSED = 0x1E0 };          /* the next tile is the open one */
    u16 tile = field_map.tiles[LAYER_1][chest.row][chest.column];

    if (tile == CHEST_CLOSED || tile == POT_CLOSED) {
        MapSetTile(LAYER_1, chest, (u16)(tile + 1));
    }
}
