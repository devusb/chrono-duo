/* field_side_scatter.c: more of a sky that has things on it apart from each other, clouds or stars: each is taken from the
 * original's picture as a whole and put somewhere else, some of them into each other, so that they have new shapes. */
#include <stdlib.h>

#include "field_side_scatter.h"

typedef struct Dot { int x, y, dot; } Dot;
typedef struct Thing { Dot *p; int n, room; } Thing;    /* round its middle */
typedef struct Things { Thing *p; int n, room, sky; } Things;

static int most_of(const SidePic *picture)
{
    int many[256] = { 0 }, best = 0, n;

    for (n = 0; n < picture->wide * picture->high; n++) {
        many[picture->dots[n]]++;
    }
    for (n = 1; n < 256; n++) {
        best = many[n] > many[best] ? n : best;
    }
    return best;
}

/* The things on a picture that goes round. What is nearer to each other than `apart` dots belongs together. */
static Things things_of(const SidePic *picture, int apart)
{
    int high = picture->high, wide = picture->wide, start_x, start_y, n, right, down;
    Things things = { .sky = most_of(picture) };
    u8 *left = get((size_t)(wide * high));
    Thing reach = { 0 };

    for (n = 0; n < wide * high; n++) {
        left[n] = picture->dots[n] != things.sky;
    }
    for (start_x = 0; start_x < wide; start_x++) {
        for (start_y = 0; start_y < high; start_y++) {
            Thing found = { 0 };
            int from_x = start_x, end_x = start_x, from_y = start_y, end_y = start_y;

            if (!left[start_y * wide + start_x]) {
                continue;
            }
            left[start_y * wide + start_x] = 0;
            *ADD(&found) = (Dot){ start_x, start_y, 0 };
            reach.n = 0;
            *ADD(&reach) = found.p[0];
            while (reach.n) {
                Dot at = reach.p[--reach.n];

                for (down = -apart; down <= apart; down++) {
                    for (right = -apart; right <= apart; right++) {
                        Dot next = { at.x + right, at.y + down, 0 };
                        u8 *there = &left[mod(next.y, high) * wide + mod(next.x, wide)];

                        if (*there) {
                            *there = 0;
                            *ADD(&reach) = next;
                            *ADD(&found) = next;
                        }
                    }
                }
            }
            for (n = 0; n < found.n; n++) {
                from_x = MIN(from_x, found.p[n].x);
                end_x = MAX(end_x, found.p[n].x);
                from_y = MIN(from_y, found.p[n].y);
                end_y = MAX(end_y, found.p[n].y);
            }
            for (n = 0; n < found.n; n++) {
                Dot *dot = &found.p[n];

                dot->dot = *side_dot(picture, mod(dot->x, wide), mod(dot->y, high));
                dot->x -= floor_div(from_x + end_x, 2);
                dot->y -= floor_div(from_y + end_y, 2);
            }
            *ADD(&things) = found;
        }
    }
    return things;
}

/* What of the picture's things comes into the new part, where these stand at its edge. */
static Thing reaching_over(const SidePic *picture, int sky, int apart, int wide)
{
    int high = picture->high, there = picture->wide, half = there / 2, side, x, y, right, down;
    Thing over = { 0 }, reach = { 0 };

    for (side = 0; side < 2; side++) {
        bool on_left = side == 0;
        u8 *seen = get((size_t)(half * high));  /* by how far it is from the edge */

        for (y = 0; y < high; y++) {
            x = on_left ? there - 1 : 0;
            if (*side_dot(picture, x, y) != sky) {
                *ADD(&reach) = (Dot){ x, y, 0 };
            }
        }
        while (reach.n) {                       /* from the edge on into the picture's other end */
            Dot at = reach.p[--reach.n];

            for (right = -apart; right <= apart; right++) {
                for (down = -apart; down <= apart; down++) {
                    Dot next = { at.x + right, mod(at.y + down, high), 0 };
                    int far = on_left ? next.x - there : -1 - next.x;

                    if (far >= 0 && far < half && !seen[far * high + next.y]
                        && *side_dot(picture, mod(next.x, there), next.y) != sky) {
                        seen[far * high + next.y] = 1;
                        *ADD(&reach) = next;
                    }
                }
            }
        }
        for (x = 0; x < half; x++) {
            int far = on_left ? x : half - 1 - x;

            for (y = 0; y < high; y++) {
                if (seen[far * high + y]) {
                    int to_x = on_left ? far : wide - 1 - far;

                    *ADD(&over) = (Dot){ to_x, y, *side_dot(picture, on_left ? far : there - 1 - far, y) };
                }
            }
        }
    }
    return over;
}

SidePic side_scatter_clusters(const SidePic *picture, int wide, const int *bright)
{
    enum { STEP = 16 };
    static const int sizes[8] = { 0, 0, 2, 2, 3, 4, 5, 9 };
    int high = picture->high, n, i, right, down, covered = 0, filled = 0;
    Things things = things_of(picture, 1);
    SidePic rows = side_pic(wide, high, things.sky);
    Thing over = reaching_over(picture, things.sky, 1, wide);
    const Thing *disc = NULL;
    Random *chance = NEW(Random, 1);
    double enough;

    for (n = 0; n < things.n; n++) {
        if (things.p[n].n > STEP * STEP && (disc == NULL || things.p[n].n < disc->n)) {
            disc = &things.p[n];
        }
    }
    if (disc == NULL) {
        fail("no disc is in a pattern of shade");
    }
    random_seed(chance, 1);
    for (n = 0; n < over.n; n++) {
        *side_dot(&rows, over.p[n].x, over.p[n].y) = (u8)over.p[n].dot;
        covered++;
    }
    for (n = 0; n < picture->wide * high; n++) {
        filled += picture->dots[n] != things.sky;
    }
    enough = (double)((s64)filled * wide) / picture->wide;
    while (covered < enough) {
        int x = random_range(chance, STEP, wide - STEP), y = random_below(chance, high), near = 0, all = 0, more;
        struct { int x, y; } cluster[10];
        int count = 1;

        for (right = -40; right < 41; right += 8) {
            for (down = -40; down < 41; down += 8) {
                near += *side_dot(&rows, MAX(0, MIN(wide - 1, x + right)), mod(y + down, high)) != things.sky;
                all++;
            }
        }
        if (near > all / 6) {
            covered++;                          /* (so that it ends) */
            continue;
        }
        cluster[0].x = x;
        cluster[0].y = y;
        for (more = sizes[random_below(chance, 8)]; more > 0; more--) {
            int from = random_below(chance, count);

            cluster[count].x = cluster[from].x + (random_below(chance, 3) - 1) * STEP;
            cluster[count].y = cluster[from].y + (random_below(chance, 2) ? STEP : -STEP);
            count++;
        }
        for (n = 0; n < count; n++) {
            for (i = 0; i < disc->n && STEP <= cluster[n].x && cluster[n].x < wide - STEP; i++) {
                const Dot *dot = &disc->p[i];
                u8 *there = side_dot(&rows, mod(cluster[n].x + dot->x, wide), mod(cluster[n].y + dot->y, high));

                covered += *there == things.sky;
                if (bright[dot->dot] > bright[*there]) {
                    *there = (u8)dot->dot;
                }
            }
        }
    }
    return rows;
}

typedef struct Work {
    const SideScatter *how;
    const int *bright;
    SidePic rows;
    u8 *taken;
    Random random;
} Work;

/* A thing somewhere, if there is room for it in so many tries. `last`: where it was put before, or -1. */
static void put(Work *w, const Thing *thing, int *last, int tries, bool over)
{
    int wide = w->rows.wide, high = w->rows.high, room = w->how->room, n, far;

    while (tries-- > 0) {
        int x = random_below(&w->random, wide), y = random_below(&w->random, high), hits = 0;

        if (*last >= 0 && abs(*last - x) < wide / 3) {
            continue;
        }
        for (n = 0; n < thing->n && room <= x + thing->p[n].x && x + thing->p[n].x < wide - room; n++) {
            hits += w->taken[mod(y + thing->p[n].y, high) * wide + x + thing->p[n].x];
        }
        if (n < thing->n || (over ? !(thing->n / 8 < hits && hits < thing->n / 2) : hits > 0)) {
            continue;
        }
        for (n = 0; n < thing->n; n++) {
            int at = x + thing->p[n].x, row = mod(y + thing->p[n].y, high), dot = thing->p[n].dot;
            u8 *there = side_dot(&w->rows, at, row);

            if (w->bright[dot] > w->bright[*there]) {
                *there = (u8)dot;
            }
            for (far = -room; far <= room; far++) {
                w->taken[row * wide + MIN(wide - 1, MAX(0, at + far))] = 1;
                w->taken[mod(row + far, high) * wide + at] = 1;
            }
        }
        *last = x;
        return;
    }
}

SidePic side_scatter(const SidePic *picture, int wide, const int *bright, const SideScatter *how)
{
    enum { APART = 2 };
    int high = picture->high, there = picture->wide, n, x, turns, count = 0;
    Things things = things_of(picture, APART);
    Thing over = reaching_over(picture, things.sky, APART, wide);
    int *big = NEW(int, things.n), *little = NEW(int, things.n), *last = NEW(int, things.n), big_count = 0, little_count = 0,
        *order;
    Work *w = NEW(Work, 1);

    w->how = how;
    w->bright = bright;
    w->rows = side_pic(wide, high, things.sky);
    w->taken = get((size_t)(wide * high));
    random_seed(&w->random, how->chance);
    for (n = 0; n < over.n; n++) {
        *side_dot(&w->rows, over.p[n].x, over.p[n].y) = (u8)over.p[n].dot;
        for (x = MAX(0, over.p[n].x - how->room); x < MIN(wide, over.p[n].x + how->room + 1); x++) {
            w->taken[over.p[n].y * wide + x] = 1;
        }
    }
    for (n = 0; n < things.n; n++) {
        last[n] = -1;
        if (things.p[n].n >= how->small) {
            big[big_count++] = n;
        } else {
            little[little_count++] = n;
        }
    }
    if (!big_count) {
        fail("no thing is in a sky");
    }
    turns = MAX(1, (int)round_py((double)wide / there * big_count));
    order = NEW(int, turns + big_count);
    while (count < turns) {
        random_sample(&w->random, big_count, big_count, order + count);
        count += big_count;
    }
    for (n = 0; n < turns; n++) {
        int which = big[order[n]];

        put(w, &things.p[which], &last[which], 400, random_random(&w->random) < how->joined);
    }
    for (n = (int)round_py((double)wide / there * little_count); n > 0; n--) {
        int which = little[random_below(&w->random, little_count)];

        put(w, &things.p[which], &last[which], 60, false);
    }
    return w->rows;
}
