/* scene_planes.c: larger grounds and longer horizons from the small ones of the cartridge. No part itself.
 *
 * A ground of the scenes is a small square of tiles that comes round and round, which a wide window or a view into the
 * distance shows several times over. planes_wider and planes_world lay it out as often as is asked and then change all of
 * it but the first: patches from other places of the art are laid over it, each grown until all along its edge there are
 * only tiles side by side that are so in the art itself, and no seam is seen. First some patches of the ground's own plain
 * pattern make room. planes_panorama does the same for a strip on the horizon, column by column. What goes where is by
 * chance, but the same each time. */
#include "scene_planes.h"

enum {
    STEP = 4,                                   /* the ground's own pattern comes round after so many tiles */
    SEED = 3,                                   /* tiles each way, that a patch begins with */
    LEAST = 16, MOST = 2400, PLAIN_MOST = 4500, /* tiles of a patch */
    WORLD_TRIES = 300,
    SQUARE = 64 * 64,                           /* tiles */
    BARE = 60                                   /* how different a dot is from none */
};

/* What patches are cut from: tiles, and for each number of a column or row where it lies in them. */
typedef struct Source { const u8 *tiles; int *column, *row; } Source;

typedef struct Place { int at; u16 x, y; } Place;

typedef struct Grower {
    const Ground *g;
    /* by two tiles' numbers: bit 0, whether the second is there right of the first in the art, bit 1, below it */
    u8 fits[0x100][0x100];
    int turn;                                   /* the patch in the making */
    int *taken;                                 /* by a place: the last patch that took it */
    u8 *tile;                                   /* and with what */
    Place *patch;                               /* the places taken, in turn */
    int count;
} Grower;

static Source source(const Ground *g, const u8 *tiles, int wide, int high)
{
    Source s = { tiles, NEW(int, g->full_wide + wide), NEW(int, g->full_high + high) };
    int n;

    for (n = 0; n < g->full_wide + wide; n++) {
        s.column[n] = n % wide;
    }
    for (n = 0; n < g->full_high + high; n++) {
        s.row[n] = n % high * wide;
    }
    return s;
}

/* A patch of `from`, moved by so much, that can be taken over; false if it would be too large or reach what stays. (In
 * which order its places are looked round makes no difference: it is all that hangs together by tiles that do not fit.) */
static bool grow(Grower *w, const Source *from, int across, int down, int most, int x, int y)
{
    const Ground *g = w->g;
    const int wide = g->full_wide, high = g->full_high, kept_wide = g->kept_wide, kept_high = g->kept_high;
    const int size = wide * high, turn = ++w->turn;
    const int *column = from->column + across, *line = from->row + down;
    const u8 *out = g->out, *tiles = from->tiles;
    int *taken = w->taken, count = 0, done, row, n;
    Place *patch = w->patch;
    u8 *laid = w->tile;

#define TAKE(at_, x_, y_) do { \
        if ((y_) < kept_high && (x_) < kept_wide) { \
            return false; \
        } \
        taken[at_] = turn; \
        laid[at_] = tiles[line[y_] + column[x_]]; \
        patch[count++] = (Place){ at_, (u16)(x_), (u16)(y_) }; \
    } while (0)
#define LOOK(at_, x_, y_, fit) do { \
        if (!(fit) && taken[at_] != turn) { \
            if (count >= most) { \
                return false; \
            } \
            TAKE(at_, x_, y_); \
        } \
    } while (0)

    for (row = 0; row < SEED; row++) {
        for (n = 0; n < SEED; n++) {
            int b = (y + row) % high, a = (x + n) % wide;

            TAKE(b * wide + a, a, b);
        }
    }
    for (done = 0; done < count; done++) {
        const Place p = patch[done];
        const int tile = laid[p.at];
        const int x1 = p.x + 1 == wide ? 0 : p.x + 1, x0 = p.x ? p.x - 1 : wide - 1;
        const int y1 = p.y + 1 == high ? 0 : p.y + 1, y0 = p.y ? p.y - 1 : high - 1;
        const int right = p.at - p.x + x1, left = p.at - p.x + x0;
        const int under = y1 ? p.at + wide : p.at + wide - size, over = p.y ? p.at - wide : p.at - wide + size;

        LOOK(right, x1, p.y, w->fits[tile][out[right]] & 1);
        LOOK(left, x0, p.y, w->fits[out[left]][tile] & 1);
        LOOK(under, p.x, y1, w->fits[tile][out[under]] & 2);
        LOOK(over, p.x, y0, w->fits[out[over]][tile] & 2);
    }
#undef TAKE
#undef LOOK
    w->count = count;
    return true;
}

/* The block that is most often in the art, the first of them. */
static const u8 *pattern_of(const Ground *g, int side)
{
    Blocks blocks = { 0 };
    Ints counts = { 0 };
    u8 *block = NEW(u8, side * side);
    int x, y, n, best = 0;

    for (y = 0; y < g->high; y += side) {
        for (x = 0; x < g->wide; x += side) {
            for (n = 0; n < side; n++) {
                memcpy(block + n * side, g->art + (y + n) * g->wide + x, (size_t)side);
            }
            n = block_number(&blocks, block, (size_t)(side * side));
            if (n == counts.n) {
                add_int(&counts, 0);
            }
            counts.p[n]++;
        }
    }
    for (n = 1; n < counts.n; n++) {
        if (counts.p[n] > counts.p[best]) {
            best = n;
        }
    }
    return blocks.p[best].data;
}

void ground_change(const Ground *g, int pattern_side, int plain, int tries, int level)
{
    size_t m = mark();
    int wide = g->wide, high = g->high, size = g->full_wide * g->full_high, squares = size / SQUARE, x, y, n, number;
    Grower *w = NEW(Grower, 1);
    const u8 *pattern = pattern_of(g, pattern_side);
    Source own = source(g, g->art, wide, high), pattern_own = source(g, pattern, pattern_side, pattern_side);
    s8 bare[0x100] = { 0 };
    Random chance;

    w->g = g;
    w->taken = NEW(int, size);
    w->tile = NEW(u8, size);
    w->patch = NEW(Place, MAX(PLAIN_MOST, MOST) + SEED * SEED);
    for (y = 0; y < high; y++) {
        for (x = 0; x < wide; x++) {
            int tile = g->art[y * wide + x];

            w->fits[tile][g->art[y * wide + (x + 1) % wide]] |= 1;
            w->fits[tile][g->art[(y + 1) % high * wide + x]] |= 2;
        }
    }
    for (n = 0; n < pattern_side * pattern_side; n++) {
        bare[pattern[n]] = 1;
    }
    random_seed(&chance, 1);
    for (number = 0; number < tries * squares; number++) {
        int across = STEP * random_below(&chance, wide / STEP), down = STEP * random_below(&chance, high / STEP);

        x = random_below(&chance, g->full_wide);
        y = random_below(&chance, g->full_high);
        if (number % 256 == 0) {
            breathe();
        }
        if (number < plain * squares) {
            if (!grow(w, &pattern_own, 0, 0, PLAIN_MOST, x, y)) {
                continue;
            }
        } else {
            int more_bare = 0;

            if (!grow(w, &own, across, y < level ? 0 : down, MOST, x, y)) {
                continue;
            }
            /* nothing is covered with less than there was */
            for (n = 0; n < w->count; n++) {
                int at = w->patch[n].at;

                more_bare += bare[w->tile[at]] - bare[g->out[at]];
            }
            if (more_bare > 0) {
                continue;
            }
        }
        if (w->count >= LEAST) {
            for (n = 0; n < w->count; n++) {
                int at = w->patch[n].at;

                g->out[at] = w->tile[at];
            }
        }
    }
    release(m);
}

u8 *planes_wider(const u8 *square, int side, int copies, int pattern_side, int plain)
{
    int full = side * copies, x, y;
    u8 *out = NEW(u8, full * full);
    Ground g = { square, side, side, out, full, full, side, side };

    for (y = 0; y < full; y++) {
        for (x = 0; x < full; x++) {
            out[y * full + x] = square[y % side * side + x % side];
        }
    }
    ground_change(&g, pattern_side, plain, GROUND_TRIES, 0);
    return out;
}

u8 *planes_world(const u8 *art, int wide, int high, int rest, int full_wide, int full_high, int pattern_side, int plain)
{
    u8 *out = NEW(u8, full_wide * full_high);
    Ground g = { art, wide, high, out, full_wide, full_high, wide, high };
    int x, y;

    for (y = 0; y < full_high; y++) {
        int row = y < high ? y : rest + (y - high) % (high - rest);

        for (x = 0; x < full_wide; x++) {
            out[y * full_wide + x] = art[row * wide + x % wide];
        }
    }
    ground_change(&g, pattern_side, plain, WORLD_TRIES, high);
    return out;
}

/* ---- what stands on the horizon ---- */

int planes_apart(const int *one, const int *other, int n)
{
    int out = 0, i, at;

    for (i = 0; i < n; i++) {
        int a = one[i], b = other[i];

        if (a < 0 || b < 0) {
            out += a < 0 && b < 0 ? 0 : BARE;
            continue;
        }
        for (at = 0; at < 15; at += 5) {
            int off = (a >> at & 31) - (b >> at & 31);

            out += off < 0 ? -off : off;
        }
    }
    return out;
}

int *planes_panorama(const int *first, const int *last, int high, int count, int length, int most)
{
    int *after = NEW(int, count * count), *afters = NEW(int, count), *out = NEW(int, length + 1), *choice = NEW(int, count);
    int one, other, n = count;
    Random chance;

    if (length < count) {
        fail("a panorama of %d columns has no room for %d", length, count);
    }
    for (one = 0; one < count; one++) {
        for (other = 0; other < count; other++) {
            if (planes_apart(last + one * high, first + other * high, high) <= most || other == (one + 1) % count) {
                after[one * count + afters[one]++] = other;
            }
        }
        out[one] = one;
    }
    random_seed(&chance, 1);
    /* (0 is the first of those that may follow, if it is one of them) */
    while (n < length || after[out[n - 1] * count] != 0) {
        const int *follow = after + out[n - 1] * count;
        int follows = afters[out[n - 1]], choices = 0, i, k;

        for (i = 0; i < follows; i++) {
            for (k = MAX(n - 3, 0); k < n && out[k] != follow[i]; k++) {
            }
            if (k == n) {
                choice[choices++] = follow[i];
            }
        }
        out[n] = choices ? choice[random_below(&chance, choices)] : follow[random_below(&chance, follows)];
        n++;
        if (n > length) {                       /* the end has to lead back to the beginning: a stretch of it once more */
            n = MIN(n, MAX(count, length - 4 * count));
        }
    }
    return out;
}
