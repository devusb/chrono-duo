/*
 * map_sides.c: scenery beside a place that is narrower than a wide window.
 *
 * A place out of doors that only stops because the original's screen did goes on: forest, cliff, sea, sky. A room
 * goes on with the dark round it, in the shade that this room has. What stands there is worked out beforehand
 * (tools/convert/field_sides.py), in map tiles of the place's own sets, so that water runs and colours change there as
 * they do in the place. It is written beside the layer into its map, over what the original has there: rooms next door,
 * or the layer once more as it goes round.
 *
 * Nobody walks there and the view stops where it did. The game's own screen always shows what the original's showed:
 * where a script takes the view past the edge, the side is taken away and the map is there as it was. A picture of 4:3
 * has no sides.
 *
 * What a script lays over the map as far as the original's screen reached goes on to the picture's edges: a bar of one
 * tile from edge to edge, or another ground for a whole room (PlaceSide.goes).
 */
#include "field/field_map.h"
#include "data/field_sides_tables.h"

typedef enum { ON_LEFT, ON_RIGHT, BOTH_SIDES } SideHand;

enum {
    SIDES_MOST = 8,                     /* that a set has */
    BARS_MOST = 8,
    BAR_COLUMNS = SCREEN_WIDTH / TILE_DOTS      /* a row of so many like tiles is a bar */
};

static struct {
    bool stands[SIDES_MOST][BOTH_SIDES];        /* by the side's number in the present place's set */
    bool art_is_there;                  /* the new tiles are in field_ground_tiles and field_over_tiles */
} shown;

/* Bars that a script has laid in layer 1. */
static struct {
    struct { u8 row; u16 number; } bars[BARS_MOST];
    u8 count;
    bool drawn;                         /* as wide as the picture */
    bool changed;
} laid;

static unsigned set_here(void)
{
    return place_record == NULL ? PLACE_HAS_NO_SIDES : side_set_of_place[place_record - place_records];
}

static const PlaceSide *sides_here(unsigned *count)
{
    unsigned set = set_here();
    Bytes list;

    *count = 0;
    if (set == PLACE_HAS_NO_SIDES) {
        return NULL;
    }
    list = block(&side_sets, set);
    *count = list.size / sizeof(PlaceSide);
    return (const PlaceSide *)(const void *)list.at;
}

bool MapHasSides(void)
{
    return set_here() != PLACE_HAS_NO_SIDES;
}

static void write_art(void)
{
    Bytes art = block(&side_art, set_here()), over = block(&side_over_art, set_here());

    tiles_write(&field_ground_tiles, FIELD_SIDE_TILES, (const Tile *)(const void *)art.at, art.size / sizeof(Tile));
    tiles_write(&field_over_tiles, FIELD_SIDE_TILES, (const Tile *)(const void *)over.at, over.size / sizeof(Tile));
    shown.art_is_there = true;
}

/* The first column of the map on that side, before the map goes round. */
static int first_column(const PlaceSide *side, SideHand hand)
{
    return hand == ON_LEFT ? side->first - side->columns : side->last + 1;
}

/* After how many rows a side is there once more: a layer of fewer rows than the map has goes round with its sides. */
static unsigned side_period(const PlaceSide *side)
{
    const MapLayer *layer = &field_map.layers[side->layer];
    unsigned rows = layer->row_mask + 1u;

    if (layer->goes_round && layer->loop_rows / 2u < rows) {
        rows = layer->loop_rows / 2u;
    }
    return side->rows == rows ? rows : MAP_SIDE;
}

/* Whether a script has changed the map at the place's edge, where this side begins; then what it is there now. */
static bool is_gone(const PlaceSide *side, SideHand hand, u16 *number)
{
    const PlaceLayout *layout = &place_layouts[place_record->layout];
    const MapLayer *layer = &field_map.layers[side->layer];
    unsigned column = hand == ON_LEFT ? side->first : side->last;

    if (!side->goes) {
        return false;
    }
    for (unsigned row = side->top; row < (unsigned)side->top + side->rows; row++) {
        unsigned of = row & layer->row_mask;

        *number = field_map.tiles[side->layer][of][column];
        if (*number != layout_tiles[layout->tiles[side->layer] + of * (layer->column_mask + 1u) + column]) {
            return true;
        }
    }
    return false;
}

/* The side's tiles into the map, or the layer's own back in their place. */
static void draw_side(const PlaceSide *side, SideHand hand, bool stands)
{
    int first = first_column(side, hand);
    unsigned period = side_period(side);
    u16 instead;
    bool gone = stands && is_gone(side, hand, &instead);

    for (unsigned row = 0; row < side->rows; row++) {
        const u16 *tiles = &side_tiles[side->tiles + (row * 2 + (hand == ON_RIGHT)) * side->columns];

        for (int n = 0; n < side->columns; n++) {
            unsigned column = (unsigned)(first + n) % MAP_SIDE;

            for (unsigned at = side->top + row; at < MAP_SIDE; at += period) {
                if (stands) {
                    MapDrawNumber(side->layer, column, at, gone ? instead : tiles[n]);
                } else {
                    MapDrawOwn(side->layer, column, at);
                }
            }
        }
    }
}

const MapTile *MapSideLook(unsigned number)
{
    return &((const MapTile *)(const void *)block(&side_looks, set_here()).at)[number];
}

/* Whether the layer and its sides together fill the map: one that drifts goes round with them as a wider one, and what
   was beside it comes into the view. */
static bool goes_round_wider(const PlaceSide *side)
{
    return side->last - side->first + 1 + 2 * side->columns == MAP_SIDE;
}

/* Whether the original's screen shows nothing past that edge. A layer that does not go along with the view is asked by
   its own scroll, and by both edges: the side belongs to that part of it. */
static bool edge_is_kept(const PlaceSide *side, SideHand hand)
{
    int dot = field_screen.scroll_x[side->layer];
    bool left = dot >= side->first * TILE_DOTS, right = dot + SCREEN_WIDTH <= (side->last + 1) * TILE_DOTS;

    if (goes_round_wider(side)) {
        return true;
    }
    if (side->layer == LAYER_1 && (field_map.limits.left != side->first || field_map.limits.right != side->last)) {
        return false;
    }
    if (field_map.layers[side->layer].goes_round) {
        return left && right;
    }
    return hand == ON_LEFT ? left : right;
}

static void draw_bars(bool wide)
{
    for (unsigned n = 0; n < laid.count; n++) {
        for (unsigned column = 0; column < MAP_SIDE; column++) {
            if (wide) {
                MapDrawNumber(LAYER_1, column, laid.bars[n].row, laid.bars[n].number);
            } else if (!MapSideCovers(LAYER_1, column, laid.bars[n].row)
                       && !MapRoomCovers(LAYER_1, column, laid.bars[n].row)) {
                MapDrawOwn(LAYER_1, column, laid.bars[n].row);
            }
        }
    }
    laid.drawn = wide;
    laid.changed = false;
}

void MapSidesDrawAgain(void)
{
    unsigned count;
    const PlaceSide *sides = sides_here(&count);

    for (unsigned n = 0; n < count; n++) {
        for (SideHand hand = ON_LEFT; hand < BOTH_SIDES; hand++) {
            if (sides[n].goes && sides[n].layer == LAYER_1 && shown.stands[n][hand]) {
                draw_side(&sides[n], hand, true);
            }
        }
    }
}

void MapSidesFollow(const MapCopy *copy)
{
    const u16 *row = &field_map.tiles[LAYER_1][copy->to_row % MAP_SIDE][copy->to_column % MAP_SIDE];
    unsigned same = 1;

    MapSidesDrawAgain();
    if (copy->first_row != copy->last_row || copy->last_column - copy->first_column + 1 < BAR_COLUMNS
        || copy->to_column + BAR_COLUMNS > MAP_SIDE || row[0] == 0) {
        return;
    }
    while (same < BAR_COLUMNS && row[same] == row[0]) {
        same++;
    }
    if (same == BAR_COLUMNS && laid.count < BARS_MOST) {
        laid.bars[laid.count].row = copy->to_row;
        laid.bars[laid.count++].number = row[0];
        laid.changed = true;
    }
}

/* Those that go away do so first: one that comes may stand where another did. */
void MapSidesFit(void)
{
    bool wide = picture_first_column() < 0;
    unsigned count;
    const PlaceSide *sides = sides_here(&count);

    for (unsigned come = 0; come < 2; come++) {
        for (unsigned n = 0; n < count; n++) {
            for (SideHand hand = ON_LEFT; hand < BOTH_SIDES; hand++) {
                bool stands = wide && edge_is_kept(&sides[n], hand);

                if (stands == shown.stands[n][hand] || stands != come) {
                    continue;
                }
                if (stands && !shown.art_is_there) {
                    write_art();
                }
                draw_side(&sides[n], hand, stands);
                shown.stands[n][hand] = stands;
                laid.changed = true;
            }
        }
    }
    if (laid.count != 0 && (laid.changed || laid.drawn != wide)) {
        draw_bars(wide);
    }
}

/* The layer may be another place's by now, so all of them are forgotten that could be this one's. */
void MapSidesForget(unsigned layer)
{
    unsigned count;
    const PlaceSide *sides = sides_here(&count);

    for (unsigned n = 0; n < SIDES_MOST; n++) {
        if (n >= count || sides[n].layer == layer) {
            shown.stands[n][ON_LEFT] = shown.stands[n][ON_RIGHT] = false;
        }
    }
    shown.art_is_there = false;
    if (layer == LAYER_1) {
        laid.count = 0;
    }
}

bool MapSideCovers(unsigned layer, unsigned column, unsigned row)
{
    unsigned count;
    const PlaceSide *sides = sides_here(&count);

    for (unsigned n = 0; n < count; n++) {
        if (sides[n].layer != layer || (row - sides[n].top) % side_period(&sides[n]) >= sides[n].rows) {
            continue;
        }
        for (SideHand hand = ON_LEFT; hand < BOTH_SIDES; hand++) {
            if (shown.stands[n][hand]
                && (column - (unsigned)first_column(&sides[n], hand)) % MAP_SIDE < sides[n].columns) {
                return true;
            }
        }
    }
    return false;
}

void MapSidesOpen(int *left, int *right)
{
    unsigned count;
    const PlaceSide *sides = sides_here(&count);

    *left = *right = 0;
    if (count != 0 && sides[0].layer == LAYER_1) {
        *left = shown.stands[0][ON_LEFT] ? sides[0].columns * TILE_DOTS : 0;
        *right = shown.stands[0][ON_RIGHT] ? sides[0].columns * TILE_DOTS : 0;
    }
}
