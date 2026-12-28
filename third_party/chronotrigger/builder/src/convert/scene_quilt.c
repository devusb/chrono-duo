/* scene_quilt.c: long strips of clouds, hills and houses from the short ones of the cartridge, for a wide window. No part
 * itself.
 *
 * A strip on a horizon comes round after 64 to 128 dots. `quilt` lays pieces of it over each other, each from another
 * place of the art and at another height, and cuts every two of them apart along the line on which they differ least: it
 * winds down between the clouds, and no edge is seen. What stands out, and would be known again, is let in seldom. What
 * goes where is by chance, but the same each time. */
#include <stdio.h>

#include "scene_quilt.h"

enum {
    BARE = 60,                                  /* how different a dot is from none */
    TRIES = 60,
    DRAWS = 100,                                /* drawn at most for each that is tried: most may not come where they would */
    NOT_YET = -0x40000000
};

typedef struct Work {
    const Quilt *q;
    u8 (*differ)[256];                          /* how different two dots are */
    int *sums[2];
    s8 *ways;                                   /* for each row and dot, how far aside the way from above comes from */
} Work;

/* How different two colours are. */
static int differ(int one, int other)
{
    int at, sum = 0;

    if (one < 0 || other < 0) {
        return one < 0 && other < 0 ? 0 : BARE;
    }
    for (at = 0; at < 15; at += 5) {
        int off = (one >> at & 31) - (other >> at & 31);

        sum += off < 0 ? -off : off;
    }
    return sum;
}

/* The way from the top to the bottom between two pieces of `overlap` columns that costs least, one dot aside in a row at
 * most: its price, and for each row the first dot that belongs to the right piece (`cuts`, or NULL). */
static int seam(const Work *w, const u8 *left, const u8 *right, int *cuts)
{
    int wide = w->q->overlap, high = w->q->high, row, x, at = 0, price;
    int *sums = w->sums[0], *next = w->sums[1];

    for (x = 0; x < wide; x++) {
        sums[x] = w->differ[left[x * high]][right[x * high]];
    }
    for (row = 1; row < high; row++) {
        s8 *way = w->ways + row * wide;
        int *turn;

        for (x = 0; x < wide; x++) {
            int least = sums[x], from = 0;      /* straight down before aside, the left before the right */

            if (x > 0 && sums[x - 1] < least) {
                least = sums[x - 1];
                from = -1;
            }
            if (x + 1 < wide && sums[x + 1] < least) {
                least = sums[x + 1];
                from = 1;
            }
            way[x] = (s8)from;
            next[x] = least + w->differ[left[x * high + row]][right[x * high + row]];
        }
        turn = sums;
        sums = next;
        next = turn;
    }
    for (x = 1; x < wide; x++) {
        if (sums[x] < sums[at]) {
            at = x;
        }
    }
    price = sums[at];
    if (cuts != NULL) {
        for (row = high - 1; row >= 0; row--) {
            cuts[row] = at;
            if (row > 0) {
                at += w->ways[row * wide + at];
            }
        }
    }
    return price;
}

/* Lays the right piece over the left one, from the cuts on. */
static void join(const Quilt *q, u8 *left, const u8 *right, const int *cuts)
{
    int x, row;

    for (x = 0; x < q->overlap; x++) {
        for (row = 0; row < q->high; row++) {
            if (x >= cuts[row]) {
                left[x * q->high + row] = right[x * q->high + row];
            }
        }
    }
}

/* Whether something would come again too soon. `found`: where each that comes seldom would be, or NOT_YET. */
static bool comes_too_soon(const Quilt *q, int x, int wide, int at, const int *last_at, const int *began, int *found)
{
    int n, turn;

    for (n = 0; n < q->seldom_count; n++) {
        const Seldom *one = &q->seldom[n];

        found[n] = NOT_YET;
        for (turn = 0; turn <= q->art_wide; turn += q->art_wide) {
            int first = one->first + turn, end = one->end + turn, here = at + first - x;

            if (x >= end || x + wide <= first) {
                continue;
            }
            /* a part of it is no better than all of it: it is cut off in its middle */
            if (x > first || x + wide < end) {
                return true;
            }
            if (last_at[n] != NOT_YET && here - last_at[n] < one->apart) {
                return true;
            }
            if (began[n] != NOT_YET && here + one->apart > q->length + began[n]) {
                return true;
            }
            found[n] = here;
        }
    }
    return false;
}

Strip quilt(const Quilt *q)
{
    int high = q->high, overlap = q->overlap, length = q->length, seldom = q->seldom_count, a, b, x, row, n;
    int most_wide = q->end + 2 * overlap, count = 0;            /* columns that are there */
    u8 *out, *art, *new, *best_new;
    int *taken = NEW(int, q->art_wide), *last_at = NEW(int, seldom), *began = NEW(int, seldom);
    int *found = NEW(int, seldom), *best_found = NEW(int, seldom), *cuts = NEW(int, high), *best_cuts = NEW(int, high);
    Work w = { q, get(256 * 256), { NEW(int, overlap), NEW(int, overlap) }, NEW(s8, high * overlap) };
    Random chance;
    Strip strip = { NULL, length, high };

    random_seed(&chance, q->number);
    for (a = 0; a < 256; a++) {
        for (b = 0; b < 256; b++) {
            w.differ[a][b] = (u8)differ(q->colour_of[a], q->colour_of[b]);
        }
    }
    /* all of the art at every height, its first columns once more behind the last */
    art = NEW(u8, q->height_count * (q->art_wide + most_wide) * high);
    for (n = 0; n < q->height_count; n++) {
        for (x = 0; x < q->art_wide + most_wide; x++) {
            u8 *column = art + (n * (q->art_wide + most_wide) + x) * high;

            if (x < q->art_wide) {
                q->piece(q->ctx, x, q->heights[n], column);
            } else {
                memcpy(column, column - q->art_wide * high, (size_t)high);
            }
        }
    }
    for (n = 0; n < seldom; n++) {
        last_at[n] = began[n] = NOT_YET;
    }
    out = NEW(u8, (length + overlap + most_wide) * high);

    while (count == 0 || count < length + overlap) {
        int tried = 0, draw, at = count == 0 ? 0 : count - overlap, best_x = 0, best_wide = 0;
        double best = 0;

        breathe();
        best_new = NULL;
        for (draw = 0; draw < DRAWS * TRIES && tried < TRIES; draw++) {
            int wide = random_range(&chance, q->least, q->end) + 2 * overlap;
            int height, sum = 0;
            double price = 0;

            x = random_below(&chance, q->art_wide);
            height = random_below(&chance, q->height_count);
            if (comes_too_soon(q, x, wide, at, last_at, began, found)) {
                continue;
            }
            tried++;
            new = art + (height * (q->art_wide + most_wide) + x) * high;
            if (count) {
                price = seam(&w, out + at * high, new, cuts);
            }
            if (at + wide >= length + overlap) {                /* the last one: how well it leads back to the beginning */
                price += seam(&w, new + (length - at) * high, out, NULL);
            }
            for (n = 0; n < wide; n++) {
                sum += taken[(x + n) % q->art_wide];
            }
            price += (double)(q->plainly * sum) / wide;
            if (best_new == NULL || price < best) {
                int *turn = cuts;

                cuts = best_cuts;
                best_cuts = turn;
                turn = found;
                found = best_found;
                best_found = turn;
                best = price;
                best_new = new;
                best_x = x;
                best_wide = wide;
            }
        }
        if (best_new == NULL) {
            fail("nothing of the art may come here");
        }
        if (count == 0) {
            memcpy(out, best_new, (size_t)(best_wide * high));
        } else {
            join(q, out + at * high, best_new, best_cuts);
            memcpy(out + count * high, best_new + overlap * high, (size_t)((best_wide - overlap) * high));
        }
        count = at + best_wide;
        for (n = 0; n < seldom; n++) {
            if (best_found[n] != NOT_YET) {
                last_at[n] = best_found[n];
                began[n] = began[n] == NOT_YET ? best_found[n] : began[n];
            }
        }
        for (n = 0; n < best_wide; n++) {
            taken[(best_x + n) % q->art_wide]++;
        }
    }
    /* the end runs over into the beginning */
    seam(&w, out + length * high, out, cuts);
    join(q, out + length * high, out, cuts);
    memcpy(out, out + length * high, (size_t)(overlap * high));
    strip.dots = NEW(u8, length * high);
    for (row = 0; row < high; row++) {
        for (x = 0; x < length; x++) {
            strip.dots[row * length + x] = out[x * high + row];
        }
    }
    return strip;
}

void quilt_lowered(void *ctx, int x, int height, u8 *column)
{
    const Strip *strip = ctx;
    int row;

    for (row = 0; row < strip->high; row++) {
        column[row] = row < height ? 0 : strip->dots[(row - height) * strip->wide + x];
    }
}

static const char *tiles_of(const char *name, char *out)
{
    if (strlen(name) + 6 >= NAME_BYTES) {
        fail("section name too long: %s", name);
    }
    snprintf(out, NAME_BYTES, "%s_tiles", name);
    return out;
}

void pack_strip(Pack *pack, const char *name, const Strip *strip, int palette, int colours)
{
    Blocks numbers = { 0 };
    Bytes tiles = { 0 }, cells = { 0 };
    u8 tile[64] = { 0 };
    char of[NAME_BYTES];
    int top, left, n;

    block_number(&numbers, tile, 64);
    for (top = 0; top < strip->high; top += 8) {
        for (left = 0; left < strip->wide; left += 8) {
            for (n = 0; n < 64; n++) {
                tile[n] = (u8)(strip->dots[(top + n / 8) * strip->wide + left + n % 8] % colours);
            }
            put_u16(&cells, block_number(&numbers, tile, 64));
            put_u8(&cells, palette);
            put_zeros(&cells, 3);
        }
    }
    for (n = 0; n < numbers.n; n++) {
        put_bytes(&tiles, numbers.p[n].data, 64);
    }
    pack_bytes(pack, tiles_of(name, of), &tiles, 64);
    pack_bytes(pack, name, &cells, 6);
}

void share_strip(const char *name)
{
    char of[NAME_BYTES];

    share(tiles_of(name, of));
    share(name);
}
