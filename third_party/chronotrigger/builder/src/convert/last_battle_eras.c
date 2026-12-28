/* last_battle_eras.c: what stands beside the pictures of other times that fade in over the last battle's place, for windows
 * that are wider than the original's screen. */
#include "last_battle_eras.h"

enum {
    BOTH = 0, OWN = -1, NOTHING = -1, MOST_THINGS = 12,
    DOTS = 8, SIDE = ERA_AROUND * DOTS, HIGH = ERA_CELLS * DOTS, WIDE = ERA_WIDE * DOTS,
    FIRST_PALETTE = 2,
    NEW_TILES = 1024 + 4096                     /* SCENE_SIDE_TILES (last_battle_scene.c) */
};

/* The place shows five pictures of other times, pale and wavering, one after the other (scene_pictures). Beside each there
 * are more things of its time, out of the places where they stand: place, layer (BOTH: the first over the second), x and y
 * there, wide and high, where they come to, left of 0 or from 256 on, and which of `corners` are those of what is cut out,
 * if not all. OWN is the picture itself. What comes first stays in front, and the picture in front of all. */
typedef struct Thing { s16 place, layer, from_x, from_y, wide, high, to_x, to_y, corner, corner_count; } Thing;
static const Thing things[ERA_COUNT][MOST_THINGS] = {
    {   /* the kingdom of magic */
        { 0x195, 1, 96, 144, 64, 74, -112, 8, 0, 0 }, { 0x1C2, 2, 32, 432, 64, 80, -206, 14, 0, 0 },
        { 0x144, 1, 108, 28, 172, 68, -206, 120, 0, 0 }, { 0x1C2, 2, 142, 6, 104, 140, 340, 6, 0, 13 },
        { 0x199, 1, 97, 176, 64, 80, 300, 132, 0, 0 }
    },
    {   /* the wizard's castle */
        { 0x0A9, 2, 96, 240, 32, 48, -58, 156, 0, 0 }, { 0x0A9, 1, 160, 48, 48, 80, -132, 60, 0, 0 },
        { 0x0A9, 2, 740, 672, 32, 192, -196, -30, 0, 0 }, { 0x0A9, 2, 128, 96, 16, 32, -176, 176, 0, 0 },
        { 0x0A9, 1, 40, 170, 64, 72, -46, 40, 0, 0 }, { 0x0A9, 1, 840, 736, 32, 64, 322, 144, 0, 0 },
        { 0x0A9, 2, 788, 672, 36, 144, 290, -44, 0, 0 }, { 0x0A9, 1, 716, 670, 84, 128, 378, 30, 0, 0 }
    },
    {   /* the ruins */
        { 0x0D4, 1, 545, 872, 72, 74, -96, 76, 0, 0 }, { 0x0D4, 1, 270, 778, 106, 92, -206, 118, 0, 0 },
        { 0x0D4, 1, 152, 572, 56, 68, -200, 20, 0, 0 }, { 0x0D4, 1, 150, 0, 88, 56, -120, -4, 0, 0 },
        { 0x0D4, 1, 46, 875, 68, 54, -62, 186, 0, 0 }, { 0x0D4, 1, 210, 120, 28, 26, -28, 160, 0, 0 },
        { 0x0D4, 1, 864, 112, 96, 48, 316, 88, 0, 0 }, { 0x0D4, 1, 653, 782, 182, 122, 262, 142, 0, 0 },
        { 0x0D4, 1, 368, 6, 96, 92, 346, -34, 0, 0 }, { 0x0D4, 1, 10, 188, 40, 92, 436, 62, 0, 0 },
        { 0x0D4, 1, 30, 360, 20, 24, 276, 74, 0, 0 }
    },
    {   /* the fair */
        { 0x005, 1, 64, 384, 98, 92, -122, 96, 13, 6 }, { 0x005, 1, 76, 496, 36, 82, -198, 50, 0, 0 },
        { 0x005, 1, 96, 334, 26, 28, -90, 30, 0, 0 }, { 0x005, 1, 320, 352, 48, 34, -188, 180, 0, 0 },
        { 0x005, 1, 640, 512, 58, 58, 376, 24, 0, 0 }, { 0x005, 1, 592, 328, 24, 80, 290, 26, 0, 0 },
        { 0x005, BOTH, 272, 424, 64, 80, 320, 124, 19, 19 }, { 0x005, 1, 433, 448, 48, 50, 412, 146, 0, 0 }
    },
    {   /* the first forest */
        { 0x11A, BOTH, 545, 284, 208, 132, -213, 100, 38, 17 }, { OWN, 1, 240, 120, 16, 136, -16, 120, 0, 0 },
        { 0x123, 1, 224, 0, 92, 43, -222, -4, 0, 0 }, { 0x123, BOTH, 799, 610, 188, 128, -172, -30, 55, 8 },
        { 0x119, 1, 48, 176, 100, 80, 284, 152, 63, 6 }, { 0x153, 1, 191, 176, 65, 48, 404, 180, 0, 0 },
        { OWN, 1, 0, 120, 40, 136, 256, 120, 0, 0 }, { 0x119, 1, 110, 48, 36, 72, 380, 104, 0, 0 },
        { 0x123, BOTH, 346, 16, 216, 156, 256, -34, 69, 13 }
    }
};
static const u8 corners[][2] = {
    { 2, 0 }, { 26, 0 }, { 26, 34 }, { 38, 26 }, { 62, 42 }, { 62, 56 }, { 72, 56 }, { 104, 70 }, { 104, 140 }, { 64, 119 },
    { 38, 102 }, { 26, 84 }, { 2, 84 }, { 0, 0 }, { 96, 0 }, { 96, 62 }, { 36, 62 }, { 36, 92 }, { 0, 92 }, { 33, 6 },
    { 40, 0 }, { 52, 4 }, { 46, 8 }, { 54, 18 }, { 58, 32 }, { 60, 56 }, { 62, 72 }, { 56, 79 }, { 50, 79 }, { 46, 60 },
    { 18, 60 }, { 14, 79 }, { 8, 79 }, { 2, 72 }, { 4, 56 }, { 6, 32 }, { 10, 18 }, { 20, 8 }, { 2, 99 }, { 12, 79 },
    { 48, 66 }, { 52, 49 }, { 115, 33 }, { 122, 9 }, { 162, 0 }, { 195, 9 }, { 206, 49 }, { 195, 66 }, { 168, 73 },
    { 148, 89 }, { 148, 109 }, { 95, 129 }, { 78, 116 }, { 55, 136 }, { 8, 129 }, { 0, 0 }, { 188, 0 }, { 188, 96 },
    { 160, 128 }, { 52, 128 }, { 50, 82 }, { 30, 45 }, { 0, 30 }, { 14, 0 }, { 100, 0 }, { 100, 80 }, { 0, 80 }, { 0, 16 },
    { 14, 16 }, { 0, 0 }, { 120, 0 }, { 216, 37 }, { 216, 80 }, { 160, 92 }, { 136, 56 }, { 112, 42 }, { 94, 50 }, { 82, 74 },
    { 88, 100 }, { 84, 128 }, { 54, 151 }, { 0, 141 }
};
static const double shades[ERA_COUNT] = { 1, 1, 1, .85, .75 };  /* how dark the picture has the things, beside their places */
static const int fills[ERA_COUNT] = { NOTHING, 0x842, NOTHING, NOTHING, NOTHING };      /* what is behind them */

static bool inside(double x, double y, const u8 (*of)[2], int count)
{
    bool within = false;
    int n;

    for (n = 0; n < count; n++) {
        const u8 *one = of[n], *other = of[(n + 1) % count];

        if ((one[1] > y) != (other[1] > y) && x < (other[0] - one[0]) * (y - one[1]) / (other[1] - one[1]) + one[0]) {
            within = !within;
        }
    }
    return within;
}

static int shaded(int colour, double much)
{
    int part, sum = 0;

    for (part = 0; part < 3; part++) {
        sum += (int)(side_part(colour, part) * much + .5) << 5 * part;
    }
    return sum;
}

/* The colours of a place's layer, or of the picture itself; NOTHING where nothing is. */
typedef struct Sheet { int place, layer, wide, high; int *colours; } Sheet;
typedef struct Sheets { Sheet *p; int n, room; } Sheets;

static Sheet sheet_of(Sheets *known, SideMaps *maps, int place, int layer)
{
    Sheet sheet = { place, layer, 0, 0, NULL };
    SidePic pic;
    Side *side;
    int n;

    for (n = 0; n < known->n; n++) {
        if (known->p[n].place == place && known->p[n].layer == layer) {
            return known->p[n];
        }
    }
    pic = side_whole_layer(maps, place, layer, &side);
    sheet.wide = pic.wide;
    sheet.high = pic.high;
    sheet.colours = NEW(int, pic.wide * pic.high);
    for (n = 0; n < pic.wide * pic.high; n++) {
        sheet.colours[n] = pic.dots[n] ? side->colours[pic.dots[n]] : NOTHING;
    }
    *ADD(known) = sheet;
    return sheet;
}

/* The colours beside a picture, NOTHING where nothing is. */
static int *laid(SideMaps *maps, int era, const Sheet *own)
{
    int *rows = NEW(int, WIDE * HIGH), n, k, x, y;
    Sheets known = { 0 };

    for (n = 0; n < WIDE * HIGH; n++) {
        rows[n] = fills[era];
    }
    for (n = MOST_THINGS - 1; n >= 0; n--) {
        const Thing *of = &things[era][n];
        double much = of->place == OWN ? 1 : shades[era];
        Sheet sheets[2];
        int count = 1;

        if (!of->wide) {
            continue;
        }
        if (of->place == OWN) {
            sheets[0] = *own;
        } else if (of->layer == BOTH) {
            sheets[0] = sheet_of(&known, maps, of->place, 0);
            sheets[1] = sheet_of(&known, maps, of->place, 1);
            count = 2;
        } else {
            sheets[0] = sheet_of(&known, maps, of->place, of->layer - 1);
        }
        for (y = MAX(0, -of->to_y); y < MIN(of->high, HIGH - of->to_y); y++) {
            for (x = MAX(0, -SIDE - of->to_x); x < MIN(of->wide, HIGH + SIDE - of->to_x); x++) {
                int from_x = of->from_x + x, from_y = of->from_y + y;

                if (of->corner_count && !inside(x + .5, y + .5, corners + of->corner, of->corner_count)) {
                    continue;
                }
                for (k = 0; k < count; k++) {
                    const Sheet *sheet = &sheets[k];

                    if (from_y >= 0 && from_y < sheet->high && from_x >= 0 && from_x < sheet->wide
                        && sheet->colours[from_y * sheet->wide + from_x] != NOTHING) {
                        rows[(of->to_y + y) * WIDE + of->to_x + x + SIDE] =
                            shaded(sheet->colours[from_y * sheet->wide + from_x], much);
                        break;
                    }
                }
            }
        }
    }
    return rows;
}

static int far(int one, int other)
{
    int red = side_part(one, 0) - side_part(other, 0), green = side_part(one, 1) - side_part(other, 1);
    int blue = side_part(one, 2) - side_part(other, 2);

    return 3 * red * red + 5 * green * green + 2 * blue * blue;
}

/* The nearest colour of a palette for each one, as far as they were asked for: how far away it is, and its number. */
typedef struct Near { struct { int far; u8 dot; } of[0x8000]; } Near;

static void find_nearest(Near *near, const int *colours, int colour)
{
    int n;

    for (n = 1; n < 16 && !near->of[colour].dot; n++) {
        near->of[colour].far = far(colour, colours[n]);
        near->of[colour].dot = (u8)n;
    }
    for (n = 2; n < 16; n++) {
        if (far(colour, colours[n]) < near->of[colour].far) {
            near->of[colour].far = far(colour, colours[n]);
            near->of[colour].dot = (u8)n;
        }
    }
}

/* A tile's dots in the one of the palettes that has the nearest colours, and which. */
static int tile_of(const int *dots, Near *near, int (*colours)[16], u8 *tile)
{
    int palette, n, best = 0, least = -1;

    for (palette = 0; palette < ERA_PALETTES; palette++) {
        int cost = 0;

        for (n = 0; n < DOTS * DOTS; n++) {
            if (dots[n] != NOTHING) {
                if (!near[palette].of[dots[n]].dot) {
                    find_nearest(&near[palette], colours[palette], dots[n]);
                }
                cost += near[palette].of[dots[n]].far;
            }
        }
        if (least < 0 || cost < least) {
            least = cost;
            best = palette;
        }
    }
    for (n = 0; n < DOTS * DOTS; n++) {
        tile[n] = dots[n] == NOTHING ? 0 : near[best].of[dots[n]].dot;
    }
    return best;
}

/* The picture's own colours. */
static Sheet own_sheet(const u8 *cells, const u8 *art, int (*colours)[16])
{
    Sheet own = { OWN, 0, HIGH, HIGH, NEW(int, HIGH * HIGH) };
    int x, y;

    for (y = 0; y < HIGH; y++) {
        for (x = 0; x < HIGH; x++) {
            const u8 *cell = cells + (y / DOTS * ERA_CELLS + x / DOTS) * ERA_CELL_BYTES;
            int tile = (int)le16(cell), palette = cell[2] - FIRST_PALETTE, dot;

            if (tile >= 1024 || palette >= ERA_PALETTES) {
                fail("a picture of the last battle has a cell of tile %d in palette %d", tile, cell[2]);
            }
            dot = art[tile * 64 + (cell[5] ? 7 - y % 8 : y % 8) * 8 + (cell[4] ? 7 - x % 8 : x % 8)];
            /* 0 and 1: the last two */
            own.colours[y * HIGH + x] = dot ? colours[mod(palette, ERA_PALETTES)][dot] : NOTHING;
        }
    }
    return own;
}

Bytes last_battle_eras_wide(SideMaps *maps, int era, const u8 *cells, const u8 *art, int (*colours)[16], Blocks *tiles)
{
    Sheet own = own_sheet(cells, art, colours);
    const int *rows = laid(maps, era, &own);
    Near *near = NEW(Near, ERA_PALETTES);
    Bytes wide = { 0 };
    int row, column, n, in_front = 0;

    for (n = 0; n < ERA_CELLS * ERA_CELLS; n++) {
        in_front += cells[n * ERA_CELL_BYTES + 3] ? 1 : -1;     /* whether most of its cells are */
    }
    for (row = 0; row < ERA_CELLS; row++) {
        for (column = -ERA_AROUND; column < ERA_CELLS + ERA_AROUND; column++) {
            bool within = column >= 0 && column < ERA_CELLS, any_own = false, any = false;
            int dots[DOTS * DOTS], palette;
            u8 tile[DOTS * DOTS];

            for (n = 0; n < DOTS * DOTS; n++) {
                int y = row * DOTS + n / DOTS, x = column * DOTS + n % DOTS;

                dots[n] = rows[y * WIDE + x + SIDE];
                any |= dots[n] > 0;             /* (black alone counts as nothing) */
                any_own |= within && own.colours[y * HIGH + x] != NOTHING;
            }
            if (any_own || (within && !any)) {
                put_bytes(&wide, cells + (row * ERA_CELLS + column) * ERA_CELL_BYTES, ERA_CELL_BYTES);
                continue;
            }
            palette = tile_of(dots, near, colours, tile);
            put_u16(&wide, NEW_TILES + block_number(tiles, tile, sizeof tile));
            put_u8(&wide, FIRST_PALETTE + palette);
            put_u8(&wide, in_front > 0);
            put_zeros(&wide, 2);
        }
    }
    return wide;
}
