/* field_side_moonlight.c: the clouds about the moon behind Magus' castle, further to both sides.
 *
 * The original has them on 256 dots, and they stop there. They are a dark haze with bright wisps where it ends. Beside the
 * picture the haze goes on in other shapes and thins out, with the same wisps at its rim. In the picture it ends
 * flat, two map tiles below the top, which is seen there; further out it goes on up. */
#include <math.h>

#include "field_side_drawn.h"
#include "field_side_noise.h"

enum { HAZE = 49, WISP = 50, NIGHT = 58, JOIN = 44 };   /* the wisps' colours are five, each brighter than the one before */

void side_moonlight(const SidePic *picture, bool on_left, SidePic *out)
{
    int edge = on_left ? 0 : picture->wide - 1, shape = on_left ? 900 : 1000, wide = out->wide, high = picture->high,
        haze_top = 0, y, n;

    memset(out->dots, NIGHT, (size_t)(wide * high));
    while (haze_top < high && *side_dot(picture, edge, haze_top) == NIGHT) {
        haze_top++;
    }
    if (haze_top == high) {
        return;
    }
    for (y = 0; y < high; y++) {
        int top = y >= haze_top ? haze_top : 0;

        for (n = 0; n < wide; n++) {
            int far = on_left ? wide - 1 - n : n, around = far / 4, x = on_left ? -far : far, k, hazy = 0, count = 0, bright;
            double there, deep, much, streak, rim;

            for (k = -around; k <= around; k += MAX(1, around / 4)) {
                hazy += *side_dot(picture, edge, MIN(high - 1, MAX(top, y + k))) == NIGHT ? -1 : 1;
                count++;
            }
            there = hazy * .5 / count;
            deep = .42 - far / 520.0 - MAX(0, y - 120) / 130.0 + 1.5 * side_noise_rough(shape, x / 66.0, y / 40.0, 5, .6);
            much = side_noise_lead(far, JOIN);
            deep += (there - deep) * much;
            streak = side_noise_rough(shape + 9, (x * .85 - y * .5) / 34, (y * .85 + x * .5) / 6, 4, .6);
            rim = MAX(0, 1 - fabs(deep + .08) / .34) * (1 - much);
            bright = (int)(rim * (streak * 7.5 + 2.6));
            *side_dot(out, n, y) = (u8)(bright > 0 ? MIN(WISP + 4, WISP - 1 + bright) : deep > 0 ? HAZE : NIGHT);
        }
    }
}
