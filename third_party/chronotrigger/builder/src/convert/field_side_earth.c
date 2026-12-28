/* field_side_earth.c: more of the Earth's clouds and seas under the Black Omen.
 *
 * The original has 256 dots of them, and its right end does not run into its left one. So the clouds first go on from each
 * edge as they come, along their own slope, and then over, dot by dot, into pieces from elsewhere in the picture. Each
 * piece is from the picture with its columns moved up and down, so that no sea has the same shore twice. */
#include "field_side_drawn.h"
#include "field_side_noise.h"
#include "field_side_quilt.h"

enum { PIECE_WIDE = 96, PIECE_HIGH = 112, CUT = 38, SOURCES = 12, CHANCES = 3 };
#define SLOPE .16                               /* the clouds go down to the right by that much */

static SidePic moved(const SidePic *picture, int shape, int most)
{
    SidePic out = side_pic(picture->wide, picture->high, 0);
    int x, y;

    for (x = 0; x < out.wide; x++) {
        int down = (int)round_py(most * 1.7 * side_noise_rough(shape, x / 85.0 + shape * 2.3, 0, 2, .55));

        for (y = 0; y < out.high; y++) {
            *side_dot(&out, x, y) = *side_dot(picture, x, mod(y - down, out.high));
        }
    }
    return out;
}

void side_earth(const SidePic *picture, bool on_left, const SideApart *apart, SidePic *out)
{
    int high = picture->high, last = picture->wide - 1, wide = out->wide, far, y, n;
    SidePic around = side_pic(wide, high, 0);
    SideQuiltFrom sources[SOURCES];
    double best = 0;

    for (far = 0; far < CUT + 40; far++) {
        int x = on_left ? wide - 1 - far : far, inner = on_left ? far : last - far;

        double uneven = 5 * side_noise_rough(5 + on_left, far / 17.0, 0, 2, .55) * MIN(1, far / 12.0);
        int slope = (int)round_py(SLOPE * 2 * far + uneven);

        for (y = 0; y < high; y++) {
            *side_dot(&around, x, y) = *side_dot(picture, inner, mod(y + (on_left ? slope : -slope), high));
        }
    }
    for (n = 0; n < SOURCES; n++) {
        sources[n] = (SideQuiltFrom){ moved(picture, 3 + n + 20 * on_left, 26), 0, last + 1, 0 };
    }
    for (n = 1; n <= CHANCES; n++) {
        SideQuilt quilt = {
            .picture = &around, .apart = apart, .piece_wide = PIECE_WIDE, .piece_high = PIECE_HIGH, .least_cut = CUT, .moved = 20,
            .tries = 260, .again = 5200, .chance = n, .sources = sources, .source_count = SOURCES, .goes_round = true,
            .soft = true
        };
        SidePic laid;

        side_quilt_start(&quilt);
        laid = side_quilt_lay(&quilt, 0, wide, !on_left, on_left);
        if (n == 1 || quilt.cost < best) {
            best = quilt.cost;
            memcpy(out->dots, laid.dots, (size_t)(wide * high));
        }
    }
}
