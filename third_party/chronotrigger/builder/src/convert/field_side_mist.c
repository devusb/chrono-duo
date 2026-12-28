/* field_side_mist.c: the mountains in the mist that are seen from the top of Death Peak, further to both sides.
 *
 * The original's picture is 256 dots wide. Its 15 colours are one row from the white of the sky to the dark of the nearest
 * slope, so a dot's number says how deep in the mist it is, and the mountains beside it are worked out as such depths:
 * ridges behind each other, each with a line of its own, dark at the top and going off into the mist below. At the edge
 * they have the original's lines and shades. */
#include "field_side_drawn.h"
#include "field_side_noise.h"

enum {
    WIDE = 256, ROWS = 256,                     /* of the original's picture */
    SKY = 81,                                   /* its colour; the darkest is 14 further on */
    JOIN = 64                                   /* so many dots from the edge the shades of the original lead over */
};

/* Each ridge from the furthest to the nearest: the row of its line, how much that goes up and down, how wide its waves
 * are; how dark it is at the line and in the mist below, and over how many rows it goes from the one to the other; then how
 * much lower the line is at the original's edge, on the left and on the right side, and over how many dots it comes up. */
static const struct Ridge { int row, high, waves; double dark, mist; int over, lower[2], up; } ridges[] = {
    { 92, 5, 60, 1.2, .3, 9, { 0, 0 }, 40 },
    { 99, 5, 34, 4.2, 1.2, 9, { 0, 6 }, 40 },
    { 106, 5, 70, 9.2, 4.2, 26, { 3, 0 }, 40 },
    { 131, 7, 44, 6.5, 4.6, 12, { 12, 22 }, 70 },
    { 146, 11, 52, 11, 6.4, 44, { -2, 90 }, 200 },
    { 178, 16, 80, 14, 14, 1, { -5, 140 }, 230 }
};

void side_mist(const SidePic *picture, bool on_left, SidePic *out)
{
    int edge = on_left ? 0 : WIDE - 1, shape = on_left ? 400 : 700, wide = out->wide, nearest = on_left ? wide - 1 : 0, number,
        n, y;
    double *shades = NEW(double, ROWS * wide), *line = NEW(double, wide), gaps[ROWS];

    for (number = 0; number < COUNT(ridges); number++) {
        const struct Ridge *r = &ridges[number];
        int of = shape + number * 20;
        double gap;

        for (n = 0; n < wide; n++) {
            int x = on_left ? n - wide : WIDE + n;

            line[n] = r->row + r->high * 1.7 * side_noise_rough(of, (double)x / r->waves, 0, 6, .5);
        }
        gap = r->row + r->lower[!on_left] - line[nearest];
        for (n = 0; n < wide; n++) {
            int x = on_left ? n - wide : WIDE + n, far = on_left ? wide - 1 - n : n;
            double first = line[n] + gap * side_noise_lead(far, r->up);
            double sides = r->over * (1 + .7 * side_noise_rough(of + 7, x / 40.0, 0, 3, .55));

            for (y = MAX(0, (int)round_py(first)); y < ROWS; y++) {
                double *shade = &shades[y * wide + n];

                *shade = r->dark;
                if (r->mist < r->dark) {
                    double down = (y - first) / sides, streak = side_noise_rough(of + 9, (x + 2 * y) / 46.0, y / 9.0, 4, .6);
                    double much = MAX(0, MIN(1, down + .5 * streak * MIN(1, down * 3)));

                    *shade = r->dark + (r->mist + 1.6 * streak - r->dark) * much;
                }
            }
        }
    }
    for (y = 0; y < ROWS; y++) {
        gaps[y] = *side_dot(picture, edge, y) - SKY + .25 - shades[y * wide + nearest];
    }
    for (y = 0; y < ROWS; y++) {
        for (n = 0; n < wide; n++) {
            int x = on_left ? n - wide : WIDE + n, far = on_left ? wide - 1 - n : n, around = far / 5, k, count = 0;
            double near[2 * WIDE], shade = shades[y * wide + n], much;

            if (shade < 13.9) {
                for (k = -around; k <= around && count < COUNT(near); k += MAX(1, around / 6)) {
                    near[count++] = gaps[MIN(ROWS - 1, MAX(0, y + k))];
                }
                much = side_noise_lead(far, JOIN);
                shade += much * sum_py(near, count) / count;
            }
            *side_dot(out, n, y) = (u8)(SKY + MAX(0, MIN(14, (int)(shade + .5 * ((y + x) & 1)))));
        }
    }
}
