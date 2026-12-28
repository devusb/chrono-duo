/* field_side_quilt.c: more of a picture that the original only has 256 or 512 dots of: sea, clouds, lava, rock, snow.
 *
 * The new part is laid of pieces of the picture, each from another place in it. A piece is chosen, out of many taken by
 * chance, that goes on best with what lies there already and that was not taken before; then it is cut into that along the
 * line where the two differ least. So nothing is drawn that is not the original's, and no shape comes round again in the
 * same surroundings. */
#include <stdlib.h>

#include "field_side_noise.h"
#include "field_side_quilt.h"

enum { NONE = 0xFF };                           /* no dot is laid there yet */
enum { LEFT, RIGHT, TOP, FOOT, ZONES };
enum { AT_ONCE = 300 };                         /* so many dots are looked at, or up to twice as many */

void side_quilt_start(SideQuilt *q)
{
    random_seed(&q->random, q->chance);
    q->cost = 0;
    q->cuts_made = 0;
    memset(&q->taken, 0, sizeof q->taken);
}

/* Where pieces begin, equally far from each other, so that each lies over the next one by the cut at least. */
static int places(const SideQuilt *q, int size, int piece, bool goes_round, int *at)
{
    int step = piece - q->least_cut, many, n;

    if (goes_round) {
        many = -floor_div(-size, step);
        for (n = 0; n < many; n++) {
            at[n] = size * n / many;
        }
        return many;
    }
    many = MAX(1, -floor_div(-(size - q->least_cut), step));
    for (n = 0; n < many; n++) {
        at[n] = floor_div((size - piece) * n, MAX(1, many - 1));
    }
    return many;
}

/* How far the pieces that begin there lie over each other at the most. */
static int overlap(const int *at, int count, int piece)
{
    int least = piece - 1, n;

    for (n = 1; n < count; n++) {
        least = n == 1 ? at[1] - at[0] : MIN(least, at[n] - at[n - 1]);
    }
    return piece - least;
}

/* What lies there, or NONE. */
static u8 there(const SideQuilt *q, int x, int y)
{
    if (x < 0 || x >= q->columns || (!q->goes_round && (y < 0 || y >= q->picture->high))) {
        return NONE;
    }
    return q->rows[mod(y, q->picture->high) * q->columns + x];
}

/* On which sides of a piece something lies already. */
static void find_zones(const SideQuilt *q, int x, int y, bool *zones)
{
    int wide = q->piece_wide, high = q->piece_high, at;

    memset(zones, 0, ZONES * sizeof *zones);
    for (at = y + q->cut[1]; at < y + high - q->cut[1] + 1; at += 4) {
        zones[LEFT] |= there(q, x, at) != NONE;
        zones[RIGHT] |= there(q, x + wide - 1, at) != NONE;
    }
    for (at = x + 4; at < x + wide; at += 8) {
        zones[TOP] |= there(q, at, y) != NONE;
        zones[FOOT] |= there(q, at, y + high - 1) != NONE;
    }
}

static int round_way(int far, int size)
{
    far = abs(far) % size;
    return MIN(far, size - far);
}

/* What it costs that a piece, or one that has much in common with it, was taken already; the picture itself stands beside
 * the new part. */
static double known(const SideQuilt *q, const SidePic *rows, int from_x, int from_y, int x)
{
    double cost = 0;
    int n;

    for (n = 0; n <= q->taken.n; n++) {
        int near = 0, at_x = from_x % q->picture->wide;

        if (n < q->taken.n) {
            const SideTaken *taken = &q->taken.p[n];

            if (taken->rows != rows->dots) {
                continue;
            }
            near = MAX(round_way(from_x - taken->x, rows->wide), round_way(from_y - taken->y, rows->high));
            at_x = taken->at_x;
        } else if (rows->dots != q->picture->dots) {
            break;
        }
        if (near < q->piece_wide) {
            int far = MAX(abs(at_x - x - q->first), 1);

            cost += q->again * (1 - (double)near / q->piece_wide) / (1 + far / 200.0);
        }
    }
    return cost;
}

/* Of the dots in a cut more and more are the new piece's; how many is not the same all along it. */
static void fade(const SideQuilt *q, u8 *take, int x, int y, const bool *zones)
{
    int wide = q->piece_wide, high = q->piece_high, n, m, side;

    for (m = 0; m < high; m++) {
        for (n = 0; n < wide; n++) {
            const int far[ZONES] = { n, wide - 1 - n, m, high - 1 - m };
            double much = 1;

            for (side = 0; side < ZONES; side++) {
                if (zones[side]) {
                    much = MIN(much, (far[side] + .5) / q->cut[side / 2]);
                }
            }
            if (much < 1) {
                int at_x = q->first + x + n, at_y = mod(y + m, q->picture->high);

                much = much * 1.5 - .25 + .45 * side_noise_rough(3, at_x / 14.0, at_y / 14.0, 3, .55);
                take[m * wide + n] = much > .5 + .5 * side_noise_dot(4, at_x, at_y);
            }
        }
    }
}

static void sew(SideQuilt *q, int x, int y, const SidePic *rows, int from_x, int from_y, const bool *zones)
{
    int wide = q->piece_wide, high = q->piece_high, across = q->cut[0], deep = q->cut[1], n, m, side;
    size_t mem = mark();
    u8 *new = get((size_t)(wide * high)), *old = get((size_t)(wide * high)), *take = get((size_t)(wide * high));
    int *apart = NEW(int, (wide + high) * MAX(wide, high)), *cuts = NEW(int, wide + high);

    for (m = 0; m < high; m++) {
        const u8 *from = rows->dots + mod(from_y + m, rows->high) * rows->wide;

        for (n = 0; n < wide; n++) {
            new[m * wide + n] = from[(from_x + n) % rows->wide];
            old[m * wide + n] = there(q, x + n, y + m);
            take[m * wide + n] = 1;
        }
    }
    if (q->soft) {
        fade(q, take, x, y, zones);
    }
    for (side = 0; side < ZONES && !q->soft; side++) {
        bool down = side >= TOP;                /* the cut is across the rows' own way: a line for each column */
        int lines = down ? wide : high, cut = down ? deep : across, begin = 0, line, at;

        if (!zones[side]) {
            continue;
        }
        if (side == RIGHT || side == FOOT) {
            begin = (down ? high : wide) - cut;
        }
        for (line = 0; line < lines; line++) {
            for (at = 0; at < cut; at++) {
                int dot = down ? (begin + at) * wide + line : line * wide + begin + at;

                apart[line * cut + at] = old[dot] == NONE ? 0 : q->apart->of[old[dot]][new[dot]];
            }
        }
        side_least_line(apart, lines, cut, cuts);
        if (q->ragged) {
            side_valley_ragged(q->ragged_shape, ++q->cuts_made, cut, lines, cuts);
        }
        for (line = 0; line < lines; line++) {
            bool after = side == RIGHT || side == FOOT;

            for (at = after ? cuts[line] : 0; at < (after ? cut : cuts[line]); at++) {
                take[down ? (begin + at) * wide + line : line * wide + begin + at] = 0;
            }
        }
    }
    for (m = 0; m < high; m++) {
        if (!q->goes_round && (y + m < 0 || y + m >= q->picture->high)) {
            continue;
        }
        for (n = MAX(0, -x); n < wide && x + n < q->columns; n++) {
            if (take[m * wide + n] || old[m * wide + n] == NONE) {
                q->rows[mod(y + m, q->picture->high) * q->columns + x + n] = new[m * wide + n];
            }
        }
    }
    release(mem);
}

static void put(SideQuilt *q, int x, int y)
{
    int wide = q->piece_wide, high = q->piece_high, cut = q->cut[0], foot = q->cut[1], n, m, count = 0, seen = 0, step;
    const SidePic *best_rows = NULL;
    int best_x = 0, best_y = 0;
    double best = 0;
    bool zones[ZONES];
    size_t mem = mark();
    int *lies = NEW(int, wide * high);
    u8 *own = get((size_t)(wide * high));

    find_zones(q, x, y, zones);
    for (m = 0; m < high; m++) {
        for (n = 0; n < wide; n++) {
            if (((zones[LEFT] && n < cut) || (zones[RIGHT] && n >= wide - cut) || (zones[TOP] && m < foot)
                 || (zones[FOOT] && m >= high - foot)) && there(q, x + n, y + m) != NONE) {
                lies[count++] = m * wide + n;
            }
        }
    }
    step = MAX(1, count / AT_ONCE);
    for (n = 0; n < count; n += step) {
        lies[seen] = lies[n];
        own[seen++] = there(q, x + lies[n] % wide, y + lies[n] / wide);
    }
    for (n = 0; n < 100 * q->tries && !(n >= q->tries && best_rows != NULL); n++) {
        const SidePic *rows = q->picture;
        int from_x, from_y, lower = 0, at;
        double cost;

        if (q->source_count) {
            const SideQuiltFrom *from = &q->sources[random_below(&q->random, q->source_count)];

            rows = &from->rows;
            lower = from->lower;
            from_x = from->end ? random_range(&q->random, from->first, from->end - wide + 1)
                : random_below(&q->random, q->picture->wide);
        } else {
            from_x = random_below(&q->random, q->picture->wide);
        }
        if (q->moved == SIDE_QUILT_AT_WILL) {
            from_y = random_below(&q->random, rows->high);
        } else {
            from_y = y + lower + random_int(&q->random, -q->moved, q->moved);
        }
        if (y < q->level) {
            from_y = y + lower;
        } else if (!q->goes_round && q->moved == SIDE_QUILT_AT_WILL) {
            from_y = MAX(q->level + lower, MIN(rows->high - high, from_y));
        }
        if (!q->goes_round && (from_y < 0 || from_y > rows->high - high)) {
            continue;                           /* that source has nothing for these rows */
        }
        cost = known(q, rows, from_x, from_y, x);
        for (at = 0; at < seen; at++) {
            int row = mod(from_y + lies[at] / wide, rows->high), column = (from_x + lies[at] % wide) % rows->wide;

            cost += 40 * q->apart->of[own[at]][rows->dots[row * rows->wide + column]];
            if (best_rows != NULL && cost >= best) {
                break;
            }
        }
        if (best_rows == NULL || cost < best) {
            best = cost;
            best_rows = rows;
            best_x = from_x;
            best_y = from_y;
        }
    }
    release(mem);
    if (best_rows == NULL) {
        fail("no piece for a quilt");
    }
    q->cost += best;
    *ADD(&q->taken) = (SideTaken){ best_rows->dots, best_x, best_y, x + q->first };
    sew(q, x, y, best_rows, best_x, best_y, zones);
}

SidePic side_quilt_lay(SideQuilt *q, int first, int wide, bool joins_left, bool joins_right)
{
    int high = q->picture->high, *across = NEW(int, wide + high + 2), *down = NEW(int, wide + high + 2), columns, lines, n, m,
        side;
    SidePic out = side_pic(wide, high, NONE);

    q->first = first;
    q->columns = wide;
    q->rows = out.dots;
    columns = places(q, wide, q->piece_wide, false, across);
    lines = places(q, high, q->piece_high, q->goes_round, down);
    q->cut[0] = overlap(across, columns, q->piece_wide);
    q->cut[1] = overlap(down, lines, q->piece_high);
    for (n = 0; n < columns * lines; n++) {     /* room for them all, as put() gives back what it takes */
        (void)ADD(&q->taken);
    }
    q->taken.n -= columns * lines;
    for (side = 0; side < 2; side++) {
        int from = side ? wide - q->cut[0] : 0;

        for (n = from; n < from + q->cut[0] && (side ? joins_right : joins_left); n++) {
            for (m = 0; m < high; m++) {
                *side_dot(&out, n, m) = *side_dot(q->picture, mod(first + n, q->picture->wide), m);
            }
        }
    }
    for (m = 0; m < lines; m++) {
        for (n = 0; n < columns; n++) {
            put(q, across[joins_right && !joins_left ? columns - 1 - n : n], down[m]);
        }
    }
    return out;
}
