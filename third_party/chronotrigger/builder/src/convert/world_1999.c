/* world_1999.c: the land around the map of the year 1999. No part itself: world_map.c uses it.
 *
 * The scenes of 1999 are the only place where its world is seen, and only what the console's screen showed of it was
 * drawn: 37 columns of the map's 96, which end in the middle of the land. A wide window shows what is beside them. In the
 * west the coast and the woods are those of the year 1000, of which 1999 took its land: the two maps meet without a seam.
 * In the east the land of 1000 lies otherwise; there it has a coast and islands of its own, put together from the same
 * tiles, only side by side as they are in the two maps. */
#include "world_1999.h"

enum {
    FIRST_ROW = 2, ROWS = 35,                   /* that are drawn */
    WEST = 14, EAST = 50,                       /* the columns up to this one are missing, and from this one on */
    COAST_WIDE = 17,
    TILES = 1024, TILE_DOTS = 64, BLOCKS = 7, BLOCK_DOTS = 8192
};
static const u8 sea[2] = { 0, 205 };            /* deep water: the big tiles of both layers */

/* four places where 1000 has a tile that 1999 has not, and one like it */
static const struct { u8 x, y, tiles[2]; } instead[] = {
    { 13, 6, { 70, 19 } }, { 9, 10, { 0, 97 } }, { 8, 15, { 0, 96 } }, { 13, 36, { 0, 8 } }
};

/* 17 columns from EAST on, for each the big tiles of layers 1 and 2; beyond them is the deep sea */
static const char *const coast[ROWS] = {
    "00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00dd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "000700dc00dd00dd00dd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "0007000700070007000700dc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00070007000700070007000700dc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "000300050006000700070007000700cc00cd00cd00dd00dd00dd00cd00cd00cd00cd",
    "004300360037000700070007000700dc00dd00de00070007000700dc00cd00cd00cd",
    "0041004600070007000700070007000700070007000700070007000700dc00cd00cd",
    "00070007000200030004000400040005001700070007000700070007000700dc00cd",
    "00070030006e004300230023003500360037000700022504000500060007000700cc",
    "00be0007007f002100230013002600460007002025213535003600370007000700cc",
    "00ce0007003000310039004300360027000700113512002600460007000700bc00cd",
    "00de000700070041004900530046000700300042003200260027000700bc00cd00cd",
    "000700070007000700070007000700070007007f002100260037000700dc00dd00cd",
    "0004240500070007000700bc00be00070007002000210026003700070007000700cc",
    "0076341500160007000700cc00ce00070007003000310036003700070007000700cc",
    "0686002300260027000700dc00ce00070007000700410046000700070007000700cc",
    "16790022002600270007000700cc00be00070007000700070007000700bc00bd00cd",
    "64990023001500160017000700cc00cd00bd00bd00bd00bd00bd00bd00cd00cd00cd",
    "12a40022003500360037000700dc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "259900350067004600070007000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "353500450055000700070007000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00450055000700070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "0057000700070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "000700070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "00070007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "0007000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "000700bc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd",
    "000700cc00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd00cd"
};

u8 *world_tiles_of(const u8 *record, const Blocks *blocks)
{
    u8 *out = NEW(u8, TILES * TILE_DOTS);
    int n;

    for (n = 0; n < BLOCKS; n++) {
        if (record[n] < blocks->n) {
            Bytes dots = { 0 };

            put_tiles(&dots, blocks->p[record[n]].data, blocks->p[record[n]].n, 4);
            memcpy(out + n * BLOCK_DOTS, dots.p, MIN(dots.n, (size_t)BLOCK_DOTS));
        }
    }
    return out;
}

int *world_1999_big_tiles(const u8 *record, const Blocks *blocks, const u8 *big, const u8 *colours, int colour_count)
{
    const u8 *tiles = world_tiles_of(record, blocks);
    int *out = NEW(int, 2 * BIG_TILES * BIG_DOTS), *to = out;
    int n, at;

    for (n = 0; n < BIG_WORDS; n++) {
        int cell = (int)le16(big + 2 * n), flip = (cell & 0x4000 ? 7 : 0) | (cell & 0x8000 ? 56 : 0);
        const u8 *tile = tiles + (cell & 0x3FF) * TILE_DOTS;

        for (at = 0; at < TILE_DOTS; at++) {
            int dot = tile[at ^ flip], number = (cell >> 10 & 7) * 16 + dot;

            if (dot && number >= colour_count) {
                fail("a big tile has a colour that its world has not");
            }
            *to++ = dot ? (int)le16(colours + 2 * number) : -1;
        }
    }
    return out;
}

/* The first big tile of the layer that looks like this one. */
static u8 number_of(const int *look, int layer, const int *one)
{
    int n;

    for (n = 0; n < BIG_TILES; n++) {
        if (memcmp(look + (layer * BIG_TILES + n) * BIG_DOTS, one, BIG_DOTS * sizeof *one) == 0) {
            return (u8)n;
        }
    }
    fail("the year 1999 has not all of the land of 1000");
}

static int digit(char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }

void world_1999_whole_map(u8 *new_map, const u8 *old_map, const int *old_look, const int *new_look)
{
    int x, y, layer, n;

    for (y = FIRST_ROW; y < FIRST_ROW + ROWS; y++) {
        for (layer = 0; layer < 2; layer++) {
            const u8 *old = old_map + (layer * MAP_HIGH + y) * MAP_WIDE;
            u8 *to = new_map + (layer * MAP_HIGH + y) * MAP_WIDE;

            for (x = 0; x < WEST; x++) {
                bool other = false;

                for (n = 0; n < COUNT(instead) && !other; n++) {
                    other = instead[n].x == x && instead[n].y == y;
                    if (other) {
                        to[x] = instead[n].tiles[layer];
                    }
                }
                if (!other) {
                    to[x] = number_of(new_look, layer, old_look + (layer * BIG_TILES + old[x]) * BIG_DOTS);
                }
            }
            for (x = EAST; x < MAP_WIDE; x++) {
                const char *both = coast[y - FIRST_ROW] + (x - EAST) * 4 + layer * 2;

                to[x] = x - EAST < COAST_WIDE ? (u8)(digit(both[0]) << 4 | digit(both[1])) : sea[layer];
            }
        }
    }
}
