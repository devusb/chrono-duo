/* cloud_field.c: a wide sheet of clouds out of the small square that the cartridge has. No part itself.
 *
 * The clouds under the floating land are a square of 64 dots that is laid side by side, and near the horizon the same
 * square pressed flat. A wide window shows it ten times next to itself. Here pieces of the square are laid over the sheet
 * at other places of it, round ones of all sizes, each cut out along the closed line on which it differs least from what
 * lies there already. Near the horizon a piece is moved sideways alone. The drawing is also stretched a little, here more
 * and there less, so that no cloud is quite like another. By chance, but the same each time. */
#include <math.h>
#include <stdlib.h>

#include "cloud_field.h"

enum {
    SIDE = CLOUD_SIDE,
    TURN = 96,                                  /* directions of a cut */
    LEAST = 10, STEP = 2,                       /* its least distance from the middle, and between two tries */
    LEAST_MOST = 26, MOST = 62,                 /* how far a piece reaches */
    TRIES = (MOST - LEAST + STEP - 1) / STEP,   /* distances that are tried at most */
    OFFERS = 18,                                /* places in the square tried for each piece */
    ALIKE = 12,                                 /* pieces moved by nearly the same are not laid next to each other */
    NEAR = 130,                                 /* how near that is */
    NEIGHBOURS = 6,                             /* and how many of the last ones are looked at */
    WAVES = 6,
    COVER = 3,                                  /* how often the sheet is covered */
    SEED = 1,
    INFINITE = 1000000000
};
static const double stretch = 5.0;              /* dots that the drawing is moved by at most */

typedef struct Offset { u8 x, y; } Offset;
typedef struct Middle { int x, y; Offset offset; } Middle;
typedef struct Middles { Middle *p; int n, room; } Middles;
typedef struct Wave { int turns; double fall, start; } Wave;
typedef int Costs[TURN][TRIES];

typedef struct Field {
    const u8 *art;
    int high, wide, flat_from;
    s8 (*moves)[2];                             /* by a dot of the sheet: how far the drawing is moved there */
} Field;

/* ---- how the drawing is stretched ---- */

/* The sum of three of the waves at a place, across the odd ones and down the others. */
static double wave_sum(const Wave *waves, int from, int x, int y, int wide)
{
    double sum = 0;
    int n;

    for (n = from; n < WAVES; n += 2) {
        sum += sin_py(2 * PI_PY * waves[n].turns * x / wide + waves[n].fall * y + waves[n].start);
    }
    return sum;
}

static int moved(double sum, double part) { return (int)round_py(sum * stretch / 3 * part); }

/* Whether a sum that is a little off could be rounded another way. */
static bool in_doubt(double sum, double part)
{
    double v = sum * stretch / 3 * part;

    return fabs(v - floor(v) - 0.5) < 1e-6;
}

/* How far the drawing is moved at each place: gently, and nothing near the horizon downwards. The sine of each place and
 * wave would take long, so it is put together from those of the column and the row, and worked out where that could
 * make a difference. */
static void make_moves(Field *f, const Wave *waves)
{
    double (*across)[WAVES][2] = (double (*)[WAVES][2])get(sizeof *across * (size_t)f->wide);
    int x, y, n;

    for (x = 0; x < f->wide; x++) {
        for (n = 0; n < WAVES; n++) {
            double at = 2 * PI_PY * waves[n].turns * x / f->wide;

            across[x][n][0] = sin_py(at);
            across[x][n][1] = cos_py(at);
        }
    }
    f->moves = (s8 (*)[2])get(sizeof *f->moves * (size_t)(f->wide * f->high));
    for (y = 0; y < f->high; y++) {
        double part = MIN((double)MAX(y - f->flat_from, 0) / SIDE, 1);
        double down[WAVES][2];
        s8 (*row)[2] = f->moves + y * f->wide;

        for (n = 0; n < WAVES; n++) {
            double at = waves[n].fall * y + waves[n].start;

            down[n][0] = sin_py(at);
            down[n][1] = cos_py(at);
        }
        for (x = 0; x < f->wide; x++) {
            double sums[2] = { 0, 0 };          /* down, across */

            for (n = 0; n < WAVES; n++) {
                sums[n % 2] += across[x][n][0] * down[n][1] + across[x][n][1] * down[n][0];
            }
            if (in_doubt(sums[1], 1)) {
                sums[1] = wave_sum(waves, 1, x, y, f->wide);
            }
            if (in_doubt(sums[0], part)) {
                sums[0] = wave_sum(waves, 0, x, y, f->wide);
            }
            row[x][0] = (s8)moved(sums[1], 1);
            row[x][1] = (s8)moved(sums[0], part);
        }
    }
}

/* The drawing's dot at a place, with the square moved by `offset`. */
static u8 dot_of(const Field *f, int x, int y, Offset offset)
{
    const s8 *move = f->moves[y * f->wide + x];
    int row = y + move[1] + offset.y;

    if (y + move[1] >= f->flat_from + 4 || offset.y) {
        row = f->flat_from + mod(row - f->flat_from, SIDE);
    }
    return f->art[MIN(row, f->high - 1) * SIDE + mod(x + move[0] + offset.x, SIDE)];
}

/* ---- the cut ---- */

/* The least sums of the ways through all rows of `costs` that begin at `start`, or anywhere (-1): for each distance at the
 * end, and in `back` for each row the distance in the row before. */
static void ways_through(Costs costs, int first, int count, int start, int sums[TRIES], u8 back[TURN][TRIES])
{
    int wide[TRIES + 2], row, n;                /* with what can not be on both sides */

    for (n = 0; n < count; n++) {
        wide[n + 1] = start < 0 || start == n ? 0 : INFINITE;
    }
    wide[0] = wide[count + 1] = INFINITE;
    for (row = 0; row < TURN; row++) {
        const int *own = costs[(first + row) % TURN];

        for (n = 0; n < count; n++) {
            int best = wide[n], from = MAX(n - 1, 0);   /* (no way leads there from beyond the first one) */

            if (wide[n + 1] < best) {
                best = wide[n + 1];
                from = n;
            }
            if (wide[n + 2] < best) {
                best = wide[n + 2];
                from = n + 1;
            }
            sums[n] = MIN(own[n] + best, INFINITE);
            back[row][n] = (u8)from;
        }
        memcpy(wide + 1, sums, (size_t)count * sizeof *sums);
    }
}

/* For each direction the number of a distance, neighbours at most one apart, for the least sum of `costs`; the end meets
 * the beginning. And that sum. */
static int closed_cut(Costs costs, int count, u8 cut[TURN])
{
    int sums[TRIES], at = 0, n, total;
    u8 back[TURN][TRIES];

    ways_through(costs, 0, count, -1, sums, back);
    for (n = 1; n < count; n++) {
        if (sums[n] < sums[at]) {
            at = n;
        }
    }
    for (n = TURN - 1; n >= TURN / 2; n--) {
        at = back[n][at];
    }
    ways_through(costs, TURN / 2, count, at, sums, back);       /* once more, from a place on the way that is good */
    total = sums[at];
    for (n = TURN - 1; n >= 0; n--) {
        cut[(n + TURN / 2) % TURN] = (u8)at;
        at = back[n][at];
    }
    return total;
}

static bool far_apart(Offset one, Offset other, bool flat)
{
    int x = abs(one.x - other.x), y = flat ? 0 : abs(one.y - other.y);

    x = MIN(x, SIDE - x);
    y = MIN(y, SIDE - y);
    return x * x + y * y >= ALIKE * ALIKE;
}

/* ---- the sheet ---- */

/* by how far a dot is from a piece's middle: the distance, and the direction, a whole one and a part */
typedef struct Way { double distance, part; int low; } Way;

static const Way *make_ways(void)
{
    Way *ways = NEW(Way, (2 * MOST + 1) * (2 * MOST + 1)), *w = ways;
    int x, y;

    for (y = -MOST; y <= MOST; y++) {
        for (x = -MOST; x <= MOST; x++, w++) {
            double turn = fmod_py(atan2_py(y, x) * TURN / (2 * PI_PY), TURN);

            w->distance = hypot_py(x, y);
            w->low = (int)turn;
            w->part = turn - floor(turn);
        }
    }
    return ways;
}

/* How different each two dots are that the art has. */
static u8 *make_differences(const u8 *art, int count, const int *colour_of)
{
    u8 *out = NEW(u8, 0x10000);
    bool there[0x100] = { false };
    int a, b, at;

    for (a = 0; a < count; a++) {
        there[art[a]] = true;
    }
    for (a = 0; a < 0x100; a++) {
        for (b = 0; b < 0x100; b++) {
            for (at = 0; at < 15 && there[a] && there[b]; at += 5) {
                out[a << 8 | b] = (u8)(out[a << 8 | b] + abs((colour_of[a] >> at & 31) - (colour_of[b] >> at & 31)));
            }
        }
    }
    return out;
}

u8 *cloud_field(const u8 *art, int high, int wide, int flat_from, const int *colour_of)
{
    Random *chance = NEW(Random, 1);
    Field f = { art, high, wide, flat_from, NULL };
    const u8 *differ = make_differences(art, high * SIDE, colour_of);
    const Way *ways = make_ways();
    double directions[TURN][2];
    u8 *out = NEW(u8, wide * high);
    Offset *laid = NEW(Offset, wide * high);
    Middles middles = { 0 };
    Wave waves[WAVES];
    int area = 0, n, x, y;

    random_seed(chance, SEED);
    for (n = 0; n < TURN; n++) {
        directions[n][0] = cos_py(2 * PI_PY * n / TURN);
        directions[n][1] = sin_py(2 * PI_PY * n / TURN);
    }
    for (n = 0; n < WAVES; n++) {
        waves[n].turns = random_range(chance, 1, 9);
        waves[n].fall = random_uniform(chance, 0.5, 1.5) * PI_PY / 90;
        waves[n].start = random_uniform(chance, 0, 6.3);
    }
    make_moves(&f, waves);
    for (y = 0; y < high; y++) {
        for (x = 0; x < wide; x++) {
            out[y * wide + x] = dot_of(&f, x, y, (Offset){ 0, 0 });
        }
    }

    while (area < COVER * wide * high) {
        int most = random_range(chance, LEAST_MOST, MOST), least_cost = 0, near_count = 0, count, offer, a, b;
        int places[TURN][TRIES][2];
        Offset near[NEIGHBOURS], best = { 0, 0 };
        u8 cut[TURN];
        bool flat, found = false;

        x = random_below(chance, wide);
        y = random_below(chance, high + 30);
        flat = y - most < flat_from + 8;
        if (flat) {
            most = MIN(most, 30);
        }
        for (n = middles.n - 1; n >= 0 && near_count < NEIGHBOURS; n--) {
            int across = abs(middles.p[n].x - x), down = middles.p[n].y - y;

            across = MIN(across, wide - across);
            if (across * across + down * down < NEAR * NEAR) {
                near[near_count++] = middles.p[n].offset;
            }
        }
        count = (most - LEAST + STEP - 1) / STEP;
        for (n = 0; n < TURN; n++) {
            for (a = 0; a < count; a++) {
                int radius = LEAST + STEP * a;

                places[n][a][0] = mod(x + (int)(radius * directions[n][0]), wide);
                places[n][a][1] = y + (int)(radius * directions[n][1]);
            }
        }
        for (offer = 0; offer < OFFERS; offer++) {
            Offset offset, here = laid[MIN(y, high - 1) * wide + x];
            Costs costs;
            u8 line[TURN];
            int cost;
            bool good;

            offset.x = (u8)random_below(chance, SIDE);
            offset.y = (u8)(flat ? 0 : random_below(chance, SIDE));
            good = far_apart(offset, here, flat);
            for (n = 0; n < near_count && good; n++) {
                good = far_apart(offset, near[n], flat);
            }
            if (!good) {
                continue;
            }
            for (n = 0; n < TURN; n++) {
                for (a = 0; a < count; a++) {
                    int px = places[n][a][0], py = places[n][a][1];

                    costs[n][a] = 0 <= py && py < high ? differ[out[py * wide + px] << 8 | dot_of(&f, px, py, offset)] + 1 : 0;
                }
            }
            cost = closed_cut(costs, count, line);
            if (!found || cost < least_cost) {
                found = true;
                least_cost = cost;
                best = offset;
                memcpy(cut, line, sizeof cut);
            }
        }
        if (!found) {
            area += 200;                        /* never for ever */
            continue;
        }
        for (b = MAX(y - most, 0); b < MIN(y + most + 1, high); b++) {
            for (a = x - most; a <= x + most; a++) {
                const Way *w = &ways[(b - y + MOST) * (2 * MOST + 1) + a - x + MOST];
                double one, other;

                if (w->distance >= most) {
                    continue;
                }
                one = LEAST + STEP * cut[w->low % TURN];
                other = LEAST + STEP * cut[(w->low + 1) % TURN];
                if (w->distance < one * (1 - w->part) + other * w->part) {
                    int column = mod(a, wide);

                    out[b * wide + column] = dot_of(&f, column, b, best);
                    laid[b * wide + column] = best;
                    area++;
                }
            }
        }
        *ADD(&middles) = (Middle){ x, y, best };
        if (middles.n % 32 == 0) {
            breathe();
        }
    }
    return out;
}
