/*
 * map_rooms.c: one room of a map that has several.
 *
 * Some maps have many rooms in one place, with dark between them that the original's screen was too narrow to see
 * across. A wide window would show the next room as well, or loose pieces that the map only keeps there, cut off by
 * its edge. So all but the room that the view is in is as dark as what lies between them
 * (tools/convert/field_side_rooms.py says where the rooms are), and nobody is seen there. Where the original's screen
 * reaches into another room, that one is there as well, all of it. A picture of 4:3 has none of this.
 *
 * Out of doors there is no dark. There more of the lava or the grass that the map has elsewhere lies beside the room.
 */
#include "field/field_map.h"
#include "data/field_sides_tables.h"

/* Tiles of the map. The last ones are inside. */
typedef struct Tiles { int left, right, top, bottom; } Tiles;

/* What of a layer is left as it is; the rest is dark. The map goes round, and the picture shows of that only the half
   to either side of a middle: no room is seen twice, or behind the map's other edge. */
typedef struct Opened {
    bool hides;
    int column, row;                    /* that middle, in the map */
    u32 parts;                          /* a bit for each of the place's list */
    unsigned nearest;                   /* the part of the list whose room has its dark round it */
} Opened;

static Opened opened[FIELD_LAYERS];

static const PlaceRoom *parts_here(unsigned *count)
{
    Bytes list;

    *count = 0;
    if (place_record == NULL) {
        return NULL;
    }
    list = block(&place_rooms, (unsigned)(place_record - place_records));
    *count = list.size / sizeof(PlaceRoom);
    return (const PlaceRoom *)(const void *)list.at;
}

/* How far a stretch of tiles is past the first or the last one of a part; 0: they meet. */
static int apart(int from, int to, int first, int last)
{
    return from > last ? from - last : to < first ? first - to : 0;
}

static int part_distance(const PlaceRoom *part, Tiles of)
{
    return apart(of.left, of.right, part->first, part->last)
           + apart(of.top, of.bottom, part->top, part->top + part->rows - 1);
}

/* Finds the parts of the room that the middle of the screen is in, or else is nearest to, and of all that the screen
   shows something of. */
static void find_open(const PlaceRoom *list, unsigned count, Opened *now)
{
    enum { ACROSS = SCREEN_WIDTH / TILE_DOTS / 2, DOWN = 224 / TILE_DOTS / 2 };
    int column = now->column, row = now->row;
    Tiles middle = { column, column, row, row };
    Tiles screen = { column - ACROSS, column + ACROSS - 1, row - DOWN, row + DOWN - 1 };

    for (unsigned n = 1; n < count; n++) {
        if (!list[n].beside && part_distance(&list[n], middle) < part_distance(&list[now->nearest], middle)) {
            now->nearest = n;
        }
    }
    for (unsigned n = 0; n < count; n++) {
        if (list[n].beside || (list[n].room != list[now->nearest].room && part_distance(&list[n], screen) != 0)) {
            continue;
        }
        for (unsigned other = 0; other < count; other++) {
            now->parts |= !list[other].beside && list[other].room == list[n].room ? 1u << other : 0;
        }
    }
}

/* Where a tile is seen that is at this place of the map: at the map's own place, or past its edge. */
static int seen_at(int at, int middle)
{
    return middle + ((at - middle + MAP_SIDE / 2) & (MAP_SIDE - 1)) - MAP_SIDE / 2;
}

static bool is_open(const Opened *of, int column, int row)
{
    int x = seen_at(column, of->column), y = seen_at(row, of->row);
    unsigned count;
    const PlaceRoom *list = parts_here(&count);

    for (unsigned n = 0; of->hides && n < count; n++) {
        if ((of->parts >> n & 1) != 0 && part_distance(&list[n], (Tiles){ x, x, y, y }) == 0) {
            return true;
        }
    }
    return !of->hides;
}

/* Whether a layer keeps step with the first, so that it has the same rooms. */
static bool has_rooms(unsigned layer)
{
    const MapLayer *of = &field_map.layers[layer];

    return (layer != LAYER_3 || of->there) && !of->on_its_own && !of->half_speed && !of->goes_round;
}

static bool shows_room(const Opened *now, const PlaceRoom *list, unsigned count, unsigned room)
{
    for (unsigned n = 0; n < count; n++) {
        if ((now->parts >> n & 1) != 0 && list[n].room == room) {
            return true;
        }
    }
    return false;
}

/* What lies at a place beside the nearest room, or else beside another one that is open; NULL: the dark. */
static const PlaceRoom *beside_at(const Opened *now, const PlaceRoom *list, unsigned count, int column, int row)
{
    const PlaceRoom *other = NULL;

    for (unsigned n = 0; n < count; n++) {
        if (!list[n].beside || part_distance(&list[n], (Tiles){ column, column, row, row }) != 0) {
            continue;
        }
        if (list[n].room == list[now->nearest].room) {
            return &list[n];
        }
        if (other == NULL && shows_room(now, list, count, list[n].room)) {
            other = &list[n];
        }
    }
    return other;
}

/* What stands at a place that is not open: a tile of the map's own from elsewhere. */
static void draw_beside(unsigned layer, const Opened *now, const PlaceRoom *list, unsigned count, int column, int row)
{
    const MapLayer *of = &field_map.layers[layer];
    const PlaceRoom *from = beside_at(now, list, count, column, row);
    int x = 0, y = 0;

    if (from == NULL) {
        from = &list[now->nearest];
    } else {
        x = (column - from->first) % from->columns;
        y = (row - from->top) % from->high;
    }
    MapDrawNumber(layer, (unsigned)column, (unsigned)row,
                  field_map.tiles[layer][(from->from_row + y) & of->row_mask][(from->from_column + x) & of->column_mask]);
}

static void fit_layer(unsigned layer, const Opened *now, const PlaceRoom *list, unsigned count)
{
    Opened before = opened[layer];

    opened[layer] = *now;
    for (int row = 0; row < MAP_SIDE; row++) {
        for (int column = 0; column < MAP_SIDE; column++) {
            bool open = is_open(now, column, row);

            if ((open && is_open(&before, column, row)) || MapSideCovers(layer, (unsigned)column, (unsigned)row)) {
                continue;
            }
            if (open) {
                MapDrawOwn(layer, (unsigned)column, (unsigned)row);
            } else {
                draw_beside(layer, now, list, count, column, row);
            }
        }
    }
}

static bool are_same(const Opened *one, const Opened *other)
{
    return one->hides == other->hides && one->parts == other->parts && one->column == other->column
           && one->row == other->row && one->nearest == other->nearest;
}

/* Whether there is dark on either side of the nearest room, however far. Else the room goes from one edge of the place to
   the other, with what lies beside it, on a map whose rooms are out of doors. */
static bool stands(const Opened *now, const PlaceRoom *list, unsigned count)
{
    bool left = false, right = false, beside = false;

    for (unsigned n = 0; n < count; n++) {
        beside |= list[n].beside;
        if (list[n].room == list[now->nearest].room) {
            left |= list[n].first <= field_map.limits.left;
            right |= list[n].last >= field_map.limits.right;
        }
    }
    return !(left && right && beside);
}

void MapRoomsFit(void)
{
    enum { LINES = 224 };
    unsigned count;
    const PlaceRoom *list = parts_here(&count);
    Opened now = { 0 };
    int left, right;

    if (count == 0) {
        return;
    }
    if (picture_first_column() < 0) {
        now.hides = true;
        now.column = (field_screen.scroll_x[LAYER_1] + SCREEN_WIDTH / 2) / TILE_DOTS & (MAP_SIDE - 1);
        now.row = (field_screen.scroll_y[LAYER_1] + LINES / 2) / TILE_DOTS & (MAP_SIDE - 1);
        find_open(list, count, &now);
        MapSidesOpen(&left, &right);
        if (left != 0 || right != 0 || !stands(&now, list, count)) {    /* the picture stays inside the map */
            now.column = MAP_SIDE / 2;
        }
    }
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        if (has_rooms(layer) && !are_same(&now, &opened[layer])) {
            fit_layer(layer, &now, list, count);
        }
    }
}

void MapRoomsForget(unsigned layer)
{
    opened[layer] = (Opened){ 0 };
}

bool MapRoomCovers(unsigned layer, unsigned column, unsigned row)
{
    return !is_open(&opened[layer], (int)column, (int)row);
}

bool MapRoomStands(void)
{
    unsigned count;
    const PlaceRoom *list = parts_here(&count);

    return opened[LAYER_1].hides && stands(&opened[LAYER_1], list, count);
}

bool MapRoomHides(int x, int y)
{
    int column = (field_screen.scroll_x[LAYER_1] + x + MAP_SIDE * TILE_DOTS) / TILE_DOTS;
    int row = (field_screen.scroll_y[LAYER_1] + y + MAP_SIDE * TILE_DOTS) / TILE_DOTS;

    return !is_open(&opened[LAYER_1], column, row);
}
