/* field_side_halls.c: what stands beside three places that are lit in the middle.
 *
 * The court: its stands end in the dark at the original's edge already, and the people in front of the view go on up to
 * either side, in ranks one before the other, with less and less light on them. The hall of the machine: the floor ends at
 * the pillar that the original's edge cuts in half, and beyond it there is what is behind its windows, dark red. The thing
 * with the long arms: its arms go on in curves of their own to their ends, before rock that is lost in the dark. */
#include <math.h>
#include <stdlib.h>

#include "field_side_halls.h"

enum {
    DOTS = SIDE_DOTS, THERE = 256,              /* the original's dots across */
    DARK = 106, GLOOM = 90,                     /* the court's two darkest colours: of the wall and of all that is before it */
    DARK_TOO = 73, GLOOM_TOO = 74,              /* the like of them in one palette, for where both are */
    IN_FRONT = 192                              /* above this row the court's layer 2 stands in front of its layer 1 */
};
/* the order that the dots of a 4x4 square change in */
static const int levels[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

static int level(int x, int y) { return levels[y % 4 * 4 + x % 4]; }

/* The dots of a picture with less light, in colours of their own palette. */
typedef struct Dimmer { int colours[SIDE_COLOURS][3]; u8 known[SIDE_COLOURS][33]; } Dimmer;     /* 0: not known yet */

static Dimmer *dimmer(const Side *side)
{
    Dimmer *dim = NEW(Dimmer, 1);
    int n, part;

    for (n = 0; n < SIDE_COLOURS; n++) {
        for (part = 0; part < 3; part++) {
            dim->colours[n][part] = side_part(side->colours[n], part);
        }
    }
    return dim;
}

static int dimmed(Dimmer *dim, int dot, double light, int x, int y)
{
    int step = MAX(0, MIN(32, (int)(light * 32 + (level(x, y) - 7.5) / 5 + 0.5)));

    if (!dim->known[dot][step]) {
        int palette = dot / 16 * 16, n, part;
        double best = 0;

        for (n = palette + 1; n < palette + 16; n++) {
            double apart[3], sum;

            for (part = 0; part < 3; part++) {
                double one = dim->colours[n][part] - dim->colours[dot][part] * step / 32.0;

                apart[part] = one * one;
            }
            sum = sum_py(apart, 3);
            if (n == palette + 1 || sum < best) {
                best = sum;
                dim->known[dot][step] = (u8)n;
            }
        }
    }
    return dim->known[dot][step];
}

/* How far two dots' colours are apart. */
static int apart_of(const Dimmer *dim, int one, int other)
{
    const int *a = dim->colours[one], *b = dim->colours[other];

    return abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
}

/* A picture turned left to right. */
static SidePic turned(const SidePic *p, int wide)
{
    SidePic out = side_pic(wide, p->high, 0);
    int x, y;

    for (y = 0; y < p->high; y++) {
        for (x = 0; x < wide; x++) {
            *side_dot(&out, x, y) = *side_dot(p, wide - 1 - x, y);
        }
    }
    return out;
}

/* Its first columns, as they are. */
static void copy(const SidePic *from, SidePic *to)
{
    int y;

    for (y = 0; y < to->high; y++) {
        memcpy(side_dot(to, 0, y), side_dot(from, 0, y), (size_t)to->wide);
    }
}

/* ---- the court ---- */

enum { CROWD_TOP = 272, CROWD_WIDE = 90 };      /* the people in front: where the picture of them begins, how wide it is */
#define RISE .47                                /* how much higher the people stand with every dot to the side */
static const struct { int lower; double light; } rank_at[] = {      /* how much lower, the light */
    { 0, 1 }, { 34, .97 }, { 70, .92 }, { 108, .87 }, { 148, .82 }, { 190, .77 }
};

typedef struct Crowd { u8 *dots; int high, line[CROWD_WIDE]; } Crowd;  /* `line`: the first row of each column with people */

static int crowd_dot(const Crowd *c, int x, int y)
{
    return x >= 0 && x < CROWD_WIDE && y >= 0 && y < c->high ? c->dots[y * CROWD_WIDE + x] : 0;
}

static int self_apart(const Dimmer *dim, const Crowd *c, int one_x, int one_y, int other_x, int other_y)
{
    int one = crowd_dot(c, one_x, one_y), other = crowd_dot(c, other_x, other_y);

    if (!one || !other) {
        return one == other ? 0 : 60;
    }
    return apart_of(dim, one, other);
}

/* The people in front of the view, laid of pieces of those that the original has, one rank before the other. */
static void ranks(const SidePic *one, SidePic *front, Dimmer *dim, int seed)
{
    static const int sizes[4] = { 18, 22, 26, 30 };
    int wide = front->wide, high = front->high, rank, x, y, step;
    Crowd crowd = { .high = high - CROWD_TOP };
    Random *chance = NEW(Random, 1);

    random_seed(chance, seed);
    crowd.dots = get((size_t)(CROWD_WIDE * crowd.high));
    for (x = 0; x < CROWD_WIDE; x++) {
        crowd.line[x] = crowd.high;
        for (y = (int)round_py(8 + x * .45); y < crowd.high; y++) {
            int dot = *side_dot(one, x, CROWD_TOP + y);

            if (dot != 0 && dot != DARK && dot != GLOOM) {
                crowd.line[x] = y;
                break;
            }
        }
        for (y = crowd.line[x]; y < crowd.high; y++) {
            crowd.dots[y * CROWD_WIDE + x] = *side_dot(one, x, CROWD_TOP + y);
        }
    }
    for (rank = 0; rank < COUNT(rank_at); rank++) {
        int at = 0, was = 0, was_down = 0, piece;       /* the first joins the original's own at its edge */
        Ints used = { 0 };

        for (; at < wide; at += piece) {
            double goal, best = 0;
            int best_x = -1, best_down = 0;

            piece = at ? sizes[random_below(chance, 4)] : 12;
            goal = 281 - CROWD_TOP - RISE * at + rank_at[rank].lower;
            for (x = 0; x < CROWD_WIDE - 26 - piece; x++) {
                /* The pieces are laid the way that they stand: `x` is the end nearer to the original. */
                int down = (int)round_py(goal - crowd.line[x + piece]), near = 0, apart = 0, n;
                double cost;

                for (n = MAX(0, used.n - 3); n < used.n; n++) {
                    near += abs(used.p[n] - x) < 16;
                }
                for (step = -3; step < 4; step++) {
                    for (y = MAX(0, down); y < MAX(0, down) + 40; y += 2) {
                        apart += self_apart(dim, &crowd, was + step, y - was_down, x + piece + step, y - down);
                    }
                }
                cost = apart * (at ? 1 : 4) + near * 4000 + random_random(chance) * 300 * (at != 0);
                if (best_x < 0 || cost < best) {
                    best = cost;
                    best_x = x;
                    best_down = down;
                }
            }
            for (step = -3; step < piece; step++) {
                int to_x = at + step, from_x = best_x + piece - 1 - step, to;
                double fade = MAX(0, 1 - to_x / 230.0);

                if (to_x < 0 || to_x >= wide || from_x < 0 || from_x >= CROWD_WIDE) {
                    continue;
                }
                for (to = MAX(0, crowd.line[from_x] + best_down + CROWD_TOP); to < high && rank == 0; to++) {
                    *side_dot(front, to_x, to) = DARK;          /* nothing is seen between them */
                }
                for (y = crowd.line[from_x]; y < crowd.high; y++) {
                    int dot = crowd_dot(&crowd, from_x, y);

                    to = y + best_down + CROWD_TOP;
                    if (to >= 0 && to < high && dot) {
                        double deep = MAX(.75, 1 - MAX(0, y - crowd.line[from_x] - 20) / 120.0);
                        const int *colour;

                        dot = dimmed(dim, dot, rank_at[rank].light * fade * deep, to_x, to);
                        colour = dim->colours[dot];
                        *side_dot(front, to_x, to) =
                            (u8)(colour[0] + colour[1] + colour[2] > 13 * (1.6 - 1.6 * fade) ? dot : DARK);
                    }
                }
            }
            add_int(&used, best_x);
            was = best_x;
            was_down = best_down;
        }
    }
}

/* The dots of layer 1 (`front`) and 2 beside the court; `one` is the first layer's own. */
static void court(const SidePic *one, Side *side, bool on_left, SidePic *front, SidePic *behind)
{
    int wide = front->wide, high = front->high, x, y, top, left;
    SidePic own = on_left ? *one : turned(one, THERE);

    /* Dot 0 is the one beside the original's edge, and they go away from it. The wall is seen between the ceiling and the
     * stands, and less of it the further out. */
    for (x = 0; x < wide; x++) {                /* (column by column: clang 21 vectorizes it wrongly the other way round) */
        double begins = 32 + x * .3, ends = 116 - x * .16, much = MIN(1, x / 40.0);

        for (y = 0; y < high; y++) {
            double uneven = level(x, y) * much;

            *side_dot(behind, x, y) = begins + uneven <= y && y < ends - uneven ? DARK : GLOOM;
        }
    }
    ranks(&own, front, dimmer(side), on_left ? 1 : 2);
    for (y = 0; y < IN_FRONT; y++) {
        for (x = 0; x < wide; x++) {
            u8 *dot = side_dot(front, x, y);

            if (*dot) {
                *side_dot(behind, x, y) = *dot;
                *dot = 0;
            }
        }
    }
    for (top = 0; top < high; top += 8) {
        for (left = 0; left < wide; left += 8) {
            bool dark = false, gloom = false, more = false;

            for (y = top; y < top + 8; y++) {
                for (x = left; x < left + 8; x++) {
                    int dot = *side_dot(behind, x, y);

                    dark |= dot == DARK;
                    gloom |= dot == GLOOM;
                    more |= dot != DARK && dot != GLOOM;
                }
            }
            for (y = top; dark && gloom && !more && y < top + 8; y++) {
                for (x = left; x < left + 8; x++) {
                    u8 *dot = side_dot(behind, x, y);

                    *dot = *dot == DARK ? DARK_TOO : GLOOM_TOO;
                }
            }
        }
    }
}

/* ---- the hall of the machine ---- */

enum {
    SHAFT = 60,                                 /* a row where nothing else is beside the shaft */
    ARCHES = 50,                                /* down to here an arch stands out from the shaft */
    FOOT = 162,                                 /* the row below the pillar's foot */
    FLOOR = 158,                                /* the floor is seen from here on beside the foot */
    FLOOR_END = 189,                            /* where the floor's edge meets the original's */
    SLATE = 166,                                /* a row where the floor is plain at the original's edge */
    PIECE = 24, OVER = 8
};

/* Layer 1 beside the hall: the other half of the pillar, and the edge of the floor below it. */
static void pillar(const SidePic *one, const SidePic *two, bool on_left, SidePic *out)
{
    int y, at;

    for (y = 0; y < out->high; y++) {
        for (at = 0; at < MIN(out->wide, 20); at++) {
            int x = on_left ? 255 - at : 256 + at, dot = 0;

            if (y < FOOT && !(at >= 16 && y < 140)) {
                dot = *side_dot(one, x, at >= 11 && y < ARCHES ? SHAFT : y);
            }
            if (FLOOR <= y && y < FLOOR_END - 2.1 * at && !dot) {
                /* The floor's edge, as it is further down on the other side. */
                if (y + 6 >= FLOOR_END - 2.1 * at) {
                    dot = *side_dot(one, on_left ? 16 - at : 239 + at, y + 34);
                }
                dot = dot ? dot : *side_dot(two, 0, SLATE);
            }
            *side_dot(out, at, y) = (u8)dot;
        }
    }
}

typedef struct Box { int left, right, top, bottom; } Box;
/* What is behind a hall: its palette, the most red and green of a piece, where pieces are from, how far out it is as light
 * as the original's, and over how many dots it gets dark. */
typedef struct Void { int palette, red, green, box_count; Box boxes[5]; int light, fades; } Void;
static const Void windows = {
    2, 11, 4, 5, { { 0, 32, 16, 110 }, { 208, 256, 200, 288 }, { 256, 304, 200, 288 }, { 208, 240, 40, 112 },
                   { 272, 304, 40, 112 } }, 40, 260
};
static const Void rock = { 3, 12, 14, 4, { { 0, 104, 0, 60 }, { 152, 256, 0, 60 }, { 0, 56, 60, 84 }, { 200, 256, 60, 84 } },
                           0, 210 };

static bool is_quiet(const SidePic *two, const Dimmer *dim, const Void *of, int x, int y)
{
    int dot = *side_dot(two, x, y);

    return dot && dot / 16 == of->palette && dim->colours[dot][0] <= of->red && dim->colours[dot][1] <= of->green;
}

static bool is_quiet_piece(const SidePic *two, const Dimmer *dim, const Void *of, int x, int y)
{
    int a, b;

    for (b = 0; b < PIECE; b++) {
        for (a = 0; a < PIECE; a++) {
            if (!is_quiet(two, dim, of, x + a, y + b)) {
                return false;
            }
        }
    }
    return true;
}

/* The way through the PIECE rows of costs that costs least, one step to the side at most from row to row. */
static void seam(const int (*cost)[OVER], int *way)
{
    int best[PIECE][OVER], row, n, at = 0;

    memcpy(best[0], cost[0], sizeof best[0]);
    for (row = 1; row < PIECE; row++) {
        for (n = 0; n < OVER; n++) {
            int least = best[row - 1][n];

            least = n > 0 ? MIN(least, best[row - 1][n - 1]) : least;
            best[row][n] = cost[row][n] + (n + 1 < OVER ? MIN(least, best[row - 1][n + 1]) : least);
        }
    }
    for (row = PIECE - 1; row >= 0; row--) {
        int from = row == PIECE - 1 ? 0 : MAX(0, at - 1), end = row == PIECE - 1 ? OVER : MIN(OVER, at + 2);

        at = from;
        for (n = from; n < end; n++) {
            at = best[row][n] < best[row][at] ? n : at;
        }
        way[row] = at;
    }
}

static int squares_apart(const Dimmer *dim, int was, int dot)
{
    int sum = 0, part;

    for (part = 0; was && part < 3; part++) {
        int apart = dim->colours[was][part] - dim->colours[dot][part];

        sum += apart * apart;
    }
    return sum;
}

/* Layer 2 beside a hall: what is behind it, laid of its own pieces and darker further out. `out` begins at the edge. */
static void lay_void(const SidePic *two, Side *side, int first, bool on_left, const Void *of, SidePic *out)
{
    enum { PICKS = 160, STEP = PIECE - OVER, RECENT = 24 };
    int wide = out->wide + OVER, high = out->high, n, x, y, a, b, at, top, left;
    SidePic laid = side_pic(wide + PIECE, high + PIECE, 0);
    struct Place { int x, y; } *fits;
    struct { struct Place *p; int n, room; } found = { 0 }, used = { 0 };
    Random *chance = NEW(Random, 1);
    Dimmer *dim = dimmer(side);
    int *picks;

    random_seed(chance, first + on_left);
    for (n = 0; n < of->box_count; n++) {
        const Box *box = &of->boxes[n];

        for (x = box->left; x < box->right - PIECE + 1; x += 2) {
            for (y = box->top; y < MIN(box->bottom, two->high) - PIECE + 1; y += 2) {
                if (is_quiet_piece(two, dim, of, x, y)) {
                    *ADD(&found) = (struct Place){ x, y };
                }
            }
        }
    }
    if (!found.n) {
        fail("nothing quiet is behind a hall");
    }
    fits = found.p;
    picks = NEW(int, found.n);
    for (y = 0; y < high; y++) {                /* the original's own dots at its edge, that the first ones join */
        for (at = 0; at < OVER; at++) {
            x = on_left ? first + OVER - 1 - at : first + THERE - OVER + at;
            *side_dot(&laid, at, y) = is_quiet(two, dim, of, x, y) ? *side_dot(two, x, y) : 0;
        }
    }
    for (top = 0; top < high; top += STEP) {
        for (left = 0; left < wide; left += STEP) {
            int count = left ? MIN(PICKS, found.n) : found.n, best = 0, costs[PIECE][OVER], down[PIECE], across[PIECE];
            struct Place piece = { -1, -1 };

            if (left) {
                random_sample(chance, found.n, count, picks);
            }
            for (n = 0; n < count; n++) {
                struct Place p = fits[left ? picks[n] : n];
                int apart = 0, near = 0;

                for (b = 0; b < PIECE; b += 2) {
                    for (a = 0; a < PIECE; a += 2) {
                        int was = *side_dot(&laid, left + a, top + b);

                        apart += was ? apart_of(dim, was, *side_dot(two, p.x + a, p.y + b)) : 0;
                    }
                }
                for (a = MAX(0, used.n - RECENT); a < used.n; a++) {
                    near += abs(used.p[a].x - p.x) + abs(p.y - used.p[a].y) < 12;
                }
                apart += near * 60;
                if (piece.x < 0 || apart < best || (apart == best && (p.x < piece.x || (p.x == piece.x && p.y < piece.y)))) {
                    best = apart;
                    piece = p;
                }
            }
            *ADD(&used) = piece;
            for (b = 0; b < PIECE; b++) {
                for (a = 0; a < OVER; a++) {
                    costs[b][a] = squares_apart(dim, *side_dot(&laid, left + a, top + b),
                                                *side_dot(two, piece.x + a, piece.y + b));
                }
            }
            seam((const int (*)[OVER])costs, down);
            for (a = 0; a < PIECE; a++) {
                across[a] = -1;
                for (b = 0; b < OVER; b++) {
                    costs[a][b] = squares_apart(dim, *side_dot(&laid, left + a, top + b),
                                                *side_dot(two, piece.x + a, piece.y + b));
                }
            }
            if (top) {
                seam((const int (*)[OVER])costs, across);
            }
            for (b = 0; b < PIECE; b++) {
                for (a = 0; a < PIECE; a++) {
                    u8 *dot = side_dot(&laid, left + a, top + b);

                    if (!*dot || (a > down[b] && b > across[a])) {
                        *dot = *side_dot(two, piece.x + a, piece.y + b);
                    }
                }
            }
        }
    }
    for (y = 0; y < high; y++) {
        for (at = 0; at < out->wide; at++) {
            double light = MAX(0, 1 - (double)MAX(0, at - of->light) / of->fades);

            *side_dot(out, at, y) = (u8)dimmed(dim, *side_dot(&laid, OVER + at, y), light, at, y);
        }
    }
}

/* ---- the arms ---- */

/* Of each arm: the rows that it takes up at the edge, how far across it is there, and the points that its middle goes
 * through, from just inside the edge to its end: dots to the side, and rows. */
typedef struct Arm { int top, end, across, count; double points[10][2]; } Arm;
static const Arm arms_at[2][2] = {
    {                                           /* on the right */
        { 25, 38, 13, 10, { { -16, 32 }, { -8, 31 }, { 0, 31 }, { 36, 40 }, { 68, 72 }, { 86, 116 }, { 124, 150 }, { 176, 152 },
                            { 204, 126 }, { 196, 104 } } },
        { 68, 85, 12, 10, { { -16, 90 }, { -8, 84 }, { 0, 76.5 }, { 30, 44 }, { 70, 20 }, { 120, 22 }, { 164, 46 }, { 196, 44 },
                            { 222, 20 }, { 238, 14 } } }
    }, {                                        /* on the left */
        { 25, 38, 13, 10, { { -16, 32 }, { -8, 31 }, { 0, 31 }, { 40, 41 }, { 84, 72 }, { 136, 92 }, { 190, 80 }, { 226, 48 },
                            { 226, 18 }, { 206, 12 } } },
        { 68, 85, 12, 7, { { -16, 90 }, { -8, 84 }, { 0, 76.5 }, { 26, 46 }, { 46, 12 }, { 54, -30 }, { 56, -60 } } }
    }
};

typedef struct Way { double x, y, along_x, along_y; } Way;
typedef struct Ways { Way *p; int n, room; } Ways;

/* A smooth line through all the points but the first, in steps of half a dot or so, with its direction. */
static Ways curve(const Arm *arm)
{
    Ways line = { 0 };
    int n, step, axis;

    for (n = 0; n + 2 < arm->count; n++) {
        const double *before = arm->points[n], *one = arm->points[n + 1], *other = arm->points[n + 2];
        const double *after = arm->points[MIN(n + 3, arm->count - 1)];
        int steps = (int)(2.5 * (fabs(one[0] - other[0]) + fabs(one[1] - other[1]))) + 1;

        for (step = 0; step < steps; step++) {
            double t = (double)step / steps, place[2], way[2], size;

            for (axis = 0; axis < 2; axis++) {
                double a = before[axis], b = one[axis], c = other[axis], d = after[axis];

                place[axis] = b + t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a))) / 2;
                way[axis] = (c - a + t * (2 * (2 * a - 5 * b + 4 * c - d) + t * 3 * (3 * (b - c) + d - a))) / 2;
            }
            size = pow_py(way[0] * way[0] + way[1] * way[1], .5);
            size = size == 0 ? 1 : size;
            *ADD(&line) = (Way){ place[0], place[1], way[0] / size, way[1] / size };
        }
    }
    return line;
}

/* Layer 1: the arms that the original's edge cuts off, each with the dots across it that it has there. */
static void arms(const SidePic *one, bool on_left, SidePic *out)
{
    int wide = out->wide, high = out->high, edge = on_left ? 0 : THERE - 1, k, n, to_x, to_y;
    double *nearest = NEW(double, wide * high);

    for (k = 0; k < 2; k++) {
        const Arm *arm = &arms_at[on_left][k];
        Ways way = curve(arm);
        int dots = arm->end - arm->top;

        for (n = 0; n < wide * high; n++) {
            nearest[n] = 1e9;
        }
        for (n = 0; n < way.n; n++) {
            const Way *w = &way.p[n];
            double left = 1 - (double)n / (way.n - 1);
            double half = arm->across / 2.0 * MIN(1, .3 + 1.1 * left) * MIN(1, pow_py(left * 14, .5));

            for (to_y = MAX(0, (int)(w->y - half - 1)); to_y < MIN(high, (int)(w->y + half + 3)); to_y++) {
                for (to_x = MAX(0, (int)(w->x - half - 1)); to_x < MIN(wide, (int)(w->x + half + 3)); to_x++) {
                    double away_x = to_x + .5 - w->x, away_y = to_y + .5 - w->y, apart = away_x * away_x + away_y * away_y, aside;
                    double *least = &nearest[to_y * wide + to_x];

                    /* What is further along the arm than a dot's own place across it is another place's. */
                    if (fabs(away_x * w->along_x + away_y * w->along_y) > 1.2 || half <= 0) {
                        continue;
                    }
                    aside = (w->along_x * away_y - w->along_y * away_x) / half;
                    if (fabs(aside) <= 1 && apart < *least) {
                        *least = apart;
                        *side_dot(out, to_x, to_y) = *side_dot(one, edge,
                                                               arm->top + MIN(dots - 1, (int)((aside + 1) / 2 * dots)));
                    }
                }
            }
        }
    }
}

/* ---- what field_sides.c puts beside the places ---- */

/* Works out both sides from the edge outwards, and turns the left one round. */
static void both(SidePic *sides, SidePic *left, SidePic *right)
{
    SidePic round = turned(&sides[1], left->wide);

    copy(&round, left);
    copy(&sides[0], right);
}

static void two_sides(const SidePic *like, SidePic *sides)
{
    sides[0] = side_pic(like->wide, like->high, 0);
    sides[1] = side_pic(like->wide, like->high, 0);
}

static void court_layer(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    SidePic whole = side_whole_layer(side->maps, side->place, 0, NULL), one = side_pic(THERE, whole.high, 0), front[2], behind[2];
    int on_left;

    (void)picture;
    (void)none;
    copy(&whole, &one);
    two_sides(left, front);
    two_sides(left, behind);
    for (on_left = 0; on_left < 2; on_left++) {
        court(&one, side, on_left, &front[on_left], &behind[on_left]);
    }
    both(side->layers[0] == 0 ? front : behind, left, right);
}

static void machine_layer(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    SidePic one = side_whole_layer(side->maps, side->place, 0, NULL), two = side_whole_layer(side->maps, side->place, 1, NULL),
        sides[2];
    int on_left;

    (void)picture;
    (void)none;
    two_sides(left, sides);
    for (on_left = 0; on_left < 2; on_left++) {
        if (side->layers[0] == 0) {
            pillar(&one, &two, on_left, &sides[on_left]);
        } else {
            lay_void(&two, side, side->first * DOTS, on_left, &windows, &sides[on_left]);
        }
    }
    both(sides, left, right);
}

static void arms_layer(Side *side, const SidePic *picture, SidePic *left, SidePic *right, const void *none)
{
    int on_left, x, y;
    SidePic sides[2];

    (void)none;
    two_sides(left, sides);
    for (on_left = 0; on_left < 2; on_left++) {
        if (side->layers[0] == 0) {
            arms(picture, on_left, &sides[on_left]);
            continue;
        }
        lay_void(picture, side, 0, on_left, &rock, &sides[on_left]);
        /* The last rows of the map have nothing at all, which a fight's view shows, so there is nothing beside them. */
        for (y = 0; y < picture->high; y++) {
            bool any = false;

            for (x = 0; x < picture->wide; x++) {
                any |= *side_dot(picture, x, y) != 0;
            }
            if (!any) {
                memset(side_dot(&sides[on_left], 0, y), 0, (size_t)left->wide);
            }
        }
    }
    both(sides, left, right);
}

const SidePainted side_halls_painted[] = {
    { { 0x1DB }, 1, 0, false, 0, 15, 0, 15, arms_layer, NULL },
    { { 0x1DB }, 1, 1, false, 0, 15, 0, 15, arms_layer, NULL },
    { { 0x01B, 0x1B6 }, 2, 0, false, 0, 15, 0, 21, court_layer, NULL },
    { { 0x01B, 0x1B6 }, 2, 1, false, 0, 15, 0, 21, court_layer, NULL },
    { { 0x14B, 0x14D }, 2, 0, false, 0, 15, 0, 18, machine_layer, NULL },
    { { 0x14B, 0x14D }, 2, 1, false, 0, 15, 0, 18, machine_layer, NULL },
    { { 0x14C, 0x14E }, 2, 0, false, 16, 31, 0, 18, machine_layer, NULL },
    { { 0x14C, 0x14E }, 2, 1, false, 16, 31, 0, 18, machine_layer, NULL }
};
const int side_halls_painted_count = COUNT(side_halls_painted);
