/* scene_craft.c: the flight under the ground: the glowing rock, the craft's inside and outside, its sparks and its
 * turns. */
#include "scene_planes.h"
#include "scene_program.h"

static const Piece rock = { 0x66, 0x69 }, rock_map = { 0x69, 0x6C }, colours_at = { 0x6C, 0x6F }, far_colours = { 0x6F, 0x72 };
static const Piece cabin = { 0x72, 0x75 }, cabin_looks = { 0x75, 0x78 }, side = { 0x78, 0x7B }, turns = { 0x7B, 0x7E };
enum {
    BACKDROP = 0x6F69,                          /* it stands in the program's own instructions */
    ROCK_SIDE = 64, SIDE_SIZE = 64,
    CABIN_ROWS = 7, HALF_ROW = 16, CABIN_FIRST = 0x90,
    METER_ROW = 2, METER_COLUMN = 22, METER_COLUMNS = 3,
    SPARK_TILES = 0x80E1, GLOWS = 4, SPARKS = 0x80E9, SPARK_COUNT = 8,
    MOTION = 0x84F8
};
static const int meter[] = { 0xB7, 0xC7 };      /* not the mirror of the one at the left */
static const int lists_at[] = { 0x8109, 0x8122, 0x819B };       /* sparks, the cabin's upper part, its lower one */

/* The cabin's lower part: rows of tiles to the middle and back again. */
static Bytes cabin_map(Bytes looks)
{
    Bytes out = { 0 };
    int row, column;

    for (row = 0; row < CABIN_ROWS; row++) {
        for (column = 0; column < 2 * HALF_ROW; column++) {
            int tile = CABIN_FIRST + 16 * row + (column < HALF_ROW ? column : 2 * HALF_ROW - 1 - column);
            int on = column - METER_COLUMN;
            size_t at = (size_t)(2 * HALF_ROW * row + column);

            if (row >= METER_ROW && row < METER_ROW + COUNT(meter) && on >= 0 && on < METER_COLUMNS) {
                tile = meter[row - METER_ROW] + on;
            }
            if (at < looks.n) {
                put_cell(&out, tile | looks.p[at] << 8);
            }
        }
    }
    return out;
}

/* The craft from the side: lines of 64 dots, as tiles in rows of eight. */
static Bytes side_tiles(Bytes picture)
{
    Bytes out = { 0 };
    size_t top, column, line;

    for (top = 0; top < picture.n; top += 8 * SIDE_SIZE) {
        for (column = 0; column < SIDE_SIZE; column += 8) {
            for (line = 0; line < 8; line++) {
                size_t at = MIN(top + column + line * SIDE_SIZE, picture.n);

                put_bytes(&out, picture.p + at, MIN(picture.n - at, 8));
            }
        }
    }
    return out;
}

/* How long each picture of the craft's turns shows and which it is; and the pictures, each once. */
static void motion(const Program *program, Pack *pack)
{
    Ints steps = { 0 }, places = { 0 };
    Parts *lists;
    int at, n;

    for (at = MOTION; program_u8(program, at) != 0; at += 3) {
        int place = program_own(program, program_u16(program, at + 1));

        for (n = 0; n < places.n && places.p[n] != place; n++) {
        }
        if (n == places.n) {
            add_int(&places, place);
        }
        add_int(&steps, program_u8(program, at));
        add_int(&steps, n);
    }
    lists = NEW(Parts, places.n);
    for (n = 0; n < places.n; n++) {
        lists[n] = program_parts(program, places.p[n], PART_SIGNED | PART_CLIPPED);
    }
    pack_u8(pack, "craft_motion", steps.p, steps.n);
    scene_pack_part_lists(pack, "craft_turns", lists, places.n);
}

void build_scene_craft(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Parts lists[COUNT(lists_at)];
    Part glows[GLOWS], sparks[SPARK_COUNT];
    Bytes piece, out;
    Ints colours = { 0 }, more;
    int n;

    piece = program_piece(&program, rock);
    pack_bytes(pack, "craft_rock_tiles", &piece, 64);
    piece = program_piece(&program, rock_map);
    if (piece.n < ROCK_SIDE * ROCK_SIDE) {
        fail("the rock's map is too short");
    }
    pack_raw(pack, "craft_rock_map", planes_wider(piece.p, ROCK_SIDE, 2, 4, 40), 4 * ROCK_SIDE * ROCK_SIDE, 1);

    add_int(&colours, BACKDROP);
    for (n = 0; n < 15; n++) {
        add_int(&colours, 0);
    }
    more = scene_words(program_piece(&program, colours_at));
    for (n = 0; n < more.n; n++) {
        add_int(&colours, more.p[n]);
    }
    for (n = 0x50, more.n = MIN(colours.n, 0x70); n < more.n; n++) {
        add_int(&colours, colours.p[n]);
    }
    more = scene_words(program_plain(&program, far_colours, 32));
    for (n = 0; n < more.n; n++) {
        add_int(&colours, more.p[n]);
    }
    pack_u16(pack, "craft_colours", colours.p, colours.n);

    piece = program_piece(&program, cabin);
    out = scene_dots(piece.p, piece.n / 32 * 32, 4);
    pack_bytes(pack, "craft_cabin_tiles", &out, 64);
    out = cabin_map(program_piece(&program, cabin_looks));
    pack_bytes(pack, "craft_cabin_map", &out, 6);
    out = side_tiles(program_piece(&program, side));
    pack_bytes(pack, "craft_side_tiles", &out, 64);
    piece = program_piece(&program, turns);
    out = scene_dots(piece.p, piece.n / 32 * 32, 4);
    pack_bytes(pack, "craft_turn_tiles", &out, 64);

    for (n = 0; n < GLOWS; n++) {               /* tiles and looks alone */
        glows[n] = program_part(&program, SPARK_TILES + 2 * n, PART_CLIPPED);
        glows[n].x = glows[n].y = 0;
    }
    scene_pack_parts(pack, "craft_glows", glows, GLOWS);
    for (n = 0; n < SPARK_COUNT; n++) {
        sparks[n] = program_part(&program, SPARKS + 4 * n, PART_SIGNED | PART_CLIPPED);
    }
    scene_pack_parts(pack, "craft_sparks", sparks, SPARK_COUNT);
    for (n = 0; n < COUNT(lists); n++) {
        lists[n] = program_parts(&program, lists_at[n], PART_SIGNED | PART_CLIPPED);
    }
    scene_pack_part_lists(pack, "craft_parts", lists, COUNT(lists));
    motion(&program, pack);
}
