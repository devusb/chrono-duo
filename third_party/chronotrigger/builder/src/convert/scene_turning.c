/* scene_turning.c: the picture that turns before the stars, and the edge of the planet it falls to.
 *
 * The edge was drawn for the screen's corner alone. What a wide window or a tall one shows more of it is made here of the
 * drawn piece: the edge is a circle, so that pieces of the drawn arc are turned along it, each from another place in the
 * arc and with an uneven seam to the one before. */
#include <math.h>

#include "scene_program.h"

static const Piece tiles_at = { 0x2D, 0x2D }, tile_list = { 0x3F, 0x3F }, listed_tiles = { 0x42, 0x42 },
    star_tiles = { 0x33, 0x33 }, map = { 0x30, 0x30 }, colours = { 0x3C, 0x3C }, sprite_colours = { 0x36, 0x36 };
enum {
    MAP_COLUMNS = 64, MAP_ROWS = 7, LISTED = 0x60,
    EDGE_PARTS = 0x56FD, EDGE_WIDE = 96, EDGE_HIGH = 112,       /* the drawn piece */
    DARK_TILE = 36, DARK = 2,                   /* the planet within */
    LEFT = -272, RIGHT = 176, TOP = -112, FOOT = 160,           /* how far it is made, in dots from the drawn piece's corner */
    LARGE = 16                                  /* dots of a large sprite each way */
};

/* the planet, in dots from the drawn piece's corner, and between which angles its edge is drawn, in degrees */
static const double centre_x = -230.59, centre_y = 301.40, radius = 374.56;
static const double drawn_first = 33.0, drawn_last = 51.5;
static const double lap = 5.0;                  /* by so much a piece lies over the one before */
/* the pieces from the drawn one on, upward and downward: by how much later each begins in the arc, and how deep below the
 * edge its coasts are seen */
static const struct { double later, depth; }
    on_ward[] = { { 2.0, 99 }, { 7.0, 20 }, { 0.0, 99 }, { 5.0, 16 }, { 1.0, 20 }, { 6.5, 99 }, { 3.0, 16 } },
    back_ward[] = { { 4.0, 16 }, { 0.5, 99 }, { 6.0, 20 } };

/* a piece laid along the circle: from an angle, one way, from an angle in the drawn arc, so large and deep */
typedef struct Arc { double at, way, begin, size, depth; } Arc;
typedef struct Edge {
    u8 art[EDGE_HIGH][EDGE_WIDE];
    struct { Arc *p; int n, room; } arcs;
} Edge;

static int nearest(double number)
{
    return (int)floor(number + 0.5);
}

static double ragged(double depth, int piece)
{
    return 2.5 + 1.6 * sin_py(depth * 0.21 + piece * 2.1) + 0.7 * sin_py(depth * 0.73 + piece);
}
static const double least_ragged = 0.1, most_ragged = 4.9;      /* it is always between these */

static void lay_arcs(Edge *e)
{
    double span = drawn_last - drawn_first, at = drawn_last - lap;
    int n;

    for (n = 0; at < 150; n++) {
        double later = on_ward[n % COUNT(on_ward)].later;

        *ADD(&e->arcs) = (Arc){ at, 1, drawn_first + later, span - later, on_ward[n % COUNT(on_ward)].depth };
        at = at + span - later - lap;
    }
    at = drawn_first + lap;
    for (n = 0; at > -10; n++) {
        double later = back_ward[n % COUNT(back_ward)].later;

        *ADD(&e->arcs) = (Arc){ at, -1, drawn_last - later, span - later, back_ward[n % COUNT(back_ward)].depth };
        at = at - (span - later - lap);
    }
}

/* The drawn piece's dot at an angle and a depth. */
static int drawn(const Edge *e, double angle, double depth)
{
    double r = radius - depth;
    int x, y;

    angle = angle * (PI_PY / 180.0);
    x = nearest(centre_x + r * cos_py(angle));
    y = nearest(centre_y - r * sin_py(angle));
    if (x < 0 || x >= EDGE_WIDE || y >= EDGE_HIGH) {
        return DARK;
    }
    return y < 0 ? 0 : e->art[y][x];
}

/* A dot beside the drawn piece. */
static int beyond(const Edge *e, int x, int y)
{
    double across = x - centre_x, up = centre_y - y, r = hypot_py(across, up), depth = radius - r, angle;
    int dot = -1, n;

    if (depth < -1.5) {
        return 0;
    }
    angle = atan2_py(up, across) * (180.0 / PI_PY);
    for (n = e->arcs.n - 1; n >= 0; n--) {      /* the last one laid there is seen */
        const Arc *arc = &e->arcs.p[n];
        double on = (angle - arc->at) * arc->way;

        if ((arc->way > 0) == (x < 0) && on < arc->size && on >= least_ragged
            && (on >= most_ragged || ragged(depth, n) <= on)) {
            dot = depth < arc->depth ? drawn(e, arc->begin + on * arc->way, depth) : DARK;
            break;
        }
    }
    /* just beside the drawn piece its streaks run out along the circle */
    if (x < 0 && x > -10) {
        if (-(1 + 1.6 * ragged(depth, 5)) < x) {
            int line = nearest(centre_y - sqrt(MAX(r * r - centre_x * centre_x, 0)));

            if (line >= 0 && line < EDGE_HIGH) {
                dot = e->art[line][x > -3 ? -1 - x : 1];
            }
        }
    } else if (x >= 0 && y >= EDGE_HIGH && y < EDGE_HIGH + 10) {
        if (y < EDGE_HIGH + (1 + 1.6 * ragged(depth, 5))) {
            double height = centre_y - EDGE_HIGH + 1;
            int column = nearest(centre_x + sqrt(r * r - height * height));

            if (column >= 0 && column < EDGE_WIDE) {
                dot = e->art[EDGE_HIGH - 1][column];
            }
        }
    }
    return dot < 0 || (dot == 0 && depth > 3) ? DARK : dot;
}

/* Where a dot of a large sprite is. */
static size_t place_of(int tile, int x, int y)
{
    return (size_t)((tile + (x >> 3) + (y >> 3) * 16) * 64 + (y & 7) * 8 + (x & 7));
}

/* Large sprites for all that is seen beside the drawn piece, their tiles behind the others. */
static Parts parts_beyond(const Edge *e, Bytes *tiles)
{
    int rows = (int)(tiles->n / (16 * 64)), more = 0, left, top, x, y;
    Parts parts = { 0 };

    for (top = TOP; top < FOOT; top += LARGE) {
        for (left = LEFT; left < RIGHT; left += LARGE) {
            u8 block[LARGE][LARGE];
            int nothing = 0, dark = 0, tile = DARK_TILE;
            Part part = { 0 };

            if (left >= 0 && left < EDGE_WIDE && top >= 0 && top < EDGE_HIGH) {
                continue;
            }
            for (y = 0; y < LARGE; y++) {
                for (x = 0; x < LARGE; x++) {
                    block[y][x] = (u8)beyond(e, left + x, top + y);
                    nothing += block[y][x] == 0;
                    dark += block[y][x] == DARK;
                }
            }
            if (nothing == LARGE * LARGE) {
                continue;
            }
            if (dark != LARGE * LARGE) {
                size_t end;

                tile = ((rows + 1) / 2 * 2 + more / 8 * 2) * 16 + more % 8 * 2;
                more++;
                end = (size_t)((tile / 16 + 2) * 16 * 64);
                put_zeros(tiles, end > tiles->n ? end - tiles->n : 0);
                for (y = 0; y < LARGE; y++) {
                    for (x = 0; x < LARGE; x++) {
                        tiles->p[place_of(tile, x, y)] = block[y][x];
                    }
                }
            }
            part.x = left;
            part.y = top;
            part.tile = tile;
            part.large = 1;
            *ADD(&parts) = part;
        }
    }
    return parts;
}

void build_scene_turning(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Bytes piece, out = { 0 }, listed, list, packed = { 0 }, tiles;
    Edge *edge = NEW(Edge, 1);
    Parts parts, beside;
    size_t n;
    int i, x, y;

    piece = program_piece(&program, tiles_at);
    for (n = 0; n < piece.n; n++) {
        put_u8(&out, piece.p[n] & 15);
        put_u8(&out, piece.p[n] >> 4);
    }
    pack_bytes(pack, "turning_tiles", &out, 64);
    piece = program_piece(&program, map);
    out = (Bytes){ 0 };
    for (n = 0; n < MAP_COLUMNS * MAP_ROWS && n < piece.n; n++) {
        put_cell(&out, piece.p[n]);
    }
    pack_bytes(pack, "turning_map", &out, 6);
    scene_pack_words(pack, "turning_colours", program_plain(&program, colours, 0x20));
    scene_pack_words(pack, "turning_sprite_colours", program_plain(&program, sprite_colours, 0x40));

    listed = program_piece(&program, listed_tiles);
    list = program_plain(&program, tile_list, LISTED);
    for (n = 0; n < list.n; n++) {
        size_t at = MIN((size_t)list.p[n] * 32, listed.n);

        put_bytes(&packed, listed.p + at, MIN(listed.n - at, 32));
    }
    piece = program_piece(&program, star_tiles);
    put_bytes(&packed, piece.p, piece.n);
    tiles = scene_dots(packed.p, packed.n, 4);
    parts = program_parts(&program, EDGE_PARTS, PART_LARGE);
    scene_pack_parts(pack, "turning_edge", parts.p, parts.n);

    for (i = 0; i < parts.n; i++) {
        const Part *part = &parts.p[i];

        for (y = 0; y < LARGE; y++) {
            for (x = 0; x < LARGE; x++) {
                size_t at = place_of(part->tile, x, y);

                if (at >= tiles.n) {
                    fail("the planet's edge has no tile %d", part->tile);
                }
                if (part->x + x < EDGE_WIDE && part->y + y < EDGE_HIGH) {
                    edge->art[part->y + y][part->x + x] = tiles.p[at];
                }
            }
        }
    }
    lay_arcs(edge);
    beside = parts_beyond(edge, &tiles);
    pack_bytes(pack, "turning_sprite_tiles", &tiles, 64);
    scene_pack_parts(pack, "turning_edge_beyond", beside.p, beside.n);
}
