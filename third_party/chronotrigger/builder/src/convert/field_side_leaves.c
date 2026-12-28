/* field_side_leaves.c: leaves that the original's screen cuts off, beside some places (field_side_rooms.c): the clearing with
 * the camp fire (1B4) and the hedge round the inventors' stand at the fair (008, 055). And the meadows beside the way up
 * the mountain (125, 126), and the forest of Guardia (02A, 02B, 08C). */
#include <math.h>

#include "field_side_growth.h"
#include "field_side_leaves.h"
#include "field_side_noise.h"
#include "field_side_shapes.h"

enum { DOTS = SIDE_DOTS };

static int seen(Side *side, int x, int y) { return side_growth_seen(side, x, y, NULL); }

/* ---- the clearing ---- */

enum {
    RIM = 15, DARK = 113,
    OWN_ENDS = 72                               /* above this row its own bushes meet */
};
/* Where the original has such rims, for the right and the left side: columns and rows of dots. */
static const struct { int first, last, top, foot; } rims_at[2] = { { 186, 206, 68, 106 }, { 56, 84, 78, 130 } };

static int light(Side *side, int x, int y)
{
    int dot = seen(side, x, y), colour = side->colours[dot];

    return dot ? side_part(colour, 0) + side_part(colour, 1) + side_part(colour, 2) : 0;
}

static bool leafy(Side *side, int x, int y)
{
    int colour = side->colours[seen(side, x, y)], red = side_part(colour, 0), green = side_part(colour, 1),
        blue = side_part(colour, 2);

    return green > red && green >= blue && red + green + blue > 9;
}

/* The clearing with the camp fire is closed on both sides by bushes in the dark, of which only the rims are lit: in uneven
 * arcs, with the leaves that the rims of its own bushes have. */
void side_leaves_thicket(Side *side)
{
    int top = -1, foot = 0, high, row, x, y, e, n, k;
    SideEdge edges[2];
    u8 *ground;

    for (row = side->top; row < side->top + side->rows; row++) {
        if (side_cell(side, side->last + 1, row) != NULL) {     /* the lowest ones have nothing laid */
            top = top < 0 ? row * DOTS : top;
            foot = row * DOTS + DOTS;
        }
    }
    high = foot - top;
    ground = get((size_t)high);
    side_growth_edges(side, 0, edges);
    for (e = 0; e < 2; e++) {
        int edge = edges[e].edge, out = edges[e].out, on_left = edges[e].on_left, first = rims_at[on_left].first,
            last = rims_at[on_left].last;
        int count = 0, run_count;
        u8 (*rims)[RIM] = get((size_t)(rims_at[on_left].foot - rims_at[on_left].top) * RIM);
        SideRun *runs;

        for (y = rims_at[on_left].top; y < rims_at[on_left].foot; y++) {
            for (n = 0; n < last - first; n++) {
                x = out > 0 ? first + n : last - 1 - n;
                if (leafy(side, x, y)) {
                    for (k = 0; k < RIM; k++) {
                        rims[count][k] = (u8)seen(side, x + out * k, y);
                    }
                    count++;
                    break;
                }
            }
        }
        if (!count) {
            fail("the bushes of the clearing have no rims");
        }
        for (y = 0; y < high; y++) {
            ground[y] = 0;
            for (k = 0; k < 4 && !ground[y]; k++) {
                ground[y] = light(side, edge - out * k, top + y) > 6 && !leafy(side, edge - out * k, top + y);
            }
        }
        for (x = 1; x <= side->columns * DOTS; x++) {
            for (y = OWN_ENDS; y < foot; y++) {
                side_growth_note(side, edge + out * x, y, DARK);
            }
        }
        run_count = side_runs(ground, 1, high, 12, &runs);
        for (n = 0; n < run_count; n++) {
            int start = runs[n].from, end = runs[n].end, arc = 0;

            if (end - start < 24) {
                continue;
            }
            for (y = start - 3; y < end + 3; arc++) {
                int tall = 28 + (int)round_py(11 * side_noise_dot(61 + on_left, arc, 1));
                double deep = 10 + 4 * side_noise_dot(67 + on_left, arc, 2);
                int begin = (int)round_py((count - 1) * fabs(side_noise_dot(71 + on_left, arc, 3)));

                for (row = 0; row < MIN(tall, end + 3 - y); row++) {
                    double along = (row + .5) / tall * 2 - 1;
                    int to_end = MIN(y + row - start + 3, end + 2 - y - row);
                    int far = 1 + MIN(floor_div(to_end, 2),
                                      2 + (int)round_py(deep * along * along
                                                        + 2 * side_noise_rough(73 + on_left, (y + row) / 3.0, 0, 2, .55)));
                    const u8 *rim = rims[mod(begin + row, count)];

                    for (k = 1; k < MIN(RIM, 4 + to_end * 2); k++) {
                        side_growth_note(side, edge + out * (far + k - 1), top + y + row, rim[k]);
                    }
                    for (k = 1; k < far; k++) {
                        side_growth_note(side, edge + out * k, top + y + row, seen(side, edge - out * (k + 5), top + y + row));
                    }
                }
                y += tall;
            }
        }
    }
    side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
}

/* ---- the hedge ---- */

/* Columns past the last one, the first dot down and the last, and how far the crowns stand out. */
static const struct { int column, top, foot, most; } hedge_crowns[2] = { { 2, 0, 112, 9 }, { 3, 128, 168, 4 } };
static const int loose[4][2] = { { 2, 2 }, { 2, 3 }, { 3, 8 }, { 3, 9 } };      /* dark pieces that belong to nothing */

/* The right end of the hedge, that stood upright as if cut with a knife, is round like its left one. */
void side_leaves_hedge(Side *side)
{
    enum { LEAVES = 5 };                        /* their palette */
    const SideSource *cell = side_cell(side, side->last + 2, 1);
    int n, k, arc = 0, row, out;
    SideSource from;

    if (cell == NULL) {
        fail("the hedge has no end");
    }
    from = *cell;
    for (n = 0; n < COUNT(loose); n++) {
        int column = side->last + loose[n][0];

        side_set_cell(side, column, loose[n][1], from.layout, from.column, from.row + loose[n][1] % 2);
        for (k = 0; k < side->layer_count; k++) {
            side_mend_with(side, side->layers[k], column, loose[n][1], NULL);
        }
    }
    for (n = 0; n < COUNT(hedge_crowns); n++) {
        int edge = (side->last + hedge_crowns[n].column) * DOTS, y = hedge_crowns[n].top, foot = hedge_crowns[n].foot;

        while (y < foot) {
            int high = MIN(22 + (int)round_py(7 * side_noise_dot(81, arc, 1)), foot - y);
            double deep = hedge_crowns[n].most + 3 * side_noise_dot(83, arc, 2);
            int from_x = edge - 17 - (int)round_py(5 * side_noise_dot(89, arc, 1));

            for (row = 0; row < high; row++) {
                double along = (row + .5) / high * 2 - 1;
                int far = 1 + (int)round_py(deep * pow_py(1 - along * along, .5)
                                            + 1.5 * side_noise_rough(87, (y + row) / 2.0, 0, 2, .55));

                for (out = 0; out < far; out++) {
                    int dot = seen(side, from_x + out, y + row);

                    if (dot / DOTS == LEAVES) {
                        side_growth_note(side, edge + out, y + row, dot);
                    }
                }
            }
            y += high;
            arc++;
        }
    }
    side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
}

/* ---- the forest ---- */

/* The one crown of the Guardia forest that is whole: layout, first column and row of dots, wide, high. */
enum { CROWN_LAYOUT = 81, CROWN_X = 192, CROWN_Y = 544, CROWN_WIDE = 112, CROWN_HIGH = 74 };
/* Where it is laid over leaves or trunks that the edge cuts: columns and rows of dots. */
static const struct { int place, count, at[4][2]; } cuts[2] = {
    { 0x02A, 1, { { -92, 190 } } },
    { 0x02B, 4, { { 205, 570 }, { 176, 614 }, { -95, 338 }, { -235, 268 } } }
};

bool side_leaves_has_boughs(int place) { return place == cuts[0].place || place == cuts[1].place; }

/* Where the edge of the forest's paths cuts a tree straight down, a whole crown hides the cut from outside. */
void side_leaves_boughs(Side *side)
{
    int of = side->place != cuts[0].place, n, x, y;

    for (n = 0; n < cuts[of].count; n++) {
        for (y = 0; y < CROWN_HIGH; y++) {
            for (x = 0; x < CROWN_WIDE; x++) {
                SideSource from = { CROWN_LAYOUT, (CROWN_X + x) / DOTS, (CROWN_Y + y) / DOTS, 0 };
                int dot = side_look_of(side, 0, from)->dots[(CROWN_Y + y) % DOTS][(CROWN_X + x) % DOTS];

                /* a lower tree begins at its foot */
                if (dot && y < CROWN_HIGH - 6 + 5 * side_noise_rough(141, x / 5.0, 0, 2, .55)) {
                    side_growth_note(side, cuts[of].at[n][0] + x, cuts[of].at[n][1] + y, dot);
                }
            }
        }
    }
    side_growth_put(side, 0, 1, SIDE_AS_IT_IS);
}

/* ---- the meadows ---- */

static const int grass_tiles[2][2] = { { 12, 13 }, { 28, 29 } };        /* the tiles of plain grass, by row and column in twos */
enum { WHOLE = 3500 };                          /* dots of a cliff that is all there; what is less is a torn piece */
/* Groves: how far from the edge their middle is, a negative one on the left, and how far down. */
static const struct { int place, count, groves[8][2]; } groves[2] = {
    { 0x125, 6, { { -112, 236 }, { -176, 500 }, { 104, 566 }, { 150, 690 }, { 60, 770 }, { -96, 830 } } },
    { 0x126, 8, { { 130, 118 }, { 84, 330 }, { 160, 420 }, { 110, 560 }, { -150, 300 }, { -120, 640 }, { -60, 850 },
                  { 150, 760 } } }
};

bool side_leaves_has_meadows(int place) { return place == groves[0].place || place == groves[1].place; }

/* Beside the way up the mountain only cliffs stand that are whole. Lines of rock and dark pieces that lead nowhere go, with
 * the shade that they throw, and here and there are trees. */
void side_leaves_meadows(Side *side)
{
    enum { NOTHING, GROUND, OTHER, NEAR = 3 };
    int wide = side->wide * DOTS, high = side->rows * DOTS, left = side->left * DOTS, top = side->top * DOTS;
    int from_x = side->first * DOTS - 8 - left, end_x = side->last * DOTS + DOTS + 8 - left;   /* the place's own */
    int column, row, x, y, n, k, right, down, last[2][2] = { { -1, -1 }, { -1, -1 } }, of = side->place != groves[0].place;
    const SideLook *grass[2][2] = { { NULL, NULL }, { NULL, NULL } };
    bool plain[256] = { false };
    u8 *things = get((size_t)(wide * high));    /* what is not plain grass: ground, or other */
    Ints thing = { 0 };
    SidePic stamps[SIDE_STAMPS];

    for (row = side->top; row < side->top + side->rows; row++) {
        for (column = side->left; column < side->left + side->wide; column++) {
            const SideSource *source = side_cell(side, column, row);

            for (n = 0; source != NULL && side_number(side, 0, *source) == 0 && n < 4; n++) {
                /* the one that was laid last of all that are alike */
                if (side_number(side, 1, *source) == grass_tiles[n / 2][n % 2] && source->order > last[n / 2][n % 2]) {
                    last[n / 2][n % 2] = source->order;
                    grass[n / 2][n % 2] = side_look_of(side, 1, *source);
                }
            }
        }
    }
    for (n = 0; n < 4; n++) {
        if (grass[n / 2][n % 2] == NULL) {
            fail("no plain grass is beside %03X", (unsigned)side->place);
        }
        for (y = 0; y < DOTS; y++) {
            for (x = 0; x < DOTS; x++) {
                plain[grass[n / 2][n % 2]->dots[y][x]] = true;
            }
        }
    }
    for (y = 0; y < high; y++) {
        for (x = 0; x < wide; x++) {
            if (side_cell(side, side->left + x / DOTS, side->top + y / DOTS) != NULL) {
                int dot = seen(side, left + x, top + y), palette = dot / DOTS;

                if (!plain[dot]) {
                    bool ground = (palette == 2 || palette == 6)
                        && side_part(side->colours[dot], 2) * 2.4 < side_part(side->colours[dot], 1);

                    things[y * wide + x] = ground ? GROUND : OTHER;
                }
            }
        }
    }
    for (n = 0; n < wide * high; n++) {
        int rock = 0, done = 0;
        bool inside = false;

        if (things[n] == NOTHING) {
            continue;
        }
        thing.n = 0;
        add_int(&thing, n);
        rock += things[n] == OTHER;
        things[n] = NOTHING;
        while (done < thing.n) {
            int at_x = thing.p[done] % wide, at_y = thing.p[done] / wide;

            done++;
            inside |= at_x >= from_x && at_x < end_x;
            for (down = MAX(-NEAR, -at_y); down <= NEAR && at_y + down < high; down++) {
                for (right = MAX(-NEAR, -at_x); right <= NEAR && at_x + right < wide; right++) {
                    int at = (at_y + down) * wide + at_x + right;

                    if (things[at] != NOTHING) {
                        rock += things[at] == OTHER;
                        things[at] = NOTHING;
                        add_int(&thing, at);
                    }
                }
            }
        }
        for (k = 0; rock && rock < WHOLE && !inside && k < thing.n; k++) {
            x = left + thing.p[k] % wide;
            y = top + thing.p[k] / wide;
            side_growth_note(side, x, y,
                             grass[mod(floor_div(y, DOTS), 2)][mod(floor_div(x, DOTS), 2)]->dots[mod(y, DOTS)][mod(x, DOTS)]);
        }
    }
    side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
    side_growth_crowns(side, stamps);
    for (n = 0; n < groves[of].count; n++) {
        int out = groves[of].groves[n][0], middle = groves[of].groves[n][1], trees = 2 + n % 3, tree;

        for (tree = 0; tree < trees; tree++) {
            const SidePic *stamp = &stamps[(n + tree) % SIDE_STAMPS];
            int left_x = (out < 0 ? side->first * DOTS : side->last * DOTS + DOTS) + out - stamp->wide / 2
                + (int)round_py(26 * side_noise_dot(131, n, tree));
            int first_y = middle + (tree * 2 - trees) * 12 + (int)round_py(5 * side_noise_dot(137, n, tree));

            for (y = 0; y < stamp->high; y++) {
                for (x = 0; x < stamp->wide; x++) {
                    if (*side_dot(stamp, x, y)) {
                        side_growth_note(side, left_x + x, first_y + y, *side_dot(stamp, x, y));
                    }
                }
            }
        }
    }
    side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
}
