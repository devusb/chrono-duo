/* field_side_bridge.c: the sky over Zenan Bridge and its capes, beside the sun: the one light band of the evening goes on,
 * without a second sun. The band's upper and its lower edge and the thin clouds below it are laid each for itself, of runs
 * of the sky that the bridge's picture has between its two suns. */
#include "field_side_bridge.h"

enum {
    DOTS = SIDE_DOTS,
    SKY = 64,                                   /* rows of dots */
    LIGHT = 97, DARK = 110,                     /* the middle of the band, the sky below it; between them all its shades */
    MIDDLE = 28,                                /* the row that parts the band's two edges */
    CLOUD_TOP = 51, CLOUD_ROWS = 13,
    SEA_TOP = 4, SEA_ROWS = 3                   /* rows of map tiles */
};

typedef struct Run { s16 from_x, many, down; } Run;     /* the column of dots it is taken from, how many, how far down */
enum { DASH, LONG, BANK, LEFT, RIGHT };
typedef struct Cloud { s16 name, at, top; } Cloud;      /* column of dots and row */
typedef struct Sky { const Run *above, *below; const Cloud *clouds; int above_count, below_count, cloud_count; } Sky;

/* Of the clouds: columns, and how many dots of either end fade. */
static const struct { int from_x, end_x, fades_in, fades_out; } clouds[] = {
    [DASH] = { 320, 368, 0, 0 }, [LONG] = { 160, 208, 0, 0 }, [BANK] = { 43, 160, 0, 0 }, [LEFT] = { 43, 92, 0, 16 },
    [RIGHT] = { 74, 160, 14, 0 }
};

/* the bridge: 64 columns of map that go round, whose right half has the second sun */
static const Run bridge_above[] = {
    { 307, 21, 0 }, { 422, 17, 0 }, { 535, 44, 0 }, { 256, 31, 0 }, { 383, 33, 0 }, { 344, 24, -1 }, { 496, 24, -1 },
    { 449, 35, -2 }, { 300, 33, -2 }, { 415, 23, -3 }, { 533, 14, -3 }, { 551, 28, -3 }, { 256, 18, -3 }, { 367, 18, -3 },
    { 385, 21, -3 }, { 454, 25, -3 }, { 351, 21, -3 }, { 275, 30, -3 }, { 479, 36, -3 }, { 307, 40, -3 }, { 418, 20, -1 },
    { 438, 20, -1 }
};
static const Run bridge_below[] = {
    { 563, 36, 0 }, { 491, 27, 0 }, { 333, 13, 0 }, { 9, 36, 0 }, { 48, 17, 0 }, { 440, 35, 0 }, { 537, 13, 0 },
    { 394, 36, 0 }, { 542, 15, 0 }, { 557, 26, 0 }, { 343, 14, 0 }, { 13, 33, 0 }, { 46, 32, 0 }, { 80, 14, 0 },
    { 488, 23, 0 }, { 404, 22, 0 }, { 428, 31, 0 }, { 459, 25, 0 }, { 348, 26, 0 }, { 573, 14, 0 }, { 536, 25, 0 },
    { 54, 43, 0 }, { 492, 20, 0 }
};
static const Cloud bridge_clouds[] = {
    { BANK, -5, 51 }, { DASH, 150, 49 }, { LEFT, 226, 51 }, { LONG, 296, 47 }, { RIGHT, 362, 51 }, { DASH, 455, 50 },
    { DASH, 560, 51 }
};
/* the capes: 16 columns of map, 18 more on either side */
static const Run cape_left_above[] = {
    { 315, 14, 0 }, { 329, 34, 0 }, { 279, 26, 0 }, { 498, 36, 0 }, { 413, 43, 0 }, { 537, 39, 0 }, { 64, 96, 0 }
};
static const Run cape_left_below[] = {
    { 417, 38, 0 }, { 567, 33, 0 }, { 75, 19, 0 }, { 503, 19, 0 }, { 41, 19, 0 }, { 60, 19, 0 }, { 15, 12, 0 },
    { 538, 20, 0 }, { 382, 13, 0 }, { 64, 96, 0 }
};
static const Cloud cape_left_clouds[] = {
    { LONG, 12, 49 }, { LEFT, 84, 51 }, { BANK, 171, 51 }
};
static const Run cape_right_above[] = {
    { 243, 45, 0 }, { 288, 38, 0 }, { 326, 38, 0 }, { 553, 27, 0 }, { 436, 21, -1 }, { 409, 28, -1 }, { 461, 44, -1 },
    { 376, 30, -1 }, { 541, 17, -1 }
};
static const Run cape_right_below[] = {
    { 351, 41, 0 }, { 443, 21, 0 }, { 64, 26, 0 }, { 10, 19, 0 }, { 469, 44, 0 }, { 542, 27, 0 }, { 42, 15, 0 },
    { 570, 30, 0 }, { 25, 12, 0 }, { 334, 32, 0 }, { 67, 21, 0 }
};
static const Cloud cape_right_clouds[] = {
    { BANK, -37, 51 }, { DASH, 113, 48 }, { RIGHT, 186, 50 }
};
static const Run dusk_left_above[] = {
    { 410, 23, 0 }, { 433, 35, 0 }, { 575, 12, 0 }, { 523, 21, -1 }, { 480, 20, -1 }, { 560, 12, -1 }, { 344, 28, -1 },
    { 276, 18, -1 }, { 389, 45, -1 }, { 322, 15, -1 }, { 433, 27, -1 }, { 64, 32, 0 }
};
static const Run dusk_left_below[] = {
    { 417, 38, 0 }, { 567, 33, 0 }, { 75, 19, 0 }, { 503, 19, 0 }, { 41, 19, 0 }, { 60, 19, 0 }, { 15, 12, 0 },
    { 538, 20, 0 }, { 296, 26, 0 }, { 323, 51, 0 }, { 64, 32, 0 }
};
static const Cloud dusk_left_clouds[] = {
    { LONG, -9, 52 }, { BANK, 235, 51 }, { DASH, 58, 83 }, { RIGHT, 118, 66 }, { DASH, 226, 96 }, { LEFT, 5, 100 }
};
static const Run dusk_right_above[] = {
    { 352, 44, 0 }, { 507, 39, 0 }, { 300, 12, 0 }, { 443, 21, 0 }, { 411, 14, -1 }, { 425, 12, -1 }, { 469, 37, -1 },
    { 283, 20, -1 }, { 371, 24, -1 }, { 506, 23, -1 }, { 530, 42, -1 }
};
static const Run dusk_right_below[] = {
    { 351, 41, 0 }, { 443, 21, 0 }, { 64, 26, 0 }, { 10, 19, 0 }, { 469, 44, 0 }, { 542, 27, 0 }, { 42, 15, 0 },
    { 570, 30, 0 }, { 25, 12, 0 }, { 334, 32, 0 }, { 67, 21, 0 }
};
static const Cloud dusk_right_clouds[] = {
    { DASH, -32, 51 }, { LONG, 30, 71 }, { LEFT, 96, 99 }, { BANK, 121, 55 }, { DASH, 214, 84 }, { LONG, 262, 63 }
};

#define SKY_OF(name) { name##_above, name##_below, name##_clouds, COUNT(name##_above), COUNT(name##_below), COUNT(name##_clouds) }
static const Sky bridge_sky = SKY_OF(bridge);
static const Sky capes[2][2] = { { SKY_OF(cape_left), SKY_OF(cape_right) }, { SKY_OF(dusk_left), SKY_OF(dusk_right) } };

static void edge(const SidePic *sky, const Run *runs, int count, bool upper, SidePic *out)
{
    int at_x = 0, n, x, y;

    for (n = 0; n < count; n++) {
        for (x = runs[n].from_x; x < runs[n].from_x + runs[n].many; x++, at_x++) {
            if (at_x == out->wide) {
                fail("the runs of a sky are too long");
            }
            for (y = upper ? 0 : MIDDLE; y < (upper ? MIDDLE : SKY); y++) {
                int at = y - runs[n].down;
                u8 *dot = side_dot(out, at_x, y);

                if (upper) {
                    *dot = at < MIDDLE ? *side_dot(sky, x, MAX(at, 0)) : LIGHT;
                } else {
                    *dot = at < CLOUD_TOP - 1 ? *side_dot(sky, x, at) : DARK;
                }
            }
        }
    }
    if (at_x != out->wide) {
        fail("the runs of a sky are too short");
    }
}

/* The sky, with nothing but dark below its rows. */
static void beside(const SidePic *sky, const Sky *of, SidePic *out)
{
    int n, x, y;

    edge(sky, of->above, of->above_count, true, out);
    edge(sky, of->below, of->below_count, false, out);
    if (out->high > SKY) {
        memset(side_dot(out, 0, SKY), DARK, (size_t)((out->high - SKY) * out->wide));
    }
    for (n = 0; n < of->cloud_count; n++) {
        const Cloud *cloud = &of->clouds[n];
        int from_x = clouds[cloud->name].from_x, end_x = clouds[cloud->name].end_x;

        for (y = 0; y < CLOUD_ROWS; y++) {
            for (x = from_x; x < end_x; x++) {
                double in = (double)(x - from_x + 1) / (clouds[cloud->name].fades_in + 1);
                double to_end = (double)(end_x - x) / (clouds[cloud->name].fades_out + 1), bright = MIN(1, MIN(in, to_end));
                int dot = DARK - (int)round_py((DARK - *side_dot(sky, x, CLOUD_TOP + y)) * bright), to = cloud->at + x - from_x;

                if (dot != DARK && to >= 0 && to < out->wide && cloud->top + y < out->high) {
                    *side_dot(out, to, cloud->top + y) = (u8)dot;
                }
            }
        }
    }
}

/* Where another light lies on the sea. */
static bool shines(int column)
{
    return (column >= 29 && column < 35) || (column >= 44 && column < 54);
}

void side_bridge(const SidePic *sky, SidePic *left, SidePic *right)
{
    int from_x = SIDE_BRIDGE_KEPT * DOTS, wide = sky->wide - from_x, x, y;
    SidePic rows = side_pic(wide, SKY + SEA_ROWS * DOTS, 0), top = { wide, SKY, rows.dots };

    beside(sky, &bridge_sky, &top);
    for (y = 0; y < SEA_ROWS * DOTS; y++) {
        for (x = from_x; x < from_x + wide; x++) {
            int of = shines(x / DOTS) ? SIDE_BRIDGE_PLAIN * DOTS + x % DOTS : x;

            *side_dot(&rows, x - from_x, SKY + y) = *side_dot(sky, of, SEA_TOP * DOTS + y);
        }
    }
    for (y = 0; y < MIN(rows.high, left->high); y++) {
        memcpy(side_dot(left, 0, y), side_dot(&rows, wide / 2, y), (size_t)left->wide);
        memcpy(side_dot(right, 0, y), side_dot(&rows, 0, y), (size_t)right->wide);
    }
}

/* ---- the bridge when it is broken: the view keeps to its right end, and its middle is gone ---- */
enum { SHORE_TOP = 7 };                         /* above it the pieces have the sky of their own map */
/* The left edge of the light on the sea: columns and rows of the map, and where to. */
enum { BEAM = 3, BEAM_TOP = 20, BEAM_FOOT = 25, BEAM_TO = 44, BEAM_TO_ROW = 4 };

void side_bridge_broken(const SidePic *sky, const SidePic *sea, const SidePic *shore, SidePic *left, SidePic *right)
{
    int beside_it = (sky->wide / DOTS - (SIDE_BRIDGE_BROKEN_LAST - SIDE_BRIDGE_BROKEN + 1)) / 2, turn = sky->wide / 2, side, n, y;
    int kept = SIDE_BRIDGE_KEPT * DOTS;
    SidePic before = side_pic((sky->wide - kept) / 2, SKY, 0), after = side_pic((sky->wide - kept) / 2, SKY, 0);
    SidePic band = side_pic(sky->wide, SKY, 0);

    side_bridge(sky, &before, &after);
    for (y = 0; y < SKY; y++) {
        memcpy(side_dot(&band, 0, y), side_dot(sky, 0, y), (size_t)kept);
        memcpy(side_dot(&band, kept, y), side_dot(&after, 0, y), (size_t)after.wide);
        memcpy(side_dot(&band, kept + after.wide, y), side_dot(&before, 0, y), (size_t)before.wide);
    }
    for (side = 0; side < 2; side++) {
        SidePic *out = side ? right : left;

        for (n = 0; n < beside_it; n++) {
            int column = n + (side ? SIDE_BRIDGE_BROKEN_LAST + 1 : SIDE_BRIDGE_BROKEN - beside_it);

            for (y = 0; y < out->high; y++) {
                int row = y / DOTS;
                const u8 *from;

                if (y < SKY) {
                    from = side_dot(&band, mod(column * DOTS - turn, sky->wide), y);
                } else if (BEAM_TO <= column && column < SIDE_BRIDGE_BROKEN && row < BEAM_TO_ROW + BEAM_FOOT - BEAM_TOP) {
                    from = side_dot(sky, (column - BEAM_TO + BEAM) * DOTS, y + (BEAM_TOP - BEAM_TO_ROW) * DOTS);
                } else if (SIDE_BRIDGE_BROKEN_LAST < column && column < SIDE_BRIDGE_SHORE) {
                    from = side_dot(sky, column * DOTS, y);
                } else if (SIDE_BRIDGE_SHORE <= column && column < SIDE_BRIDGE_SHORE_END && row >= SHORE_TOP) {
                    from = side_dot(shore, (column - SIDE_BRIDGE_SHORE) * DOTS, y);
                } else {
                    from = side_dot(sea, 0, y % DOTS);
                }
                memcpy(side_dot(out, n * DOTS, y), from, DOTS);
            }
        }
    }
}

void side_bridge_cape(const SidePic *sky, SideCape cape, int rows, SidePic *left, SidePic *right)
{
    enum { BESIDE = 18 * DOTS };

    *left = side_pic(BESIDE, rows, 0);
    *right = side_pic(BESIDE, rows, 0);
    beside(sky, &capes[cape][0], left);
    beside(sky, &capes[cape][1], right);
}
