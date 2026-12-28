/* field_side_growth.c: what the edge of a map cuts off comes to its own end beside it (field_sides.c).
 *
 * The original's maps stop in the middle of a tree or a cliff where its screen stopped, and there is no map tile that ends
 * one just there. So the trees of the mountains go on past the edge, of whole crowns that stand alone somewhere in the
 * mountains, one over the other as leaves are, and a cliff under snow runs out to a point. */
#include <math.h>
#include <stdlib.h>

#include "field_side_growth.h"
#include "field_side_noise.h"
#include "field_side_shapes.h"

enum {
    DOTS = SIDE_DOTS,
    GRASS = 2, LEAVES = 3, ROCK = 6,            /* their palettes in all these places; dry land is of these */
    PAST = 3,                                   /* so many tiles past the edge a thing may be cut as well */
    BARE = 106, NOT_NOTED = 0xFF, MOST_EDGES = 16
};
/* The one crown that is all there: layout, dots, wide, high. */
enum { CROWN = 106, CROWN_X = 176, CROWN_Y = 304, CROWN_WIDE = 64, CROWN_HIGH = 48 };

/* ---- new dots ---- */
typedef struct SideDots { u8 (*tiles)[DOTS][DOTS]; bool *noted; } SideDots;    /* by the side's tiles, and which have any */

static int tile_of(const Side *side, int column, int row)
{
    int x = column - side->left, y = row - side->top + 1;

    return x < 0 || x >= side->wide || y < 0 || y >= side->high ? -1 : y * side->wide + x;
}

void side_growth_note(Side *side, int x, int y, int dot)
{
    int at = tile_of(side, floor_div(x, DOTS), floor_div(y, DOTS));

    if (at < 0) {
        return;
    }
    if (side->dots == NULL) {
        int count = side->wide * side->high;

        side->dots = NEW(SideDots, 1);
        side->dots->tiles = get((size_t)count * sizeof *side->dots->tiles);
        side->dots->noted = NEW(bool, count);
    }
    if (!side->dots->noted[at]) {
        side->dots->noted[at] = true;
        memset(side->dots->tiles[at], NOT_NOTED, sizeof side->dots->tiles[at]);
    }
    side->dots->tiles[at][mod(y, DOTS)][mod(x, DOTS)] = (u8)dot;
}

static int seen_in(const SideLook *const *looks, int x, int y, int *layer)
{
    int quarter = y / 8 * 2 + x / 8, one = looks[0]->dots[y][x], other = looks[1]->dots[y][x];
    bool first = one && (looks[0]->cells[quarter].high || !other || !looks[1]->cells[quarter].high);

    if (layer != NULL) {
        *layer = !first && other;
    }
    return first ? one : other;
}

int side_growth_seen(Side *side, int x, int y, int *layer)
{
    int column = floor_div(x, DOTS), row = floor_div(y, DOTS);
    const SideLook *looks[2] = { side_look(side, 0, column, row), side_look(side, 1, column, row) };

    return seen_in(looks, x - column * DOTS, y - row * DOTS, layer);
}

static int seen(Side *side, int x, int y) { return side_growth_seen(side, x, y, NULL); }

static int nearest(const Side *side, int dot, int palette)
{
    int best = palette * DOTS + 1, n;

    for (n = best + 1; n < palette * DOTS + DOTS; n++) {
        if (side_colours_apart(side->colours[n], side->colours[dot]) < side_colours_apart(side->colours[best],
                                                                                          side->colours[dot])) {
            best = n;
        }
    }
    return best;
}

static bool is_rubble(int place) { return place == 0x0DF; }     /* here the palette of the leaves is the floor's */

/* A quarter of a tile with the new dots. */
static void put_quarter(Side *side, const SideLook *const *looks, SideLook *new, const u8 (*dots)[DOTS], int quarter,
                        int layer, int front, int palette)
{
    int other = 1 - layer, top = quarter / 2 * 8, left = quarter % 2 * 8, x, y;
    int stays = is_rubble(side->place) ? -1 : LEAVES;           /* leaves stand in front already */
    bool any = false, hides = false;

    for (y = top; y < top + 8; y++) {
        for (x = left; x < left + 8; x++) {
            any |= dots[y][x] != NOT_NOTED;
            hides |= looks[layer]->dots[y][x] && looks[layer]->dots[y][x] / DOTS != stays;
        }
    }
    if (!any) {
        return;
    }
    if (front == SIDE_AS_IT_IS || hides) {
        int to = front == SIDE_AS_IT_IS ? layer : other;

        for (y = top; y < top + 8; y++) {
            for (x = left; x < left + 8; x++) {
                new[to].dots[y][x] = (u8)seen_in(looks, x, y, NULL);
                new[1 - to].dots[y][x] = 0;
            }
        }
        if (to == other) {
            side_one_palette(side, new[other].dots, quarter, 16);
        }
    }
    new[other].cells[quarter] = side_own_dots(0);
    new[layer].cells[quarter] = side_own_dots(front == SIDE_AS_IT_IS ? 0 : front);
    for (y = top; y < top + 8; y++) {
        for (x = left; x < left + 8; x++) {
            u8 *dot = &new[layer].dots[y][x];

            if (dots[y][x] != NOT_NOTED && dots[y][x]) {
                *dot = dots[y][x];
            }
            if (palette != SIDE_AS_IT_IS && *dot && *dot / DOTS != palette) {
                *dot = (u8)nearest(side, *dot, palette);
            }
        }
    }
    side_one_palette(side, new[layer].dots, quarter, 16);
}

void side_growth_put(Side *side, int layer, int front, int palette)
{
    int column, row, n;

    for (row = side->top - 1; side->dots != NULL && row <= side->top + side->rows; row++) {
        for (column = side->left; column < side->left + side->wide; column++) {
            int at = tile_of(side, column, row);
            const SideLook *looks[2];
            SideLook *new;

            if (!side->dots->noted[at]) {
                continue;
            }
            side->dots->noted[at] = false;
            if ((side->first <= column && column <= side->last) || row < side->top || row >= side->top + side->rows
                || side_cell(side, column, row) == NULL) {
                continue;
            }
            new = NEW(SideLook, 2);
            for (n = 0; n < 2; n++) {
                looks[n] = side_look(side, n, column, row);
                new[n] = *looks[n];
            }
            for (n = 0; n < 4; n++) {
                put_quarter(side, looks, new, (const u8 (*)[DOTS])side->dots->tiles[at], n, layer, front, palette);
            }
            side_mend_with(side, 0, column, row, &new[0]);
            side_mend_with(side, 1, column, row, &new[1]);
        }
    }
}

/* ---- crowns, edges, runs ---- */

/* Its upper half ends one tile sooner on the right than its lower one. */
void side_growth_crowns(Side *side, SidePic *stamps)
{
    SidePic whole = side_pic(CROWN_WIDE, CROWN_HIGH, 0), end = side_pic(DOTS, CROWN_HIGH, 0);
    int x, y, layer, n;

    for (y = 0; y < CROWN_HIGH; y++) {
        for (x = 0; x < CROWN_WIDE; x++) {
            int from_x = CROWN_X + x, from_y = CROWN_Y + y;

            for (layer = 0; layer < 2; layer++) {
                const SideLook *look = side_look_of(side, layer, (SideSource){ CROWN, from_x / DOTS, from_y / DOTS, 0 });
                u8 dot = look->dots[from_y % DOTS][from_x % DOTS];

                if (dot / DOTS == LEAVES) {
                    *side_dot(&whole, x, y) = dot;
                }
            }
        }
    }
    for (y = 0; y < CROWN_HIGH; y++) {
        for (x = 0; x < DOTS; x++) {
            u8 dot = *side_dot(&whole, 32 + x, y);

            if (y >= DOTS) {
                u8 under = y < 24 && *side_dot(&end, x, y - 8) ? dot : 0;

                dot = *side_dot(&whole, 48 + x, y);
                dot = dot ? dot : under;
            }
            *side_dot(&end, x, y) = dot;
        }
    }
    for (n = 0; n < 2; n++) {
        int kept = (n + 1) * DOTS;

        stamps[n] = side_pic(kept + DOTS, CROWN_HIGH, 0);
        for (y = 0; y < CROWN_HIGH; y++) {
            memcpy(side_dot(&stamps[n], 0, y), side_dot(&whole, 0, y), (size_t)kept);
            memcpy(side_dot(&stamps[n], kept, y), side_dot(&end, 0, y), DOTS);
        }
    }
    stamps[2] = whole;
}

int side_growth_edges(const Side *side, int most, SideEdge *edges)
{
    int past, n = 0;

    for (past = 0; past <= most; past++) {
        edges[n++] = (SideEdge){ true, (side->first - past) * DOTS, -1 };
        edges[n++] = (SideEdge){ false, (side->last + past) * DOTS + DOTS - 1, 1 };
    }
    return n;
}

/* The cells that were laid, in the order of columns: how many. */
static int columns_first(const Side *side, int (**places)[2])
{
    int (*found)[2] = get((size_t)(side->laid + 1) * sizeof *found), column, row, n = 0;

    for (column = side->left; column < side->left + side->wide; column++) {
        for (row = side->top - 1; row <= side->top + side->rows; row++) {
            if (side_cell(side, column, row) != NULL) {
                found[n][0] = column;
                found[n++][1] = row;
            }
        }
    }
    *places = found;
    return n;
}

static int sum_of(const u8 *marks, int from, int end)
{
    int n, sum = 0;

    for (n = from; n < end; n++) {
        sum += marks[n];
    }
    return sum;
}

/* ---- what is done to them ---- */

/* Where layer 2 is added to layer 1, as falling water is, none of it is under dry land that was laid beside. */
static void nothing_shines_through(Side *side)
{
    int (*places)[2], count = columns_first(side, &places), n, x, y;

    for (n = 0; n < count; n++) {
        int column = places[n][0], row = places[n][1];
        const SideLook *above = side_look(side, 0, column, row), *look = side_look(side, 1, column, row);
        SideLook new = *look;

        for (y = 0; y < DOTS; y++) {
            for (x = 0; x < DOTS; x++) {
                int palette = above->dots[y][x] / DOTS;

                if ((palette == GRASS || palette == LEAVES || palette == ROCK) && !look->cells[y / 8 * 2 + x / 8].high) {
                    new.dots[y][x] = 0;
                }
            }
        }
        if (memcmp(new.dots, look->dots, sizeof new.dots) != 0) {
            for (x = 0; x < 4; x++) {
                new.cells[x] = side_own_dots(look->cells[x].high);
            }
            side_mend_with(side, 1, column, row, get_copy(&new, sizeof new));
        }
    }
}

/* Whether a dot is of grass, 1 or 0; -1 if it is neither that nor rock, which have one palette in part. */
static int is_grass(const Side *side, int dot)
{
    int colour = side->colours[dot];

    if (dot / DOTS != GRASS && dot / DOTS != ROCK) {
        return -1;
    }
    return side_part(colour, 2) * 2.4 < side_part(colour, 1);
}

/* Where a face of rock beside the place stops upright at the grass, the grass goes up it in a round, rough line. */
static void worn(Side *side)
{
    enum { NEAR = 7 };
    int top = side->top * DOTS, high = side->rows * DOTS, column, x, y, n, k, rock;
    bool *there = NEW(bool, side->wide);
    u8 *marks = get((size_t)high);
    s8 (*pairs)[2] = get((size_t)high * sizeof *pairs);

    for (column = 0; column < side->wide; column++) {
        for (y = 0; y < side->rows; y++) {
            there[column] |= side_cell(side, side->left + column, side->top + y) != NULL;
        }
    }
    for (column = side->left + 1; column < side->left + side->wide; column++) {
        if (!there[column - side->left] || !there[column - side->left - 1]) {
            continue;
        }
        for (x = column * DOTS; x < column * DOTS + DOTS; x += 8) {
            int grass[NEAR], grasses = 0;

            for (y = 0; y < high; y++) {
                for (k = 0; k < 2; k++) {
                    pairs[y][k] = (s8)is_grass(side, seen(side, x - 1 + k, top + y));
                }
            }
            for (rock = 1; rock >= 0; rock--) {         /* the grass is on the left, or on the right */
                int out = rock ? -1 : 1, count;
                SideRun *runs;

                for (y = 0; y < high; y++) {
                    marks[y] = pairs[y][rock] == 0 && pairs[y][1 - rock] == 1;
                }
                count = side_runs(marks, 1, high, 2, &runs);
                for (n = 0; n < count; n++) {
                    int start = runs[n].from, end = runs[n].end, dark = 0;

                    if (end - start < 14) {
                        continue;
                    }
                    for (y = start; y < end; y++) {
                        dark += side_part(side->colours[seen(side, x - rock, top + y)], 2) == 0;
                    }
                    if (dark * 6 > end - start) {
                        continue;               /* its shadow: upright in the original */
                    }
                    for (y = start; y < end; y++) {
                        double along = fabs((y - start + .5) / (end - start) * 2 - 1);
                        double deep = 1 + 9 * pow_py(along, 3) + 5 * (.5 + side_noise_rough(91, y / 6.0, x, 2, .55));
                        int own[NEAR], owns = 0, far;

                        for (far = 0; far < NEAR; far++) {
                            int dot = seen(side, out > 0 ? x + far : x - 1 - far, top + y);

                            if (is_grass(side, dot) == 1) {
                                own[owns++] = dot;
                            }
                        }
                        if (owns) {
                            memcpy(grass, own, sizeof grass);
                            grasses = owns;
                        }
                        for (far = 0; grasses && far < (int)round_py(deep); far++) {
                            int to = out > 0 ? x - 1 - far : x + far, to_column = floor_div(to, DOTS) - side->left;

                            if (to_column >= 0 && to_column < side->wide && there[to_column]) {
                                side_growth_note(side, to, top + y, grass[far % grasses]);
                            }
                        }
                    }
                }
            }
        }
    }
    side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
}

/* A plain brown that the foot of the cliffs has where the original always covers it: beside the place grass stands there. */
static void bare(Side *side)
{
    static const u8 grasses[10] = { 103, 104, 103, 104, 103, 102, 103, 104, 103, 104 };
    int (*places)[2], count = columns_first(side, &places), n, x, y;

    for (n = 0; n < count; n++) {
        for (y = places[n][1] * DOTS; y < places[n][1] * DOTS + DOTS; y++) {
            for (x = places[n][0] * DOTS; x < places[n][0] * DOTS + DOTS; x++) {
                if (seen(side, x, y) == BARE) {
                    side_growth_note(side, x, y, grasses[(int)((side_noise_dot(113, x, y) + 1) * 4.99)]);
                }
            }
        }
    }
    side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
}

/* Crowns along each stretch of leaves that the edge cuts. */
static void trees(Side *side)
{
    int mixing = side->maps->layouts[side->layout].mixing;
    bool adds = mixing & 1;                     /* what lies in layer 2 is added to layer 1, unless in front */
    bool shaded = mixing & 2;                   /* the shade falls on layer 2 alone */
    int top = side->top * DOTS, high = side->rows * DOTS, edge_count, e, n, y, far, across, down;
    u8 *dots = get((size_t)high), *layers = get((size_t)high), *leaves = get((size_t)high), *beyond = get((size_t)high);
    SidePic stamps[SIDE_STAMPS];
    SideEdge edges[MOST_EDGES];

    side_growth_crowns(side, stamps);
    if (adds) {
        nothing_shines_through(side);
    }
    worn(side);
    edge_count = side_growth_edges(side, PAST, edges);
    for (e = 0; e < edge_count; e++) {
        int edge = edges[e].edge, out = edges[e].out, on_left = edges[e].on_left, count;
        SideRun *runs;

        for (y = 0; y < high; y++) {
            int layer;

            dots[y] = (u8)side_growth_seen(side, edge, top + y, &layer);
            layers[y] = (u8)layer;
            leaves[y] = dots[y] / DOTS == LEAVES;
            beyond[y] = seen(side, edge + out, top + y) / DOTS == LEAVES;
        }
        count = side_runs(leaves, 1, high, 7, &runs);
        for (n = 0; n < count; n++) {
            int start = runs[n].from, end = runs[n].end, of[2] = { 0, 0 }, marks[2] = { 0, 0 }, layer, at = start - 4, number = 0;

            if (end - start < 7 || sum_of(beyond, start, end) > .8 * (end - start)) {
                continue;
            }
            for (y = start; y < end; y++) {
                of[layers[y]] += leaves[y];
            }
            layer = adds ? 1 : shaded ? 0 : of[1] > of[0];
            for (y = top + start; y < top + end; y++) {
                const SideLook *look = side_look(side, layer, floor_div(edge, DOTS), floor_div(y, DOTS));

                marks[look->cells[mod(y, DOTS) / 8 * 2 + mod(edge, DOTS) / 8].high != 0]++;
            }
            /* A few dots go on as leaves do, so that no crown stands apart from the edge. */
            for (y = start; y < end; y++) {
                int deep = 3 + (int)round_py(3 * side_noise_rough(31 + on_left, y / 5.0, 0, 2, .55));

                for (far = 1; far < MAX(2, deep) + 1 && leaves[y]; far++) {
                    int dot = seen(side, edge - out * (far + 7), top + y);

                    side_growth_note(side, edge + out * far, top + y, dot / DOTS == LEAVES ? dot : dots[y]);
                }
            }
            while (at < end - 8) {
                /* (never the widest where there are few leaves) */
                const SidePic *stamp = &stamps[end - start > 40 ? (number * 2 + start) % 3 : (number + start) % 2];
                int from = end - start > stamp->high - 10 ? MIN(at, end + 7 - stamp->high)
                    : floor_div(start + end - stamp->high, 2);
                int over = (int)round_py(stamp->wide * .5 + (4 + stamp->wide * .2)
                                         * side_noise_rough(47 + on_left, (top + at) / 23.0, number, 2, .55));

                for (down = 0; down < stamp->high; down++) {
                    for (across = 0; across < stamp->wide; across++) {
                        int dot = *side_dot(stamp, across, down);

                        if (dot) {
                            side_growth_note(side, out > 0 ? edge - over + across : edge + over - stamp->wide + 1 + across,
                                             top + from + down, dot);
                        }
                    }
                }
                at += 11 + (int)round_py(4 * side_noise_dot(53 + on_left, number, start));
                number++;
            }
            side_growth_put(side, layer, layer ? 1 : marks[1] > marks[0], SIDE_AS_IT_IS);
        }
    }
}

static bool is_rock(int dot)
{
    int of = dot - ROCK * DOTS;

    return (of >= 1 && of <= 5) || of == 9 || of == 10 || of == 14 || of == 15;
}

static u8 *rocks(Side *side, int x)
{
    u8 *marks = get((size_t)(side->rows * DOTS));
    int y;

    for (y = 0; y < side->rows * DOTS; y++) {
        marks[y] = is_rock(seen(side, x, side->top * DOTS + y));
    }
    return marks;
}

/* A face of rock that is cut goes on as it leaned and gets lower till it ends. */
static void cliffs(Side *side)
{
    int top = side->top * DOTS, all = side->rows * DOTS, e, n, k, y, far;
    SideEdge edges[2];

    side_growth_edges(side, 0, edges);
    for (e = 0; e < 2; e++) {
        int edge = edges[e].edge, out = edges[e].out, count, before_count;
        SideRun *runs, *before;
        const u8 *beyond;

        count = side_runs(rocks(side, edge), 1, all, 3, &runs);
        before_count = side_runs(rocks(side, edge - out * 9), 1, all, 3, &before);
        beyond = rocks(side, edge + out);
        for (n = 0; n < count; n++) {
            int start = runs[n].from, end = runs[n].end, high = end - start, was = start, far_most;
            const SideRun *near = NULL;
            double lean;

            if (high < 12 || sum_of(beyond, start, end) > .75 * high) {
                continue;
            }
            for (k = 0; k < before_count; k++) {
                const SideRun *run = &before[k];

                if (run->from < end + 5 && run->end > start - 5
                    && (near == NULL || abs(run->from + run->end - start - end) < abs(near->from + near->end - start - end))) {
                    near = run;
                    was = run->from;
                }
            }
            lean = MAX(.35, MIN(1.4, (start - was) / 9.0));
            far_most = (int)round_py(MAX(9, MIN(30, high * .5)));
            for (far = 1; far <= far_most; far++) {
                /* The fringe of the snow above hangs down in tips; below, the rock goes back to where it was cut. */
                double up = start + lean * far + (3 * fabs(side_noise_rough(73, far / 2.3, start, 2, .55))
                                                  + (far * 5 + start) % 4);
                double down = end - .012 * far * far * high / 16 - 2 * side_noise_rough(79, far / 5.0, start, 2, .55);

                for (y = MAX(0, (int)round_py(up)); y < MIN(all, (int)round_py(down)); y++) {
                    int back = far - 1 - (far - 1) % DOTS + DOTS;       /* the rock's own dots, a tile or two further in */
                    int x = edge + out * (far - back), dot = seen(side, x, top + y);
                    int row = y, inward = y < (start + end) / 2.0 ? 1 : -1;

                    while (!is_rock(dot) && start - 40 < row && row < end + 40) {
                        row += inward;
                        dot = seen(side, x, top + row + far * 3 % 5 * inward);
                    }
                    side_growth_note(side, edge + out * far, top + y, is_rock(dot) ? dot : ROCK * DOTS + 5);
                }
            }
            side_growth_put(side, 0, SIDE_AS_IT_IS, ROCK);
        }
    }
}

/* ---- the banks of streams ---- */

typedef struct Quarter { int column, row; u8 dots[8][8]; } Quarter;     /* 8 by 8 dots of layer 2, by its own column and row */

static Quarter quarter_of(Side *side, int column, int row)
{
    const SideLook *look = side_look(side, 1, floor_div(column, 2), floor_div(row, 2));
    Quarter q = { column, row, { { 0 } } };
    int y;

    for (y = 0; y < 8; y++) {
        memcpy(q.dots[y], &look->dots[mod(row, 2) * 8 + y][mod(column, 2) * 8], 8);
    }
    return q;
}

static int light_of(const Side *side, int dot)
{
    return side_part(side->colours[dot], 0) + side_part(side->colours[dot], 1) + side_part(side->colours[dot], 2);
}

static bool is_bank_grass(const Side *side, int dot)
{
    int red = side_part(side->colours[dot], 0), green = side_part(side->colours[dot], 1), blue = side_part(side->colours[dot], 2);

    return green >= red * .9 && blue * 2.4 < green && red + green > 14;
}

static bool has_corners(int number)             /* the tiles with such corners */
{
    return number == 259 || number == 275 || number == 290 || number == 291 || number == 306;
}

/* The grass on a stream's bank, which the original has with black corners: its dots alone are laid in layer 1 and the bed
 * of the stream goes on under them. */
static void banks(Side *side)
{
    enum { NEAR = 4 };
    int (*places)[2], count = columns_first(side, &places), n, k, x, y, layer;
    struct { Quarter *p; int n, room; } found = { 0 }, beds = { 0 };
    SideLook *(*new)[2] = get((size_t)(side->wide * side->high) * sizeof *new);

    for (n = 0; n < count; n++) {
        bool corners = has_corners(side_number(side, 1, side_source(side, places[n][0], places[n][1])));

        for (k = 0; k < 4; k++) {
            Quarter q = quarter_of(side, places[n][0] * 2 + k % 2, places[n][1] * 2 + k / 2);
            int black = 0, brightest = 0, palette = q.dots[0][0] / DOTS;
            bool grass = false, empty = false, one = true;

            for (y = 0; y < 8; y++) {
                for (x = 0; x < 8; x++) {
                    int dot = q.dots[y][x], light = light_of(side, dot);

                    black += light < 8;
                    brightest = MAX(brightest, light);
                    grass |= is_bank_grass(side, dot);
                    empty |= dot == 0;
                    one &= dot / DOTS == palette;
                }
            }
            if (corners && black && grass) {
                *ADD(&found) = q;
            } else if (!empty && black < 20 && one && brightest < 50 && !grass) {
                *ADD(&beds) = q;
            }
        }
    }
    for (n = 0; n < found.n; n++) {
        const Quarter *q = &found.p[n], *near[NEAR + 1], *bed;
        int nears = 0, column = floor_div(q->column, 2), row = floor_div(q->row, 2), at = tile_of(side, column, row);
        int left = mod(q->column, 2) * 8, top = mod(q->row, 2) * 8;

        for (k = 0; k < beds.n; k++) {
            int right = beds.p[k].column - q->column, down = beds.p[k].row - q->row, far = right * right + 2 * down * down;
            int to = nears;

            while (to > 0) {
                int own_right = near[to - 1]->column - q->column, own_down = near[to - 1]->row - q->row;

                if (own_right * own_right + 2 * own_down * own_down <= far) {
                    break;
                }
                near[to] = near[to - 1];
                to--;
            }
            if (to < NEAR) {
                near[to] = &beds.p[k];
                nears = MIN(nears + 1, NEAR);
            }
        }
        if (!nears || abs(near[0]->column - q->column) + abs(near[0]->row - q->row) > 6) {
            continue;
        }
        bed = near[mod(q->column * 7 + q->row * 5, nears)];
        for (layer = 0; layer < 2; layer++) {
            if (new[at][layer] == NULL) {
                new[at][layer] = get_copy(side_look(side, layer, column, row), sizeof(SideLook));
            }
        }
        for (y = 0; y < 8; y++) {
            for (x = 0; x < 8; x++) {
                u8 *dot = &new[at][0]->dots[top + y][left + x];

                if (is_bank_grass(side, q->dots[y][x]) && !*dot) {
                    *dot = q->dots[y][x];
                }
                new[at][1]->dots[top + y][left + x] = bed->dots[y][x];
            }
        }
        for (layer = 0; layer < 2; layer++) {
            side_one_palette(side, new[at][layer]->dots, top / 8 * 2 + left / 8, 16);
        }
    }
    for (n = 0; n < count; n++) {
        int at = tile_of(side, places[n][0], places[n][1]);

        for (layer = 0; layer < 2 && new[at][0] != NULL; layer++) {
            for (k = 0; k < 4; k++) {
                new[at][layer]->cells[k] = side_own_dots(new[at][layer]->cells[k].high);
            }
            side_mend_with(side, layer, places[n][0], places[n][1], new[at][layer]);
        }
    }
}

/* ---- ragged ends ---- */

/* How many tiles past the edge that is looked for, and whether the hue tells the two sides apart. */
static const struct { int place, past; bool by_hue; } ragged_places[] = {
    { 0x090, 0, false }, { 0x093, 0, false }, { 0x0DF, 3, true }
};
/* A row with a thing of its own at the edge, a chest, that is not gone on with. */
static bool is_alone(int place, int row) { return place == 0x093 && row == 9; }

/* Where the colours jump at the edge, or a tile or more past it, as they do nowhere near it, what is inside goes on past it
 * to a round, rough end. */
static void ragged(Side *side)
{
    enum { ROW = 12 };
    int top = side->top * DOTS, high = side->rows * DOTS, of = 0, e, y, n, k, part,
        edge_count, far;
    int (*means)[2][3] = get((size_t)high * sizeof *means);
    double *jump = NEW(double, high), *near = NEW(double, high);
    u8 *marks = get((size_t)high);
    SideEdge edges[MOST_EDGES];

    while (ragged_places[of].place != side->place) {
        of++;
    }
    edge_count = side_growth_edges(side, ragged_places[of].past, edges);
    if (side->place == 0x0DF) {                 /* rock that begins upright further out, and goes on to the left */
        edges[edge_count++] = (SideEdge){ true, 52 * DOTS, -1 };
    }
    for (e = 0; e < edge_count; e++) {
        int edge = edges[e].edge, out = edges[e].out, on_left = edges[e].on_left, count;
        SideRun *runs;

        for (y = 0; y < high; y++) {
            int row[ROW][3], apart[ROW - 2] = { 0 };

            memset(means[y], 0, sizeof means[y]);
            for (n = 0; n < ROW; n++) {
                int dot = seen(side, edge + out * (n - 5), top + y);

                for (part = 0; part < 3; part++) {
                    row[n][part] = dot ? side_part(side->colours[dot], part) : 0;
                    means[y][n / 6][part] += row[n][part];
                    if (n >= 2) {
                        apart[n - 2] += abs(row[n - 2][part] - row[n][part]);
                    }
                }
            }
            jump[y] = (apart[4] + apart[5]) / 2.0;      /* over the edge */
            near[y] = (apart[0] + apart[1] + apart[2] + apart[7] + apart[8] + apart[9]) / 6.0;
        }
        for (y = 0; y < high; y++) {
            int from = MAX(0, y - 3), end = MIN(high, y + 4), sums[2][3] = { { 0 } }, unlike = 0;
            double other, jumps, usual;

            marks[y] = 0;
            if (is_alone(side->place, (top + y) / DOTS)) {
                continue;
            }
            for (part = 0; part < 3; part++) {
                for (n = from; n < end; n++) {
                    sums[0][part] += means[n][0][part];
                    sums[1][part] += means[n][1][part];
                }
                unlike += abs(sums[0][part] - sums[1][part]);
            }
            other = (double)unlike / (end - from) / 6;  /* how unlike the two sides are */
            jumps = sum_py(jump + from, end - from);
            usual = sum_py(near + from, end - from);
            if (ragged_places[of].by_hue) {     /* bluish rubble on a brown floor, both dark */
                double hue[2];

                for (k = 0; k < 2; k++) {
                    hue[k] = (double)(sums[k][0] - sums[k][2]) / (sums[k][0] + sums[k][1] + sums[k][2] + 1);
                }
                marks[y] = fabs(hue[0] - hue[1]) > .15;
            } else {
                marks[y] = jumps > 1.5 * usual + 4 * (end - from) || (other > 11 && jumps > .9 * usual);
            }
        }
        count = side_runs(marks, 1, high, 5, &runs);
        for (n = 0; n < count; n++) {
            int start = runs[n].from, tall = runs[n].end - start;
            double most = MIN(13, 4 + tall * .3);

            for (y = start; tall >= 9 && y < runs[n].end; y++) {
                double along = (y - start + .5) / tall * 2 - 1;
                double deep = most * pow_py(1 - along * along, .5) + 5 * side_noise_rough(97 + on_left, y / 5.0, start, 3, .55);

                for (far = 1; far <= (int)round_py(deep); far++) {
                    int dot = seen(side, edge - out * mod(-far, 14), top + y);

                    if (dot) {
                        side_growth_note(side, edge + out * far, top + y, dot);
                    }
                }
            }
        }
        side_growth_put(side, 1, 1, SIDE_AS_IT_IS);
    }
}

/* The shade of the trees is layer 3: a lit spot in it, or a dark one, that the edge cuts comes to a round end. */
static void shade(Side *side)
{
    int top = side->top * DOTS, all = side->rows * DOTS, e, n, y, k, far, column, row;
    u8 *inner = get((size_t)all), *marks = get((size_t)all);
    SideLook **rows = NEW(SideLook *, side->wide * side->high);
    SideEdge edges[2];

    side_growth_edges(side, 0, edges);
    for (e = 0; e < 2; e++) {
        int edge = edges[e].edge, out = edges[e].out, on_left = edges[e].on_left, count;
        SideRun *runs;

        for (y = 0; y < all; y++) {
            int beyond = edge + out;

            row = floor_div(top + y, DOTS);
            inner[y] = side_look(side, 2, floor_div(edge, DOTS), row)->dots[mod(top + y, DOTS)][mod(edge, DOTS)];
            marks[y] = inner[y] % 4 != side_look(side, 2, floor_div(beyond, DOTS),
                                                 row)->dots[mod(top + y, DOTS)][mod(beyond, DOTS)] % 4;
        }
        count = side_runs(marks, 1, all, 2, &runs);
        for (n = 0; n < count; n++) {
            int start = runs[n].from, high = runs[n].end - start;
            double most = MIN(44, 5 + high * .45);

            for (y = start; high >= 4 && y < runs[n].end; y++) {
                double along = (y - start + .5) / high * 2 - 1;
                double rough = side_noise_rough(103 + on_left, y / 13.0, start, 2, .55);
                double deep = most * pow_py(1 - along * along, .5) * (.8 + .5 * rough);
                int end = (int)round_py(deep + 2 * side_noise_rough(107, y / 2.0, start, 1, .55));

                for (far = 1; far <= end; far++) {
                    int x = edge + out * far, at;

                    column = floor_div(x, DOTS);
                    row = floor_div(top + y, DOTS);
                    at = tile_of(side, column, row);
                    if (at < 0) {
                        fail("the shade beside %03X goes on too far", (unsigned)side->place);
                    }
                    if (rows[at] == NULL) {
                        rows[at] = get_copy(side_look(side, 2, column, row), sizeof(SideLook));
                    }
                    rows[at]->dots[mod(top + y, DOTS)][mod(x, DOTS)] = inner[y];
                }
            }
        }
    }
    for (row = side->top; row < side->top + side->rows; row++) {
        for (column = side->left; column < side->left + side->wide; column++) {
            SideLook *look = rows[tile_of(side, column, row)];

            for (k = 0; look != NULL && k < 4; k++) {
                look->cells[k] = side_own_dots(look->cells[k].high);
            }
            if (look != NULL) {
                side_mend_with(side, 2, column, row, look);
            }
        }
    }
}

/* Places, a layer that the sides have to have, and what is done to them. */
static const struct { s16 places[8]; int count, layer; void (*grow)(Side *side); } grown[] = {
    { { 0x070, 0x092, 0x0A3, 0x150, 0x160, 0x161, 0x1B3 }, 7, 0, banks },
    { { 0x125, 0x126 }, 2, 0, bare },
    { { 0x070, 0x08E, 0x08F, 0x090, 0x092, 0x093, 0x125, 0x126 }, 8, 0, trees },
    { { 0x0F4, 0x104 }, 2, 0, cliffs },
    { { 0x090, 0x093, 0x0DF }, 3, 0, ragged },
    { { 0x093, 0x125, 0x126 }, 3, 2, shade }
};

void side_growth(Side *side)
{
    int n, k;

    for (n = 0; n < COUNT(grown); n++) {
        for (k = 0; k < grown[n].count; k++) {
            if (grown[n].places[k] == side->place && side_has(side, grown[n].layer)) {
                grown[n].grow(side);
            }
        }
    }
}
