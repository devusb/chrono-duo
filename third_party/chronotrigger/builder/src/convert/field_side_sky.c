/* field_side_sky.c: the night sky and the mountains beside Guardia's prison bridge and Magus' tower.
 *
 * The original's picture is 256 dots wide with one mountain, and goes round. Beside it the clouds, the pale hills behind
 * the plain and the ridges go on here in other shapes. The colours of the sky are in the palette from the dark of the night
 * to the brightest cloud, so a dot's number says how bright it is, and clouds are heights that the numbers are read from.
 * The ridges have new lines, and under these the ground of the original's. */
#include <math.h>

#include "field_side_drawn.h"
#include "field_side_noise.h"

enum {
    WIDE = 256,                                 /* of the original's picture */
    NIGHT = 47, FIRST_CLOUD = 33, BRIGHTEST = 45, BLACK = 79,
    STEPS = BRIGHTEST - FIRST_CLOUD + 1,
    CLOUDS_END = 92,                            /* the row from which on all is bright, and the hills begin */
    GROUND = 70,                                /* rows of the original's under a ridge */
    CUT = 10                                    /* dots in which one stretch of ground goes over into the next */
};

static const struct Hill { int colour; double row, high; int wide; double rough; } hills[] = {     /* how much it goes up and
                                                                    down, how wide its waves are, how rough */
    { 43, 103, 5, 60, .45 }, { 42, 111, 3.4, 30, .6 }, { 40, 114.5, 2.2, 17, .6 }, { 39, 116, 1.8, 14, .6 },
    { 37, 118.4, 1, 12, .5 }, { 35, 119.4, .7, 30, .5 }, { 34, 122, 2.5, 90, .3 }, { 33, 131, 7, 120, .25 }
};
static const struct Ridge { int row, high, wide, over; } ridges[] = {   /* row, up and down, how wide, and over so many dots
                                                                    from the edge */
    { 138, 17, 70, 70 }, { 161, 15, 42, 55 }
};

typedef struct Sky {
    const SidePic *picture;
    const SideApart *apart;
    SidePic *out;
    int ridge[WIDE];                            /* the first row of land in each column */
    int shape, edge, nearest, wide;
    bool on_left;
} Sky;

static int far_of(const Sky *s, int n) { return s->on_left ? s->wide - 1 - n : n; }
static int at_of(const Sky *s, int n) { return s->on_left ? n - s->wide : WIDE + n; }

static void find_ridge(Sky *s, const int *colours)
{
    int x, y, n, dot;

    for (x = 0; x < WIDE; x++) {
        int land = 0;                           /* so many rows of it one below the other */

        for (y = CLOUDS_END; y < 250 + 2 && land < 3; y++) {
            int colour = colours[*side_dot(s->picture, x, y)];
            bool sky = false;

            for (dot = FIRST_CLOUD; dot <= BRIGHTEST; dot++) {
                sky |= colours[dot] == colour;
            }
            for (n = 0; n < 4; n++) {
                sky |= colours[(int[]){ 49, 50, 61, 62 }[n]] == colour;
            }
            land = sky ? 0 : land + 1;
        }
        s->ridge[x] = land == 3 ? y - 3 : 250;
    }
}

static void clouds(const Sky *s)
{
    int shape = s->shape, wide = s->wide, n, y;
    double *bright = NEW(double, CLOUDS_END * wide), gaps[CLOUDS_END];

    for (n = 0; n < wide; n++) {
        int x = at_of(s, n);
        double line = 79 + 13 * side_noise_rough(shape, x / 75.0, 0, 2, .55);

        for (y = 0; y < CLOUDS_END; y++) {
            double high = (y - line) / 9
                + 1.9 * side_noise_rough(shape + 10, x / 24.0, y / 13.0, 5, .62) * MAX(.25, MIN(1, 1.4 - fabs(y - line) / 26));
            double value = (high + 1.1) * 7;

            if (high > .6) {
                double shade = side_noise_rough(shape + 30, x / 30.0, y / 9.0, 4, .6) - .12;

                value = STEPS;
                if (shade > 0) {
                    value = MIN(STEPS, STEPS - 11 * shade * MAX(0, MIN(1, (90 - y) / 9.0)));
                }
            }
            value = MAX(0, MIN(STEPS, value));
            bright[y * wide + n] = value + (STEPS - value) * MAX(0, MIN(1, (y - 78) / 12.0));
        }
    }
    for (y = 0; y < CLOUDS_END; y++) {
        int dot = *side_dot(s->picture, s->edge, y);

        gaps[y] = (dot == NIGHT ? 0 : MAX(0, dot - FIRST_CLOUD + 1)) - bright[y * wide + s->nearest];
    }
    for (y = 0; y < CLOUDS_END; y++) {
        for (n = 0; n < wide; n++) {
            int far = far_of(s, n), around = far / 5, k, value;
            size_t mem = mark();
            double rough = 9 * side_noise_rough(shape + 70, n / 9.0, y / 5.0, 3, .55) + 3;
            double much = side_noise_lead(far + rough * MIN(1, far / 6.0), 40);
            double *near = NEW(double, 2 * around + 1);

            for (k = -around; k <= around; k++) {
                near[k + around] = gaps[MIN(CLOUDS_END - 1, MAX(0, y + k))];
            }
            value = (int)round_py(bright[y * wide + n] + much * sum_py(near, 2 * around + 1) / (2 * around + 1));
            value = MAX(0, MIN(STEPS, value));
            *side_dot(s->out, n, y) = (u8)(value ? FIRST_CLOUD - 1 + value : NIGHT);
            release(mem);
        }
    }
}

static void lay_hills(const Sky *s)
{
    double *line = NEW(double, s->wide), gap;
    int number, n, y;

    for (number = 0; number < COUNT(hills); number++) {
        const struct Hill *h = &hills[number];
        double there = h->row;

        for (y = CLOUDS_END + 2; y < 150; y++) {
            if (*side_dot(s->picture, s->edge, y) <= h->colour) {
                there = y;
                break;
            }
        }
        for (n = 0; n < s->wide; n++) {
            line[n] = h->row + h->high * 1.6 * side_noise_rough(s->shape + 50 + number * 7, (double)at_of(s, n) / h->wide, 0,
                                                                5, h->rough);
        }
        gap = there - line[s->nearest];
        for (n = 0; n < s->wide; n++) {
            double first = line[n] + gap * side_noise_lead(far_of(s, n), 40);

            for (y = CLOUDS_END + 2; y < WIDE; y++) {
                if (y >= first + (number == 0 && (y + n) & 1 ? .5 : 0)) {
                    u8 *dot = side_dot(s->out, n, y);

                    *dot = (u8)MIN(*dot, h->colour);
                }
            }
        }
    }
}

/* A dot so many rows under the original's ridge. */
static u8 ground_dot(const Sky *s, int x, int under)
{
    return x < WIDE ? *side_dot(s->picture, x, MIN(s->ridge[x] + under, 250)) : BLACK;
}

/* Stretches of the original's ground side by side, with its line in row 0, each cut into the next one. */
static SidePic ground(const Sky *s, int seed)
{
    SidePic rows = side_pic(s->wide, GROUND, BLACK);
    Random *chance = NEW(Random, 1);
    int first = 0, before = -1, n, under;

    random_seed(chance, seed);
    while (first < s->wide) {
        int many = random_range(chance, 36, 64), source = random_range(chance, 130, 254 - many);

        for (n = first; n < MIN(s->wide, first + many); n++) {
            for (under = 0; under < GROUND; under++) {
                *side_dot(&rows, n, under) = ground_dot(s, source + n - first, under);
            }
        }
        if (before >= 0 && first + CUT <= s->wide) {
            int apart[GROUND * CUT], cuts[GROUND];

            for (under = 0; under < GROUND; under++) {
                for (n = 0; n < CUT; n++) {
                    apart[under * CUT + n] = s->apart->of[ground_dot(s, before + n, under)][*side_dot(&rows, first + n, under)];
                }
            }
            side_least_line(apart, GROUND, CUT, cuts);
            for (under = 0; under < GROUND; under++) {
                for (n = 0; n < cuts[under]; n++) {
                    *side_dot(&rows, first + n, under) = ground_dot(s, before + n, under);
                }
            }
        }
        first += many;
        before = source + many;
    }
    return rows;
}

static void land(const Sky *s, int number)
{
    const struct Ridge *r = &ridges[number];
    int shape = s->shape, n, y;
    SidePic rows = ground(s, shape * 7 + number);
    double *line = NEW(double, s->wide), gap;

    for (n = 0; n < s->wide; n++) {
        line[n] = r->row + r->high * 1.7 * side_noise_rough(shape + 90 + number * 9, (double)at_of(s, n) / r->wide, 0, 6, .5);
    }
    gap = s->ridge[s->edge] - line[s->nearest];
    for (n = 0; n < s->wide; n++) {
        int x = at_of(s, n), far = far_of(s, n);
        int first = (int)round_py(line[n] + (number ? 26 * side_noise_lead(far, 40) : gap * side_noise_lead(far, r->over)));
        double deep = 24 + 20 * side_noise_rough(shape + 110 + number, x / 23.0, 0, 3, .6);

        deep = deep * MIN(1, far / 60.0) - 12 * side_noise_lead(far, 50);       /* the original's edge is dark under its line */
        for (y = MAX(first, CLOUDS_END); y < WIDE; y++) {
            int under = y - first;
            bool seen = under < GROUND;

            if (seen) {
                double dark = (under - deep) / 16 + .35 * side_noise_rough(shape + 120 + number, x / 3.0, y / 3.0, 2, .55);

                seen = dark < side_noise_dot(shape + 130, x, y) * .25 + .25;
            }
            *side_dot(s->out, n, y) = seen ? *side_dot(&rows, n, under) : BLACK;
        }
    }
}

void side_sky(const SidePic *picture, const int *colours, const SideApart *apart, bool on_left, int shape, SidePic *out)
{
    Sky *s = NEW(Sky, 1);
    int number;

    s->picture = picture;
    s->apart = apart;
    s->out = out;
    s->shape = shape;
    s->on_left = on_left;
    s->wide = out->wide;
    s->edge = on_left ? 0 : WIDE - 1;
    s->nearest = on_left ? s->wide - 1 : 0;
    find_ridge(s, colours);
    clouds(s);
    memset(side_dot(out, 0, CLOUDS_END), BRIGHTEST, (size_t)(s->wide * (WIDE - CLOUDS_END)));
    lay_hills(s);
    for (number = 0; number < COUNT(ridges); number++) {
        land(s, number);
    }
}
