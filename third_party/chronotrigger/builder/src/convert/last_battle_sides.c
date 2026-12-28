/* last_battle_sides.c: what stands beside the last battle's place, for windows that are wider than the original's screen.
 * (Beside the pictures that fade in over it: last_battle_eras.c.)
 *
 * The place is a burst of rays. Each ray is a wedge from the middle of the picture, and its colours go on by one of the
 * fourteen that run (scene_colour_sets) as the logarithm of the way from there, faster in one ray than in another. So the
 * rays at the picture's edge go on beyond it as they are. They would grow broader and broader: new ones begin between
 * them, each in a point, as they do in the picture itself. */
#include <math.h>

#include "last_battle_sides.h"

enum { WIDE = LAST_BATTLE_WIDE, HIGH = LAST_BATTLE_HIGH, RUNNING = 14 };
enum { SEEN = 224 };                            /* beside it, in a picture of 32:9 */
#define MIDDLE_X 127.5
#define MIDDLE_Y 111.5
#define EDGE 127.5
static const int palettes[2][2] = { { 7, 5 }, { 6, 7 } };       /* above and below the middle, on its left and right */
static const int first_of[8] = { [5] = 0, [6] = 4, [7] = 10 };  /* where in the set of colours each palette begins */

/* A dot's place in the round of colours. */
static int step_of(int dot) { return mod(dot % 16 - 1 + first_of[dot / 16], RUNNING); }
static int dot_of(int step, int palette) { return palette * 16 + 1 + mod(step - first_of[palette], RUNNING); }

/* `slant`: how many colours further one of the ray's edges is than the other, by the angle from its middle. */
typedef struct Ray { double first, pace, middle, slant; } Ray;
/* A new one: where it begins, where it has its whole width, and how wide it is there on both sides of its middle. */
typedef struct NewRay { double tip, whole, angle, before, after; Ray ray; } NewRay;

/* One side of the picture: `hand` is -1 for the left and 1 for the right. Angles are the ways down for one way across, so
 * that a ray's edges are straight lines through the middle. */
typedef struct Burst {
    const u8 *dots;
    int hand;
    Random chance;
    double edges[HIGH], paces[HIGH];            /* the angles between the rays at the edge; how fast all of them are */
    Ray rays[HIGH];
    int ray_count, pace_count;
    NewRay *new;
    int new_count;
} Burst;

typedef struct Line { double angle; int step; double pace; } Line;      /* a row at the edge; pace 0: it is not known */

static int ray_step(const Ray *ray, double log_far, double angle)
{
    return mod((int)floor(ray->first + ray->pace * log_far + ray->slant * (angle - ray->middle)), RUNNING);
}

static int seen(const Burst *b, double angle, double across)
{
    int x = (int)floor(MIDDLE_X + b->hand * across + 0.5), y = (int)floor(MIDDLE_Y + angle * across + 0.5);

    return step_of(b->dots[MIN(MAX(y, 0), HIGH - 1) * WIDE + MIN(MAX(x, 0), WIDE - 1)]);
}

/* How fast the colours go on in the ray at an angle, by its last stretch before the edge: as long as they only go on by one
 * each time. */
static double pace_of(const Burst *b, double angle)
{
    double stretch = sqrt(1 + angle * angle), high = 0, low = 0;
    int steps = 0, before = seen(b, angle, EDGE), n;

    for (n = 1; n < 100; n++) {
        double across = EDGE - n;
        int now = seen(b, angle, across);

        if (mod(before - now, RUNNING) == 1) {
            steps++;
            low = log_py((across + 0.5) * stretch);
            high = steps == 1 ? low : high;
        } else if (now != before) {
            break;
        }
        before = now;
    }
    return steps < 2 ? 0 : (double)(steps - 1) / (high - low);
}

/* How the colours go on from one of a ray's edges to the other, by its dots at the picture's edge. */
static double slant_of(const Line *group, int count, double pace)
{
    double angles[HIGH], plain[HIGH], above[HIGH], below[HIGH], middle, mean;
    int n, at = 0;

    if (count < 4) {
        return 0;
    }
    for (n = 0; n < count; n++) {
        at += n ? mod(group[n].step - group[n - 1].step + 7, RUNNING) - 7 : 0;
        angles[n] = group[n].angle;
        plain[n] = at - pace * log_py(sqrt(1 + group[n].angle * group[n].angle));
    }
    middle = sum_py(angles, count) / count;
    mean = sum_py(plain, count) / count;
    for (n = 0; n < count; n++) {
        above[n] = (angles[n] - middle) * (plain[n] - mean);
        below[n] = (angles[n] - middle) * (angles[n] - middle);
    }
    return sum_py(above, count) / sum_py(below, count);
}

static int by_size(const void *a, const void *b, void *none)
{
    double x = *(const double *)a, y = *(const double *)b;

    (void)none;
    return (x > y) - (x < y);
}

/* The rays that reach the edge. */
static void rays_at_edge(Burst *b)
{
    Line lines[HIGH];
    int y, from, end, n;

    for (y = 0; y < HIGH; y++) {
        double angle = (y - MIDDLE_Y) / EDGE;

        lines[y] = (Line){ angle, seen(b, angle, EDGE), pace_of(b, angle) };
        if (lines[y].pace != 0) {
            b->paces[b->pace_count++] = lines[y].pace;
        }
    }
    for (from = 0; from < HIGH; from = end) {
        double known[HIGH], pace, far, within = 0.5;
        int count = 0;
        Line of;

        for (end = from + 1; end < HIGH; end++) {
            const Line *one = &lines[end - 1], *other = &lines[end];
            int apart = mod(other->step - one->step + 7, RUNNING) - 7;

            if (apart > 1 || apart < -1
                || (one->pace != 0 && other->pace != 0 && fabs(log_py(one->pace / other->pace)) > 0.35)) {
                break;
            }
        }
        for (n = from; n < end; n++) {
            if (lines[n].pace != 0) {
                known[count++] = lines[n].pace;
            }
        }
        sort_py(known, count, sizeof *known, by_size, NULL);
        pace = count ? known[count / 2] : b->paces[random_below(&b->chance, b->pace_count)];
        of = lines[from + (end - from) / 2];
        far = EDGE * sqrt(1 + of.angle * of.angle);
        for (n = 1; n < 60; n++) {              /* As far into its step as the picture shows it at the edge. */
            if (seen(b, of.angle, EDGE - n) != of.step) {
                within = MIN(pace * log_py(EDGE / (EDGE - n + 0.5)), 0.95);
                break;
            }
        }
        b->rays[b->ray_count] = (Ray){ of.step + within - pace * log_py(far), pace, of.angle,
                                       slant_of(lines + from, end - from, pace) };
        b->edges[b->ray_count++] = lines[from].angle - 0.5 / EDGE;
    }
}

static int by_tip(const void *a, const void *b, void *none)
{
    double x = ((const NewRay *)a)->tip, y = ((const NewRay *)b)->tip;

    (void)none;
    return (x > y) - (x < y);
}

/* New rays, so that they stay as narrow as they are at the edge: where the picture is twice as wide there are twice as
 * many. */
static void grow(Burst *b, double across_most)
{
    double lowest = b->edges[0], highest = -b->edges[0], widths[HIGH], *places;
    int many, n;

    for (n = 0; n < b->ray_count; n++) {        /* of the rays at the edge, as angles */
        widths[n] = (n + 1 < b->ray_count ? b->edges[n + 1] : highest) - b->edges[n];
    }
    many = (int)((highest - lowest) / (sum_py(widths, b->ray_count) / b->ray_count) * 1.5);
    places = NEW(double, many);
    b->new = NEW(NewRay, many);
    b->new_count = many;
    for (n = 0; n < many; n++) {
        places[n] = (random_random(&b->chance) + n) / many;
    }
    random_shuffle(&b->chance, places, many, sizeof *places);
    for (n = 0; n < many; n++) {
        NewRay *ray = &b->new[n];
        double width, lean, pace, slant;

        /* Evenly by the logarithm, and so that some have begun just beyond the edge. */
        ray->tip = 129 * pow_py(across_most / 129, 0.9 * (n + random_random(&b->chance)) / many);
        ray->whole = ray->tip * random_uniform(&b->chance, 1.15, 1.7);
        width = widths[random_below(&b->chance, b->ray_count)];
        width = width * random_uniform(&b->chance, 0.5, 1) * pow_py(129 / ray->tip, 0.5);
        width = MAX(width, 5 / ray->whole);
        pace = b->paces[random_below(&b->chance, b->pace_count)];
        pace = pace * random_uniform(&b->chance, 0.85, 1.15);
        lean = random_uniform(&b->chance, 0.2, 0.8);
        ray->angle = lowest + (highest - lowest) * places[n];
        slant = random_below(&b->chance, 2) ? 1 : -1;
        slant = slant * random_uniform(&b->chance, 1, 3.5) / width;
        ray->before = width * lean;
        ray->after = width * (1 - lean);
        ray->ray = (Ray){ random_uniform(&b->chance, 0, RUNNING), pace, ray->angle, slant };
    }
    sort_py(b->new, many, sizeof *b->new, by_tip, NULL);
}

static int step_at(const Burst *b, double across, double down)
{
    double angle = down / across, far = log_py(hypot_py(across, down));
    int n;

    for (n = b->new_count - 1; n >= 0; n--) {
        const NewRay *ray = &b->new[n];

        if (across > ray->tip) {
            double share = MIN((across - ray->tip) / (ray->whole - ray->tip), 1);

            if (ray->angle - ray->before * share < angle && angle <= ray->angle + ray->after * share) {
                return ray_step(&ray->ray, far, angle);
            }
        }
    }
    for (n = b->ray_count - 1; n > 0 && b->edges[n] > angle; n--) {
    }
    return ray_step(&b->rays[n], far, angle);
}

static bool alike(int one, int other) { return mod(step_of(one) - step_of(other) + 1, RUNNING) <= 2; }

/* Where a ray is thinner than a dot, single dots of it are left: they take the colour of the dot above. */
static void without_specks(u8 *rows, int wide)
{
    const u8 *old = get_copy(rows, (size_t)(wide * HIGH));
    int x, y;

    for (y = 1; y < HIGH - 1; y++) {
        for (x = 1; x < wide - 1; x++) {
            const u8 *dot = old + y * wide + x;

            if (!alike(*dot, dot[-wide]) && !alike(*dot, dot[wide]) && !alike(*dot, dot[-1]) && !alike(*dot, dot[1])) {
                rows[y * wide + x] = (u8)dot_of(step_of(rows[(y - 1) * wide + x]), *dot / 16);
            }
        }
    }
}

void last_battle_sides_burst(const u8 *dots, int columns, u8 *left, u8 *right)
{
    int side, y, n;

    for (side = 0; side < 2; side++) {
        Burst *b = NEW(Burst, 1);
        u8 *rows = side ? right : left;

        b->dots = dots;
        b->hand = side ? 1 : -1;
        random_seed(&b->chance, side ? 8 : 3);
        rays_at_edge(b);
        grow(b, EDGE + MIN(columns, SEEN));
        for (y = 0; y < HIGH; y++) {
            int palette = palettes[y > MIDDLE_Y][side];

            for (n = 0; n < columns; n++) {
                rows[y * columns + (side ? n : columns - 1 - n)] = (u8)dot_of(step_at(b, 128.5 + n, y - MIDDLE_Y), palette);
            }
        }
        without_specks(rows, columns);
    }
}
