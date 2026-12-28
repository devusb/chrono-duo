/* field_side_valley.c: how the valley of the North Cape goes on: night clouds, a far ridge and the crags before it.
 *
 * The original has 256 dots of it, and its left half is its right one turned round. So each side is laid of the wall that
 * is there already, never of the other one, and of pieces that are not wider than a few crags. Each is taken from a wall
 * whose columns have moved up and down like a rope, so that neither its crest nor its slabs are the same twice. */
#include "field_side_drawn.h"
#include "field_side_noise.h"
#include "field_side_quilt.h"
#include "field_side_shapes.h"

enum { CLOUDS_TO = 74, RIDGE_TO = 128, CRAGS_FROM = 104 };      /* the rows above which the first two are; crags may be so high */
enum { WALLS = 30, CHANCES = 4, CLOUD_WALLS = 8 };
typedef struct Wall { int high, wide, moves; double foot; int piece_wide, piece_high, cut; } Wall;
static const Wall ridge = { RIDGE_TO - CLOUDS_TO, 78, 9, .3, 48, 54, 26 };
static const Wall crags = { 152, 80, 24, .7, 50, 152, 28 };

/* The rows with each column higher or lower than the one beside it by a little; the last row by `foot` of that. `above`:
 * what is there where a column has nothing; -1: its own end. */
static SidePic moved_wall(const SidePic *rows, int shape, int moves, double foot, int above)
{
    SidePic walls = side_pic(rows->wide, rows->high, MAX(above, 0));
    int high = rows->high, x, y;

    for (x = 0; x < rows->wide; x++) {
        double down = moves * 1.6 * side_noise_rough(shape, x / 44.0 + shape * 3.1, 0, 2, .55);

        for (y = 0; y < high; y++) {
            int source = (int)round_py(y - down * (1 - (1 - foot) * y / high));

            if ((source >= 0 && source < high) || above < 0) {
                *side_dot(&walls, x, y) = *side_dot(rows, x, MAX(0, MIN(high - 1, source)));
            }
        }
    }
    return walls;
}

void side_valley_ragged(int shape, int count, int wide, int lines, int *cuts)
{
    enum { UNEVEN = 9 };
    int y;

    for (y = 0; y < lines; y++) {
        int at = (int)round_py(MAX(UNEVEN, MIN(wide - UNEVEN, cuts[y]))
                               + 1.8 * UNEVEN * side_noise_rough(shape, y / 9.0, count * 1.7, SIDE_ROUGH));

        cuts[y] = MAX(0, MIN(wide, at));
    }
}

/* `out` has the wall's rows. */
static void lay_wall(const SidePic *picture, bool on_left, const SideApart *apart, int top, int shape, const Wall *how,
                     SidePic *out)
{
    int first = on_left ? 0 : picture->wide - how->wide, wide = out->wide, y, n;
    SidePic rows = side_pic(how->wide, how->high, 0), around = side_pic(wide, how->high, 0);
    SideQuiltFrom sources[WALLS];
    double best = 0;

    for (y = 0; y < how->high; y++) {
        memcpy(side_dot(&rows, 0, y), side_dot(picture, first, top + y), (size_t)how->wide);
        /* Beyond the edge the wall itself goes on a few dots as it came, and what is laid cuts into that. */
        for (n = 0; n < how->cut; n++) {
            if (on_left) {
                *side_dot(&around, wide - how->cut + n, y) = *side_dot(&rows, how->cut - n, y);
            } else {
                *side_dot(&around, n, y) = *side_dot(&rows, how->wide - 2 - n, y);
            }
        }
    }
    for (n = 0; n < WALLS; n++) {
        sources[n] = (SideQuiltFrom){ moved_wall(&rows, shape + n, how->moves, how->foot, -1), 0, how->wide, 0 };
    }
    for (n = 1; n <= CHANCES; n++) {
        SideQuilt quilt = {
            .picture = &around, .apart = apart, .piece_wide = how->piece_wide, .piece_high = how->piece_high,
            .least_cut = how->cut,
            .moved = 0, .tries = 260, .again = 2600, .chance = n, .sources = sources, .source_count = WALLS, .ragged = true,
            .ragged_shape = shape + n
        };
        SidePic laid;

        side_quilt_start(&quilt);
        laid = side_quilt_lay(&quilt, 0, wide, !on_left, on_left);
        if (n == 1 || quilt.cost < best) {
            best = quilt.cost;
            memcpy(out->dots, laid.dots, (size_t)(wide * how->high));
        }
    }
}

/* Clouds that are cut off at the edge come to an end there; others are beyond them. */
static void lay_clouds(const SidePic *picture, bool on_left, const SideApart *apart, SidePic *out)
{
    SidePic rows = { picture->wide, CLOUDS_TO, picture->dots }, things = side_pic(rows.wide, CLOUDS_TO, 0), laid;
    SidePic ends = side_pic(out->wide, CLOUDS_TO, 0);
    int counts[256] = { 0 }, sky = -1, edge = on_left ? 0 : rows.wide - 1, wide = out->wide, n, x, y;
    SideQuiltFrom sources[CLOUD_WALLS];
    SideQuilt quilt = {
        .picture = &rows, .apart = apart, .piece_wide = 58, .piece_high = 40, .least_cut = 16, .moved = 14, .tries = 200,
        .again = 9000, .chance = 5 + on_left, .sources = sources, .source_count = CLOUD_WALLS, .soft = true
    };

    for (n = 0; n < rows.wide * CLOUDS_TO; n++) {
        counts[rows.dots[n]]++;
    }
    for (n = 0; n < rows.wide * CLOUDS_TO; n++) {       /* the first of those that there are most of */
        sky = sky < 0 || counts[rows.dots[n]] > counts[sky] ? rows.dots[n] : sky;
    }
    for (n = 0; n < CLOUD_WALLS; n++) {
        sources[n] = (SideQuiltFrom){ moved_wall(&rows, 70 + n, 16, 1, sky), 14, 242, 0 };
    }
    side_quilt_start(&quilt);
    laid = side_quilt_lay(&quilt, 0, wide, false, false);
    for (n = 0; n < rows.wide * CLOUDS_TO; n++) {
        things.dots[n] = rows.dots[n] == sky ? 0 : rows.dots[n];
    }
    side_shapes_tips(&things, on_left, 0, 2.2, 8, &ends);
    for (y = 0; y < CLOUDS_TO; y++) {
        for (x = 0; x < wide; x++) {
            int far = on_left ? wide - x : x + 1, dot = *side_dot(&laid, x, y);
            double much = (far - 30 - 22 * side_noise_rough(9, y / 11.0, on_left, 3, .55)) / 26;

            if (much < .5 + .7 * side_noise_rough(4, x / 5.0, y / 5.0, 3, .55)) {
                dot = sky;
            }
            if (*side_dot(&ends, x, y)) {
                int inner = (far * 5 + y * 3) % 11;

                dot = *side_dot(&rows, on_left ? edge + inner : edge - inner, y);
            }
            *side_dot(out, x, y) = (u8)dot;
        }
    }
}

void side_valley(const SidePic *picture, bool on_left, const SideApart *apart, SidePic *out)
{
    int wide = out->wide, dark = *side_dot(picture, picture->wide / 2, RIDGE_TO - 4), n;
    SidePic behind = { wide, CLOUDS_TO, out->dots }, far = { wide, ridge.high, side_dot(out, 0, CLOUDS_TO) };
    SidePic alone = side_pic(picture->wide, picture->high, 0), near = side_pic(wide, crags.high, 0);

    if (picture->high < CRAGS_FROM + crags.high || out->high != CRAGS_FROM + crags.high) {
        fail("the valley has not its rows");
    }
    lay_wall(picture, on_left, apart, CLOUDS_TO, 20 + 40 * on_left, &ridge, &far);
    memcpy(alone.dots, picture->dots, (size_t)(picture->wide * picture->high));
    memset(alone.dots, dark, (size_t)(picture->wide * RIDGE_TO));
    lay_wall(&alone, on_left, apart, CRAGS_FROM, 120 + 40 * on_left, &crags, &near);
    lay_clouds(picture, on_left, apart, &behind);
    for (n = 0; n < wide * crags.high; n++) {
        if (n >= wide * (RIDGE_TO - CRAGS_FROM) || near.dots[n] != dark) {
            out->dots[CRAGS_FROM * wide + n] = near.dots[n];
        }
    }
}
