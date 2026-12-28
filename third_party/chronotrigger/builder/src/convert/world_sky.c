/* world_sky.c: layer 3 of the worlds for a wide window. The console's clouds, mist and snow come round after 512 dots,
 * which such a window shows twice. Here they are laid out anew, four times as long: the clouds one by one, each whole,
 * where chance puts them, and the loose flakes one by one too; driving snow in patches that are grown until all along
 * their edge there are only tiles side by side that are so in the art itself; mist in bands that hardly touch, each a
 * strip of its own that is put together from stretches of the art (scene_planes.c). Chance is the same each time. */
#include "scene_planes.h"
#include "world_sky.h"

enum {
    WIDE = 64, HIGH = 32, SQUARE = 32, LONG = 256,      /* cells: the console's map in two squares, and what is made */
    CELLS = WIDE * HIGH, TIMES = LONG / WIDE,
    CLOUDS = 0, MIST = 1, FLAKES = 3, SNOW = 4,         /* numbers of the maps */
    CHANCE = 4,
    CLOUD_TRIES = 6, GAP = 2,                   /* places tried for each cloud, the best taken; cells between two */
    WOVEN_TRIES = 500, PATTERN_SIDE = 2,
    STRETCH = 9, STRETCH_END = 25,              /* columns of the art that stay together: from so many to less than that */
    CHOICE = 5,                                 /* where the next stretch can begin: so many of the best fitting columns */
    TORN = 59, TORN_END = 64                    /* columns in which the art breaks off */
};
static const u8 bands[] = { 0, 6, 8, 14, 16, 17, 23, 25, 31, 32 };      /* rows of the mist: where one band ends and the
                                                                         * next begins */

/* The two squares side by side, row by row. */
static u16 *rows_of(const u16 *cells)
{
    u16 *out = NEW(u16, CELLS);
    int x, y;

    for (y = 0; y < HIGH; y++) {
        for (x = 0; x < WIDE; x++) {
            out[y * WIDE + x] = cells[SQUARE * SQUARE * (x / SQUARE) + SQUARE * y + x % SQUARE];
        }
    }
    return out;
}

/* ---- clouds ---- */
typedef struct Piece { int x, y; u16 cell; } Piece;
typedef struct Cloud { Piece *p; int n, room; } Cloud;
typedef struct Clouds { Cloud *p; int n, room; } Clouds;
typedef struct Edge { int x, y, column, row; } Edge;
typedef struct Spot { int x, y; } Spot;

/* Every cloud once for each time it is there: its cells, counted from the one that is found first. */
static Clouds clouds_of(const u16 *cells, u16 empty)
{
    bool *left = NEW(bool, CELLS);
    struct { Edge *p; int n, room; } edge = { 0 };
    Clouds out = { 0 };
    int x, y, n;

    for (n = 0; n < CELLS; n++) {
        left[n] = cells[n] != empty;
    }
    for (x = 0; x < WIDE; x++) {
        for (y = 0; y < HIGH; y++) {
            Cloud cloud = { 0 };

            if (!left[y * WIDE + x]) {
                continue;
            }
            left[y * WIDE + x] = false;
            *ADD(&edge) = (Edge){ 0, 0, x, y };
            while (edge.n) {
                Edge at = edge.p[--edge.n];
                int right, lower;

                *ADD(&cloud) = (Piece){ at.x, at.y, cells[at.row * WIDE + at.column] };
                for (right = -1; right <= 1; right++) {
                    for (lower = -1; lower <= 1; lower++) {
                        int column = mod(at.column + right, WIDE), row = mod(at.row + lower, HIGH);

                        if (left[row * WIDE + column]) {
                            left[row * WIDE + column] = false;
                            *ADD(&edge) = (Edge){ at.x + right, at.y + lower, column, row };
                        }
                    }
                }
            }
            *ADD(&out) = cloud;
        }
    }
    return out;
}

/* The cell that is there most often. */
static u16 most_common(const u16 *cells)
{
    int *counts = NEW(int, 0x10000), best = 0, n;

    for (n = 0; n < CELLS; n++) {
        counts[cells[n]]++;
    }
    for (n = 1; n < 0x10000; n++) {
        if (counts[n] > counts[best]) {
            best = n;
        }
    }
    return (u16)best;
}

/* How far the nearest cloud is, a row counting as two columns: they are wider than high. */
static int far_from(const Spot *middles, int count, int x, int y)
{
    int least = 0, n;

    for (n = 0; n < count; n++) {
        int across = mod(x - middles[n].x, LONG), down = mod(y - middles[n].y, HIGH), far;

        across = MIN(across, LONG - across);
        down = MIN(down, HIGH - down);
        far = across * across + 4 * down * down;
        if (n == 0 || far < least) {
            least = far;
        }
    }
    return least;
}

static u16 *scattered(const u16 *cells, Random *chance)
{
    u16 empty = most_common(cells), *out = NEW(u16, SKY_CELLS);
    Clouds own = clouds_of(cells, empty);
    const Cloud **clouds = NEW(const Cloud *, own.n * TIMES);
    Spot *middles = NEW(Spot, own.n * TIMES);
    bool *taken = NEW(bool, SKY_CELLS);
    int n, k, right, lower;

    for (n = 0; n < own.n * TIMES; n++) {
        clouds[n] = &own.p[n % own.n];
    }
    random_shuffle(chance, clouds, own.n * TIMES, sizeof *clouds);
    for (n = 0; n < SKY_CELLS; n++) {
        out[n] = empty;
    }
    for (n = 0; n < own.n * TIMES; n++) {
        const Cloud *cloud = clouds[n];
        int places = 0, best = 0;
        Spot at = { 0, 0 };

        while (places < CLOUD_TRIES) {
            int x = random_below(chance, LONG), y = random_below(chance, HIGH), far;
            bool room = true;

            for (k = 0; k < cloud->n && room; k++) {
                room = !taken[mod(y + cloud->p[k].y, HIGH) * LONG + mod(x + cloud->p[k].x, LONG)];
            }
            if (!room) {
                continue;
            }
            far = far_from(middles, n, x, y);
            if (places == 0 || far > best || (far == best && (x > at.x || (x == at.x && y > at.y)))) {
                best = far;
                at = (Spot){ x, y };
            }
            places++;
        }
        middles[n] = at;
        for (k = 0; k < cloud->n; k++) {
            int x = at.x + cloud->p[k].x, y = at.y + cloud->p[k].y;

            out[mod(y, HIGH) * LONG + mod(x, LONG)] = cloud->p[k].cell;
            for (right = -GAP; right <= GAP; right++) {
                for (lower = -GAP; lower <= GAP; lower++) {
                    taken[mod(y + lower, HIGH) * LONG + mod(x + right, LONG)] = true;
                }
            }
        }
    }
    return out;
}

/* ---- flakes ---- */
static u16 *strewn(const u16 *cells, Random *chance)
{
    u16 *out = NEW(u16, SKY_CELLS);
    int n;

    for (n = 0; n < SKY_CELLS; n++) {
        out[n] = cells[n % CELLS];
    }
    random_shuffle(chance, out, SKY_CELLS, sizeof *out);
    return out;
}

/* ---- mist ---- */
/* The dots at a side of a column of cells, from one row to another: 0 the left one of each, 7 the right one. */
static int *side_dots(const u16 *cells, const Bytes *tiles, int column, int first, int end, int dot)
{
    int *out = NEW(int, (end - first) * 8), *to = out, y, row;

    for (y = first; y < end; y++) {
        int cell = cells[y * WIDE + column];
        size_t tile = 64 * (size_t)(cell & 0x3FF);

        if (tile + 64 > tiles->n) {
            fail("the mist has no tile %d", cell & 0x3FF);
        }
        for (row = 0; row < 8; row++) {
            int one = tiles->p[tile + (size_t)((cell & 0x8000 ? 7 - row : row) * 8 + (cell & 0x4000 ? 7 - dot : dot))];

            *to++ = one ? one : -1;
        }
    }
    return out;
}

typedef struct Fit { int column, apart; } Fit;
static int by_fit(const void *one, const void *other, void *none)
{
    const Fit *a = one, *b = other;

    (void)none;
    return (a->apart > b->apart) - (a->apart < b->apart);
}

/* Which columns follow each other in a strip that is LONG columns long. `left`, `right`: the dots at the sides of each
 * column, `high` of them. */
static const int *stretches(int *const *left, int *const *right, int high, Random *chance)
{
    enum { EARLY = TORN - STRETCH };            /* a stretch begins before this column */
    int best[TORN][CHOICE], *out = NEW(int, LONG + STRETCH_END + 1), count = 0, x, n, k;

    for (x = 0; x < TORN; x++) {
        Fit fits[EARLY];
        int found = 0;

        for (n = 0; n < EARLY; n++) {
            if (n != x + 1) {
                fits[found++] = (Fit){ n, planes_apart(right[x], left[n], high) };
            }
        }
        sort_py(fits, found, sizeof *fits, by_fit, NULL);
        for (n = 0; n < CHOICE; n++) {
            best[x][n] = fits[n].column;
        }
    }
    out[count++] = random_below(chance, EARLY);
    while (count < LONG) {
        int fresh[CHOICE], fresh_count = 0;
        const int *own;

        for (n = random_range(chance, STRETCH, STRETCH_END); n > 0; n--) {
            if (out[count - 1] + 1 >= TORN) {
                break;
            }
            out[count] = out[count - 1] + 1;
            count++;
        }
        own = best[out[count - 1]];
        for (n = 0; n < CHOICE; n++) {          /* one that was not there lately, if there is one */
            bool lately = false;

            for (k = MAX(0, count - 4 * STRETCH); k < count && !lately; k++) {
                lately = out[k] == own[n];
            }
            if (!lately) {
                fresh[fresh_count++] = own[n];
            }
        }
        out[count] = fresh_count ? fresh[random_below(chance, fresh_count)] : own[random_below(chance, CHOICE)];
        count++;
    }
    return out;
}

static u16 *banded(const u16 *cells, const Bytes *tiles, Random *chance)
{
    u16 *out = NEW(u16, SKY_CELLS);
    int band, x, y;

    for (band = 0; band + 1 < COUNT(bands); band++) {
        int first = bands[band], end = bands[band + 1];
        int *left[WIDE], *right[WIDE];
        const int *order;

        for (x = 0; x < WIDE; x++) {
            left[x] = side_dots(cells, tiles, x, first, end, 0);
            right[x] = side_dots(cells, tiles, x, first, end, 7);
        }
        order = stretches(left, right, (end - first) * 8, chance);
        for (y = first; y < end; y++) {
            for (x = 0; x < LONG; x++) {
                out[y * LONG + x] = cells[y * WIDE + order[x]];
            }
        }
    }
    return out;
}

/* ---- driving snow ---- */
static u16 *woven(const u16 *cells)
{
    u8 *art = NEW(u8, CELLS), *laid = NEW(u8, SKY_CELLS);
    int *number = NEW(int, 0x10000), kinds[0x100], count = 0, n;
    u16 *out = NEW(u16, SKY_CELLS);
    Ground ground = { art, WIDE, HIGH, laid, LONG, HIGH, 0, 0 };

    for (n = 0; n < CELLS; n++) {
        number[cells[n]] = 1;
    }
    for (n = 0; n < 0x10000; n++) {
        if (number[n]) {
            if (count == COUNT(kinds)) {
                fail("the snow has too many different cells");
            }
            number[n] = count;
            kinds[count++] = n;
        }
    }
    for (n = 0; n < CELLS; n++) {
        art[n] = (u8)number[cells[n]];
    }
    for (n = 0; n < SKY_CELLS; n++) {
        laid[n] = art[n / LONG * WIDE + n % LONG % WIDE];
    }
    ground_change(&ground, PATTERN_SIDE, 0, WOVEN_TRIES, 0);
    for (n = 0; n < SKY_CELLS; n++) {
        out[n] = (u16)kinds[laid[n]];
    }
    return out;
}

u16 *world_sky_long_map(int number, const u16 *cells, int count, const Bytes *tiles)
{
    Random *chance;

    if (number != CLOUDS && number != MIST && number != FLAKES && number != SNOW) {
        return NULL;
    }
    if (count != CELLS) {
        fail("the map %d of layer 3 has %d cells", number, count);
    }
    chance = NEW(Random, 1);
    random_seed(chance, CHANCE);
    switch (number) {
    case CLOUDS:
        return scattered(rows_of(cells), chance);
    case MIST:
        return banded(rows_of(cells), tiles, chance);
    case FLAKES:
        return strewn(cells, chance);
    default:
        return woven(rows_of(cells));
    }
}
