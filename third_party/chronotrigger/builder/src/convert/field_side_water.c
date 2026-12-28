/* field_side_water.c: the water of Lavos beside its 256 dots.
 *
 * The original has one picture of rings that goes round in every direction, so a wide window would show the same two rings
 * again and again. Here others are worked out beside it. Its 14 colours are a round of waves: each dot says how far on a
 * wave is there, and the colours running through the palette make the waves run. A ring of the picture is therefore read as
 * a surface, turned and drawn again round another middle in another size and at another time; each dot belongs to the ring
 * that is nearest. Towards the original's edge the waves are drawn on until they meet the ones that stand there.
 *
 * Up and down the sides go round after 256 dots, as the water does that drifts there. */
#include <math.h>

#include "field_side_drawn.h"
#include "field_side_noise.h"

enum {
    DOTS = 256,                                 /* of the picture, and up and down of a side */
    WAVE = 14,                                  /* colours in the round */
    MIDDLE_X = 128, MIDDLE_Y = 64,              /* of a ring of the original */
    BENDS = 9,                                  /* how far the line where two rings meet swings */
    JOIN = 56,                                  /* so many dots from the edge the waves lead over */
    RINGS = 4, CHOICES = 5
};
#define WIDER 1.55                              /* than high, that a ring is drawn */

/* The rings of each side: middle x and y, size, turned by, and how far on its waves are. */
typedef struct Ring { int middle_x, middle_y; double size, turn; int time; } Ring;
static const Ring left_rings[RINGS] = { { -100, 150, 1.15, 1.1, 0 }, { -46, 14, .9, 2.2, 5 }, { -222, 46, 1.0, .6, 9 },
                                        { -268, 200, .9, 2.7, 3 } };
static const Ring right_rings[RINGS] = { { 362, 36, 1.2, 2.0, 3 }, { 326, 166, .9, .7, 8 }, { 470, 150, 1.05, 2.6, 0 },
                                         { 556, 30, .95, 1.4, 6 } };

typedef struct Round { double across[WAVE], up[WAVE]; } Round;  /* the round of waves */

/* How far on the wave is between the dots of the picture. */
static double wave_at(const SidePic *picture, const Round *round, double x, double y)
{
    int column = (int)floor(x), row = (int)floor(y), down, on;
    double right = x - column, below = y - row, across = 0, up = 0;

    for (down = 0; down < 2; down++) {
        double much = down ? below : 1 - below;

        for (on = 0; on < 2; on++) {
            double part = on ? right : 1 - right;
            int wave = *side_dot(picture, mod(column + on, DOTS), mod(row + down, DOTS));

            across += round->across[wave] * part * much;
            up += round->up[wave] * part * much;
        }
    }
    return atan2_py(up, across) * WAVE / 2 / PI_PY;
}

static double ring_wave(const SidePic *picture, const Round *round, double x, double y, const Ring *rings, double across,
                        double up)
{
    double bend = BENDS * side_noise_rough(40, x / 60 + 1.5 * across, 1.5 * up, SIDE_ROUGH);
    double least = 0, right = 0, down = 0, far = 0, angle;
    const Ring *ring = NULL;
    int n;

    for (n = 0; n < RINGS; n++) {
        double to_right = (x - rings[n].middle_x) / WIDER / rings[n].size;
        double to_foot = (fmod_py(y - rings[n].middle_y + DOTS / 2.0, DOTS) - DOTS / 2.0) / rings[n].size;
        double away = hypot_py(to_right, to_foot), meets = away + bend;

        bend = -bend;
        if (ring == NULL || meets < least) {
            ring = &rings[n];
            least = meets;
            far = away;
            right = to_right;
            down = to_foot;
        }
    }
    angle = atan2_py(down, right) + ring->turn;
    return wave_at(picture, round, MIDDLE_X + far * cos_py(angle) * WIDER, MIDDLE_Y + far * sin_py(angle)) + ring->time;
}

/* What is to be added in each row at the edge: whole waves more or less, so that rows below each other agree. */
static void leads_over(const double *gaps, double *chosen)
{
    double (*choices)[CHOICES] = get(DOTS * sizeof *choices), costs[CHOICES] = { 0 }, next[CHOICES];
    int counts[DOTS] = { 0 }, came[DOTS][CHOICES] = { { 0 } }, row, n, k, at = 0;

    for (row = 0; row < DOTS; row++) {
        for (n = -2; n <= 2; n++) {
            if (fabs(gaps[row] + WAVE * n) <= WAVE) {
                choices[row][counts[row]++] = gaps[row] + WAVE * n;
            }
        }
        if (!counts[row]) {
            fail("waves too far apart to meet");
        }
        for (n = 0; n < counts[row]; n++) {
            double one = choices[row][n], best = 0;

            for (k = 0; row > 0 && k < counts[row - 1]; k++) {
                double way = costs[k] + MIN(fabs(choices[row - 1][k] - one), 6);

                if (k == 0 || way < best) {
                    best = way;
                    came[row][n] = k;
                }
            }
            next[n] = best + fabs(one) * .15;
        }
        memcpy(costs, next, sizeof costs);
    }
    for (n = 1; n < counts[DOTS - 1]; n++) {
        at = costs[n] < costs[at] ? n : at;
    }
    for (row = DOTS - 1; row >= 0; row--) {
        chosen[row] = choices[row][at];
        at = came[row][at];
    }
}

/* The picture has its own first column at 0. */
void side_water(const SidePic *picture, bool on_left, SidePic *out)
{
    const Ring *rings = on_left ? left_rings : right_rings;
    int wide = out->wide, first = on_left ? -wide : DOTS, edge = on_left ? 0 : DOTS - 1, x, y, n;
    double *waves = NEW(double, DOTS * wide), gaps[DOTS], more[DOTS];
    Round round;

    if (picture->wide != DOTS || picture->high != DOTS || out->high != DOTS) {
        fail("the water has not its size");
    }
    for (n = 0; n < WAVE; n++) {
        round.across[n] = cos_py(2 * PI_PY * n / WAVE);
        round.up[n] = sin_py(2 * PI_PY * n / WAVE);
    }
    for (y = 0; y < DOTS; y++) {
        double around = 2 * PI_PY * (y + .5) / DOTS, across = cos_py(around), up = sin_py(around);

        for (x = 0; x < wide; x++) {
            waves[y * wide + x] = ring_wave(picture, &round, first + x + .5, y + .5, rings, across, up);
        }
        gaps[y] = *side_dot(picture, edge, y) - waves[y * wide + (on_left ? wide - 1 : 0)];
    }
    leads_over(gaps, more);
    for (y = 0; y < DOTS; y++) {
        for (x = 0; x < wide; x++) {
            int far = on_left ? wide - 1 - x : x, around = far / 4, count = 0;
            double much = MAX(0, 1 - (double)far / JOIN), near[DOTS], wave = waves[y * wide + x];

            if (much > 0) {
                much *= much * (3 - 2 * much);
                for (n = -around; n <= around; n += MAX(1, around / 6)) {
                    near[count++] = more[mod(y + n, DOTS)];
                }
                wave += much * sum_py(near, count) / count;
            }
            *side_dot(out, x, y) = (u8)mod((int)round_py(wave), WAVE);
        }
    }
}
