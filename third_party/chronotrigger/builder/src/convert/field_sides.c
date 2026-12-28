/* field_sides.c: what stands beside the places that are narrower than a wide window (src/data/field_sides_tables.h,
 * src/field/map_sides.c).
 *
 * It is laid in map tiles, and they come from the game's own maps: from this one and from others with the same art. Two
 * rules serve most places:
 *
 *   - A place whose rim is all of one colour goes on with it: the dark round a room, in the shade that this room has.
 *   - For all others field_side_patches.c says from which map a piece is cut out and where it goes. A piece is laid so
 *     that wherever two of them meet, tiles stand side by side that do so somewhere in the game, or that fit as well.
 *     Where no piece fits, the two are cut into each other here, along the line where they differ least, in new tiles.
 *
 * Rooms have few pieces, which close a wall that ran into the edge of the screen, and the dark round them. */
#include <stdlib.h>

#include "field_side_bridge.h"
#include "field_side_drawn.h"
#include "field_side_growth.h"
#include "field_side_halls.h"
#include "field_side_huts.h"
#include "field_side_more.h"
#include "field_side_patches.h"
#include "field_side_quilt.h"
#include "field_side_rooms.h"
#include "field_side_scatter.h"
#include "field_side_sea.h"
#include "field_side_shapes.h"
#include "field_sides.h"
#include "last_battle_sides.h"

enum {
    PLACES = 512, NOTHING = 0xFF, SETS = 64, OVER_SETS = 32,
    COLUMNS = 52,                               /* map tiles in a picture of 32:9, and a little more */
    SCREEN = 16,                                /* and in the original's */
    MAP_SIDE = 64,                              /* map tiles that a map has room for each way */
    SET_TILES = 512,                            /* from here on a number means one of the new tiles */
    FIRST_TILE = 1024,                          /* FIELD_SIDE_TILES (field/field_video.h) */
    DOTS = SIDE_DOTS,
    WATER_FIRST = 81,                           /* the first colour of Lavos' water */
    NOWHERE = -1                                /* no colour, no difference */
};

/* ==== the places ==== */

static const struct Copied { s16 place, first, top, last, foot, to_column, to_row; u8 layers; } copied[] = {
    { 0x0F4, 16, 48, 31, 63, 48, 16, 2 }, { 0x1B3, 29, 0, 31, 6, 7, 2, 1 }, { 0x1B3, 12, 9, 12, 13, 9, 4, 1 },
    { 0x1B3, 5, 0, 20, 9, 0, 0, 1 }
};

/* Some scripts lay one piece of the map over another as the place begins, and sides stand beside that. Such a place has a
 * layout of its own here, as others may show the same map without it. */
static void copy_pieces(SideMaps *maps, int *tile_count)
{
    int n, layer, row, column;

    for (n = 0; n < COUNT(copied); n++) {
        SidePlace *place = &maps->places[copied[n].place];

        if (n == 0 || copied[n].place != copied[n - 1].place) {
            SideLayout *own = &maps->layouts[maps->layout_count];

            *own = maps->layouts[place->layout];
            for (layer = 0; layer < SIDE_LAYERS; layer++) {
                int many = own->columns[layer] * own->rows[layer];

                memcpy(maps->tiles + *tile_count, maps->tiles + own->start[layer], (size_t)many * sizeof *maps->tiles);
                own->start[layer] = *tile_count;
                *tile_count += many;
            }
            place->layout = maps->layout_count++;
        }
        for (layer = 0; layer < copied[n].layers; layer++) {
            const struct Copied *c = &copied[n];
            int columns = maps->layouts[place->layout].columns[layer];
            u16 *tiles = maps->tiles + maps->layouts[place->layout].start[layer];

            for (row = 0; row <= c->foot - c->top; row++) {
                for (column = 0; column <= c->last - c->first; column++) {
                    tiles[(c->to_row + row) * columns + c->to_column + column] =
                        tiles[(c->top + row) * columns + c->first + column];
                }
            }
        }
    }
}

static void find_ground(SideMaps *maps, int number);

/* The places as the game has them, out of the sections of field_places.c. */
SideMaps *side_maps(const Rom *rom)
{
    enum { MORE_LAYOUTS = 2, LAYOUT_TILES = 3 * MAP_SIDE * MAP_SIDE };
    SideMaps *maps = NEW(SideMaps, 1);
    Pack pack = { 0 }, moving = { 0 };
    const Section *s;
    int n, layer, tile_count;

    build_field_places(rom, &pack);
    build_field_moving(rom, &moving);
    s = pack_section(&pack, "place_records");
    for (n = 0; n < PLACES; n++) {
        const u8 *of = s->data + n * 14;

        maps->places[n] = (SidePlace){ (int)le16(of + 4), of[1], of[2], of[3], of[8], of[9], of[10], of[11], of[12] };
    }
    s = pack_section(&pack, "place_layouts");
    maps->layout_count = (int)s->count;
    maps->layouts = NEW(SideLayout, s->count + MORE_LAYOUTS);
    for (n = 0; n < maps->layout_count; n++) {
        const u8 *of = s->data + n * 36;
        SideLayout *l = &maps->layouts[n];

        for (layer = 0; layer < SIDE_LAYERS; layer++) {
            l->start[layer] = (int)le32(of + 4 * layer);
            l->columns[layer] = of[16 + layer * 2];
            l->rows[layer] = of[17 + layer * 2];
        }
        l->there = of[22];
        l->own_2 = of[23];
        l->own_3 = of[24];
        l->half = of[25];
        for (layer = 0; layer < 4; layer++) {
            l->drift[layer] = (s8)of[26 + layer];
        }
        l->main = of[30];
        l->sub = of[31];
        l->mixing = of[32];
    }
    s = pack_section(&pack, "layout_tiles");
    tile_count = (int)s->count;
    maps->tiles = NEW(u16, tile_count + MORE_LAYOUTS * LAYOUT_TILES);
    memcpy(maps->tiles, s->data, s->bytes);
    copy_pieces(maps, &tile_count);
    maps->sets[0] = pack_blocks_of(&pack, "place_tile_sets");
    maps->sets[1] = pack_blocks_of(&pack, "place_over_sets");
    maps->sheets[0] = pack_blocks_of(&pack, "ground_sheets");
    maps->sheets[1] = pack_blocks_of(&pack, "over_sheets");
    s = pack_section(&pack, "ground_sheet_sets");
    maps->sheet_sets = get_copy(s->data, s->bytes);
    s = pack_section(&pack, "place_colours");
    maps->colours = get_copy(s->data, s->bytes);
    s = pack_section(&moving, "place_moving_tiles");
    maps->moving = get_copy(s->data, s->bytes);
    maps->moving_sheets = pack_blocks_of(&moving, "moving_tile_sheets");
    pack_free(&pack);
    pack_free(&moving);
    for (n = 0; n < maps->layout_count; n++) {
        maps->layouts[n].first_set = NOWHERE;
    }
    for (n = 0; n < PLACES; n++) {
        const SidePlace *place = &maps->places[n];
        SideLayout *l = &maps->layouts[place->layout];

        if (place->set != NOTHING) {
            l->sets |= (u64)1 << place->set;
            l->first_set = l->first_set == NOWHERE ? place->set : l->first_set;
        }
    }
    /* What is found out later on has its room from now on: whoever finds it gives back what he takes. */
    for (n = 0; n < SETS; n++) {
        if (maps->sets[0].p[n].n) {
            find_ground(maps, n);
        }
    }
    for (n = 0; n < 2; n++) {
        int count = (n ? OVER_SETS : SETS) * SET_TILES;

        maps->looks[n] = NEW(SideLook, count);
        maps->known[n] = NEW(bool, count);
    }
    return maps;
}

SideLimits side_limits(const SideMaps *maps, int number)
{
    const SidePlace *place = &maps->places[number];
    int columns = maps->layouts[place->layout].columns[0], rows = maps->layouts[place->layout].rows[0];

    if (place->whole) {
        return (SideLimits){ 0, columns - 1, 0, rows - 1 };
    }
    /* They can lie past the layer, where it goes round. */
    return (SideLimits){ place->left, place->left >= columns ? place->right : MIN(place->right, columns - 1),
                         place->top, place->top >= rows ? place->bottom : MIN(place->bottom, rows - 1) };
}

/* The set of map tiles that a layout's numbers are of: a place's own, if some place shows it with that. */
static int set_for(const SideMaps *maps, int layout, int own)
{
    const SideLayout *l = &maps->layouts[MAX(layout, 0)];

    if (layout < 0 || l->first_set == NOWHERE) {
        fail("no place shows the map %d", layout);
    }
    return own < SETS && l->sets >> own & 1 ? own : l->first_set;
}

/* Whether some place shows both of two tiles: maps have places side by side that have nothing in common. */
static bool together(const SideMaps *maps, SideSource one, SideSource other)
{
    int n;

    for (n = 0; n < PLACES; n++) {
        if (maps->places[n].layout == one.layout && maps->places[n].set != NOTHING) {
            SideLimits l = side_limits(maps, n);

            if (l.left <= MIN(one.column, other.column) && MAX(one.column, other.column) <= l.right
                && l.top <= MIN(one.row, other.row) && MAX(one.row, other.row) <= l.bottom) {
                return true;
            }
        }
    }
    return false;
}

static bool is_seen(const SideMaps *maps, int number, int layer)
{
    const SidePlace *place = &maps->places[number];
    const SideLayout *l = &maps->layouts[place->layout];

    if (layer == 2 && (!l->there || place->over == NOTHING)) {
        return false;
    }
    return (l->main | l->sub) >> layer & 1;
}

/* Whether a layer that is seen keeps step with the first. */
static bool goes_along(const SideMaps *maps, int place, int layer)
{
    const SideLayout *l = &maps->layouts[maps->places[place].layout];

    if ((layer == 1 && (l->own_2 || l->half || l->drift[0] || l->drift[1]))
        || (layer == 2 && (l->own_3 || l->drift[2] || l->drift[3]))) {
        return false;
    }
    return is_seen(maps, place, layer);
}

int side_tile(const SideMaps *maps, int layout, int layer, int column, int row)
{
    const SideLayout *l = &maps->layouts[layout];

    return maps->tiles[l->start[layer] + mod(row, l->rows[layer]) * l->columns[layer] + mod(column, l->columns[layer])];
}

/* The tiles that a set of map tiles is drawn with, and which of them move by themselves. */
static void find_ground(SideMaps *maps, int number)
{
    SideGround *g = &maps->grounds[number];
    int n, k;

    g->art = get(1024 * 64);
    for (n = 0; n < 6; n++) {
        int sheet = maps->sheet_sets[number * 8 + n];

        if (sheet != NOTHING) {
            memcpy(g->art + (256 + n * 128) * 64, maps->sheets[0].p[sheet].data,
                   MIN(maps->sheets[0].p[sheet].n, (size_t)(n < 5 ? 128 : 124) * 64));
        }
    }
    for (n = 0; n < 12; n++) {
        const u8 *of = maps->moving + number * 12 * 34 + n * 34;
        int first = (int)le16(of);
        size_t from = le16(of + 18) * 64;       /* the first of its eight pictures */

        if (first == 0xFFFF) {
            continue;
        }
        if (first > 1020) {
            fail("moving tiles outside the sheets");
        }
        if (from < maps->moving_sheets.p[number].n) {
            memcpy(g->art + first * 64, maps->moving_sheets.p[number].data + from,
                   MIN(256, maps->moving_sheets.p[number].n - from));
        }
        for (k = 0; k < 4; k++) {
            g->moves[first + k] = true;
        }
    }
}

static const SideGround *ground(const SideMaps *maps, int number)
{
    if (number < 0 || number >= SETS || maps->grounds[number].art == NULL) {
        fail("no set of map tiles has the number %d", number);
    }
    return &maps->grounds[number];
}

/* ==== a side ==== */

SidePic side_pic(int wide, int high, int dot)
{
    SidePic p = { wide, high, get((size_t)(wide * high)) };

    if (dot) {
        memset(p.dots, dot, (size_t)(wide * high));
    }
    return p;
}

int side_colours_apart(int one, int other)
{
    return abs(side_part(one, 0) - side_part(other, 0)) + abs(side_part(one, 1) - side_part(other, 1))
        + abs(side_part(one, 2) - side_part(other, 2));
}

const SideApart *side_apart(const Side *side)
{
    SideApart *apart = NEW(SideApart, 1);
    int one, other;

    for (one = 0; one < 128; one++) {
        for (other = 0; other < 128; other++) {
            apart->of[one][other] = (u8)side_colours_apart(side->colours[one], side->colours[other]);
        }
    }
    return apart;
}

SideCell side_own_dots(int high) { return (SideCell){ SIDE_OWN_DOTS, 0, (u8)high, 0, 0 }; }

Side *side_new(SideMaps *maps, int place, const int *layers, int layer_count, int first, int last, int top, int rows, int columns)
{
    Side *side = NEW(Side, 1);
    int number = maps->places[place].colours, n;

    side->maps = maps;
    side->place = place;
    side->layer_count = layer_count;
    memcpy(side->layers, layers, (size_t)layer_count * sizeof *layers);
    side->first = first;
    side->last = last;
    side->top = top;
    side->rows = rows;
    side->columns = columns;
    side->layout = maps->places[place].layout;
    side->set = maps->places[place].set;
    side->over = maps->places[place].over;
    for (n = 0; n < 105 && number != NOTHING; n++) {
        side->colours[(n / 15 + 1) * 16 + n % 15 + 1] = (int)le16(maps->colours + number * 210 + 2 * n);
    }
    side->left = first - columns - 1;
    side->wide = last - first + 1 + 2 * columns + 2;
    side->high = rows + 2;
    side->cells = NEW(SideSource, side->wide * side->high);
    for (n = 0; n < side->wide * side->high; n++) {
        side->cells[n].layout = SIDE_NO_LAYOUT;
    }
    for (n = 0; n < SIDE_LAYERS; n++) {
        side->mended[n] = NEW(const SideLook *, side->wide * side->high);
    }
    return side;
}

bool side_has(const Side *side, int layer)
{
    int n;

    for (n = 0; n < side->layer_count; n++) {
        if (side->layers[n] == layer) {
            return true;
        }
    }
    return false;
}

int side_beside(const Side *side, int n)
{
    return n < side->columns ? side->first - side->columns + n : side->last + 1 + n - side->columns;
}

/* Where a place is in the side's tables, or -1. */
static int slot(const Side *side, int column, int row)
{
    int x = column - side->left, y = row - side->top + 1;

    return x < 0 || x >= side->wide || y < 0 || y >= side->high ? -1 : y * side->wide + x;
}

SideSource *side_cell(const Side *side, int column, int row)
{
    int at = slot(side, column, row);

    return at < 0 || side->cells[at].layout == SIDE_NO_LAYOUT ? NULL : &side->cells[at];
}

void side_set_cell(Side *side, int column, int row, int layout, int from_column, int from_row)
{
    int at = slot(side, column, row);
    SideSource *cell = at < 0 ? NULL : &side->cells[at];

    if (cell == NULL) {
        fail("a tile laid outside its side");
    }
    *cell = (SideSource){ layout, from_column, from_row, cell->layout == SIDE_NO_LAYOUT ? side->laid++ : cell->order };
}

SideSource side_source(const Side *side, int column, int row)
{
    const SideSource *cell;

    if (row >= side->top && row < side->top + side->rows) {
        if (side->first <= column && column <= side->last) {
            return (SideSource){ side->layout, column, row, 0 };
        }
        cell = side_cell(side, column, row);
        if (cell != NULL) {
            return *cell;
        }
    }
    return (SideSource){ SIDE_NO_LAYOUT, 0, 0, 0 };
}

int side_number(const Side *side, int layer, SideSource source)
{
    if (source.layout == SIDE_NO_LAYOUT) {
        fail("nothing is laid at a place beside %03X", (unsigned)side->place);
    }
    return side_tile(side->maps, source.layout, layer, source.column, source.row);
}

const SideLook *side_look(Side *side, int layer, int column, int row)
{
    int at = slot(side, column, row);

    if (at >= 0 && side->mended[layer][at] != NULL) {
        return side->mended[layer][at];
    }
    return side_look_of(side, layer, side_source(side, column, row));
}

/* The look of a tile of a set, out of its cells and the art. */
static void make_look(SideLook *look, const Blocks *sets, int set, int number, const u8 *art, size_t art_bytes, int colours)
{
    const u8 *cell = sets->p[set].data + (number * 4) * 6;
    int n, x, y;

    if ((size_t)(number * 4 + 4) * 6 > sets->p[set].n) {
        fail("a set of map tiles has no number %d", number);
    }
    for (n = 0; n < 4; n++, cell += 6) {
        int tile = (int)le16(cell), palette = cell[2], across = cell[4], down = cell[5];

        if ((size_t)(tile + 1) * 64 > art_bytes) {
            fail("a map tile of dots that are not there");
        }
        look->cells[n] = (SideCell){ (s16)tile, (u8)palette, cell[3], (u8)across, (u8)down };
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 8; x++) {
                int dot = art[tile * 64 + (down ? 7 - y : y) * 8 + (across ? 7 - x : x)];

                look->dots[n / 2 * 8 + y][n % 2 * 8 + x] = (u8)(dot ? palette * colours + dot : 0);
            }
        }
    }
}

const SideLook *side_look_of(Side *side, int layer, SideSource source)
{
    SideMaps *maps = side->maps;
    int number = side_number(side, layer, source), set = side->over, over = layer == 2, n;
    SideLook *look, **others;

    if (!over) {
        set = set_for(maps, source.layout, side->set);
    } else if (set >= OVER_SETS) {
        fail("no set of map tiles over the ground has the number %d", set);
    }
    if (number >= SET_TILES) {
        fail("no map tile has the number %d", number);
    }
    look = &maps->looks[over][set * SET_TILES + number];
    if (!maps->known[over][set * SET_TILES + number]) {
        if (over) {
            make_look(look, &maps->sets[1], set, number, maps->sheets[1].p[set].data, maps->sheets[1].p[set].n, 4);
        } else {
            make_look(look, &maps->sets[0], set, number, ground(maps, set)->art, 1024 * 64, 16);
        }
        maps->known[over][set * SET_TILES + number] = true;
    }
    if (over || set == side->set) {
        return look;
    }
    /* A cell of another set can stay only if this place's own set has the same tile under the same number. */
    if (side->foreign[set] == NULL) {
        side->foreign[set] = NEW(SideLook *, SET_TILES);
    }
    others = side->foreign[set];
    if (others[number] == NULL) {
        SideLook *own = others[number] = get_copy(look, sizeof *look);

        for (n = 0; n < 4; n++) {
            size_t at = (size_t)own->cells[n].tile * 64;

            if (memcmp(ground(maps, set)->art + at, ground(maps, side->set)->art + at, 64) != 0) {
                own->cells[n] = side_own_dots(own->cells[n].high);
            }
        }
    }
    return others[number];
}

void side_mend_with(Side *side, int layer, int column, int row, const SideLook *look)
{
    int at = slot(side, column, row);

    if (at >= 0) {
        side->mended[layer][at] = look;
    }
}

SideLook *side_new_look(Side *side, int layer, int column, int row)
{
    SideLook *look = NEW(SideLook, 1);

    side_mend_with(side, layer, column, row, look);
    return look;
}

SidePic side_whole_layer(SideMaps *maps, int place, int layer, Side **with)
{
    Side *side = side_new(maps, place, &layer, 1, 0, 0, 0, 1, 0);
    int columns = maps->layouts[side->layout].columns[layer], rows = maps->layouts[side->layout].rows[layer], column, row, y;
    SidePic p = side_pic(columns * DOTS, rows * DOTS, 0);

    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            const SideLook *look = side_look_of(side, layer, (SideSource){ side->layout, column, row, 0 });

            for (y = 0; y < DOTS; y++) {
                memcpy(side_dot(&p, column * DOTS, row * DOTS + y), look->dots[y], DOTS);
            }
        }
    }
    if (with != NULL) {
        *with = side;
    }
    return p;
}

static void lay(Side *side, const SideLine *line)
{
    int row, n, x, y;

    for (row = side->top; line->fill[0] >= 0 && row < side->top + side->rows; row++) {
        for (n = 0; n < 2 * side->columns; n++) {
            side_set_cell(side, side_beside(side, n), row, line->fill[0], line->fill[1], line->fill[2]);
        }
    }
    for (n = 0; n < line->patch_count; n++) {
        const SidePatch *p = &line->patches[n];

        for (y = 0; y < p->high; y++) {
            for (x = 0; x < p->wide; x++) {
                side_set_cell(side, p->column + x, p->row + y, p->layout, p->from_x + x, p->from_y + y);
            }
        }
    }
    if (line->made != NULL) {
        line->made(side);
    }
}

/* The same side for its other layers alone. */
static Side *without(Side *side, int layer)
{
    Side *rest;
    int n;

    if (!side_has(side, layer)) {
        return side;
    }
    rest = get_copy(side, sizeof *side);
    rest->layer_count = 0;
    for (n = 0; n < side->layer_count; n++) {
        if (side->layers[n] != layer) {
            rest->layers[rest->layer_count++] = side->layers[n];
        }
    }
    return rest;
}

/* The rows of a sky for the left and the right of layer 2. The open sea below it stays as it is. */
static void put_sky(Side *side, const SidePic *skies)
{
    int high = skies[0].high / DOTS, layer, n, row, y;

    for (n = 0; n < 2 * side->columns; n++) {
        int column = side_beside(side, n), of = n / side->columns;

        for (row = side->top; row < side->top + side->rows; row++) {
            for (layer = 0; layer < SIDE_LAYERS; layer++) {
                if (side->mended[layer][slot(side, column, row)] != NULL
                    && (row == high || side_number(side, 1, side_source(side, column, row)) == SIDE_BRIDGE_SEA)) {
                    side_mend_with(side, layer, column, row, NULL);
                }
            }
        }
        for (row = 0; row < high; row++) {
            SideLook *look = side_new_look(side, 1, column, row);

            for (y = 0; y < DOTS; y++) {
                memcpy(look->dots[y], side_dot(&skies[of], n % side->columns * DOTS, row * DOTS + y), DOTS);
            }
            for (y = 0; y < 4; y++) {
                look->cells[y] = side_own_dots(0);
            }
        }
    }
}

/* A rectangle of the layer's dots once more at a place beside it. */
static void put_end(Side *side, const SideEnd *end)
{
    int layer = end->layer - 1, column, row, x, y, n;
    u8 *new = get((size_t)(end->wide * end->high));

    for (y = 0; y < end->high; y++) {
        for (x = 0; x < end->wide; x++) {
            int from_x = end->x + x, from_y = end->y + y;

            new[y * end->wide + x] =
                side_look(side, layer, floor_div(from_x, DOTS),
                          floor_div(from_y, DOTS))->dots[mod(from_y, DOTS)][mod(from_x, DOTS)];
        }
    }
    for (row = floor_div(end->to_y, DOTS); row <= floor_div(end->to_y + end->high - 1, DOTS); row++) {
        for (column = floor_div(end->to_x, DOTS); column <= floor_div(end->to_x + end->wide - 1, DOTS); column++) {
            const SideLook *there;
            SideLook *look;

            if (side->first <= column && column <= side->last) {
                continue;
            }
            there = side_look(side, layer, column, row);
            look = side_new_look(side, layer, column, row);
            memcpy(look->dots, there->dots, sizeof look->dots);
            for (y = 0; y < DOTS; y++) {
                for (x = 0; x < DOTS; x++) {
                    int at_x = column * DOTS + x - end->to_x, at_y = row * DOTS + y - end->to_y;

                    if (at_x >= 0 && at_x < end->wide && at_y >= 0 && at_y < end->high && new[at_y * end->wide + at_x]) {
                        look->dots[y][x] = new[at_y * end->wide + at_x];
                    }
                }
            }
            for (n = 0; n < 4; n++) {
                side_one_palette(side, look->dots, n, 16);
                look->cells[n] = side_own_dots(there->cells[n].high);
            }
        }
    }
}

/* ==== where two pieces do not fit ==== */

typedef const SideLook *Looks[2];               /* of the layers of the ground that a side has */
typedef struct Place { int column, row; } Place;
typedef struct Pair { Place here, there; } Pair;
enum { AT_LEFT, AT_RIGHT, AT_TOP, AT_FOOT };

static int ground_layers(const Side *side, int *layers)
{
    int n, count = 0;

    for (n = 0; n < side->layer_count; n++) {
        if (side->layers[n] < 2) {
            layers[count++] = side->layers[n];
        }
    }
    return count;
}

/* The colour of what lies in front, of the looks of layer 1 and layer 2. */
static int seen_dot(const Side *side, const SideLook *const *looks, int count, int x, int y)
{
    int quarter = y / 8 * 2 + x / 8, n, behind = 0;

    for (n = 0; n < count; n++) {
        int dot = looks[n]->dots[y][x];

        if (dot && looks[n]->cells[quarter].high) {
            return side->colours[dot];
        }
        behind = behind ? behind : dot;
    }
    return side->colours[behind];
}

/* The colours along a side of a tile. */
static void edge_of(const Side *side, const SideLook *const *looks, int count, int which, int *edge)
{
    int n;

    for (n = 0; n < DOTS; n++) {
        int x = which == AT_LEFT ? 0 : which == AT_RIGHT ? DOTS - 1 : n;
        int y = which == AT_TOP ? 0 : which == AT_FOOT ? DOTS - 1 : n;

        edge[n] = seen_dot(side, looks, count, x, y);
    }
}

/* How far two edges are apart; a dot may have its like one further on. */
static int differ(const int *edge, const int *other)
{
    int all_dots = 0, n, near;

    for (n = 0; n < DOTS; n++) {
        int least = side_colours_apart(edge[n], other[n]);

        for (near = MAX(n - 1, 0); near < MIN(n + 2, DOTS); near++) {
            least = MIN(least, side_colours_apart(edge[n], other[near]));
        }
        all_dots += least;
    }
    return all_dots;
}

/* What stands beside a tile in the map it is from, or nothing at that map's edge. */
static SideSource next_to(const Side *side, SideSource source, int across, int down)
{
    const SideLayout *l = &side->maps->layouts[source.layout];
    SideSource next = { source.layout, source.column + across, source.row + down, 0 };
    int layer = side->layers[0];

    if (next.column < 0 || next.column >= l->columns[layer] || next.row < 0 || next.row >= l->rows[layer]
        || (side_has(side, 0) && !together(side->maps, source, next))) {
        next.layout = SIDE_NO_LAYOUT;
    }
    return next;
}

/* Whether two tiles side by side, or one above the other, are seen to be cut: they differ along their edge by much more
 * than either does from what stood there in its own map. */
static bool does_not_fit(Side *side, Pair pair, bool down)
{
    SideSource one = side_source(side, pair.here.column, pair.here.row),
        other = side_source(side, pair.there.column, pair.there.row);
    SideSource after, before;
    int layers[2], count = ground_layers(side, layers), n, far = down ? AT_FOOT : AT_RIGHT, near = down ? AT_TOP : AT_LEFT;
    int edge[DOTS], edge_there[DOTS], usual_edge[DOTS], usual = 0;
    Looks looks;

    if (one.layout == SIDE_NO_LAYOUT || other.layout == SIDE_NO_LAYOUT) {
        return false;
    }
    after = next_to(side, one, !down, down);
    if (after.layout == other.layout && after.column == other.column && after.row == other.row) {
        return false;
    }
    before = next_to(side, other, -!down, -down);
    for (n = 0; n < count; n++) {
        looks[n] = side_look(side, layers[n], pair.here.column, pair.here.row);
    }
    edge_of(side, looks, count, far, edge);
    for (n = 0; n < count; n++) {
        looks[n] = side_look(side, layers[n], pair.there.column, pair.there.row);
    }
    edge_of(side, looks, count, near, edge_there);
    if (after.layout != SIDE_NO_LAYOUT) {
        for (n = 0; n < count; n++) {
            looks[n] = side_look_of(side, layers[n], after);
        }
        edge_of(side, looks, count, near, usual_edge);
        usual = differ(edge, usual_edge);
    }
    if (before.layout != SIDE_NO_LAYOUT) {
        int other_way;

        for (n = 0; n < count; n++) {
            looks[n] = side_look_of(side, layers[n], before);
        }
        edge_of(side, looks, count, far, usual_edge);
        other_way = differ(usual_edge, edge_there);
        usual = MAX(usual, other_way);
    }
    return differ(edge, edge_there) > usual * 5 / 4 + 4 * DOTS;
}

void side_least_line(const int *apart, int lines, int wide, int *cuts)
{
    static const int ways[3] = { 0, -1, 1 };
    const s64 never = (s64)1 << 30;
    size_t mem = mark();
    s64 *before = NEW(s64, wide + 1), *costs = NEW(s64, wide + 1);
    s8 *came = get((size_t)(lines * (wide + 1)));
    int line, cut, n;

    for (line = 0; line < lines; line++, apart += wide) {
        s64 *turn;

        for (cut = 0; cut <= wide; cut++) {     /* the first dot that is the other's */
            s64 best = before[cut], cost = 0;
            int open = 0;

            for (n = 1; n < 3; n++) {
                int from = cut + ways[n];

                if (from >= 0 && from <= wide && before[from] < best) {
                    best = before[from];
                    came[line * (wide + 1) + cut] = (s8)ways[n];
                }
            }
            for (n = cut - 1; n <= cut; n++) {
                if (n >= 0 && n < wide && apart[n] != NOWHERE) {
                    cost += apart[n];
                    open++;
                }
            }
            /* The edge between the two tiles, where one of them can not be changed, is open to a cut as well. */
            cost = open ? cost * 2 / open : never;
            costs[cut] = MIN(best + cost, never);
        }
        turn = before;
        before = costs;
        costs = turn;
    }
    cut = 0;
    for (n = 1; n <= wide; n++) {
        cut = before[n] < before[cut] ? n : cut;
    }
    for (line = lines - 1; line >= 0; line--) {
        cuts[line] = cut;
        cut += came[line * (wide + 1) + cut];
    }
    release(mem);
}

static int nearest_in_palette(const Side *side, int dot, int palette, int colours)
{
    int best = palette * colours + 1, n;

    for (n = best + 1; n < palette * colours + colours; n++) {
        if (side_colours_apart(side->colours[n], side->colours[dot]) < side_colours_apart(side->colours[best],
                                                                                          side->colours[dot])) {
            best = n;
        }
    }
    return best;
}

void side_one_palette(const Side *side, u8 (*dots)[SIDE_DOTS], int quarter, int colours)
{
    int many[64] = { 0 }, palettes = 0, palette = 0, top = quarter / 2 * 8, left = quarter % 2 * 8, x, y, n;

    for (y = top; y < top + 8; y++) {
        for (x = left; x < left + 8; x++) {
            if (dots[y][x]) {
                palettes += many[dots[y][x] / colours]++ == 0;
            }
        }
    }
    if (palettes < 2) {
        return;
    }
    for (n = 1; n < 64; n++) {
        palette = many[n] > many[palette] ? n : palette;
    }
    for (y = top; y < top + 8; y++) {
        for (x = left; x < left + 8; x++) {
            int dot = dots[y][x];

            if (dot && dot / colours != palette) {
                dots[y][x] = (u8)nearest_in_palette(side, dot, palette, colours);
            }
        }
    }
}

/* A look with the dots of one where `taken` says so, and else of the other. A quarter with tiles that move is not
 * divided. */
static void join(Side *side, SideLook *out, const SideLook *one, const SideLook *other, bool (*taken)[DOTS])
{
    const bool *moves = ground(side->maps, side->set)->moves;
    int quarter, x, y;

    for (quarter = 0; quarter < 4; quarter++) {
        int top = quarter / 2 * 8, left = quarter % 2 * 8, many = 0;
        int tile = one->cells[quarter].tile, other_tile = other->cells[quarter].tile;
        const SideLook *more;
        bool whole;

        for (y = top; y < top + 8; y++) {
            for (x = left; x < left + 8; x++) {
                many += taken[y][x];
            }
        }
        whole = many == 0 || many == 64 || (tile >= 0 && moves[tile]) || (other_tile >= 0 && moves[other_tile]);
        more = many >= 32 ? one : other;
        out->cells[quarter] = whole ? more->cells[quarter] : side_own_dots(more->cells[quarter].high);
        for (y = top; y < top + 8; y++) {
            for (x = left; x < left + 8; x++) {
                out->dots[y][x] = (whole ? more : taken[y][x] ? one : other)->dots[y][x];
            }
        }
        if (!whole) {
            side_one_palette(side, out->dots, quarter, 16);
        }
    }
}

/* Along a run of pairs of tiles: the one goes on into the other up to the line where they differ least. */
static void cut(Side *side, const Pair *run, int count, bool down)
{
    typedef struct Strip { bool there; Looks one, other; } Strip;       /* what a tile has if it is the one's, and if not */
    Strip (*strips)[2] = get((size_t)count * sizeof *strips);
    int layers[2], layer_count = ground_layers(side, layers), number, which, n, deep;
    int *apart = NEW(int, count * DOTS * 2 * DOTS), *cuts = NEW(int, count * DOTS);

    for (number = 0; number < count; number++) {
        Place here = run[number].here, there = run[number].there;
        SideSource after = next_to(side, side_source(side, here.column, here.row), !down, down);
        SideSource before = next_to(side, side_source(side, there.column, there.row), -!down, -down);

        for (which = 0; which < 2; which++) {
            Place place = which ? there : here;
            SideSource source = which ? after : before;
            Strip *s = &strips[number][which];

            s->there = !(side->first <= place.column && place.column <= side->last) && source.layout != SIDE_NO_LAYOUT;
            for (n = 0; n < layer_count && s->there; n++) {
                const SideLook *own = side_look(side, layers[n], place.column, place.row);
                const SideLook *taken = side_look_of(side, layers[n], source);

                s->one[n] = which ? taken : own;
                s->other[n] = which ? own : taken;
            }
            /* For each line across the seam, how far the two differ at each of its 32 dots. */
            for (n = 0; n < DOTS; n++) {
                for (deep = 0; deep < DOTS; deep++) {
                    int x = down ? n : deep, y = down ? deep : n;

                    apart[((number * DOTS + n) * 2 + which) * DOTS + deep] = s->there
                        ? side_colours_apart(seen_dot(side, s->one, layer_count, x, y),
                                             seen_dot(side, s->other, layer_count, x, y))
                        : NOWHERE;
                }
            }
        }
    }
    side_least_line(apart, count * DOTS, 2 * DOTS, cuts);
    for (number = 0; number < count; number++) {
        for (which = 0; which < 2; which++) {
            Place place = which ? run[number].there : run[number].here;
            const Strip *s = &strips[number][which];
            bool taken[DOTS][DOTS];
            int x, y;

            if (!s->there) {
                continue;
            }
            for (y = 0; y < DOTS; y++) {
                for (x = 0; x < DOTS; x++) {
                    taken[y][x] = cuts[number * DOTS + (down ? x : y)] > which * DOTS + (down ? y : x);
                }
            }
            for (n = 0; n < layer_count; n++) {
                join(side, side_new_look(side, layers[n], place.column, place.row), s->one[n], s->other[n], taken);
            }
        }
    }
}

/* Cuts pieces that do not fit into each other. Each run of tiles along a seam is done in one go. */
static void mend(Side *side)
{
    int from = side->first - side->columns, columns = side->last - side->first + 1 + 2 * side->columns, way, line, n;
    Pair *run = NEW(Pair, MAX(columns, side->rows));

    for (way = 0; way < 2; way++) {
        bool down = way == 1;
        int lines = down ? side->rows : columns, along = down ? columns : side->rows;

        for (line = 0; line < lines - 1; line++) {
            int count = 0;

            for (n = 0; n <= along; n++) {
                Pair pair = { { from + (down ? n : line), side->top + (down ? line : n) },
                              { from + (down ? n : line + 1), side->top + (down ? line + 1 : n) } };

                if (n < along && does_not_fit(side, pair, down)) {
                    run[count++] = pair;
                    continue;
                }
                if (count) {
                    cut(side, run, count, down);
                }
                count = 0;
            }
        }
    }
}

/* ==== the two rules ==== */

typedef struct SideList { Side *p[12]; int n; } SideList;       /* of a place */

static void add_side(SideList *l, Side *side)
{
    if (l->n == COUNT(l->p)) {
        fail("more sides beside a place than there is room for");
    }
    l->p[l->n++] = side;
}

static bool is_time_gate(int place) { return place == 0x1A6 || place == 0x1A7; }     /* scenes take their pictures out of
                                                                    these maps: nothing is added to layer 1 */

/* The colour of a tile that has only one, in all its layers together, or NOWHERE. */
static int one_colour(Side *side, SideSource source)
{
    int layers[2], count = ground_layers(side, layers), n, x, y, colour;
    Looks looks;

    for (n = 0; n < count; n++) {
        looks[n] = side_look_of(side, layers[n], source);
    }
    colour = seen_dot(side, looks, count, 0, 0);
    for (y = 0; y < DOTS; y++) {
        for (x = 0; x < DOTS; x++) {
            if (seen_dot(side, looks, count, x, y) != colour) {
                return NOWHERE;
            }
        }
    }
    return colour;
}

/* The side of a place whose rim is all of one colour, or NULL. Nothing is needed beside pure black, unless another layer
 * goes on there. */
static Side *of_one_colour(SideMaps *maps, int place)
{
    SideLimits l = side_limits(maps, place);
    int wide = l.right - l.left + 1, layers[SIDE_LAYERS], count = 0, layer, row, n, colour = NOWHERE, over = NOWHERE;
    bool others = false;
    SideLine line = { .fill = { (s16)maps->places[place].layout, (s16)l.left, (s16)l.top } };
    Side *side;

    if (is_time_gate(place) || maps->places[place].set == NOTHING || l.bottom < l.top || wide < SCREEN || wide >= COLUMNS - 2) {
        return NULL;
    }
    for (layer = 0; layer < SIDE_LAYERS; layer++) {
        if (goes_along(maps, place, layer)) {
            layers[count++] = layer;
        } else if (layer > 0 && is_seen(maps, place, layer)) {
            others = true;
        }
    }
    side = side_new(maps, place, layers, count, l.left, l.right, l.top, l.bottom - l.top + 1, (COLUMNS - wide + 1) / 2);
    for (n = 0; n < 2; n++) {
        for (row = 0; row < side->rows; row++) {
            SideSource source = { side->layout, n ? side->last : side->first, side->top + row, 0 };
            int own = one_colour(side, source), own_over = side_has(side, 2) ? side_number(side, 2, source) : 0;

            if (own == NOWHERE || (colour != NOWHERE && own != colour) || (over != NOWHERE && own_over != over)) {
                return NULL;
            }
            colour = own;
            over = own_over;
        }
    }
    if (colour == 0 && !others) {
        return NULL;
    }
    lay(side, &line);
    return side;
}

/* The side of a line of the table. */
static Side *of_line(SideMaps *maps, const SideLine *line)
{
    int layers[SIDE_LAYERS], place = line->places[0], n;
    Side *side;

    for (n = 0; n < line->layer_count; n++) {
        layers[n] = line->layers[n] - 1;
    }
    side = side_new(maps, place, layers, line->layer_count, line->first, line->last, line->top, line->rows, line->columns);
    lay(side, line);
    if (ground_layers(side, layers) && !side_sea_as_laid(place) && !side_more_as_laid(place) && !side_huts_has(place)
        && !side_rooms_as_laid(place)) {
        mend(side);
    }
    if (side_huts_has(place)) {
        side_huts_lay(side);
    }
    side_growth(side);
    side_more_finish(side);
    for (n = 0; n < side_sea_sky_count; n++) {
        const SideSky *sky = &side_sea_skies[n];

        if (sky->places[0] == place || sky->places[1] == place) {
            SidePic whole = side_whole_layer(maps, SIDE_BRIDGE_PATTERN, SIDE_BRIDGE_PATTERN_LAYER, NULL), skies[2];

            side_bridge_cape(&whole, sky->cape, sky->high * DOTS, &skies[0], &skies[1]);
            put_sky(side, skies);
        }
    }
    side_rooms_put(side);
    for (n = 0; n < side_end_count; n++) {
        if (side_ends[n].place == place && side_has(side, side_ends[n].layer - 1)) {
            put_end(side, &side_ends[n]);
        }
    }
    return side;
}

static bool is_first_place(const SideLine *lines, int count, int place)
{
    int n, k;

    for (n = 0; n < count; n++) {
        for (k = 0; k < lines[n].place_count; k++) {
            if (lines[n].places[k] == place) {
                return true;
            }
        }
    }
    return false;
}

/* The sides of the tables, by place. */
static void compose(SideMaps *maps, SideList *sides)
{
    const struct { const SideLine *lines; int count; } tables[] = {
        { side_patch_lines, side_patch_line_count }, { side_sea_lines, side_sea_line_count },
        { side_more_lines, side_more_line_count },
        { side_huts_lines, side_huts_line_count }, { side_rooms_lines, side_rooms_line_count }
    };
    int table, n, k;

    for (table = 0; table < COUNT(tables); table++) {
        for (n = 0; n < tables[table].count; n++) {
            const SideLine *line = &tables[table].lines[n];
            Side *side;

            if (table == 0 && (is_first_place(side_sea_lines, side_sea_line_count, line->places[0])
                               || is_first_place(side_more_lines, side_more_line_count, line->places[0])
                               || is_first_place(side_rooms_lines, side_rooms_line_count, line->places[0]))) {
                continue;
            }
            breathe();
            side = of_line(maps, line);
            for (k = 0; k < line->place_count; k++) {
                add_side(&sides[line->places[k]], side);
            }
        }
    }
}

/* ==== what is painted ==== */

typedef const SideLook *const *Own;

/* Whether the layer's tiles stand in front in a row: as most of those do that have anything in them, there or, if that row
 * is empty, in all the layer. */
static int in_front(Own own, int columns, int rows, int row)
{
    int all, n, quarter, x, y;

    for (all = 0; all < 2; all++) {
        int many[2] = { 0, 0 };

        for (n = all ? 0 : row * columns; n < (all ? rows : row + 1) * columns; n++) {
            for (quarter = 0; quarter < 4; quarter++) {
                bool any = false;

                for (y = 0; y < 8; y++) {
                    for (x = 0; x < 8; x++) {
                        any |= own[n]->dots[quarter / 2 * 8 + y][quarter % 2 * 8 + x] != 0;
                    }
                }
                many[own[n]->cells[quarter].high != 0] += any;
            }
        }
        if (many[0] || many[1]) {
            return many[1] > many[0];
        }
    }
    return 0;
}

/* The side of a layer that is worked out dot by dot. */
static Side *painted(SideMaps *maps, const SidePainted *p)
{
    int first = p->first, last = p->last, layer = p->layer, columns = (COLUMNS - SCREEN) / 2, own_columns = last - first + 1,
        row, column, y, n;
    SidePic picture, sides[2];
    const SideLook **own;
    SideLook *looks;
    Side *side;
    size_t mem;

    if (p->all_round) {
        columns = (MAP_SIDE - own_columns) / 2;
    }
    side = side_new(maps, p->places[0], &layer, 1, first, last, p->top, p->rows, columns);
    looks = NEW(SideLook, 2 * columns * p->rows);
    mem = mark();                               /* what is needed from now on is given back */
    own = NEW(const SideLook *, own_columns * p->rows);
    picture = side_pic(own_columns * DOTS, p->rows * DOTS, 0);
    for (row = 0; row < p->rows; row++) {
        for (column = 0; column < own_columns; column++) {
            const SideLook *look = own[row * own_columns + column] = side_look(side, layer, first + column, p->top + row);

            for (y = 0; y < DOTS; y++) {
                memcpy(side_dot(&picture, column * DOTS, row * DOTS + y), look->dots[y], DOTS);
            }
        }
    }
    sides[0] = side_pic(columns * DOTS, p->rows * DOTS, 0);
    sides[1] = side_pic(columns * DOTS, p->rows * DOTS, 0);
    p->paint(side, &picture, &sides[0], &sides[1], p->how);
    for (row = 0; row < p->rows; row++) {
        int high = in_front(own, own_columns, p->rows, row);

        for (n = 0; n < 2 * columns; n++, looks++) {
            for (y = 0; y < DOTS; y++) {
                memcpy(looks->dots[y], side_dot(&sides[n / columns], n % columns * DOTS, row * DOTS + y), DOTS);
            }
            for (y = 0; y < 4; y++) {
                side_one_palette(side, looks->dots, y, layer == 2 ? 4 : 16);
                looks->cells[y] = side_own_dots(high);
            }
            side_mend_with(side, layer, side_beside(side, n), p->top + row, looks);
        }
    }
    memset(side->foreign, 0, sizeof side->foreign);
    release(mem);
    return side;
}

/* More of the layer's own picture, laid of pieces of it (field_side_quilt.c). `sources`: other places whose layer has the
 * same art: place, layer, the columns and rows of dots. Of several `layings` from `chance` on the one is taken whose pieces
 * fit best. */
typedef struct Source { int place, layer, x, end_x, y, end_y; } Source;
typedef struct Quilted {
    int piece_wide, piece_high, cut, moved, tries, again, chance, layings;
    const Source *sources;
    int source_count, level;
    bool stays;                                 /* it does not go round down */
} Quilted;

static void quilted(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *with)
{
    const Quilted *how = with;
    const SideApart *apart = side_apart(side);
    SideQuiltFrom *sources = NEW(SideQuiltFrom, how->source_count);
    int wide = left->wide, there = picture->wide, n, y;
    double best = 0;

    for (n = 0; n < how->source_count; n++) {
        const Source *s = &how->sources[n];
        SidePic whole = side_whole_layer(side->maps, s->place, s->layer, NULL);

        whole.dots += s->y * whole.wide;
        whole.high = MIN(whole.high, s->end_y) - s->y;
        sources[n] = (SideQuiltFrom){ whole, s->x, s->end_x, 0 };
    }
    for (n = 0; n < how->layings; n++) {
        SideQuilt quilt = {
            .picture = picture, .apart = apart, .piece_wide = how->piece_wide, .piece_high = how->piece_high,
            .least_cut = how->cut,
            .moved = how->moved, .tries = how->tries, .again = how->again, .chance = how->chance + n, .sources = sources,
            .source_count = how->source_count, .goes_round = !how->stays, .level = how->level
        };
        SidePic after, before;

        side_quilt_start(&quilt);
        if (side->last - side->first + 1 + 2 * side->columns == MAP_SIDE) {     /* it goes round, wider than before */
            after = side_quilt_lay(&quilt, there, 2 * wide, true, true);
            before = after;
            before.dots += wide;
        } else {
            after = side_quilt_lay(&quilt, there, wide, true, false);
            before = side_quilt_lay(&quilt, -wide, wide, false, true);
        }
        if (n > 0 && quilt.cost >= best) {
            continue;
        }
        best = quilt.cost;
        for (y = 0; y < picture->high; y++) {
            memcpy(side_dot(left, 0, y), side_dot(&before, 0, y), (size_t)wide);
            memcpy(side_dot(right, 0, y), side_dot(&after, 0, y), (size_t)wide);
        }
    }
}

/* The valley of the North Cape, of place 1CB's picture, which has nothing else in it (field_side_valley.c). */
static void valley(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    const SideApart *apart = side_apart(side);
    SidePic clean = side_whole_layer(side->maps, 0x1CB, 1, NULL);

    (void)none;
    clean.high = MIN(clean.high, picture->high);
    side_valley(&clean, true, apart, left);
    side_valley(&clean, false, apart, right);
}

static void earth(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    const SideApart *apart = side_apart(side);

    (void)none;
    side_earth(picture, true, apart, left);
    side_earth(picture, false, apart, right);
}

/* The things of a layer's sky at other places (field_side_scatter.c). */
static void scattered(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *how)
{
    int bright[SIDE_COLOURS], wide = left->wide, n, y;
    SidePic rows;

    for (n = 0; n < SIDE_COLOURS; n++) {
        bright[n] = side_part(side->colours[n], 0) + side_part(side->colours[n], 1) + side_part(side->colours[n], 2);
    }
    rows = how != NULL ? side_scatter(picture, 2 * wide, bright, how) : side_scatter_clusters(picture, 2 * wide, bright);
    for (y = 0; y < picture->high; y++) {
        memcpy(side_dot(right, 0, y), side_dot(&rows, 0, y), (size_t)wide);
        memcpy(side_dot(left, 0, y), side_dot(&rows, wide, y), (size_t)wide);
    }
}

static void water(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    SidePic waves = side_pic(picture->wide, picture->high, 0);
    int n;

    (void)side;
    (void)none;
    for (n = 0; n < picture->wide * picture->high; n++) {
        waves.dots[n] = (u8)(picture->dots[n] - WATER_FIRST);
    }
    side_water(&waves, true, left);
    side_water(&waves, false, right);
    for (n = 0; n < left->wide * left->high; n++) {
        left->dots[n] += WATER_FIRST;
        right->dots[n] += WATER_FIRST;
    }
}

enum { SKY_LEFT = 3, SKY_RIGHT = 34 };          /* their shapes */

static void night_sky(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    const SideApart *apart = side_apart(side);

    (void)none;
    side_sky(picture, side->colours, apart, true, SKY_LEFT, left);
    side_sky(picture, side->colours, apart, false, SKY_RIGHT, right);
}

static void bridge(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    SidePic whole = side_whole_layer(side->maps, side->place, side->layers[0], NULL);

    (void)picture;
    (void)none;
    side_bridge(&whole, left, right);
}

static void bridge_broken(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    static const int layers[2] = { 0, 1 };
    const SideLine *shore = side_sea_lines;
    SidePic whole = side_whole_layer(side->maps, side->place, side->layers[0], NULL), sea = side_pic(DOTS, DOTS, 0);
    SidePic rows = side_pic((SIDE_BRIDGE_SHORE_END - SIDE_BRIDGE_SHORE) * DOTS, 16 * DOTS, 0);
    Side *laid;
    int column, y;

    (void)picture;
    (void)none;
    while (shore->places[0] != side->place) {
        shore++;
    }
    laid = side_new(side->maps, side->place, layers, 2, shore->first, shore->last, shore->top, shore->rows, shore->columns);
    lay(laid, shore);
    for (column = SIDE_BRIDGE_SHORE; column < SIDE_BRIDGE_SHORE_END; column++) {
        for (y = 0; y < rows.high; y++) {
            memcpy(side_dot(&rows, (column - SIDE_BRIDGE_SHORE) * DOTS, y),
                   side_look(laid, 1, column, y / DOTS)->dots[y % DOTS], DOTS);
        }
    }
    for (y = 0; y < DOTS; y++) {
        memcpy(side_dot(&sea, 0, y), side_dot(&whole, SIDE_BRIDGE_PLAIN * DOTS, 4 * DOTS + y), DOTS);
    }
    side_bridge_broken(&whole, &sea, &rows, left, right);
}

static void mist(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    (void)side;
    (void)none;
    side_mist(picture, true, left);
    side_mist(picture, false, right);
}

static void moonlit(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    (void)side;
    (void)none;
    side_moonlight(picture, true, left);
    side_moonlight(picture, false, right);
}

static void dead_trees(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    (void)side;
    (void)none;
    side_gate(picture, true, left);
    side_gate(picture, false, right);
}

static void tips(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    (void)side;
    (void)none;
    side_shapes_tips(picture, true, 0, 3, 10, left);
    side_shapes_tips(picture, false, 0, 3, 10, right);
}

enum { RIM = 84 };                              /* the row down to which the Earth is seen */

static void earth_rim(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    (void)side;
    (void)none;
    side_shapes_earth_rim(picture, true, RIM, left);
    side_shapes_earth_rim(picture, false, RIM, right);
}

/* The deck of the Black Omen comes to its end, and the Earth's rim goes on behind it. The sky is there twice, in the colours
 * of the moon and, from a row on, in those of the haze, which a script lights up. That row is one from edge to edge, as in
 * the place itself. */
static void omen_deck(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    enum { MOON_SKY = 65, MOON_SKY_TOO = 79, HAZE_SKY = 58, HAZE_FROM = 48 };
    int n, of;

    (void)side;
    (void)none;
    for (of = 0; of < 2; of++) {
        SidePic *out = of ? right : left, rim = side_pic(out->wide, out->high, 0);

        side_shapes_tips(picture, !of, RIM, 1.4, 10, out);
        side_shapes_earth_rim(picture, !of, RIM, &rim);
        for (n = 0; n < out->wide * out->high; n++) {
            out->dots[n] = out->dots[n] ? out->dots[n] : rim.dots[n];
            if (n >= HAZE_FROM * out->wide && (out->dots[n] == MOON_SKY || out->dots[n] == MOON_SKY_TOO)) {
                out->dots[n] = HAZE_SKY;
            }
        }
    }
}

static void tower_shade(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    static const int rims[2] = { 101, 100 };

    (void)side;
    (void)picture;
    (void)none;
    side_shapes_tower_shade(true, 16, 256, 111, rims, left);
    side_shapes_tower_shade(false, 16, 256, 111, rims, right);
}

static void last_battle(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    (void)side;
    (void)none;
    last_battle_sides_burst(picture->dots, left->wide, left->dots, right->dots);
}

/* The same sky behind Magus' tower, which hides what is on the left: the tower's picture has the sky from `from_x` on in
 * its first column, and so many dots lower. What is above the bridge's picture is in the one of place 0B6, which has the
 * sky lowest. */
typedef struct TowerSky { int from_x, down; } TowerSky;

static void tower_sky(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *with)
{
    enum { LOWEST = 64 };
    const TowerSky *how = with;
    Side *of;
    SidePic whole = side_whole_layer(side->maps, 0x01C, 1, &of), above = side_whole_layer(side->maps, 0x0B6, 1, NULL);
    SidePic more = side_pic(right->wide, 256, 0);
    u8 like[256];
    int n, dot, x, y;

    for (dot = 0; dot < 256; dot++) {
        like[dot] = (u8)dot;
        if (dot >= 64 && dot < 128) {
            like[dot] = 17;
            for (n = 18; n < 32; n++) {
                if (side_colours_apart(side->colours[n], of->colours[dot]) < side_colours_apart(side->colours[like[dot]],
                                                                                                of->colours[dot])) {
                    like[dot] = (u8)n;
                }
            }
        }
    }
    side_sky(&whole, side->colours, side_apart(side), false, SKY_RIGHT, &more);
    for (y = 0; y < picture->high; y++) {
        int row = MAX(0, y - how->down), own = how->from_x ? whole.wide - how->from_x : 0;

        memset(side_dot(left, 0, y), *side_dot(picture, 0, y), (size_t)left->wide);
        for (x = 0; x < right->wide; x++) {
            if (x >= own) {
                dot = like[*side_dot(&more, x - own, row)];
            } else if (y < how->down) {
                dot = *side_dot(&above, how->from_x + x, LOWEST - how->down + y);
            } else {
                dot = like[*side_dot(&whole, how->from_x + x, row)];
            }
            *side_dot(right, x, y) = (u8)dot;
        }
    }
}

/* Usually: pieces of 48 by 48, a cut of 16, at will up and down, 70 tries, 9000 for what was taken before, chance 1, once. */
static const Quilted plain = { 48, 48, 16, SIDE_QUILT_AT_WILL, 70, 9000, 1, 1, NULL, 0, 0, false };
#define clouds plain                            /* the white ones that a floor stands on */
/* round the Blackbird */
static const Quilted high_clouds = { 48, 48, 16, SIDE_QUILT_AT_WILL, 70, 9000, 4, 1, NULL, 0, 0, false };
static const Quilted snow = { 112, 64, 20, SIDE_QUILT_AT_WILL, 300, 1000, 1, 1, NULL, 0, 0, false };
static const Quilted broad = { 96, 96, 30, SIDE_QUILT_AT_WILL, 70, 9000, 1, 1, NULL, 0, 0, false };
static const Quilted best_of_six = { 80, 56, 24, SIDE_QUILT_AT_WILL, 600, 500, 1, 6, NULL, 0, 0, false };
static const Source lava_from[] = {
    { 0x12A, 1, 580, 1024, 304, 640 }, { 0x12A, 1, 800, 960, 0, 300 }, { 0x12A, 1, 0, 100, 0, 300 }, { 0x1CA, 1, 0, 80, 0, 512 },
    { 0x1CA, 1, 176, 256, 0, 512 }
};
static const Quilted lava = { 48, 48, 16, 60, 200, 6000, 1, 1, lava_from, 5, 112, true };
static const Quilted lava_below = { 48, 48, 16, 60, 200, 4000, 1, 1, lava_from + 3, 2, 96, true };
static const SideScatter stars = { .room = 8, .joined = .35, .small = 40, .chance = 7 };
static const TowerSky tower_near = { 112, 32 }, tower_far = { 0, 64 };

#define ROUND(last) true, 0, last, 0            /* first ... top; what does not go round has them written out */
static const SidePainted before_halls[] = {
    { { 0x0D1, 0x0D2, 0x0D3, 0x0E2, 0x0F1, 0x0F2, 0x0D6, 0x0D7, 0x0D8, 0x0DA, 0x0DC, 0x158, 0x0D9, 0x0DD }, 14, 2, ROUND(31), 16,
      quilted, &snow },
    { { 0x0B0, 0x1BE, 0x1BF }, 3, 2, ROUND(31), 16, scattered, &stars },
    { { 0x0AD }, 1, 1, ROUND(15), 16, quilted, &broad },
    { { 0x020, 0x059, 0x087, 0x15D }, 4, 1, ROUND(SIDE_BRIDGE_KEPT - 1), 7, bridge, NULL },
    { { 0x085 }, 1, 1, true, SIDE_BRIDGE_BROKEN, SIDE_BRIDGE_BROKEN_LAST, 0, 16, bridge_broken, NULL }
};
static const SidePainted after_halls[] = {
    { { 0x008, 0x055 }, 2, 2, ROUND(15), 16, scattered, NULL },
    { { 0x00A }, 1, 2, ROUND(15), 16, scattered, NULL },
    { { 0x014 }, 1, 2, ROUND(15), 16, scattered, NULL },
    { { 0x024 }, 1, 2, ROUND(15), 16, scattered, NULL },
    { { 0x071 }, 1, 2, ROUND(15), 16, scattered, NULL },
    { { 0x0D0, 0x0E3 }, 2, 2, ROUND(15), 16, scattered, NULL },
    { { 0x110 }, 1, 2, ROUND(15), 16, scattered, NULL },
    { { 0x133, 0x15F }, 2, 2, ROUND(15), 16, scattered, NULL },
    { { 0x1D2 }, 1, 2, ROUND(15), 16, scattered, NULL },
    { { 0x106, 0x107 }, 2, 2, ROUND(15), 16, quilted, &plain },
    { { 0x1E1 }, 1, 1, ROUND(15), 16, quilted, &plain },
    { { 0x1E1 }, 1, 2, ROUND(15), 16, quilted, &best_of_six },
    { { 0x16E }, 1, 1, ROUND(15), 16, quilted, &clouds },
    { { 0x1C1 }, 1, 1, ROUND(15), 32, quilted, &clouds },
    { { 0x0A5 }, 1, 1, false, 0, 15, 0, 18, moonlit, NULL },
    { { 0x0A5 }, 1, 2, false, 0, 15, 0, 39, dead_trees, NULL },
    { { 0x0B0, 0x1BE }, 2, 1, false, 0, 31, 0, 18, moonlit, NULL },
    { { 0x105 }, 1, 1, false, 48, 63, 19, 21, quilted, &lava },
    { { 0x12D, 0x1CA }, 2, 1, false, 0, 15, 0, 32, quilted, &lava_below },
    { { 0x1B0 }, 1, 1, ROUND(15), 16, quilted, &clouds },
    { { 0x179 }, 1, 1, ROUND(15), 16, quilted, &clouds },
    { { 0x16A }, 1, 1, ROUND(15), 16, quilted, &high_clouds },
    { { 0x16B, 0x16C, 0x16D }, 3, 1, ROUND(15), 16, quilted, &high_clouds },
    { { 0x15A }, 1, 2, ROUND(15), 16, tips, NULL },
    { { 0x15B }, 1, 2, ROUND(15), 16, tips, NULL },
    { { 0x15C, 0x15E, 0x1C8 }, 3, 2, ROUND(15), 16, tips, NULL },
    { { 0x15D }, 1, 2, ROUND(15), 16, tips, NULL },
    { { 0x1C9 }, 1, 2, ROUND(15), 16, tips, NULL },
    { { 0x1CB }, 1, 2, ROUND(15), 16, tips, NULL },
    { { 0x18D }, 1, 1, false, 0, 15, 0, 16, valley, NULL },
    { { 0x1CB }, 1, 1, false, 0, 15, 0, 16, valley, NULL },
    { { 0x06B }, 1, 0, false, 0, 15, 0, 16, omen_deck, NULL },
    { { 0x06B }, 1, 1, ROUND(15), 16, earth, NULL },
    { { 0x06B }, 1, 2, false, 0, 15, 0, 16, earth_rim, NULL },
    { { 0x1D8 }, 1, 1, ROUND(15), 16, quilted, &plain },
    { { 0x106, 0x107 }, 2, 1, false, 0, 15, 0, 16, mist, NULL },
    { { 0x1D3, 0x1A7 }, 2, 1, false, 0, 15, 0, 16, water, NULL },
    { { 0x1A6 }, 1, 1, false, 0, 15, 0, 16, water, NULL },
    { { 0x01C, 0x05A, 0x15B }, 3, 1, false, 0, 15, 0, 16, night_sky, NULL },
    { { 0x01C, 0x05A, 0x15B }, 3, 0, ROUND(47), 64, tower_shade, NULL },
    { { 0x1DF }, 1, 0, false, 0, 15, 1, 14, last_battle, NULL },
    { { 0x04B }, 1, 1, false, 0, 15, 0, 16, tower_sky, &tower_near },
    { { 0x0B6 }, 1, 1, false, 0, 15, 0, 16, tower_sky, &tower_far }
};

/* ==== as the game reads them ==== */

/* The sets of sides, each with its new map tiles and their dots. */
typedef struct Written {
    Blocks sets, looks, art, over_art;          /* one block for each set of sides */
    Bytes tiles;
    Blocks blocks;                              /* the runs of numbers in `tiles`, and */
    Ints blocks_at;                             /* where they begin */
    struct { SideList *p; int n, room; } numbers;
} Written;

/* A map tile in the game's form; its new tiles are added to the others of the set. */
static void put_map_tile(Bytes *out, const SideLook *look, Blocks *art, int colours)
{
    int quarter, x, y;

    for (quarter = 0; quarter < 4; quarter++) {
        SideCell cell = look->cells[quarter];
        int tile = cell.tile, palette = cell.palette;

        if (tile == SIDE_OWN_DOTS) {
            u8 dots[64];
            int most = 0;

            for (y = 0; y < 8; y++) {
                for (x = 0; x < 8; x++) {
                    int dot = look->dots[quarter / 2 * 8 + y][quarter % 2 * 8 + x];

                    most = MAX(most, dot);
                    dots[y * 8 + x] = (u8)(dot % colours);
                }
            }
            palette = most / colours;
            tile = FIRST_TILE + block_number(art, dots, sizeof dots);
        }
        put_u16(out, tile);
        put_u8(out, palette);
        put_u8(out, cell.high);
        put_u8(out, cell.across);
        put_u8(out, cell.down);
    }
}

static void join_blocks(Blocks *to, const Blocks *of)
{
    Bytes all = { 0 };
    int n;

    for (n = 0; n < of->n; n++) {
        put_bytes(&all, of->p[n].data, of->p[n].n);
    }
    block_add(to, all.p, all.n);
}

/* In layer 1 of these a script takes away the walls, the arms or the spikes that go on beside the place. */
static bool goes(int place) { return place == 0x0AD || place == 0x1A7 || place == 0x1D3 || place == 0x1DB; }

static void write_sides(Written *w, const SideList *sides)
{
    Blocks looks = { 0 }, art[2] = { { 0 }, { 0 } };
    Bytes records = { 0 };
    int s, l, n, row, number;

    for (s = 0; s < sides->n; s++) {
        Side *side = sides->p[s];

        for (l = 0; l < side->layer_count; l++) {
            int layer = side->layers[l];
            Bytes numbers = { 0 };

            for (row = side->top; row < side->top + side->rows; row++) {
                for (n = 0; n < 2 * side->columns; n++) {
                    int column = side_beside(side, n);
                    const SideLook *look = side->mended[layer][slot(side, column, row)];

                    if (look == NULL && layer < 2 && set_for(side->maps, side_source(side, column, row).layout,
                                                             side->set) != side->set) {
                        look = side_look(side, layer, column, row);
                    }
                    if (look == NULL) {
                        number = side_number(side, layer, side_source(side, column, row));
                    } else {
                        Bytes tile = { 0 };

                        put_map_tile(&tile, look, &art[layer == 2], layer == 2 ? 4 : 16);
                        number = SET_TILES + block_number(&looks, tile.p, tile.n);
                    }
                    put_u16(&numbers, number);
                }
            }
            number = block_number(&w->blocks, numbers.p, numbers.n);
            if (number == w->blocks_at.n) {
                add_int(&w->blocks_at, (int)(w->tiles.n / 2));
                put_bytes(&w->tiles, numbers.p, numbers.n);
            }
            put_u8(&records, layer);
            put_u8(&records, side->first);
            put_u8(&records, side->last);
            put_u8(&records, side->columns);
            put_u8(&records, side->top);
            put_u8(&records, side->rows);
            put_u16(&records, layer == 0 && goes(side->place));
            put_u32(&records, w->blocks_at.p[number]);
        }
    }
    block_add(&w->sets, records.p, records.n);
    join_blocks(&w->looks, &looks);
    join_blocks(&w->art, &art[0]);
    join_blocks(&w->over_art, &art[1]);
}

/* The number of a place's sides together: some places have the very same. */
static int number_of(Written *w, const SideList *sides)
{
    int n;

    for (n = 0; n < w->numbers.n; n++) {
        if (w->numbers.p[n].n == sides->n && memcmp(w->numbers.p[n].p, sides->p, (size_t)sides->n * sizeof *sides->p) == 0) {
            return n;
        }
    }
    *ADD(&w->numbers) = *sides;
    write_sides(w, sides);
    return n;
}

static void all_sides(SideMaps *maps, SideList *sides)
{
    const struct { const SidePainted *p; int n; } tables[3] = {
        { before_halls, COUNT(before_halls) }, { side_halls_painted, side_halls_painted_count },
        { after_halls, COUNT(after_halls) }
    };
    bool of_layer_1[PLACES] = { false };
    int table, n, k, i;

    compose(maps, sides);
    for (table = 0; table < COUNT(tables); table++) {
        for (n = 0; n < tables[table].n; n++) {
            for (k = 0; k < tables[table].p[n].place_count && tables[table].p[n].layer == 0; k++) {
                of_layer_1[tables[table].p[n].places[k]] = true;
            }
        }
    }
    for (n = 0; n < PLACES; n++) {
        Side *side = of_layer_1[n] || (sides[n].n && side_has(sides[n].p[0], 0)) ? NULL : of_one_colour(maps, n);

        if (side != NULL) {
            SideList rest = sides[n];

            sides[n].n = 0;
            add_side(&sides[n], side);
            for (i = 0; i < rest.n; i++) {
                add_side(&sides[n], rest.p[i]);
            }
        }
    }
    for (table = 0; table < COUNT(tables); table++) {
        for (n = 0; n < tables[table].n; n++) {
            const SidePainted *p = &tables[table].p[n];
            Side *side;

            breathe();
            side = painted(maps, p);
            for (k = 0; k < p->place_count; k++) {
                SideList *of = &sides[p->places[k]], others = *of;

                of->n = 0;
                if (p->layer == 0) {
                    add_side(of, side);
                }
                for (i = 0; i < others.n; i++) {
                    if (others.p[i]->layer_count != 1 || others.p[i]->layers[0] != p->layer) {
                        add_side(of, others.p[i]->top == side->top ? without(others.p[i], p->layer) : others.p[i]);
                    }
                }
                if (p->layer != 0) {
                    add_side(of, side);
                }
            }
        }
    }
}

void build_field_sides(const Rom *rom, Pack *pack)
{
    static const char *const shared[] = {
        "side_set_of_place", "side_sets", "side_sets.starts", "side_tiles", "side_looks", "side_looks.starts", "side_art",
        "side_art.starts", "side_over_art", "side_over_art.starts", "place_rooms", "place_rooms.starts"
    };
    SideMaps *maps;
    SideList *sides;
    Written written = { 0 };
    Blocks rooms;
    int *numbers, n;

    for (n = 0; n < COUNT(shared); n++) {
        share(shared[n]);
    }
    if (rom->jp) {                              /* all of it is shared: what stands in the US version's file is for both */
        return;
    }
    maps = side_maps(rom);
    sides = NEW(SideList, PLACES);
    all_sides(maps, sides);
    rooms = side_rooms_records(PLACES);
    pack_blocks(pack, "place_rooms", &rooms);
    numbers = NEW(int, PLACES);
    for (n = 0; n < PLACES; n++) {
        numbers[n] = sides[n].n && !side_rooms_without_sides(n) ? number_of(&written, &sides[n]) : 0xFFFF;
    }
    pack_u16(pack, "side_set_of_place", numbers, PLACES);
    pack_blocks(pack, "side_sets", &written.sets);
    pack_bytes(pack, "side_tiles", &written.tiles, 2);
    pack_blocks(pack, "side_looks", &written.looks);
    pack_blocks(pack, "side_art", &written.art);
    pack_blocks(pack, "side_over_art", &written.over_art);
}
