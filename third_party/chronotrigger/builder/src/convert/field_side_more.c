/* field_side_more.c: the sides of some more places, instead of what field_side_patches.c has for them: the hangar of the
 * Epoch, a cave of sand, the scaffold and the mast of the Blackbird, and the shafts of the Black Omen. The lines are made as
 * in that table, but most of them lay their tiles here. */
#include "field_side_more.h"

enum { DOTS = SIDE_DOTS, WIDE = 18 };

/* ---- the hangar ---- */

enum { HANGAR = 170 };
/* Its floor, plain: the columns and rows where the map has a tile of it. They fit in any order. */
static const u8 floor_tiles[][2] = {
    { 3, 6 }, { 4, 6 }, { 8, 6 }, { 9, 6 }, { 2, 8 }, { 3, 8 }, { 4, 8 }, { 6, 8 }, { 7, 8 }, { 8, 8 }, { 9, 8 }, { 6, 5 },
    { 7, 5 },
    { 3, 9 }, { 4, 9 }, { 0, 13 }, { 1, 13 }, { 2, 13 }, { 9, 13 }, { 12, 13 }, { 4, 7 }, { 13, 7 }, { 14, 7 }, { 11, 8 },
    { 14, 13 }
};
/* Column and row, and where they are from. */
static const s8 hangar_things[][4] = {
    { -1, 9, 15, 9 }, { -1, 10, 15, 10 }, { -1, 11, 15, 11 }, { -1, 12, 1, 6 }, { 16, 9, 0, 9 }, { 16, 10, 0, 10 },
    { 16, 11, 0, 10 },
    { 16, 12, 0, 10 }, { 16, 13, 0, 10 }, { 16, 14, 0, 10 }, { 16, 15, 0, 10 }, { -5, 12, 5, 3 }, { -5, 13, 5, 6 },
    { -5, 14, 5, 14 },
    { -5, 15, 5, 15 }, { 20, 11, 5, 3 }, { 20, 12, 5, 6 }, { 20, 13, 13, 9 }, { 20, 14, 13, 8 }, { 20, 15, 13, 12 }
};

/* The slanting walls go on outward and down, one map tile lower in each column, until the picture ends. The two boxes in the
 * floor at the edges get their other half, and a pipe lies there on either side. */
static void hangar(Side *side)
{
    int far, right, row, n;

    for (far = 1; far <= WIDE; far++) {
        for (right = 0; right < 2; right++) {
            int column = right ? 15 + far : -far, wall = right ? 15 : 0;

            for (row = 0; row < 16; row++) {
                int up = row - far;
                const u8 *of = floor_tiles[mod(column * 7 + row * 11 + column * row * 3 + row / 3, COUNT(floor_tiles))];

                if (up < 6) {
                    side_set_cell(side, column, row, HANGAR, up < 1 ? 0 : wall, up < 1 ? 0 : up);
                } else {
                    side_set_cell(side, column, row, HANGAR, of[0], of[1]);
                }
            }
        }
    }
    for (n = 0; n < COUNT(hangar_things); n++) {
        const s8 *of = hangar_things[n];

        side_set_cell(side, of[0], of[1], HANGAR, of[2], of[3]);
    }
}

/* ---- the scaffold under the Blackbird, and its mast ---- */

enum { SCAFFOLD = 50, WING = 171 };
/* the columns of the wide map that its edge goes on with */
static const u8 right_wing[WIDE] = { 29, 30, 29, 30, 29, 30, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40 };
static const u8 beams[][3] = {
    { 16, 6, 2 }, { 17, 5, 2 }, { 18, 6, 2 }, { 19, 5, 2 }, { 20, 6, 2 }, { 16, 9, 3 }, { 17, 10, 3 }, { 18, 6, 3 },
    { 19, 7, 3 }, { 20, 8, 3 }
};

/* The scaffold to its other end. From the wheels on there are the same bays as on the left: two columns that are open, three
 * of wood, the ends of the beams. Each tile is from a row as far down in the three of a storey. */
static void scaffold(Side *side)
{
    static const u8 upper[5] = { 9, 10, 6, 7, 8 }, middle[5] = { 11, 9, 10, 7, 8 }, lower[5] = { 0, 8, 9, 10, 0 };
    int n, row, column;

    for (n = 0; n < WIDE; n++) {
        for (row = 0; row < 5; row++) {
            if (row < 2 || n > 6) {
                side_set_cell(side, 16 + n, row, WING, right_wing[n], 24 + row);
            }
        }
    }
    for (n = 0; n < COUNT(beams); n++) {
        side_set_cell(side, beams[n][0], beams[n][2], SCAFFOLD, beams[n][1], beams[n][2]);
    }
    for (row = 4; row < 32; row++) {
        int near = row < 10 ? row + 3 : row - 3;
        const u8 *bays = row < 19 ? upper : row < 22 ? middle : lower;

        if (row >= 22) {
            side_set_cell(side, 16, row, SCAFFOLD, 14, 4 + (row - 22) % 12);
            near = row > 24 ? row - 3 : row + 3;
        }
        for (n = 0; n < 5; n++) {
            if (bays[n]) {
                side_set_cell(side, 16 + n, row, SCAFFOLD, bays[n], near);
            }
        }
    }
    for (row = 0; row < 5; row++) {
        for (column = -1; column < 4; column++) {
            side_set_cell(side, column - 4, row, WING, column + 9, row + 24);
        }
    }
}

/* A map tile of the place's first layer once more, left for right. */
static void turned(Side *side, int column, int row, int from_column, int from_row)
{
    static const int cells[4] = { 1, 0, 3, 2 };
    const SideLook *look = side_look(side, 0, from_column, from_row);
    SideLook *new = side_new_look(side, 0, column, row);
    int x, y;

    for (y = 0; y < DOTS; y++) {
        for (x = 0; x < DOTS; x++) {
            new->dots[y][x] = look->dots[y][DOTS - 1 - x];
        }
    }
    for (x = 0; x < 4; x++) {
        new->cells[x] = look->cells[cells[x]];
        new->cells[x].across = !new->cells[x].across;
    }
}

/* The ends of the beams on the right are those on the left. They stand out less the further down they are. */
static void beam_ends(Side *side)
{
    int row, far;

    turned(side, 21, 2, 4, 2);
    turned(side, 22, 2, 3, 2);
    turned(side, 21, 3, 5, 3);
    turned(side, 22, 3, 4, 3);
    for (row = 4; row < 13; row++) {
        for (far = 0; far < 3; far++) {
            turned(side, 21 + far, row, 5 - far, row);
        }
    }
    for (row = 13; row < 22; row++) {
        turned(side, 21, row, 5, row);
    }
    for (row = 22; row < 32; row++) {
        turned(side, 20, row, 7, row);
    }
}

/* ---- the cave of sand ---- */

enum {
    PIT = 112, CAVE = 43, NEXT_CAVE = 22,       /* this one, and those whose sand goes on beside it */
    ROCK_TOP = 176, ROCK_FOOT = 240, ROCK_END = 27,     /* rows of dots, and how far the rock goes on */
    ROCK_FROM = 117, ROCK_LOWER = 95            /* its other half in that cave: column, how much lower */
};

static bool is_sand(int number) { return (number >= 295 && number < 299) || (number >= 311 && number < 315); }

/* Sand with its ripples as the two caves next door have it. Where those have walls it lies plain. */
static void sand(Side *side)
{
    int n, row;

    for (n = 0; n < 2 * side->columns; n++) {
        int column = side_beside(side, n);
        bool right = column > side->last;

        for (row = side->top; row < side->top + side->rows; row++) {
            SideSource source = { right ? NEXT_CAVE : CAVE, right ? column - side->last + 5 : column - side->first + 25,
                                  row + 8, 0 };

            if (side_number(side, 0, source) || !is_sand(side_number(side, 1, source))) {
                source = (SideSource){ PIT, mod(column, 16), row % 16 ? 14 + row % 2 : 0, 0 };
                if (side_number(side, 0, source)) {
                    source.column = mod(column, 8) + 5;
                }
            }
            side_set_cell(side, column, row, source.layout, source.column, source.row);
        }
    }
}

static int rock_dot(Side *side, int layout, int x, int y)
{
    return side_look_of(side, 0, (SideSource){ layout, x / DOTS, y / DOTS, 0 })->dots[y % DOTS][x % DOTS];
}

/* The rock at the edge gets its other half: that of a rock next door which goes on best with it, as high as this one and
 * rounded off, with the dark ragged top that this one has. */
static void rock(Side *side)
{
    enum { COLUMNS = (ROCK_END + DOTS - 1) / DOTS, ROWS = (ROCK_FOOT - ROCK_TOP) / DOTS };
    SidePic dots = side_pic(COLUMNS * DOTS, ROWS * DOTS, 0);
    int n, y, column, row;

    for (n = 0; n < ROCK_END; n++) {
        int like = 255 - n % 15, ragged = ROCK_TOP, top;

        while (!rock_dot(side, PIT, like, ragged)) {
            if (++ragged == ROCK_FOOT) {
                fail("the rock in the cave of sand is not there");
            }
        }
        top = ragged + (int)round_py(20 * pow_py((double)n / ROCK_END, 3));
        for (y = top; y < ROCK_FOOT; y++) {
            int own = rock_dot(side, CAVE, ROCK_FROM + n, y + ROCK_LOWER);

            *side_dot(&dots, n, y - ROCK_TOP) = (u8)(own && y - top < 5 ? rock_dot(side, PIT, like, ragged + y - top) : own);
        }
    }
    for (column = 0; column < COLUMNS; column++) {
        for (row = 0; row < ROWS; row++) {
            const SideLook *like = side_look_of(side, 0, (SideSource){ PIT, 15, ROCK_TOP / DOTS + row, 0 });
            SideLook *look = side_new_look(side, 0, side->last + 1 + column, ROCK_TOP / DOTS + row);

            for (y = 0; y < DOTS; y++) {
                memcpy(look->dots[y], side_dot(&dots, column * DOTS, row * DOTS + y), DOTS);
            }
            for (n = 0; n < 4; n++) {
                look->cells[n] = side_own_dots(like->cells[n].high);
            }
        }
    }
}

/* ---- the shafts of the Black Omen ---- */

enum { SHAFT = 180, TALL_SHAFT = 181 };
enum { STOREY = 4, MOST_PARTS = WIDE, NO_MASK = -1 };   /* rows of map tiles */
/* What the wall is built of: for each of the four rows, the layout, the first column and the row; and how wide it is. */
enum { BAY, OTHER_BAY, TURNED_BAY, PIPE, MASK };
static const struct { s16 rows[STOREY][3]; int wide; } wall_parts[] = {
    [BAY] = { { { SHAFT, 4, 19 }, { SHAFT, 4, 20 }, { SHAFT, 4, 21 }, { SHAFT, 4, 22 } }, 2 },
    [OTHER_BAY] = { { { SHAFT, 4, 23 }, { SHAFT, 4, 24 }, { SHAFT, 4, 25 }, { SHAFT, 4, 26 } }, 2 },
    [TURNED_BAY] = { { { SHAFT, 9, 19 }, { SHAFT, 9, 20 }, { SHAFT, 9, 21 }, { SHAFT, 9, 22 } }, 2 },
    [PIPE] = { { { SHAFT, 8, 19 }, { SHAFT, 8, 20 }, { SHAFT, 8, 21 }, { SHAFT, 8, 22 } }, 1 },
    [MASK] = { { { TALL_SHAFT, 7, 9 }, { TALL_SHAFT, 7, 10 }, { SHAFT, 9, 20 }, { SHAFT, 6, 2 } }, 2 }
};
typedef struct Storey { int part[MOST_PARTS], at[MOST_PARTS], n; } Storey;     /* the parts with their columns */

/* One storey of the wall from the corner on. No part stands under one like it, and no more than two pipes stand side by
 * side. */
static Storey storey(Random *chance, const Storey *above, int mask)
{
    static const u8 choices[7] = { BAY, BAY, OTHER_BAY, TURNED_BAY, TURNED_BAY, PIPE, PIPE };

    for (;;) {
        Storey s = { .n = 0 };
        int at = 0, same = 0, pipes = 0, n, k;
        bool masked = false, in_line = false;

        while (at < WIDE) {
            int part = choices[random_below(chance, 7)];

            if (mask != NO_MASK && (at == mask || at == mask + 1) && !masked) {
                part = MASK;
                masked = true;
            }
            s.part[s.n] = part;
            s.at[s.n++] = at;
            at += wall_parts[part].wide;
        }
        for (n = 0; n < s.n; n++) {
            pipes += s.part[n] == PIPE;
            in_line |= n + 2 < s.n && s.part[n] == s.part[n + 1] && s.part[n] == s.part[n + 2];
            for (k = 0; k < above->n; k++) {
                same += above->part[k] == s.part[n] && above->at[k] == s.at[n];
            }
        }
        if (at == WIDE && same < 2 && !in_line && 2 < pipes && pipes < 7) {
            return s;
        }
    }
}

/* Beside the slanting walls the shaft's wall faces us again, storey over storey, each with its bays, pipes and here and
 * there a mask in an order of its own. `first`: the row where a storey begins. */
static void shaft(Side *side, int first, int seed)
{
    size_t m = mark();
    Random *chance = NEW(Random, 1);
    int way, n, k, down, across;

    for (way = 0; way < 2; way++) {
        int edge = way ? 16 : -WIDE;
        Storey s = { .n = 0 };

        random_seed(chance, seed + way);
        for (n = 0; n < side->rows / STOREY; n++) {
            int mask = n % 3 == way ? random_range(chance, 1, 13) : NO_MASK;

            s = storey(chance, &s, mask);
            for (k = 0; k < s.n; k++) {
                for (down = 0; down < STOREY; down++) {
                    const s16 *of = wall_parts[s.part[k]].rows[down];

                    for (across = 0; across < wall_parts[s.part[k]].wide; across++) {
                        side_set_cell(side, edge + s.at[k] + across, (first + n * STOREY + down) % side->rows, of[0],
                                      of[1] + across, of[2]);
                    }
                }
            }
        }
    }
    release(m);
}

static void first_shaft(Side *side) { shaft(side, 1, 7); }
static void second_shaft(Side *side) { shaft(side, 3, 21); }
static void third_shaft(Side *side) { shaft(side, 3, 41); }

static const SidePatch mast[] = { { 171, 16, 32, 16, 32, 6, 16 } };

const SideLine side_more_lines[] = {
    { { 0x16F }, 1, 1, { 2 }, 0, 15, 0, 16, WIDE, { -1, 0, 0 }, 0, NULL, hangar },
    { { 0x16F }, 1, 1, { 3 }, 0, 15, 0, 16, WIDE, { HANGAR, 0, 0 }, 0, NULL, NULL },
    { { 0x16F }, 1, 1, { 3 }, 16, 31, 0, 16, WIDE, { HANGAR, 16, 0 }, 0, NULL, NULL },
    { { 0x09F }, 1, 3, { 1, 2, 3 }, 16, 31, 1, 14, WIDE, { PIT, 0, 0 }, 0, NULL, NULL },
    { { 0x16A }, 1, 1, { 1 }, 0, 15, 0, 32, WIDE, { SCAFFOLD, 0, 3 }, 0, NULL, scaffold },
    { { 0x16D }, 1, 1, { 1 }, 0, 15, 32, 16, WIDE, { WING, 3, 6 }, 1, mast, NULL },
    { { 0x063, 0x19B, 0x1A1, 0x1A2 }, 4, 2, { 1, 2 }, 0, 15, 0, 48, WIDE, { -1, 0, 0 }, 0, NULL, first_shaft },
    { { 0x064, 0x1A0 }, 2, 1, { 1 }, 0, 15, 0, 32, WIDE, { SHAFT, 11, 25 }, 0, NULL, NULL },
    { { 0x064, 0x1A0 }, 2, 1, { 2 }, 0, 15, 0, 32, WIDE, { -1, 0, 0 }, 0, NULL, second_shaft },
    { { 0x065 }, 1, 1, { 1 }, 0, 15, 0, 32, WIDE, { 184, 11, 25 }, 0, NULL, NULL },
    { { 0x065 }, 1, 1, { 2 }, 0, 15, 0, 32, WIDE, { -1, 0, 0 }, 0, NULL, third_shaft }
};
const int side_more_line_count = COUNT(side_more_lines);

bool side_more_as_laid(int place)
{
    return place == 0x09F || place == 0x16A || place == 0x16D || (place >= 0x063 && place <= 0x065);
}

void side_more_finish(Side *side)
{
    if (side->place == 0x09F && side_has(side, 0)) {
        sand(side);
        rock(side);
    }
    if (side->place == 0x16A && side_has(side, 0)) {
        beam_ends(side);
    }
}
