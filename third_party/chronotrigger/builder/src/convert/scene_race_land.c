/* scene_race_land.c: the race's land for a wide window. No part itself: scene_race.c calls race_wide_land.
 *
 * The cartridge has a square of land with each thing in it once, and a wide window sees so much of the land that the same
 * heap stood in a row twenty times. The art is made of single things on a ground of two tiles that take turns by chance: a
 * heap of rubble that is laid over itself to larger ones, bushes, lights, holes, a ledge, the road's edges, its white
 * dashes and dirt on it. Here a land is laid out from these things: no two large heaps are piled alike, the ledges wander
 * and end, the road's edges run in and out, and dirt lies in different shapes. By chance, but the same each time. */
#include <stdlib.h>

#include "scene_race_land.h"

enum {
    WIDE = 64, HIGH = 128,                      /* tiles of the art */
    NOTHING = 0xFF,                             /* a dot of a thing that is not there */
    ROAD_FIRST = 18, ROAD_LAST = 45,            /* rows that belong to the road */
    PLACES = 60,                                /* tried for each thing */
    MOST_PILED = 12
};
static const int ground[] = { 71, 87 };         /* the ground's tiles */

/* the art's things: where they are, in tiles, and how large */
typedef struct Box { int x, y, wide, high; } Box;
static const Box heap = { 1, 57, 8, 7 }, half_heap = { 0, 72, 7, 7 };
static const Box light = { 9, 1, 4, 4 }, glow = { 54, 1, 2, 2 }, bush = { 31, 1, 4, 2 };
static const struct { Box box; int often; } small_things[] = {
    { { 17, 3, 2, 2 }, 3 }, { { 25, 2, 3, 2 }, 3 }, { { 32, 8, 2, 2 }, 2 }, { { 50, 8, 2, 2 }, 2 }, { { 53, 8, 2, 2 }, 2 },
    { { 54, 45, 3, 3 }, 3 }, { { 21, 67, 3, 3 }, 2 }, { { 56, 0, 1, 1 }, 5 }, { { 59, 13, 3, 3 }, 2 },
};
/* a ledge's columns, from its upper edge down: level, two that take turns; rising; falling; its first two, its last one */
static const int level[2][2] = { { 75, 91 }, { 76, 92 } }, rises[] = { 94, 110, 126 }, falls[] = { 93, 109, 125 };
static const int ledge_begins[] = { 94, 92 }, ledge_ends[] = { 93 };
/* the road's: rows of its two kinds of rows, its edges, dashes, dirt */
static const int surface[2][3] = { { 88, 89, 90 }, { 104, 105, 106 } };
static const int upper[] = { 100, 101, 102 }, lower[] = { 116, 117, 118 };
enum { UPPER_BEFORE = 107, UPPER_DOWN = 108, LOWER_BEFORE = 123, LOWER_UP = 124, DASH_FIRST = 29, DASH_ROWS = 4 };
static const int dash[3][DASH_ROWS] = { { 56, 72, 61, 77 }, { 57, 73, 62, 78 }, { 58, 74, 63, 79 } };   /* by columns */
static const int splash[4][2] = { { 119, 103 }, { 120, 95 }, { 121, 111 }, { 122, 127 } };
static const int corners[] = { 3, 15, 4, 16 };  /* of a slab of dirt that stands on its corner */
static const struct { int left, right; } slabs[] = { { 1, 1 }, { 2, 1 }, { 1, 2 }, { 2, 2 }, { 3, 1 }, { 1, 3 }, { 3, 2 } };

#define CHOICE(r, list) ((list)[random_below(r, COUNT(list))])

/* A thing cut out of the ground: its tiles that are not all ground. `number`: of all tiles of things. */
typedef struct ThingTile { int column, row, number; const u8 *dots; } ThingTile;
typedef struct Thing { ThingTile *tiles; int n, wide, high; } Thing;

typedef struct Land {
    const u8 *art;
    int side;
    Random chance;
    Bytes tiles;                                /* 64 dots each */
    Blocks known;                               /* those that are not alike, and which number each has: `number` */
    Ints number;
    Map laid;                                   /* by a tile of the land and one of a thing: the tile that they make */
    int thing_tiles;
    int *out;
    u8 *taken;
} Land;

/* What a strewn thing consists of: things, each so far across and down, and the room for it. */
typedef struct Pile { struct { const Thing *thing; int across, down; } part[MOST_PILED]; int n, wide, high; } Pile;

/* What is strewn: the same thing always, or piles of so many heaps, or any small thing. */
typedef struct Strewn { const Thing *thing; int least, most; const Thing *any; int count; } Strewn;

static int tile_number(Land *l, const u8 *dots)
{
    int known = block_number(&l->known, dots, 64);

    if (known == l->number.n) {
        add_int(&l->number, (int)(l->tiles.n / 64));
        put_bytes(&l->tiles, dots, 64);
    }
    return l->number.p[known];
}

/* Cuts a thing out of the ground that it is drawn on. */
static Thing thing(Land *l, const Box *box)
{
    int wide = box->wide * 8, high = box->high * 8, x, y, n;
    u8 *dots = NEW(u8, wide * high), *like_ground = NEW(u8, wide * high), *bare = NEW(u8, wide * high);
    Ints edge = { 0 };
    Thing out = { NEW(ThingTile, box->wide * box->high), 0, box->wide, box->high };

    for (y = 0; y < high; y++) {
        for (x = 0; x < wide; x++) {
            int tile = l->art[(box->y + y / 8) * WIDE + (box->x + x / 8) % WIDE], at = y % 8 * 8 + x % 8;
            int dot = l->tiles.p[tile * 64 + at];

            dots[y * wide + x] = (u8)dot;
            like_ground[y * wide + x] = dot == l->tiles.p[ground[0] * 64 + at] || dot == l->tiles.p[ground[1] * 64 + at];
            if (x == 0 || x == wide - 1 || y == 0 || y == high - 1) {
                add_int(&edge, y * wide + x);
            }
        }
    }
    /* the ground reaches in from its edge */
    while (edge.n) {
        int at = pop_int(&edge);

        if (bare[at] || !like_ground[at]) {
            continue;
        }
        bare[at] = 1;
        if (at % wide > 0) {
            add_int(&edge, at - 1);
        }
        if (at % wide < wide - 1) {
            add_int(&edge, at + 1);
        }
        if (at >= wide) {
            add_int(&edge, at - wide);
        }
        if (at < wide * (high - 1)) {
            add_int(&edge, at + wide);
        }
    }
    for (y = 0; y < high; y += 8) {
        for (x = 0; x < wide; x += 8) {
            u8 tile[64];
            bool any = false;

            for (n = 0; n < 64; n++) {
                int at = (y + n / 8) * wide + x + n % 8;

                tile[n] = bare[at] ? NOTHING : dots[at];
                any |= tile[n] != NOTHING;
            }
            if (any) {
                out.tiles[out.n++] = (ThingTile){ x / 8, y / 8, l->thing_tiles++, get_copy(tile, 64) };
            }
        }
    }
    return out;
}

static int place_at(const Land *l, int x, int y)
{
    return mod(y, l->side) * l->side + mod(x, l->side);
}

/* Lays a thing over what is there. */
static void lay(Land *l, const Thing *thing, int x, int y)
{
    int i, n;

    for (i = 0; i < thing->n; i++) {
        const ThingTile *tile = &thing->tiles[i];
        int *under = &l->out[place_at(l, x + tile->column, y + tile->row)];
        s64 key = pair(*under, tile->number), *made = map_find(&l->laid, key);

        if (made == NULL) {
            u8 new[64];

            for (n = 0; n < 64; n++) {
                new[n] = tile->dots[n] == NOTHING ? l->tiles.p[*under * 64 + n] : tile->dots[n];
            }
            made = map_put(&l->laid, key, tile_number(l, new));
        }
        *under = (int)*made;
    }
}

static bool is_free(const Land *l, int x, int y, int wide, int high, int room)
{
    int row, column;

    for (row = -room; row < high + room; row++) {
        for (column = -room; column < wide + room; column++) {
            if (l->taken[place_at(l, x + column, y + row)]) {
                return false;
            }
        }
    }
    return true;
}

static void take(Land *l, int x, int y, int wide, int high)
{
    int row, column;

    for (row = 0; row < high; row++) {
        for (column = 0; column < wide; column++) {
            l->taken[place_at(l, x + column, y + row)] = 1;
        }
    }
}

static int near_first(const int *place)
{
    return abs(place[0]) + 2 * abs(place[1]);
}

static int by_line(const void *a, const void *b, void *none)
{
    (void)none;
    return ((const int *)a)[1] - ((const int *)b)[1];
}

/* Heaps over each other, the nearer ones over those behind; each lies against one that is there. `heaps`: to choose from. */
static Pile pile(Land *l, const Thing *heaps, int heap_count, int least, int most)
{
    static const int asides[] = { -5, -4, -4, -3, -1, 0, 1, 3, 4, 4, 5 }, downs[] = { -4, -3, -2, -1, 0, 0, 1, 2, 3, 4 };
    int places[MOST_PILED][2] = { { 0, 0 } }, count = 1, left, top, i;
    Pile out = { 0 };

    while (count < least || (count < most && random_random(&l->chance) < 0.7)) {
        /* not far from the first one, so that they make a heap and no row */
        const int *one = places[random_any(&l->chance, count)], *other = places[random_any(&l->chance, count)];
        const int *from = near_first(other) < near_first(one) ? other : one;
        int across = from[0] + CHOICE(&l->chance, asides);
        int down = from[1] + CHOICE(&l->chance, downs);

        for (i = 0; i < count && abs(across - places[i][0]) + abs(down - places[i][1]) > 3; i++) {
        }
        if (i == count) {
            places[count][0] = across;
            places[count++][1] = down;
        }
    }
    sort_py(places, count, sizeof places[0], by_line, NULL);
    left = places[0][0];
    top = places[0][1];
    for (i = 1; i < count; i++) {
        left = MIN(left, places[i][0]);
    }
    for (i = 0; i < count; i++) {
        out.part[i].thing = &heaps[random_below(&l->chance, heap_count)];
        out.part[i].across = places[i][0] - left;
        out.part[i].down = places[i][1] - top;
        out.wide = MAX(out.wide, out.part[i].across + heap.wide);
        out.high = MAX(out.high, out.part[i].down + heap.high);
    }
    out.n = count;
    return out;
}

/* Lays `count` things, each made anew, where there is room for them, in the rows from `first` to `end` - 1. */
static void strew(Land *l, const Strewn *what, int count, int room, int first, int end)
{
    int n, tries, i;

    for (n = 0; n < count; n++) {
        Pile one = { 0 };

        if (what->most) {
            one = pile(l, what->any, what->count, what->least, what->most);
        } else {
            const Thing *thing = what->any != NULL ? &what->any[random_below(&l->chance, what->count)] : what->thing;

            one.part[0].thing = thing;
            one.n = 1;
            one.wide = thing->wide;
            one.high = thing->high;
        }
        for (tries = 0; tries < PLACES; tries++) {
            int x = random_below(&l->chance, l->side), y = random_range(&l->chance, first, end);

            if (is_free(l, x, y, one.wide, one.high, room)) {
                take(l, x, y, one.wide, one.high);
                for (i = 0; i < one.n; i++) {
                    lay(l, one.part[i].thing, x + one.part[i].across, y + one.part[i].down);
                }
                break;
            }
        }
    }
}

/* A column of the art's own tiles, down from a place; what was there is gone. */
static void put(Land *l, int x, int y, const int *tiles, int n)
{
    int row;

    for (row = 0; row < n; row++) {
        l->out[place_at(l, x, y + row)] = tiles[row];
    }
}

static void ledge_column(Land *l, int x, int top, const int *tiles, int n)
{
    put(l, x, top, tiles, n);
    take(l, x, top - 1, 1, 5);
}

/* A ledge that wanders up and down, but not far from the row `home`. */
static void ledge(Land *l, int x, int home, int length)
{
    static const int long_ways[] = { 1, 2, 3, 4, 5, 7 }, short_ways[] = { 1, 1, 2, 2, 3, 4 };
    enum { LEVEL, RISES, FALLS };
    int y = home, way = LEVEL, left = 3, column;

    ledge_column(l, x, y + 1, ledge_begins, 1);
    ledge_column(l, x + 1, y, ledge_begins, 2);
    for (column = 2; column < length; column++) {
        if (left == 0) {
            int before = way, weights[] = { 3, y > home - 8 ? 2 : 0, y < home + 8 ? 2 : 0 };

            while (way == before) {
                way = random_weighted_int(&l->chance, weights, 3);
            }
            left = way == LEVEL ? CHOICE(&l->chance, long_ways) : CHOICE(&l->chance, short_ways);
            y -= way == RISES && before == LEVEL;
            y += before == FALLS && way == LEVEL;
        } else if (way != LEVEL) {
            y += way == FALLS ? 1 : -1;
        }
        left--;
        if (way == LEVEL) {
            ledge_column(l, x + column, y, level[column & 1], 2);
        } else {
            ledge_column(l, x + column, y, way == RISES ? rises : falls, 3);
        }
    }
    y += way == FALLS;
    ledge_column(l, x + length, y, level[0], 2);
    ledge_column(l, x + length + 1, y + 1, ledge_ends, 1);
}

/* They lie one above the other, each row of them with gaps at other places. */
static void ledges(Land *l)
{
    int home = ROAD_LAST + 34;

    while (home < l->side + ROAD_FIRST - 26) {
        int first = random_below(&l->chance, l->side), x = first;

        while (x < first + l->side - 60) {
            int length = random_range(&l->chance, 30, 150), at;

            length = MIN(length, first + l->side - 14 - x);
            at = home + random_range(&l->chance, -4, 5);
            ledge(l, x, at, length);
            x += length + random_range(&l->chance, 12, 90);
        }
        home += random_range(&l->chance, 28, 46);
    }
}

/* ---- the road ---- */

/* The road's edge in a column: its row, and what it does there: 1 before it goes down by one, 2 where it does. */
typedef struct Step { int row, does; } Step;
typedef struct Steps { Step *p; int n, room; } Steps;

/* The edge in each column, within four rows from `first` on. The first columns and the last ones are level: the white line
 * is there. */
static Step *road_edge(Land *l, int first)
{
    static const int runs[] = { 2, 3, 4, 5, 6, 8, 10, 12 }, rises_for[] = { 1, 2, 2, 3 };
    int side = l->side, straight = first + 1, y = straight, new, row, n;
    Steps out = { 0 };

    while (out.n < side) {
        for (n = CHOICE(&l->chance, runs); n > 0; n--) {
            *ADD(&out) = (Step){ y, 0 };
        }
        new = straight;
        if (out.n <= side - 30) {
            int near[4], count = 0;

            for (row = first; row < first + 4; row++) {
                if (row != y && abs(row - y) < 3) {
                    near[count++] = row;
                }
            }
            new = near[random_below(&l->chance, count)];
        }
        if (new > y) {
            out.p[out.n - 1].does = 1;
            for (row = y; row < new; row++) {
                *ADD(&out) = (Step){ row, 2 };
            }
        }
        for (row = y - 1; row > new; row--) {
            for (n = CHOICE(&l->chance, rises_for); n > 0; n--) {
                *ADD(&out) = (Step){ row, 0 };
            }
        }
        y = new;
    }
    for (n = side - 8; n < side; n++) {
        out.p[n] = (Step){ straight, 0 };
    }
    return out.p;
}

static void dashes(Land *l)
{
    int x = random_range(&l->chance, 6, 12), column;

    while (x < l->side - 20) {
        int length = random_range(&l->chance, 9, 16);

        for (column = 0; column < length; column++) {
            put(l, x + column, DASH_FIRST, dash[column == 0 ? 0 : column == length - 1 ? 2 : 1], DASH_ROWS);
        }
        x += length + random_range(&l->chance, 8, 19);
    }
}

/* A slab whose upper corner is between two columns, so many tiles long down to the left and to the right. */
static void slab(Land *l, int x, int y, int left, int right)
{
    int row, column;

    for (row = 0; row < left + right; row++) {
        int begin = row < left ? -row - 1 : row - 2 * left;
        int end = row < right ? row : 2 * right - row - 1;

        for (column = begin; column <= end; column++) {
            int tile = CHOICE(&l->chance, ground);

            if (column == begin) {
                tile = corners[row < left ? 0 : 2];
            } else if (column == end) {
                tile = corners[row < right ? 1 : 3];
            }
            l->out[place_at(l, x + column, y + row)] = tile;
        }
    }
}

/* Slabs of all shapes and splashes take turns, on both sides of the road by chance. */
static void dirt(Land *l)
{
    enum { SPLASH = COUNT(slabs), ORDER = COUNT(slabs) + 2 };
    int x = 6, order[ORDER], left = 0, last = SPLASH, n;

    while (x < l->side - 14) {
        int high, free[40], count = 0, y;

        if (left == 0) {
            for (n = 0; n < ORDER; n++) {
                order[n] = MIN(n, SPLASH);
            }
            random_shuffle(&l->chance, order, ORDER, sizeof order[0]);
            if (order[ORDER - 1] == last) {
                for (n = 0; n < ORDER / 2; n++) {
                    int turn = order[n];

                    order[n] = order[ORDER - 1 - n];
                    order[ORDER - 1 - n] = turn;
                }
            }
            left = ORDER;
        }
        last = order[--left];
        high = last == SPLASH ? 2 : slabs[last].left + slabs[last].right;
        for (y = 25; y < 40 - high; y++) {
            if (y + high <= DASH_FIRST || y >= DASH_FIRST + DASH_ROWS) {
                free[count++] = y;
            }
        }
        y = free[random_below(&l->chance, count)];
        if (last == SPLASH) {
            for (n = 0; n < COUNT(splash); n++) {
                put(l, x + n, y, splash[n], 2);
            }
        } else {
            slab(l, x + slabs[last].left, y, slabs[last].left, slabs[last].right);
        }
        x += random_range(&l->chance, 9, 26);
    }
}

static void road(Land *l)
{
    /* the lower edge is the upper one seen from below: there it is the way up that has tiles of its own */
    const Step *above = road_edge(l, 20), *below = road_edge(l, -42);
    int x, row;

    for (x = 0; x < l->side; x++) {
        int top = above[x].row, foot = -below[x].row, does = above[x].does;
        int tile = does == 2 ? UPPER_DOWN : does == 1 ? UPPER_BEFORE : upper[x % 3];

        put(l, x, top, &tile, 1);
        for (row = top + 1; row < foot; row++) {
            put(l, x, row, &surface[row & 1][x % 3], 1);
        }
        does = below[x].does;
        tile = does == 2 ? LOWER_UP : does == 1 ? LOWER_BEFORE : lower[x % 3];
        put(l, x, foot, &tile, 1);
    }
    dashes(l);
    dirt(l);
}

int *race_wide_land(const u8 *art, const Bytes *tiles, int side, Bytes *made)
{
    static const int next_to_road[][2] = { { -10, ROAD_FIRST - 6 }, { ROAD_LAST + 1, ROAD_LAST + 14 } };
    Land *l = NEW(Land, 1);
    Thing heaps[6], small[32], lights, glows, bushes;
    int squares = side * side / (64 * 64), small_count = 0, n, k;

    l->art = art;
    l->side = side;
    l->out = NEW(int, side * side);
    l->taken = NEW(u8, side * side);
    random_seed(&l->chance, 5);
    put_bytes(&l->tiles, tiles->p, tiles->n);
    for (n = 0; n < WIDE * HIGH; n++) {
        if ((size_t)art[n] * 64 + 64 > tiles->n) {
            fail("the race's land has no tile %d", art[n]);
        }
    }
    for (n = 0; n < (int)(tiles->n / 64); n++) {
        if (block_number(&l->known, tiles->p + n * 64, 64) == l->number.n) {
            add_int(&l->number, n);
        }
    }
    for (n = 0; n < side * side; n++) {
        l->out[n] = CHOICE(&l->chance, ground);
    }
    heaps[0] = thing(l, &heap);
    for (n = 1; n < 5; n++) {
        heaps[n] = heaps[0];
    }
    heaps[5] = thing(l, &half_heap);
    for (n = 0; n < COUNT(small_things); n++) {
        Thing one = thing(l, &small_things[n].box);

        for (k = 0; k < small_things[n].often; k++) {
            small[small_count++] = one;
        }
    }
    lights = thing(l, &light);
    glows = thing(l, &glow);
    bushes = thing(l, &bush);

    take(l, 0, ROAD_FIRST, side, ROAD_LAST - ROAD_FIRST + 1);
    road(l);
    ledges(l);
#define PILES(from, to) &(Strewn){ NULL, from, to, heaps, COUNT(heaps) }
#define ONE(thing) &(Strewn){ &thing, 0, 0, NULL, 0 }
    /* most of what is seen well lies next to the road */
    for (n = 0; n < COUNT(next_to_road); n++) {
        int first = next_to_road[n][0], end = next_to_road[n][1];

        strew(l, PILES(5, 9), side / 100, 0, first, end);
        strew(l, PILES(1, 4), side / 50, 0, first, end);
        strew(l, ONE(lights), side / 60, 1, first, end);
    }
    strew(l, PILES(7, 12), squares * 2 / 3, 2, 0, side);
    strew(l, PILES(4, 7), squares / 2, 2, 0, side);
    strew(l, PILES(2, 4), squares * 3 / 2, 1, 0, side);
    strew(l, PILES(1, 1), squares / 2, 1, 0, side);
    strew(l, ONE(lights), squares * 2, 2, 0, side);
    strew(l, ONE(glows), squares * 3, 1, 0, side);
    strew(l, ONE(bushes), squares * 3, 1, 0, side);
    strew(l, &(Strewn){ NULL, 0, 0, small, small_count }, squares * 9, 0, 0, side);
#undef PILES
#undef ONE
    *made = l->tiles;
    return l->out;
}
