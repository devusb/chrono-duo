/* field_side_rooms.c: the maps that have many rooms, with dark between them (src/field/map_rooms.c). A wide picture shows the
 * one that the party is in, and the dark round it. And the rooms whose walls run on past the place's edge: how they end
 * there. */
#include "field_side_leaves.h"
#include "field_side_rooms.h"

enum { DOTS = SIDE_DOTS };

/* The parts of the rooms: the first and the last column, the first row, how many rows, and the room's number. */
static const u8 parts[][5] = {
    { 7, 29, 0, 22, 0 }, { 37, 59, 0, 22, 1 }, { 7, 29, 22, 22, 2 }, { 37, 59, 22, 22, 3 }, { 7, 35, 44, 20, 4 },
    { 43, 52, 44, 20, 5 },
    { 8, 47, 0, 21, 0 }, { 55, 63, 0, 21, 1 }, { 8, 25, 21, 27, 2 }, { 34, 51, 21, 27, 3 },
    { 8, 24, 0, 21, 0 }, { 30, 46, 0, 21, 1 }, { 8, 24, 21, 21, 2 }, { 30, 46, 21, 21, 3 }, { 8, 24, 42, 22, 4 },
    { 30, 46, 42, 22, 5 },
    { 2, 17, 0, 32, 0 }, { 30, 45, 0, 32, 1 }, { 0, 47, 32, 25, 2 }, { 0, 20, 57, 7, 2 }, { 27, 47, 57, 7, 2 },
    { 21, 26, 57, 7, 3 },
    { 3, 12, 0, 17, 0 }, { 19, 28, 0, 17, 1 }, { 33, 46, 0, 17, 2 }, { 49, 62, 0, 17, 3 }, { 1, 14, 17, 16, 4 },
    { 17, 30, 17, 16, 5 }, { 37, 42, 17, 16, 6 }, { 53, 58, 17, 16, 7 }, { 2, 12, 33, 31, 8 }, { 19, 30, 33, 31, 9 },
    { 32, 47, 46, 18, 0 },
    { 32, 47, 0, 16, 0 },
    { 32, 63, 0, 33, 0 },
    { 32, 50, 0, 25, 0 },
    { 17, 30, 0, 16, 0 },
    { 0, 22, 0, 48, 0 }, { 22, 47, 35, 13, 0 }, { 35, 47, 27, 8, 0 }, { 25, 34, 25, 10, 0 }, { 26, 47, 0, 16, 1 },
    { 0, 47, 0, 44, 0 }, { 4, 47, 44, 4, 0 },
    { 21, 42, 0, 35, 0 }, { 53, 63, 0, 13, 1 }, { 7, 55, 35, 29, 2 }, { 7, 19, 28, 7, 2 }, { 43, 55, 28, 7, 2 },
    { 6, 16, 0, 29, 0 }, { 25, 33, 0, 27, 1 }, { 42, 56, 0, 28, 2 }, { 47, 60, 28, 10, 3 }, { 45, 62, 38, 24, 4 },
    { 10, 41, 34, 28, 5 }, { 58, 63, 0, 24, 6 }, { 0, 8, 40, 24, 7 },
    { 8, 36, 5, 13, 0 }, { 45, 63, 5, 20, 1 }, { 8, 37, 23, 23, 2 }, { 48, 59, 31, 13, 3 }, { 8, 18, 50, 12, 4 },
    { 27, 37, 51, 11, 5 }, { 45, 63, 54, 10, 6 },
    { 16, 63, 0, 48, 0 }, { 48, 63, 56, 8, 1 },
    { 6, 63, 0, 64, 0 }, { 0, 5, 0, 31, 0 }, { 0, 5, 38, 26, 0 }, { 0, 5, 31, 7, 1 },
    { 0, 59, 0, 19, 0 }, { 0, 63, 19, 21, 1 }, { 0, 47, 40, 24, 2 },
    { 0, 21, 0, 28, 0 }, { 22, 42, 0, 28, 1 }, { 43, 63, 0, 28, 2 }, { 0, 21, 28, 24, 3 }, { 48, 63, 28, 30, 4 }
};
/* By places: a tile of the dark, and the parts. Loose pieces that the map keeps for its scripts are rooms of their own: they
 * are there where the original's screen showed them. */
static const struct { int places[4], place_count, column, row, first, count; } rooms[] = {
    { { 0x047 }, 1, 32, 0, 0, 6 },
    { { 0x048 }, 1, 52, 0, 6, 4 },
    { { 0x196 }, 1, 0, 0, 10, 6 },
    { { 0x197 }, 1, 24, 17, 16, 6 },
    { { 0x1E2, 0x1E3, 0x1E4, 0x1E5 }, 4, 0, 0, 22, 10 },
    { { 0x0F9 }, 1, 34, 63, 32, 1 },
    { { 0x00E }, 1, 16, 14, 33, 1 },
    { { 0x044 }, 1, 30, 14, 34, 1 },
    { { 0x0B4 }, 1, 51, 10, 35, 1 },
    { { 0x114 }, 1, 0, 0, 36, 1 },
    { { 0x10C }, 1, 24, 22, 37, 5 },
    { { 0x0EC }, 1, 2, 40, 42, 2 },
    { { 0x015, 0x026, 0x04F, 0x078 }, 4, 2, 20, 44, 5 },
    { { 0x06E, 0x12F }, 2, 0, 0, 49, 8 },
    { { 0x06D, 0x12E }, 2, 0, 0, 57, 7 },
    { { 0x082 }, 1, 0, 0, 64, 2 },
    { { 0x054 }, 1, 0, 0, 66, 4 },
    { { 0x12A }, 1, 0, 0, 70, 3 },
    { { 0x185 }, 1, 30, 40, 73, 5 }
};
/* What lies beside a room out of doors, instead of the dark, as the game reads it (PlaceRoom): the first and the last column,
 * the first row, how many rows, the room, 1, and the map's column and row, columns and rows that are there again and again. */
static const struct { int place; u8 lies[10]; } beside[] = {
    { 0x12A, { 60, 63, 0, 19, 0, 1, 54, 0, 4, 19 } }, { 0x12A, { 48, 63, 40, 11, 2, 1, 43, 40, 1, 11 } },
    { 0x12A, { 48, 63, 51, 13, 2, 1, 42, 51, 6, 13 } },
    { 0x185, { 22, 63, 0, 28, 0, 1, 22, 24, 42, 4 } }, { 0x185, { 0, 21, 0, 28, 1, 1, 0, 24, 22, 4 } },
    { 0x185, { 43, 63, 0, 28, 1, 1, 43, 24, 21, 4 } }, { 0x185, { 0, 42, 0, 28, 2, 1, 0, 24, 43, 4 } },
    { 0x185, { 22, 63, 28, 24, 3, 1, 22, 24, 42, 4 } }
};

/* The lines are like those in field_side_patches.c, but the pieces stay as they are laid. */
/* The outline of the hall, and the round windows in it, as the game has them on its other halls. */
static const SidePatch hall[] = {
    { 9, 1, 29, 31, 16, 1, 1 }, { 9, 1, 29, 31, 17, 1, 1 }, { 9, 1, 29, 31, 18, 1, 1 }, { 9, 1, 29, 31, 19, 1, 1 },
    { 9, 1, 29, 31, 20, 1, 1 }, { 9, 1, 29, 31, 21, 1, 1 }, { 9, 1, 29, 31, 22, 1, 1 }, { 9, 14, 29, 48, 16, 1, 1 },
    { 9, 14, 29, 48, 17, 1, 1 }, { 9, 14, 29, 48, 18, 1, 1 }, { 9, 14, 29, 48, 19, 1, 1 }, { 9, 14, 29, 48, 20, 1, 1 },
    { 9, 14, 29, 48, 21, 1, 1 }, { 9, 14, 29, 48, 22, 1, 1 }, { 9, 0, 31, 30, 23, 2, 12 }, { 9, 14, 31, 48, 23, 2, 12 }
};
static const SidePatch other_hall[] = {
    { 9, 1, 29, 47, 15, 1, 1 }, { 9, 1, 29, 47, 16, 1, 1 }, { 9, 1, 29, 47, 17, 1, 1 }, { 9, 1, 29, 47, 18, 1, 1 },
    { 9, 1, 29, 47, 19, 1, 1 }, { 9, 1, 29, 47, 20, 1, 1 }, { 9, 14, 29, 64, 15, 1, 1 }, { 9, 14, 29, 64, 16, 1, 1 },
    { 9, 14, 29, 64, 17, 1, 1 }, { 9, 14, 29, 64, 18, 1, 1 }, { 9, 14, 29, 64, 19, 1, 1 }, { 9, 14, 29, 64, 20, 1, 1 },
    { 9, 0, 31, 46, 21, 2, 12 }, { 9, 14, 31, 64, 21, 2, 12 }
};
/* The rail round the room, that closes its open corners. */
static const SidePatch railed_room[] = {
    { 179, 0, 22, -1, 8, 1, 1 }, { 179, 0, 22, -1, 9, 1, 1 }, { 179, 0, 22, -1, 10, 1, 1 }, { 179, 0, 22, -1, 11, 1, 1 },
    { 179, 0, 22, -1, 12, 1, 1 }, { 179, 0, 22, -1, 13, 1, 1 }, { 179, 0, 22, -1, 14, 1, 1 }, { 179, 0, 22, -1, 15, 1, 1 },
    { 179, 0, 22, -1, 16, 1, 1 }, { 179, 0, 22, -1, 17, 1, 1 }, { 179, 0, 22, -1, 18, 1, 1 }, { 179, 0, 22, -1, 19, 1, 1 },
    { 179, 0, 22, -1, 20, 1, 1 }, { 179, 0, 22, -1, 21, 1, 1 }, { 179, 0, 22, -1, 22, 1, 1 }, { 179, 0, 22, -1, 23, 1, 1 },
    { 179, 15, 22, 16, 8, 1, 1 }, { 179, 15, 22, 16, 9, 1, 1 }, { 179, 15, 22, 16, 10, 1, 1 }, { 179, 15, 22, 16, 11, 1, 1 },
    { 179, 15, 22, 16, 12, 1, 1 }, { 179, 15, 22, 16, 13, 1, 1 }, { 179, 15, 22, 16, 14, 1, 1 },
    { 179, 15, 22, 16, 15, 1, 1 }, { 179, 15, 22, 16, 16, 1, 1 }, { 179, 15, 22, 16, 17, 1, 1 },
    { 179, 15, 22, 16, 18, 1, 1 }, { 179, 15, 22, 16, 19, 1, 1 }, { 179, 15, 22, 16, 20, 1, 1 },
    { 179, 15, 22, 16, 21, 1, 1 }, { 179, 15, 22, 16, 22, 1, 1 }, { 179, 15, 22, 16, 23, 1, 1 }
};
/* The walls of the shaft end outside as they do inside: a column of panels with its pipe, and a slope into the dark. */
static const SidePatch shaft[] = {
    { 3, 13, 8, -1, 0, 1, 38 }, { 3, 13, 2, -1, 38, 1, 10 }, { 3, 12, 5, -2, 0, 1, 1 }, { 3, 12, 9, -2, 1, 1, 37 },
    { 3, 12, 9, -2, 38, 1, 10 }, { 3, 2, 0, 16, 0, 1, 48 }, { 3, 3, 0, 17, 0, 1, 48 }
};
/* The cave's rock ends unevenly. */
static const SidePatch cave[] = {
    { 39, 22, 14, 16, 0, 1, 1 }, { 89, 62, 47, 16, 1, 1, 1 }, { 89, 62, 48, 16, 2, 1, 1 }, { 39, 21, 26, 16, 3, 1, 1 },
    { 116, 45, 20, 16, 4, 1, 1 }, { 56, 40, 62, 16, 5, 1, 1 }, { 89, 36, 11, 16, 6, 1, 1 }, { 56, 42, 46, 16, 7, 1, 1 },
    { 39, 58, 33, 16, 8, 1, 1 }, { 43, 27, 10, 16, 9, 1, 1 }, { 151, 15, 10, 16, 10, 1, 1 }, { 89, 30, 9, 16, 11, 1, 1 },
    { 116, 20, 6, 16, 12, 1, 1 }, { 89, 17, 18, 16, 13, 1, 1 }, { 39, 26, 9, -1, 0, 1, 1 }, { 89, 46, 28, -1, 1, 1, 1 },
    { 150, 34, 54, -1, 2, 1, 1 }, { 89, 7, 10, -1, 3, 1, 1 }, { 89, 7, 11, -1, 4, 1, 1 }, { 39, 28, 27, -1, 5, 1, 1 },
    { 89, 10, 16, -1, 6, 1, 1 }, { 116, 27, 12, -1, 7, 1, 1 }, { 138, 3, 0, -1, 8, 1, 1 }, { 150, 51, 19, -1, 9, 1, 1 },
    { 56, 3, 57, -1, 10, 1, 1 }, { 56, 38, 61, -1, 11, 1, 1 }, { 39, 12, 28, -1, 12, 1, 1 }, { 89, 47, 56, -1, 13, 1, 1 }
};
/* The arches to both sides go on as they do in the hall: each three columns further out and a row nearer. */
static const SidePatch arches[] = {
    { 21, 1, 2, -2, 3, 2, 10 }, { 21, 13, 2, 16, 3, 1, 10 }, { 21, 1, 2, -5, 4, 3, 10 }, { 21, 11, 2, 17, 4, 3, 10 },
    { 21, 1, 2, -8, 5, 3, 10 }, { 21, 11, 2, 20, 5, 3, 10 }, { 21, 1, 2, -11, 6, 3, 10 }, { 21, 11, 2, 23, 6, 3, 10 },
    { 21, 1, 2, -14, 7, 3, 10 }, { 21, 11, 2, 26, 7, 3, 10 }, { 21, 1, 2, -17, 8, 3, 10 }, { 21, 11, 2, 29, 8, 3, 10 }
};
/* The stairs go on up. */
static const SidePatch stairs[] = {
    { 173, 22, 4, 26, 0, 4, 8 }
};
/* What the map's left edge has only the half of has its other half too (other_halves). */
static const SidePatch half[] = {
    { 134, 0, 24, -3, 24, 1, 1 }, { 134, 0, 24, -2, 24, 1, 1 }, { 134, 0, 24, -1, 24, 1, 1 }
};
/* The top of the wall ends in a corner, as the one next door does. */
static const SidePatch wall_top[] = {
    { 128, 6, 36, 32, 18, 1, 12 }, { 128, 6, 39, 32, 30, 1, 2 }
};
/* One more frame, and it has both its ends. */
static const SidePatch frames[] = {
    { 0, 1, 0, 37, 0, 8, 16 }, { 0, 13, 0, 45, 0, 1, 16 }
};

const SideLine side_rooms_lines[] = {
    { { 0x143 }, 1, 2, { 1, 2 }, 32, 47, 16, 32, 18, { 9, 0, 28 }, COUNT(hall), hall, NULL },
    { { 0x13F }, 1, 2, { 1, 2 }, 48, 63, 15, 49, 18, { 9, 0, 28 }, COUNT(other_hall), other_hall, NULL },
    { { 0x194 }, 1, 2, { 1, 2 }, 0, 15, 0, 32, 18, { 179, 0, 0 }, COUNT(railed_room), railed_room, NULL },
    { { 0x134 }, 1, 1, { 1 }, 0, 15, 0, 48, 18, { 3, 4, 46 }, COUNT(shaft), shaft, NULL },
    { { 0x134 }, 1, 1, { 2 }, 0, 15, 0, 32, 18, { 3, 0, 0 }, 0, NULL, NULL },
    { { 0x133 }, 1, 2, { 1, 2 }, 0, 15, 0, 14, 18, { 113, 5, 4 }, COUNT(cave), cave, NULL },
    { { 0x1C9 }, 1, 2, { 1, 2 }, 0, 15, 0, 48, 18, { 21, 9, 24 }, COUNT(arches), arches, NULL },
    { { 0x19A }, 1, 2, { 1, 2 }, 0, 25, 0, 16, 13, { 173, 20, 11 }, COUNT(stairs), stairs, NULL },
    { { 0x10C }, 1, 2, { 1, 2 }, 0, 47, 0, 48, 3, { 134, 24, 22 }, COUNT(half), half, NULL },
    { { 0x0ED }, 1, 2, { 1, 2 }, 0, 31, 0, 32, 10, { 129, 24, 9 }, COUNT(wall_top), wall_top, NULL },
    { { 0x086 }, 1, 2, { 1, 2 }, 46, 63, 0, 16, 17, { 0, 0, 0 }, COUNT(frames), frames, NULL }
};
const int side_rooms_line_count = COUNT(side_rooms_lines);

bool side_rooms_as_laid(int place)
{
    int n;

    for (n = 0; n < COUNT(side_rooms_lines); n++) {
        if (side_rooms_lines[n].places[0] == place) {
            return true;
        }
    }
    return false;
}

bool side_rooms_without_sides(int place)
{
    int n, k;

    if (place == 0x0EC || place == 0x10C || place == 0x197) {
        return false;                           /* a map as wide as this has something of its own past its edges as well */
    }
    for (n = 0; n < COUNT(rooms); n++) {
        for (k = 0; k < rooms[n].place_count; k++) {
            if (rooms[n].places[k] == place) {
                return true;
            }
        }
    }
    return false;
}

/* ---- tiles of the place's own map, laid when all else is done ---- */

static void put_tile(Side *side, int layer, int from_x, int from_y, int column, int row)
{
    side_mend_with(side, layer, column, row, side_look_of(side, layer, (SideSource){ side->layout, from_x, from_y, 0 }));
}

/* The back wall of the hall of 0x142 goes on down to the side as it begins to: one arch after the other, each two tiles
 * further down, and the edge of the floor below them. */
static void corner(Side *side, bool turned)
{
    enum { WIDE = 10, DEEP = 18, PATH = 4 };    /* PATH: where one of the ways over the light begins at the edge */
    int n, row;

    for (n = 0; n < WIDE; n++) {
        int column = turned ? -1 - n : 32 + n, arch = turned ? 1 - n % 2 : 30 + n % 2, down = n / 2 * 2 + 2;
        int edge = turned ? 2 : 30, below = n + 1;
        int first = turned ? 3 : 4;             /* the row above the floor's edge where the tiles of that column begin */

        for (row = 0; row < DEEP; row++) {
            int like = row - below;

            if (row < down) {
                put_tile(side, 0, 31, 0, column, row);
            } else if (row - down < 7) {
                put_tile(side, 0, arch, row - down, column, row);
            } else {
                put_tile(side, 0, 28, 6, column, row);
            }
            if (like < first + 1) {
                put_tile(side, 1, 28, 4, column, row);
            } else if ((n == PATH || n == PATH + 1) && like > first + 1) {
                put_tile(side, 1, turned ? (n == PATH ? 28 : 27) : 3 + n - PATH, 16 + row % 8, column, row);
            } else {
                put_tile(side, 1, edge, MIN(like, turned ? 7 : 8), column, row);
            }
        }
    }
}

/* Two ends of the drain: the walls that stood open past the map's edge. Column and row, where to, wide and high. */
static const s8 drain[][6] = {
    { 13, 24, -1, 25, 1, 3 }, { 13, 24, -1, 36, 1, 8 }, { 13, 26, -1, 44, 1, 4 }, { 46, 8, 48, 8, 1, 1 }, { 2, 37, 48, 9, 1, 6 },
    { 2, 37, 48, 15, 1, 3 }, { 2, 28, 48, 18, 1, 1 }, { 1, 29, 48, 19, 1, 6 }, { 25, 42, 49, 8, 1, 6 }, { 6, 37, 49, 14, 1, 4 },
    { 6, 28, 49, 18, 1, 5 }, { 10, 43, 49, 23, 1, 2 }
};

/* Tiles turned left to right: the first column that is taken, its row, where the last of them comes to stand, columns and
 * rows. */
static const struct { int place, from_x, from_y, to_x, to_y, wide, high; } other_halves[] = { { 0x10C, 0, 25, -2, 25, 2, 14 } };

static void put_other_half(Side *side, int of)
{
    static const int turned[4] = { 1, 0, 3, 2 };
    int wide = other_halves[of].wide, l, x, y, n, k;

    for (l = 0; l < side->layer_count; l++) {
        for (n = 0; n < wide * other_halves[of].high; n++) {
            int layer = side->layers[l], column = n % wide, row = n / wide;
            const SideLook *look = side_look_of(side, layer, (SideSource){ side->layout, other_halves[of].from_x + column,
                                                                          other_halves[of].from_y + row, 0 });
            SideLook *new = side_new_look(side, layer, other_halves[of].to_x + wide - 1 - column, other_halves[of].to_y + row);

            for (y = 0; y < DOTS; y++) {
                for (x = 0; x < DOTS; x++) {
                    new->dots[y][x] = look->dots[y][DOTS - 1 - x];
                }
            }
            for (k = 0; k < 4; k++) {
                new->cells[k] = look->cells[turned[k]];
                new->cells[k].across = !new->cells[k].across;
            }
        }
    }
}

/* Tiles that fit better as they were laid than cut into their neighbours: place, column, row. */
static const int uncut[][3] = { { 0x090, 66, 42 }, { 0x090, 67, 42 } };

/* The cliff of 0x1EE stands before the sky, which is behind both layers. Beside it no water is laid: only grass and rock
 * stay, without the black corners of the grass, on the right no further than the cliff goes, and below the cliff there is
 * nothing. */
static void aloft(Side *side)
{
    enum { GRASS = 2, ROCK = 6, BLACK = 106, LAST = 19, FOOT = 14 };
    int column, row, l, x, y, k;

    for (row = side->top; row < side->top + side->rows; row++) {
        for (column = side->left; column < side->left + side->wide; column++) {
            bool there = column <= LAST && row < FOOT;

            if (side_cell(side, column, row) == NULL
                || (column >= side->first - side->columns && column < side->first && row < FOOT && !(column == -1 && row == 0))) {
                continue;
            }
            for (l = 0; l < side->layer_count; l++) {
                const SideLook *was = side_look(side, side->layers[l], column, row);
                SideLook *look = side_new_look(side, side->layers[l], column, row);

                for (y = 0; y < DOTS; y++) {
                    for (x = 0; x < DOTS; x++) {
                        int dot = was->dots[y][x], palette = dot / DOTS;

                        look->dots[y][x] = (u8)(there && (palette == GRASS || palette == ROCK) && dot != BLACK ? dot : 0);
                    }
                }
                for (k = 0; k < 4; k++) {
                    look->cells[k] = side_own_dots(was->cells[k].high);
                }
            }
        }
    }
}

void side_rooms_put(Side *side)
{
    int place = side->place, layer, n, x, y;

    for (n = 0; n < COUNT(uncut); n++) {
        for (layer = 0; layer < side->layer_count && uncut[n][0] == place; layer++) {
            side_mend_with(side, side->layers[layer], uncut[n][1], uncut[n][2], NULL);
        }
    }
    if (place == 0x1EE && side_has(side, 0)) {
        aloft(side);
    }
    if (place == 0x1B4 && side_has(side, 0)) {
        side_leaves_thicket(side);
    }
    if (place == 0x008 && side_has(side, 0)) {
        side_leaves_hedge(side);
    }
    if (side_leaves_has_boughs(place) && side_has(side, 0)) {
        side_leaves_boughs(side);
    }
    if (side_leaves_has_meadows(place) && side_has(side, 0)) {
        side_leaves_meadows(side);
    }
    if (place == 0x142) {
        corner(side, true);
        corner(side, false);
    }
    for (n = 0; n < COUNT(drain) && place == 0x0EC; n++) {
        const s8 *of = drain[n];

        for (layer = 0; layer < 2; layer++) {
            for (y = 0; y < of[5]; y++) {
                for (x = 0; x < of[4]; x++) {
                    put_tile(side, layer, of[0] + x, of[1] + y, of[2] + x, of[3] + y);
                }
            }
        }
    }
    for (n = 0; n < COUNT(other_halves); n++) {
        if (other_halves[n].place == place) {
            put_other_half(side, n);
        }
    }
}

Blocks side_rooms_records(int places)
{
    Blocks blocks = { 0 };
    int place, n, k, i;

    for (place = 0; place < places; place++) {
        Bytes block = { 0 };

        for (n = 0; n < COUNT(rooms); n++) {
            for (k = 0; k < rooms[n].place_count; k++) {
                if (rooms[n].places[k] != place) {
                    continue;
                }
                for (i = rooms[n].first; i < rooms[n].first + rooms[n].count; i++) {
                    put_bytes(&block, parts[i], sizeof parts[i]);
                    put_u8(&block, 0);
                    put_u8(&block, rooms[n].column);
                    put_u8(&block, rooms[n].row);
                    put_u8(&block, 1);
                    put_u8(&block, 1);
                    put_u16(&block, 0);
                }
            }
        }
        for (n = 0; n < COUNT(beside); n++) {
            if (beside[n].place == place) {
                put_bytes(&block, beside[n].lies, sizeof beside[n].lies);
                put_u16(&block, 0);
            }
        }
        block_add(&blocks, block.p, block.n);
    }
    return blocks;
}
