/* field_side_shapes.c: things that the edge of the original's screen cut through, drawn to their end: spikes and claws
 * that run out into a point, and the rim of the Earth. */
#include <stdlib.h>

#include "field_side_noise.h"
#include "field_side_shapes.h"

int side_runs(const u8 *marks, int step, int count, int joined, SideRun **runs)
{
    SideRun *found = NEW(SideRun, count / 2 + 1);
    int at, n = 0;

    for (at = 0; at < count; at++) {
        if (marks[at * step]) {
            if (n && at - found[n - 1].end <= joined) {
                found[n - 1].end = at + 1;
            } else {
                found[n++] = (SideRun){ at, at + 1 };
            }
        }
    }
    *runs = found;
    return n;
}

void side_shapes_tips(const SidePic *picture, bool on_left, int first, double longest, int inside, SidePic *out)
{
    int there = picture->wide, rows = picture->high, wide = out->wide, edge = on_left ? 0 : there - 1, count, before_count, n, i;
    SideRun *before, *cut;

    before_count = side_runs(picture->dots + (on_left ? inside : there - 1 - inside), there, rows, 1, &before);
    count = side_runs(picture->dots + edge, there, rows, 1, &cut);
    for (n = 0; n < count; n++) {
        int top = cut[n].from, foot = cut[n].end, high = foot - top, far;
        double middle = (top + foot) / 2.0, lean = 0, grows = -.5, far_most, nearest = 0;
        const SideRun *was = NULL;

        if (top < first) {
            continue;
        }
        for (i = 0; i < before_count; i++) {
            const SideRun *run = &before[i];
            double away = (run->from + run->end) / 2.0 - middle;

            away = away < 0 ? -away : away;
            if (run->from < foot + 6 && run->end > top - 6 && (was == NULL || away < nearest)) {
                was = run;
                nearest = away;
            }
        }
        if (was != NULL) {
            lean = MAX(-.7, MIN(.7, (middle - (was->from + was->end) / 2.0) / inside));
            grows = (double)(high - (was->end - was->from)) / inside;
        }
        far_most = MIN(wide - 1, MAX(high * .8 + 3, MIN(high * longest, high / MAX(.05, -grows))));
        for (far = 1; far <= (int)far_most; far++) {
            double part = far / far_most, half = high / 2.0 * pow_py(1 - part, .8), at = middle + lean * far * (1 - part / 3);
            int from = (int)round_py(at - half), y;

            for (y = MAX(0, from); y < MIN(rows, MAX((int)round_py(at + half), from + 1)); y++) {
                double source = top + (y + .5 - at + half) / MAX(half * 2, 1) * high;

                *side_dot(out, on_left ? wide - far : far - 1, y) =
                    *side_dot(picture, edge, MAX(top, MIN(foot - 1, (int)source)));
            }
        }
    }
}

/* The last row before `last` that has something in a column. */
static int bow_line(const SidePic *picture, int x, int last)
{
    int y = last - 1;

    while (!*side_dot(picture, x, y)) {
        if (--y < 0) {
            fail("the Earth has no rim");
        }
    }
    return y;
}

void side_shapes_earth_rim(const SidePic *picture, bool on_left, int last, SidePic *out)
{
    enum { FLAT = 128 };                        /* where the bow is highest */
    int edge = on_left ? 0 : picture->wide - 1, n, y;
    double bend = (double)(bow_line(picture, edge, last) - bow_line(picture, FLAT, last)) / (FLAT * FLAT);

    for (n = 0; n < out->wide; n++) {
        int far = on_left ? out->wide - n : n + 1;
        int lower = (int)round_py(bend * ((FLAT + far) * (FLAT + far) - FLAT * FLAT));

        for (y = 0; y < last + lower && y < picture->high; y++) {
            *side_dot(out, n, y) = *side_dot(picture, edge, MAX(0, y - lower));
        }
    }
}

/* The far side of a tower of Magus' castle, which stands at the end of its map: from this row of each of its storeys on,
 * how many dots it goes on beyond the map. It is as round there as on its bright side. */
static const s16 tower_shade[][2] = {
    { 0, 118 }, { 24, 110 }, { 56, 108 }, { 62, 112 }, { 76, 111 }, { 80, 103 }, { 100, 100 }, { 106, 93 }, { 180, 90 },
    { 186, 80 }, { 192, 72 }, { 198, 69 }, { 216, 67 }, { 256, 66 }
};

void side_shapes_tower_shade(bool on_left, int top, int storey, int dark, const int *rims, SidePic *out)
{
    int wide = out->wide, y, x;

    for (y = top; y < out->high; y++) {
        int at = (y - top) % storey, of = 0, uneven, end, depth;
        const s16 *one, *next;
        double lit;

        while (of + 1 < COUNT(tower_shade) && tower_shade[of + 1][0] <= at) {
            of++;
        }
        one = tower_shade[of];
        next = tower_shade[of + 1];
        uneven = (int)round_py(side_noise_dot(51 + on_left, y / 9, 0) + 1);
        end = (int)round_py(one[1] + (double)((next[1] - one[1]) * (at - one[0])) / (next[0] - one[0])) - uneven;
        for (x = 0; x < MIN(end, wide); x++) {
            *side_dot(out, on_left ? wide - 1 - x : x, y) = (u8)dark;
        }
        lit = side_noise_rough(61 + 7 * on_left, y / 13.0, 0, SIDE_ROUGH);
        for (depth = 0; depth < 1 + (lit > .4) && lit > .15 && y % 9; depth++) {
            x = on_left ? wide - end + depth : end - 1 - depth;
            if (x < 0 || x >= wide) {
                fail("a tower wider than its side");
            }
            *side_dot(out, x, y) = (u8)rims[depth];
        }
    }
}
