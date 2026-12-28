/* effect_sides.c: what the pictures of a screen effect have beside the 256 dots that the original's screen showed
 * (btlgfx/effect_tile_maps.c of the game lays them out). No part itself.
 *
 * Each is put together anew from the effect's own art, so that nothing in a wide window is seen twice: nets and bolts of
 * lightning from the strands that the effects' pictures are drawn with, and what leaves the picture goes on; discs, lumps
 * and bubbles as whole things, each with a time and a place of its own.
 *
 * An effect gets for each of its pictures one picture for the quarter on the left and one or more for those on the right. */
#include <math.h>
#include <stdlib.h>

#include "effect_sides.h"

enum {
    SIDE = 16,                                  /* cells of a picture, across and down */
    PICTURE = SIDE * SIDE,
    CELL_BYTES = 6,
    EMPTY = 0x00EE,                             /* a cell is kept as the cartridge has it, as one word (put_cell) */
    MOST_QUARTERS = 6                           /* of a plane */
};

/* the pictures of an effect, or those beside them, one after the other */
typedef struct Pictures { const u16 *cells; int n; } Pictures;

static Pictures unpacked(const u8 *data, size_t bytes)
{
    int count = (int)(bytes / CELL_BYTES), n;
    u16 *cells = NEW(u16, count);

    for (n = 0; n < count; n++) {
        const u8 *c = data + n * CELL_BYTES;

        cells[n] = (u16)(le16(c) | (u32)c[2] << 10 | (u32)c[3] << 13 | (u32)c[4] << 14 | (u32)c[5] << 15);
        if (le16(c) == EMPTY) {
            cells[n] = EMPTY;
        }
    }
    return (Pictures){ cells, count / PICTURE };
}

static const u16 *picture_of(const Pictures *pictures, int n) { return pictures->cells + n * PICTURE; }

static void put_picture(Bytes *out, const u16 *picture)
{
    int n;

    for (n = 0; n < PICTURE; n++) {
        put_cell(out, picture[n]);
    }
}

static u16 art(int tile, int across, int down)
{
    return (u16)(tile | 6 << 10 | 1 << 13 | across << 14 | down << 15);
}

/* ---- cells beside and in a picture: the picture has columns 0 to 15, what is composed goes on both sides of it ---- */
typedef struct Plane {
    int first, end;                             /* columns */
    s32 cells[SIDE][MOST_QUARTERS * SIDE];      /* by row, and by column from the first on; -1: nothing is there */
} Plane;

static void start_plane(Plane *p, const u16 *picture, int first, int end)
{
    int x, y;

    p->first = first;
    p->end = end;
    memset(p->cells, 0xFF, sizeof p->cells);
    for (y = 0; y < SIDE; y++) {
        for (x = 0; x < SIDE; x++) {
            if (picture[y * SIDE + x] != EMPTY) {
                p->cells[y][x - first] = picture[y * SIDE + x];
            }
        }
    }
}

static bool beside(const Plane *p, int x) { return (p->first <= x && x < 0) || (SIDE <= x && x < p->end); }
static bool in_side(int n) { return 0 <= n && n < SIDE; }

static int cell_at(const Plane *p, int x, int y)
{
    return in_side(y) && p->first <= x && x < p->end ? p->cells[y][x - p->first] : -1;
}

/* The pictures of the quarters but the first, from the left. */
static void put_quarters(Bytes *out, const Plane *p)
{
    int left, x, y;

    for (left = p->first; left < p->end; left += SIDE) {
        u16 picture[PICTURE];

        if (left == 0) {
            continue;
        }
        for (y = 0; y < SIDE; y++) {
            for (x = 0; x < SIDE; x++) {
                int cell = p->cells[y][left + x - p->first];

                picture[y * SIDE + x] = (u16)(cell < 0 ? EMPTY : cell);
            }
        }
        put_picture(out, picture);
    }
}

/* ---- things that are whole: discs, lumps and bubbles ---- */

/* Where a thing's middle lies is a corner of cells; cells are counted from there. */
typedef struct ThingCell { int x, y; u16 cell; } ThingCell;
typedef struct Thing { int size, n; ThingCell cells[100]; } Thing;      /* size: half of it, in cells */
enum { DISCS = 7, LUMPS = 8 };

/* A thing that is the same on all four sides, from the tiles of its upper left quarter. */
static Thing round_thing(const u8 *quadrant, int half)
{
    Thing out = { .size = half };
    int x, y, turn;

    for (y = 0; y < half; y++) {
        for (x = 0; x < half; x++) {
            int tile = quadrant[y * half + x];

            for (turn = 0; tile && turn < 4; turn++) {
                int across = turn >> 1, down = turn & 1;

                out.cells[out.n++] = (ThingCell){ across ? half - 1 - x : x - half, down ? half - 1 - y : y - half,
                                                  art(tile, across, down) };
            }
        }
    }
    return out;
}

static Thing square(u16 upper_left, u16 upper_right, u16 lower_left, u16 lower_right)
{
    return (Thing){ 1, 4, { { -1, -1, upper_left }, { 0, -1, upper_right }, { -1, 0, lower_left }, { 0, 0, lower_right } } };
}

static const Thing *make_discs(void)
{
    static const u8 quadrants[DISCS][25] = {
        { 0, 0, 0x0A, 0x0C, 0x0E, 0, 0x28, 0x2A, 0x24, 0x24, 0x46, 0x48, 0x24, 0x24, 0x24, 0x66, 0x24, 0x24, 0x24, 0x24,
          0x68, 0x24, 0x24, 0x24, 0x24 },
        { 0, 0x02, 0x04, 0x06, 0x20, 0x22, 0x24, 0x24, 0x40, 0x24, 0x24, 0x24, 0x60, 0x24, 0x24, 0x24 },
        { 0x4A, 0x2C, 0x2E, 0x6A, 0x24, 0x24, 0x6C, 0x24, 0x24 },
        { 0x42, 0x44, 0x62, 0x24 }, { 0x64 }, { 0x26 }, { 0xAC }
    };
    static const u8 halves[DISCS] = { 5, 4, 3, 2, 1, 1, 1 };
    Thing *out = NEW(Thing, DISCS);
    int n;

    for (n = 0; n < DISCS; n++) {
        out[n] = round_thing(quadrants[n], halves[n]);
    }
    return out;
}

static const Thing *make_lumps(void)
{
    static const u8 first = 0xAA, tiles[6][4] = {
        { 0x62, 0x64, 0x82, 0x84 }, { 0x66, 0x68, 0x86, 0x88 }, { 0x6A, 0x6C, 0x8A, 0x8C }, { 0x6E, 0xA0, 0x8E, 0xC0 },
        { 0xA2, 0xA4, 0xC2, 0xC4 }, { 0xA6, 0xA8, 0xC6, 0xC8 }
    };
    Thing *out = NEW(Thing, LUMPS);
    int n;

    out[0] = round_thing(&first, 1);
    out[1] = square(art(0x60, 0, 0), art(0x60, 1, 0), art(0x80, 0, 0), art(0x60, 1, 1));
    for (n = 0; n < COUNT(tiles); n++) {
        out[2 + n] = square(art(tiles[n][0], 0, 0), art(tiles[n][1], 0, 0), art(tiles[n][2], 0, 0), art(tiles[n][3], 0, 0));
    }
    return out;
}

/* Only beside the picture: what is in it is there. */
static void put_thing(Plane *p, const Thing *thing, int x, int y)
{
    int n;

    for (n = 0; n < thing->n; n++) {
        const ThingCell *c = &thing->cells[n];

        if (beside(p, x + c->x) && in_side(y + c->y)) {
            p->cells[y + c->y][x + c->x - p->first] = c->cell;
        }
    }
}

typedef struct Round { int x, y, size; } Round;
typedef struct Rounds { Round *p; int n, room; } Rounds;

/* Whether two round things leave a gap between them. */
static bool apart(Round one, Round other, double gap)
{
    double least = one.size + other.size + gap;

    return (one.x - other.x) * (one.x - other.x) + (one.y - other.y) * (one.y - other.y) >= least * least;
}

typedef struct Known { int birth, x, y; } Known;
typedef struct Birth { int birth, height; } Birth;

/* Things that come and pass through their stages, one with each picture. */
typedef struct Changing {
    Plane *planes;
    int count;
    const Thing *stages;
    int stage_count;
    Rounds *there;                              /* by the picture */
} Changing;

static void live(Changing *c, int birth, int x, int y)
{
    int stage;

    for (stage = 0; stage < c->stage_count; stage++) {
        *ADD(&c->there[birth + stage]) = (Round){ x, y, c->stages[stage].size };
        if (birth + stage < c->count) {
            put_thing(&c->planes[birth + stage], &c->stages[stage], x, y);
        }
    }
}

static bool has_room(const Changing *c, int birth, int x, int y, double gap)
{
    int stage, n;

    for (stage = 0; stage < c->stage_count; stage++) {
        const Rounds *there = &c->there[birth + stage];

        for (n = 0; n < there->n; n++) {
            if (!apart((Round){ x, y, c->stages[stage].size }, there->p[n], gap)) {
                return false;
            }
        }
    }
    return true;
}

/* `known` are the things of the picture itself that reach over its edge, `births` the pictures in which one comes and
 * about how high, for each side. */
static const Plane *changing(const Pictures *pictures, Random *chance, const Thing *stages, int stage_count,
                             const Known *known, int known_count, const Birth *const births[2], const int birth_counts[2],
                             double gap)
{
    Changing c = { NEW(Plane, pictures->n), pictures->n, stages, stage_count, NEW(Rounds, pictures->n + stage_count) };
    int most = 0, side, n, attempt;

    for (n = 0; n < pictures->n; n++) {
        start_plane(&c.planes[n], picture_of(pictures, n), -SIDE, 2 * SIDE);
    }
    for (n = 0; n < known_count; n++) {
        live(&c, known[n].birth, known[n].x, known[n].y);
    }
    for (n = 0; n < stage_count; n++) {
        most = MAX(most, stages[n].size);
    }
    for (side = 0; side < 2; side++) {
        int first = side == 0 ? -SIDE + 2 : SIDE + most;

        for (n = 0; n < birth_counts[side]; n++) {
            Birth own = births[side][n];

            for (attempt = 0; attempt < 400; attempt++) {
                int x = first + random_below(chance, SIDE - most - 1);
                int y = own.height + random_int(chance, -1 - attempt / 60, 1 + attempt / 60);

                if (in_side(y) && has_room(&c, own.birth, x, y, gap)) {
                    live(&c, own.birth, x, y);
                    break;
                }
            }
        }
    }
    return c.planes;
}

/* A picture that is all one colour is so on its sides. */
static void discs(const Pictures *pictures, Random *chance, Bytes *out)
{
    static const Known known[] = { { 2, 12, 12 }, { 5, 2, 14 }, { 6, 13, 0 } };
    static const Birth left[] = { { 1, 9 }, { 2, 3 }, { 4, 12 }, { 5, 5 }, { 7, 10 }, { 9, 3 } };
    static const Birth right[] = { { 0, 11 }, { 3, 5 }, { 4, 8 }, { 6, 12 }, { 8, 4 }, { 10, 10 } };
    static const Birth *const births[2] = { left, right };
    static const int counts[2] = { COUNT(left), COUNT(right) };
    const Plane *planes = changing(pictures, chance, make_discs(), DISCS, known, COUNT(known), births, counts, 0.9);
    int n, y;

    for (n = 0; n < pictures->n; n++) {
        const u16 *picture = picture_of(pictures, n);
        bool plain = picture[0] != EMPTY;

        for (y = 1; y < SIDE && plain; y++) {
            plain = memcmp(picture, picture + y * SIDE, SIDE * sizeof *picture) == 0;
        }
        if (plain) {
            put_picture(out, picture);
            put_picture(out, picture);
        } else {
            put_quarters(out, &planes[n]);
        }
    }
}

static void lumps(const Pictures *pictures, Random *chance, Bytes *out)
{
    const Thing *stages = make_lumps();
    struct { Known *p; int n, room; } whole = { 0 }, cut = { 0 };
    const Birth *births[2];
    const Plane *planes;
    Birth *all;
    int counts[2], n, x, y, k;

    /* where the pictures have a lump's first stage, and those that their edge cuts */
    for (n = 0; n < pictures->n; n++) {
        const u16 *picture = picture_of(pictures, n);

        for (y = 1; y < SIDE; y++) {
            for (x = 0; x <= SIDE; x++) {
                int own = 0;
                bool there = true;

                for (k = 0; k < stages[0].n; k++) {
                    const ThingCell *c = &stages[0].cells[k];

                    if (in_side(x + c->x)) {
                        own++;
                        there = there && picture[(y + c->y) * SIDE + x + c->x] == c->cell;
                    }
                }
                if (there && own == 4) {
                    *ADD(&whole) = (Known){ n, x, y };
                } else if (there) {
                    *ADD(&cut) = (Known){ n, x, y };
                }
            }
        }
    }
    counts[0] = counts[1] = whole.n + cut.n;
    births[0] = births[1] = all = NEW(Birth, counts[0]);
    for (n = 0; n < counts[0]; n++) {
        const Known *one = n < whole.n ? &whole.p[n] : &cut.p[n - whole.n];

        all[n] = (Birth){ one->birth, one->y };
    }
    planes = changing(pictures, chance, stages, LUMPS, cut.p, cut.n, births, counts, 0.42);
    for (n = 0; n < pictures->n; n++) {
        put_quarters(out, &planes[n]);
    }
}

/* One picture that drifts by: other bubbles in the three quarters that follow it. */
static void bubbles(const Pictures *pictures, Random *chance, Bytes *out)
{
    enum { QUARTERS = 3 };
    static const Round first[] = { { 0, 7, 1 }, { SIDE, 7, 1 }, { 4, 3, 3 }, { 3, 10, 2 }, { 13, 11, 3 }, { 14, 2, 1 } };
    static const u8 things[] = { 2, 2, 3, 3, 4, 4, 5, 5, 6, 6 };
    const Thing *all = make_discs();
    Plane *plane = NEW(Plane, 1);
    Rounds there = { 0 };
    int left, n, k, attempt;

    if (pictures->n == 0) {
        fail("the bubbles have no picture");
    }
    start_plane(plane, picture_of(pictures, 0), -SIDE, (QUARTERS + 1) * SIDE);
    for (n = 0; n < COUNT(first); n++) {
        *ADD(&there) = first[n];
    }
    put_thing(plane, &all[5], 0, 7);
    put_thing(plane, &all[5], SIDE, 7);
    for (left = -SIDE; left < (QUARTERS + 1) * SIDE; left += SIDE) {
        for (n = 0; left != 0 && n < COUNT(things); n++) {
            const Thing *thing = &all[things[n]];
            int half = thing->size;

            for (attempt = 0; attempt < 600; attempt++) {
                Round own = { left + random_below(chance, SIDE), 0, half };
                bool room;

                own.y = random_int(chance, half, SIDE - 1 - half);
                room = (own.x + half <= 0 || own.x - half >= SIDE) && own.x - half >= plane->first
                       && own.x + half <= plane->end;
                for (k = 0; k < there.n && room; k++) {
                    room = apart(own, there.p[k], 0.4);
                }
                if (room) {
                    *ADD(&there) = own;
                    put_thing(plane, thing, own.x, own.y);
                    break;
                }
            }
        }
    }
    put_quarters(out, plane);
}

/* ---- lightning ---- */

/* A piece of a bolt from the corner (0, 0): where it ends, and its cells: across, down and the tile. */
typedef struct StrandCell { s8 x, y; u16 cell; } StrandCell;
typedef struct Strand { int x, y, n; StrandCell cells[4]; } Strand;

/* Drawn from the lower left to the upper right, or upward. */
enum { THIN = 9, THICK = 7, SHORT = 2, STRANDS = THIN + THICK + SHORT, TURNS = 8 };
static const Strand strands[STRANDS] = {
    /* thin ones */
    { 0, -1, 2, { { -1, -1, 0x00 }, { 0, -1, 0x02 } } }, { 0, -1, 2, { { -1, -1, 0x04 }, { 0, -1, 0x06 } } },
    { 1, -1, 1, { { 0, -1, 0x0A } } }, { 1, -1, 1, { { 0, -1, 0x28 } } },
    { 1, -1, 1, { { 0, -1, 0x2A } } }, { 1, 0, 2, { { 0, -1, 0x0C }, { 0, 0, 0x2C } } },
    { 1, 0, 2, { { 0, -1, 0x0E }, { 0, 0, 0x2E } } }, { 1, -2, 2, { { 0, -2, 0x20 }, { 0, -1, 0x40 } } },
    { 2, -1, 2, { { 0, -1, 0x24 }, { 1, -1, 0x26 } } },
    /* thick ones */
    { 1, -2, 4, { { -1, -2, 0x60 }, { 0, -2, 0x62 }, { -1, -1, 0x80 }, { 0, -1, 0x82 } } },
    { 2, -2, 3, { { 1, -2, 0x6A }, { 0, -1, 0x88 }, { 1, -1, 0x8A } } },
    { 2, -2, 4, { { 0, -2, 0x6C }, { 1, -2, 0x6E }, { 0, -1, 0x8C }, { 1, -1, 0x8E } } },
    { 1, -2, 3, { { 0, -2, 0xA0 }, { 1, -2, 0xA2 }, { 0, -1, 0xC0 } } },
    { 2, -2, 4, { { 0, -2, 0xA4 }, { 1, -2, 0xA6 }, { 0, -1, 0xC4 }, { 1, -1, 0xC6 } } },
    { 2, -1, 4, { { 0, -2, 0xA8 }, { 1, -2, 0xAA }, { 0, -1, 0xC8 }, { 1, -1, 0xCA } } },
    { 2, -1, 3, { { 0, -1, 0xAC }, { 1, -1, 0xAE }, { 0, 0, 0xCC } } },
    /* two that end short of their corner: the pictures have them, but none are laid */
    { 1, -1, 1, { { 0, -1, 0x08 } } }, { 1, -1, 1, { { 0, -1, 0x22 } } }
};

/* Turned to all sides, and from the other end. */
typedef struct Ways { const Strand *p; int n; } Ways;
static Ways every_way(int first, int end)
{
    Strand *out = NEW(Strand, (end - first) * TURNS);
    int count = 0, n, turn, k;

    for (n = first; n < end; n++) {
        for (turn = 0; turn < 4; turn++) {
            int across = turn >> 1, down = turn & 1;
            Strand one = { across ? -strands[n].x : strands[n].x, down ? -strands[n].y : strands[n].y, strands[n].n, { { 0 } } };
            Strand back = { -one.x, -one.y, one.n, { { 0 } } };

            for (k = 0; k < one.n; k++) {
                const StrandCell *c = &strands[n].cells[k];

                one.cells[k] = (StrandCell){ (s8)(across ? -1 - c->x : c->x), (s8)(down ? -1 - c->y : c->y),
                                             art(c->cell, across, down) };
                back.cells[k] = (StrandCell){ (s8)(one.cells[k].x - one.x), (s8)(one.cells[k].y - one.y), one.cells[k].cell };
            }
            out[count++] = one;
            out[count++] = back;
        }
    }
    return (Ways){ out, count };
}

/* Lightning beside a picture, on the corners of its cells. Where bolts go round, up out of the picture and in from below,
 * their corners and cells keep the rows they come to on the way. */
enum {
    MOST_STEPS = 60,                            /* of a bolt */
    AROUND = 4,                                 /* corners so far outside are noted */
    ROWS_OVER = 2 * MOST_STEPS + 3 * AROUND,    /* rows that a bolt can come to, over and under the picture */
    ROWS = SIDE + 2 * ROWS_OVER,
    COLUMNS = MOST_QUARTERS * SIDE
};

typedef struct Spot { int x, y; } Spot;
typedef struct Laid { int x, y; u16 cell; } Laid;
typedef struct Bolt { Spot corners[MOST_STEPS + 1]; int corner_count; Laid cells[MOST_STEPS * 4]; int cell_count; } Bolt;
typedef struct Open { int x, y, out; } Open;

typedef struct Bolts {
    Plane plane;
    Random *chance;
    Ways ways;
    bool round_down;
    s8 nodes[SIDE + 1 + 2 * AROUND][COLUMNS + 1 + 2 * AROUND];  /* corners that a strand comes to: on which side, -1 or 1 */
    struct { Open *p; int n, room; } open;      /* and those from which one has to go on */
    Bolt bolt;                                  /* the one that walk() made last */
    int walk;                                   /* its number */
    int walked[ROWS][COLUMNS];                  /* the number of the last bolt that has a cell there */
} Bolts;

static s8 *node_at(Bolts *b, int x, int y)
{
    int column = x - b->plane.first + AROUND, row = y + AROUND;

    if (row < 0 || row >= COUNT(b->nodes) || column < 0 || column >= COUNT(b->nodes[0])) {
        fail("a bolt of lightning is out of its picture");
    }
    return &b->nodes[row][column];
}

static bool is_free(const Bolts *b, int x, int y) { return cell_at(&b->plane, x, b->round_down ? mod(y, SIDE) : y) < 0; }

static int *walked_at(Bolts *b, int x, int y) { return &b->walked[y + ROWS_OVER][x - b->plane.first]; }

static bool is_walked(Bolts *b, int x, int y)
{
    return b->plane.first <= x && x < b->plane.end && y >= -ROWS_OVER && y < SIDE + ROWS_OVER && *walked_at(b, x, y) == b->walk;
}

static void start_bolt(Bolts *b, int x, int y, int out)
{
    s8 *node = node_at(b, x, y);

    if (*node == 0) {
        *node = (s8)out;
    }
    if ((0 < y && y < SIDE) || b->round_down) {
        *ADD(&b->open) = (Open){ x, y, out };
    }
}

static int by_place(const void *one, const void *other, void *none)
{
    const Open *a = one, *b = other;

    (void)none;
    return a->x != b->x ? (a->x > b->x) - (a->x < b->x) : a->y != b->y ? (a->y > b->y) - (a->y < b->y)
                                                                         : (a->out > b->out) - (a->out < b->out);
}

/* What of a strand, that begins at a corner, lies in the picture is there. */
static bool fits(const Plane *p, const Strand *s, int x, int y)
{
    int n;

    for (n = 0; n < s->n; n++) {
        int cx = x + s->cells[n].x, cy = y + s->cells[n].y;

        if (in_side(cx) && in_side(cy) && p->cells[cy][cx - p->first] != s->cells[n].cell) {
            return false;
        }
    }
    return true;
}

static Bolts *make_bolts(const u16 *picture, Random *chance, Ways ways, Ways whole, int first, int end, bool round_down)
{
    Bolts *b = NEW(Bolts, 1);
    Plane *p = &b->plane;
    int side, y, n, k, m;

    start_plane(p, picture, first, end);
    b->chance = chance;
    b->ways = ways;
    b->round_down = round_down;
    for (side = 0; side < 2; side++) {          /* the strands that the picture's edges cut are made whole */
        int x = side == 0 ? 0 : SIDE - 1, out = side == 0 ? -1 : 1, edge = side == 0 ? 0 : SIDE;

        for (y = 0; y < SIDE; y++) {
            int there = p->cells[y][x - first];

            for (n = 0; there >= 0 && n < whole.n; n++) {
                const Strand *s = &whole.p[n];

                for (k = 0; k < s->n; k++) {
                    int ox = x - s->cells[k].x, oy = y - s->cells[k].y;

                    if (s->cells[k].cell != there || !fits(p, s, ox, oy)) {
                        continue;
                    }
                    for (m = 0; m < s->n; m++) {
                        int cx = ox + s->cells[m].x, cy = oy + s->cells[m].y;

                        if (beside(p, cx) && in_side(cy)) {
                            p->cells[cy][cx - first] = s->cells[m].cell;
                        }
                    }
                    if ((s->x + ox - edge) * out >= 0) {
                        start_bolt(b, s->x + ox, s->y + oy, out);
                    }
                }
            }
        }
    }
    sort_py(b->open.p, b->open.n, sizeof *b->open.p, by_place, NULL);
    for (n = 0, k = 0; n < b->open.n; n++) {    /* each once */
        if (n == 0 || by_place(&b->open.p[n], &b->open.p[n - 1], NULL) != 0) {
            b->open.p[k++] = b->open.p[n];
        }
    }
    b->open.n = k;
    return b;
}

static double length_of(int x, int y) { return sqrt((double)(x * x + y * y)); }

/* 2.718 ** x, as good as doubles alone have it. */
static double quick_power(double x)
{
    static const double log_of_it = 0.99989631572895197, log_of_2 = 0.69314718055994531;
    double turns, rest, sum = 1;
    int n;

    x *= log_of_it;
    turns = floor(x / log_of_2 + 0.5);
    rest = x - turns * log_of_2;
    for (n = 13; n > 0; n--) {
        sum = 1 + sum * rest / n;
    }
    return ldexp(sum, (int)turns);
}

/* One of choices(things, weights) for the weights 2.718 ** power * part. The exact powers take long, so they are only
 * worked out when chance falls so near to where one thing ends and the next begins that they could tell. */
static int choose(Random *chance, const double *powers, const double *parts, int count)
{
    double ends[(THIN + THICK) * TURNS], all = 0, at = random_random(chance);
    bool near = false;
    int n;

    for (n = 0; n < count; n++) {
        all += quick_power(powers[n]) * parts[n];
        ends[n] = all;
    }
    for (n = 0; n < count - 1; n++) {
        near = near || fabs(at * all - ends[n]) < 1e-9 * all;
    }
    if (near) {
        all = 0;
        for (n = 0; n < count; n++) {
            all += pow_py(2.718, powers[n]) * parts[n];
            ends[n] = all;
        }
    }
    for (n = 0; n < count - 1 && at * all >= ends[n]; n++) {
    }
    return n;
}

/* Strands from a corner toward a goal, until they come to the edge or, if it `joins`, to another bolt: b->bolt; false if
 * there is no way. With `ends` it may end anywhere. */
static bool walk(Bolts *b, Spot start, Spot goal, int out, int most, bool joins, bool ends, double loose)
{
    const int left = out < 0 ? b->plane.first : SIDE, right = out < 0 ? 0 : b->plane.end;
    const bool round_down = b->round_down;
    Bolt *bolt = &b->bolt;
    int x = start.x, y = start.y, last_x = 0, last_y = 0, turn, n, k;

    bolt->corners[0] = start;
    bolt->corner_count = 1;
    bolt->cell_count = 0;
    b->walk++;
    for (turn = 0; turn < most; turn++) {
        const Strand *choices[(THIN + THICK) * TURNS];
        double powers[(THIN + THICK) * TURNS], parts[(THIN + THICK) * TURNS];
        int count = 0, gx = goal.x - x, gy = goal.y - y;
        double far = length_of(gx, gy), last = length_of(last_x, last_y);

        if (far == 0) {
            far = 1;
        }
        for (n = 0; n < b->ways.n; n++) {
            const Strand *s = &b->ways.p[n];
            int nx = x + s->x, ny = y + s->y;
            double length, toward, along;
            bool good = left <= nx && nx <= right && (round_down || (0 <= ny && ny <= SIDE));

            for (k = 0; k < bolt->corner_count && good; k++) {
                good = bolt->corners[k].x != nx || bolt->corners[k].y != ny;
            }
            for (k = 0; k < s->n && good; k++) {
                int cx = x + s->cells[k].x, cy = y + s->cells[k].y;

                good = left <= cx && cx < right && (round_down || in_side(cy)) && !is_walked(b, cx, cy) && is_free(b, cx, cy);
            }
            if (!good) {
                continue;
            }
            length = length_of(s->x, s->y);
            toward = (s->x * gx + s->y * gy) / length / far;
            along = turn == 0 ? 0 : (s->x * last_x + s->y * last_y) / length / last;
            if (along < -0.1) {
                continue;
            }
            powers[count] = (toward * 2.2 + along) / loose;
            parts[count] = s->x == 0 || s->y == 0 ? 0.35 : 1;
            choices[count++] = s;
        }
        if (count == 0) {
            return false;
        }
        {
            const Strand *s = choices[choose(b->chance, powers, parts, count)];

            for (k = 0; k < s->n; k++) {
                int cx = x + s->cells[k].x, cy = y + s->cells[k].y;

                bolt->cells[bolt->cell_count++] = (Laid){ cx, cy, s->cells[k].cell };
                *walked_at(b, cx, cy) = b->walk;
            }
            last_x = s->x;
            last_y = s->y;
            x += last_x;
            y += last_y;
            bolt->corners[bolt->corner_count++] = (Spot){ x, y };
        }
        if (((x == left || x == right) && x != 0 && x != SIDE) || (!round_down && (y == 0 || y == SIDE))) {
            return true;
        }
        if (joins && *node_at(b, x, round_down ? mod(y, SIDE) : y) == out) {
            return true;
        }
    }
    return ends;
}

/* How many of the last bolt's cells lie next to another bolt, away from the new one's ends. */
static int crowded(Bolts *b)
{
    const Bolt *bolt = &b->bolt;
    Spot first = bolt->corners[0], end = bolt->corners[bolt->corner_count - 1];
    int count = 0, n, dx, dy;

    for (n = 0; n < bolt->cell_count; n++) {
        int x = bolt->cells[n].x, y = bolt->cells[n].y;
        bool near = false;

        if (abs(x - first.x) + abs(y - first.y) < 3 || abs(x - end.x) + abs(y - end.y) < 3) {
            continue;
        }
        for (dx = -1; dx <= 1 && !near; dx++) {
            for (dy = -1; dy <= 1 && !near; dy++) {
                near = !is_free(b, x + dx, y + dy) && !is_walked(b, x + dx, y + dy);
            }
        }
        count += near;
    }
    return count;
}

/* The last bolt stays. */
static void take(Bolts *b, int out)
{
    const Bolt *bolt = &b->bolt;
    int n;

    for (n = 0; n < bolt->cell_count; n++) {
        const Laid *c = &bolt->cells[n];

        b->plane.cells[b->round_down ? mod(c->y, SIDE) : c->y][c->x - b->plane.first] = c->cell;
    }
    for (n = 0; n < bolt->corner_count; n++) {
        *node_at(b, bolt->corners[n].x, b->round_down ? mod(bolt->corners[n].y, SIDE) : bolt->corners[n].y) = (s8)out;
    }
}

/* How much of a side is not empty. */
static double share_of(const Bolts *b, int out)
{
    int left = out < 0 ? b->plane.first : SIDE, right = out < 0 ? 0 : b->plane.end, count = 0, x, y;

    for (y = 0; y < SIDE; y++) {
        for (x = left; x < right; x++) {
            count += b->plane.cells[y][x - b->plane.first] >= 0;
        }
    }
    return (double)count / ((right - left) * SIDE);
}

/* What leaves the picture goes on: to the end of the side, or for a few strands. */
static void go_on(Bolts *b, int most, bool ends)
{
    int n, attempt;

    for (n = 0; n < b->open.n; n++) {
        Open from = b->open.p[n];

        for (attempt = 0; attempt < 300; attempt++) {
            Spot goal = { from.x + from.out * SIDE, from.y + random_int(b->chance, -9, 9) };

            if (!b->round_down) {
                goal.y = MAX(-2, MIN(SIDE + 2, goal.y));
            }
            if (walk(b, (Spot){ from.x, from.y }, goal, from.out, most, true, ends, 0.8) && b->bolt.corner_count > 2) {
                take(b, from.out);
                break;
            }
        }
    }
}

/* The corners within a side that bolts of it come to, from the left, and from the top. */
static int corners_of(Bolts *b, int out, int left, int right, Spot *own)
{
    int count = 0, x, y;

    for (x = left + 1; x < right; x++) {
        for (y = -AROUND; y <= SIDE + AROUND; y++) {
            if (*node_at(b, x, y) == out) {
                own[count++] = (Spot){ x, y };
            }
        }
    }
    return count;
}

static int far_of(Spot one, Spot other) { return abs(other.x - one.x) + abs(other.y - one.y); }

/* More bolts between those that are there, until so much of each side is filled. */
static void net(Bolts *b, double share)
{
    Spot *own = NEW(Spot, COLUMNS * COUNT(b->nodes));
    int side;

    for (side = 0; side < 2; side++) {
        int out = side == 0 ? -1 : 1, left = out < 0 ? b->plane.first : SIDE, right = out < 0 ? 0 : b->plane.end, tries = 0;

        while (tries < 900 && share_of(b, out) < share) {
            int count = corners_of(b, out, left, right, own);
            Spot start, goal;

            tries++;
            if (count && (tries % 3 || b->round_down)) {
                start = own[random_below(b->chance, count)];
            } else {
                start.x = random_range(b->chance, left + 1, right);
                start.y = random_below(b->chance, 2) ? SIDE : 0;
            }
            if (count && (tries % 2 || b->round_down)) {
                goal = own[random_below(b->chance, count)];
            } else {
                goal.x = random_range(b->chance, left, right);
                goal.y = random_below(b->chance, 2) ? SIDE + 1 : -1;
            }
            if (far_of(start, goal) < 6 || !walk(b, start, goal, out, 40, true, false, 0.8) || b->bolt.corner_count < 5
                || crowded(b) > tries / 400 || far_of(start, b->bolt.corners[b->bolt.corner_count - 1]) < 6) {
                continue;
            }
            take(b, out);
        }
    }
}

static double filled(const u16 *picture)
{
    int count = 0, n;

    for (n = 0; n < PICTURE; n++) {
        count += picture[n] != EMPTY;
    }
    return (double)count / PICTURE;
}

/* Nets of `thin` or thick strands beside the pictures from `first` on. Without a share: as full as each picture is. */
static void nets(const Pictures *pictures, int first, Random *chance, bool thin, int quarters, bool round_down, bool shared,
                 Bytes *out)
{
    Ways ways = thin ? every_way(0, THIN) : every_way(THIN, THIN + THICK), whole = every_way(0, STRANDS);
    int n;

    for (n = first; n < pictures->n; n++) {
        const u16 *picture = picture_of(pictures, n);
        size_t kept = out->n;
        Bolts *b;

        put_zeros(out, (size_t)(quarters + 1) * PICTURE * CELL_BYTES);  /* (room is made before the mark) */
        out->n = kept;
        {
            size_t m = mark();

            b = make_bolts(picture, chance, ways, whole, -SIDE, (quarters + 1) * SIDE, round_down);
            go_on(b, MOST_STEPS, false);
            net(b, shared ? 0 : filled(picture));
            put_quarters(out, &b->plane);
            release(m);
        }
        breathe();
    }
}

/* ---- bolts that run over the sides ---- */
typedef struct Runner { int start; Bolt bolt; } Runner;

/* The cells of a way's strands from one of its corners to another: each has those it was laid with, in order. */
static int strands_between(const Bolt *bolt, Ways ways, int first, int end, Laid *out)
{
    int at = 0, count = 0, n, k, m;

    for (n = 0; n + 1 < bolt->corner_count; n++) {
        Spot one = bolt->corners[n], other = bolt->corners[n + 1];

        for (k = 0; k < ways.n; k++) {
            const Strand *s = &ways.p[k];
            bool same = s->x == other.x - one.x && s->y == other.y - one.y && at + s->n <= bolt->cell_count;

            for (m = 0; m < s->n && same; m++) {
                const Laid *c = &bolt->cells[at + m];

                same = c->x == one.x + s->cells[m].x && c->y == one.y + s->cells[m].y && c->cell == s->cells[m].cell;
            }
            if (same) {
                for (m = 0; m < s->n && first <= n && n < end; m++) {
                    out[count++] = bolt->cells[at + m];
                }
                at += s->n;
                break;
            }
        }
    }
    return count;
}

/* Bolts that run over the sides from picture to picture, as those in the middle do, in ten pictures in which some come and
 * go. What leaves the picture goes on for a little way. */
static void running(const Pictures *pictures, int first, int end, Random *chance, Bytes *out)
{
    Ways ways = every_way(0, THIN + THICK), whole = every_way(0, STRANDS);
    Runner *runners = NEW(Runner, 8);
    u16 bare[PICTURE];
    int count = 0, side, start, attempt, n, k, m;

    for (n = 0; n < PICTURE; n++) {
        bare[n] = EMPTY;
    }
    for (side = -1; side <= 1; side += 2) {
        Bolts *own = make_bolts(bare, chance, ways, whole, -SIDE, 2 * SIDE, false);
        int left = side < 0 ? own->plane.first : SIDE;

        for (start = 0; start < 8; start += 2) {
            for (attempt = 0; attempt < 300; attempt++) {
                Spot begin, goal;

                begin.x = left + random_range(chance, 3, SIDE - 3);
                begin.y = random_range(chance, 2, SIDE - 2);
                goal.x = left + random_below(chance, SIDE);
                goal.y = random_below(chance, 2) ? SIDE + 3 : -3;
                if (walk(own, begin, goal, side, 30, false, false, 1) && own->bolt.corner_count >= 7) {
                    runners[count++] = (Runner){ first + start, own->bolt };
                    take(own, side);
                    break;
                }
            }
        }
    }
    for (n = first; n < end; n++) {
        Bolts *b = make_bolts(picture_of(pictures, n), chance, ways, whole, -SIDE, 2 * SIDE, false);

        go_on(b, 3, true);
        for (k = 0; k < count; k++) {
            const Bolt *bolt = &runners[k].bolt;
            int steps = bolt->corner_count - 1, head = (n - runners[k].start) * 2 + 1, tail = head - 4, cells;
            Laid own[MOST_STEPS * 4];
            bool room = true;

            if (head <= 0 || tail >= steps) {
                continue;
            }
            cells = strands_between(bolt, ways, MAX(tail, 0), MIN(head, steps), own);
            for (m = 0; m < cells && room; m++) {
                room = is_free(b, own[m].x, own[m].y);
            }
            for (m = 0; m < cells && room; m++) {
                b->plane.cells[own[m].y][own[m].x - b->plane.first] = own[m].cell;
            }
        }
        put_quarters(out, &b->plane);
        breathe();
    }
}

/* ---- the effects ---- */
static void sides_of(int effect, const Pictures *pictures, Bytes *out)
{
    Random *chance = NEW(Random, 1);

    random_seed(chance, effect == 0x66 ? 2 : 1);
    switch (effect) {
    case 0x00: case 0x66:
        discs(pictures, chance, out);
        break;
    case 0x02: case 0x3E:
        nets(pictures, 0, chance, true, 1, false, false, out);
        break;
    case 0x23:                                  /* nothing but what leaves the pictures */
        nets(pictures, 0, chance, false, 1, false, true, out);
        break;
    case 0x29:
        nets(pictures, 0, chance, true, 1, true, false, out);
        break;
    case 0x3D:
        nets(pictures, 0, chance, true, 4, false, false, out);
        break;
    case 0x22: case 0x48:                       /* bolts all over */
        if (pictures->n < 20) {
            fail("the effect %02X has only %d pictures", effect, pictures->n);
        }
        running(pictures, 0, 10, chance, out);
        running(pictures, 10, 20, chance, out);
        nets(pictures, 20, chance, true, 1, false, false, out);
        break;
    case 0x1C: case 0x3F: case 0x77:
        lumps(pictures, chance, out);
        break;
    case 0x2B: case 0x3A: case 0x70:
        bubbles(pictures, chance, out);
        break;
    default:
        break;
    }
}

Blocks effect_side_blocks(const Blocks *maps)
{
    Blocks out = { 0 };
    int effect;

    for (effect = 0; effect < maps->n; effect++) {
        Pictures pictures = unpacked(maps->p[effect].data, maps->p[effect].n);
        Bytes sides = { 0 };

        sides_of(effect, &pictures, &sides);
        block_add(&out, sides.p, sides.n);
    }
    return out;
}
