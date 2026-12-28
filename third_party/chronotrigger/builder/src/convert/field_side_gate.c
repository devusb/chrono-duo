/* field_side_gate.c: the dead trees before the gate of Magus' castle (place 0A5), further to both sides.
 *
 * The original has two on its 256 dots, one the other's mirror image and three map tiles lower. Their limbs that the edge
 * cuts lead to more trees here: the same one again, but each leans and is as large in its own way, so that no two look
 * alike. All are one dark shape with a thin rim. */
#include "field_side_drawn.h"
#include "field_side_noise.h"

enum {
    DARK = 19, RIM = 18,
    TREE = 128, TOP = 416, WIDE = 128, HIGH = 208,      /* where the right one stands in the layer's picture, in dots */
    FULL = 64                                           /* the tree's own size */
};

/* All from the picture's edge outward. A tree: how far out it begins, how much lower, whether its long limbs are on the far
 * side, its size, and how many dots its top leans outward for 64 rows. */
typedef struct GateTree { int at, lower; bool limbs_far; int size, lean; } GateTree;
/* A limb leads to a tree: from where to where, and its upper and lower edge at both ends. */
typedef struct GateLimb { int start, end, top, foot, last_top, last_foot; } GateLimb;

static const struct { GateTree trees[2]; GateLimb limbs[3]; int limb_count; } gate_sides[2] = {      /* right, left */
    { { { 46, 38, true, 70, -8 }, { 190, 84, false, 54, 10 } },
      { { 0, 62, 537, 577, 588, 628 }, { 0, 22, 613, 640, 634, 640 }, { 0, 7, 471, 479, 473, 474 } }, 3 },
    { { { 44, 70, true, 58, 14 }, { 184, 34, false, 60, -10 } },
      { { 0, 74, 585, 640, 598, 640 }, { 0, 9, 519, 527, 524, 525 } }, 2 }
};

static void put_tree(SidePic *shape, const SidePic *picture, const GateTree *of)
{
    int y, out;

    for (y = TOP + of->lower; y < shape->high; y++) {
        int from_y = (y - TOP - of->lower) * FULL / of->size;
        int shift = of->at + floor_div((HIGH - from_y) * of->lean, 64);

        for (out = 0; out < WIDE * of->size / FULL; out++) {
            int n = shift + out, from_x = out * FULL / of->size;

            if (n >= 0 && n < shape->wide
                && *side_dot(picture, TREE + (of->limbs_far ? WIDE - 1 - from_x : from_x), TOP + MIN(from_y, HIGH - 1))) {
                *side_dot(shape, n, y) = 1;
            }
        }
    }
}

static void put_limb(SidePic *shape, int seed, const GateLimb *of)
{
    enum { WHOLE = 1 << 18 };
    int n, y;

    for (n = of->start; n < of->end; n++) {
        int part = (n - of->start) * 64 / (of->end - of->start), upper, lower, much;

        part = part * part * (192 - 2 * part);          /* slow, fast, slow: 0 to WHOLE */
        upper = (of->top * (WHOLE - part) + of->last_top * part) / WHOLE;
        lower = (of->foot * (WHOLE - part) + of->last_foot * part) / WHOLE;
        much = MIN(MIN(n - of->start, of->end - n), 8);
        upper += (int)(much * side_noise_rough(seed, n / 15.0, 0, 3, .55));
        lower += (int)(much * side_noise_rough(seed + 9, n / 15.0, 0, 3, .55));
        for (y = upper; y < MIN(lower, shape->high); y++) {
            *side_dot(shape, n, y) = 1;
        }
    }
}

void side_gate(const SidePic *picture, bool on_left, SidePic *out)
{
    int wide = out->wide, high = picture->high, x, y, n;
    SidePic shape = side_pic(wide, high, 0);

    for (n = 0; n < 2; n++) {
        put_tree(&shape, picture, &gate_sides[on_left].trees[n]);
    }
    for (n = 0; n < gate_sides[on_left].limb_count; n++) {
        put_limb(&shape, 1100 + 20 * n + on_left, &gate_sides[on_left].limbs[n]);
    }
    memset(out->dots, 0, (size_t)(wide * high));
    for (y = 0; y < high; y++) {
        for (x = 0; x < wide; x++) {
            if (*side_dot(&shape, x, y)) {
                bool inside = (x == 0 || *side_dot(&shape, x - 1, y)) && (x == wide - 1 || *side_dot(&shape, x + 1, y))
                    && (y == 0 || *side_dot(&shape, x, y - 1)) && (y == high - 1 || *side_dot(&shape, x, y + 1));

                *side_dot(out, on_left ? wide - 1 - x : x, y) = inside ? DARK : RIM;
            }
        }
    }
}
