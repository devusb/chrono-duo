/* scene_flight.c: the ending flight: the lands under it by night and by day, the moon over the clouds, balloons, fireworks
 * and the flyer, the names, and the falling star of the last picture. */
#include "scene_planes.h"
#include "scene_program.h"
#include "scene_race.h"

static const Piece land = { 0x7E, 0x81 }, night_maps[] = { { 0x81, 0x84 }, { 0xD2, 0xD2 } }, day_map = { 0x84, 0x87 };
static const Piece night_colours = { 0x96, 0x9C }, day_colours[] = { { 0x99, 0x9F }, { 0x9C, 0xA2 }, { 0x9F, 0xA5 } };
static const Piece sprite_colours = { 0x90, 0x96 }, more_colours = { 0x8A, 0x8D };
static const Piece fireworks_at = { 0x87, 0x8A }, balloons = { 0xBD, 0xBD }, balloon_order = { 0xB4, 0x90 };
static const Piece flyer = { 0xD8, 0xD8 }, flyer_colours = { 0xA5, 0xAB }, moon = { 0xB7, 0xB7 }, moon_map = { 0xBA, 0xBA };
static const Piece clouds = { 0xC6, 0xC6 }, near_map = { 0xC9, 0xC9 }, far_map = { 0xCC, 0xCC }, cloud_colours = { 0x93, 0x99 };
static const Piece star_dust = { 0xC0, 0xC0 }, star_colours = { 0xA2, 0xA8 }, dust_colours = { 0xAB, 0xB1 };
enum {
    SIDE = 64, LARGER = 4,
    FIREWORK_MOTIONS = 0x9C4E, MOTIONS = 5, PAUSE = 0xA60A,
    READY = 0x9D25, READY_PICTURES = 4, READY_TILES = 0xD800,
    LINE = 64, LARGE_LINES = 32, SMALL_LINES = 16,
    NEAR_ROWS = 4, FAR_ROWS = 6, CLOUDS_LONG = 1024,            /* cells, dots */
    CLOUD_LINES = 16,                           /* colours of a palette */
    NEAR_PALETTE = 1, FAR_PALETTE = 2, SKY_FROM = 42,           /* the far one's colours from here on are the sky's */
    STAR = 0xA1E2, NAMES = 0xA651, NAMES_END = 0xAB1A
};

/* The flyer from above and in seventeen steps of a half turn, all 32 dots wide: tiles in rows of sixteen, a picture beside
 * the other. */
static Bytes flyer_tiles(Bytes picture)
{
    static const struct { int lines, pictures; } sets[] = {
        { LARGE_LINES, 1 }, { SMALL_LINES, 4 }, { SMALL_LINES, 4 }, { SMALL_LINES, 4 }, { SMALL_LINES, 4 }, { SMALL_LINES, 1 },
    };
    Bytes rows = { 0 }, out = { 0 };
    size_t at = 0, top, column, line;
    int set, n;

    for (set = 0; set < COUNT(sets); set++) {
        for (line = 0; line < (size_t)sets[set].lines; line++) {
            for (n = 0; n < sets[set].pictures; n++) {
                size_t from = at + ((size_t)(n * sets[set].lines) + line) * LINE;

                if (from + 32 > picture.n) {
                    fail("the flyer's pictures are too few");
                }
                put_bytes(&rows, picture.p + from, 32);
            }
            put_zeros(&rows, (size_t)(128 - 32 * n));
        }
        at += (size_t)(sets[set].pictures * sets[set].lines * LINE);
    }
    for (top = 0; top < rows.n; top += 8 * 128) {
        for (column = 0; column < 128; column += 8) {
            for (line = 0; line < 8; line++) {
                put_bytes(&out, rows.p + top + line * 128 + column, 8);
            }
        }
    }
    return out;
}

/* Motions, each a list of frames and pictures; the pictures; the motion that is nothing but a pause comes last. */
static void fireworks(const Program *program, Pack *pack)
{
    Ints steps = { 0 }, starts = { 0 }, places = { 0 };
    Parts *lists;
    int motion, n, at;

    add_int(&starts, 0);
    for (motion = 0; motion <= MOTIONS; motion++) {
        at = motion < MOTIONS ? program_own(program, program_u16(program, FIREWORK_MOTIONS + 2 * motion)) : PAUSE;
        for (at += 2; program_u8(program, at) != 0; at += 3) {
            int picture = program_own(program, program_u16(program, at + 1));

            for (n = 0; n < places.n && places.p[n] != picture; n++) {
            }
            if (n == places.n) {
                add_int(&places, picture);
            }
            add_int(&steps, program_u8(program, at));
            add_int(&steps, n);
        }
        add_int(&starts, steps.n / 2);
    }
    lists = NEW(Parts, places.n);
    for (n = 0; n < places.n; n++) {
        lists[n] = program_parts(program, places.p[n], PART_SIGNED | PART_LARGE);
    }
    pack_u8(pack, "firework_steps", steps.p, steps.n);
    pack_u16(pack, "firework_motions", starts.p, starts.n);
    scene_pack_part_lists(pack, "firework_parts", lists, places.n);
}

/* The far clouds and what each row of theirs has where there is only sky, and how far down that goes. */
typedef struct Far { Strip strip; u8 sky[8 * FAR_ROWS]; int head[8 * RACE_STRIP]; } Far;

static void far_at(void *ctx, int x, int height, u8 *column)
{
    const Far *far = ctx;
    int y;

    for (y = 0; y < far->strip.high; y++) {
        column[y] = y - height < far->head[x] ? far->sky[y] : far->strip.dots[(y - height) * far->strip.wide + x];
    }
}

/* For a wide window: both rows of clouds so long that nothing is there twice. */
static void wide_clouds(const Program *program, Pack *pack)
{
    static const int near_heights[] = { 0, 2, 4, 6, 8, 10, 12 }, far_heights[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };
    Bytes piece = program_piece(program, clouds), tiles = scene_dots(piece.p, piece.n, 4);
    Ints colours = scene_words(program_plain(program, cloud_colours, 96));
    Ints near_cells = scene_words(program_piece(program, near_map)), far_cells = scene_words(program_piece(program, far_map));
    Strip near = race_strip(&near_cells, 0, NEAR_ROWS, &tiles, CLOUD_LINES), wide;
    Far far = { race_strip(&far_cells, 0, FAR_ROWS, &tiles, CLOUD_LINES), { 0 }, { 0 } };
    Quilt q = { 0 };
    int x, y;

    for (y = 0; y < far.strip.high; y++) {
        const u8 *row = far.strip.dots + y * far.strip.wide;

        for (x = 1; x < far.strip.wide && row[x] == row[0]; x++) {
        }
        far.sky[y] = x == far.strip.wide ? row[0] : SKY_FROM;
    }
    for (x = 0; x < far.strip.wide; x++) {
        for (y = 0; far.strip.dots[y * far.strip.wide + x] >= SKY_FROM; y++) {
            if (y + 1 == far.strip.high) {
                fail("there is no cloud under the sky");
            }
        }
        far.head[x] = y;
    }

    q.colour_of = race_colour_of(&colours);
    q.length = CLOUDS_LONG;
    q.number = 2;
    q.piece = quilt_lowered;
    q.ctx = &near;
    q.art_wide = 4 * RACE_STRIP;
    q.high = near.high;
    q.overlap = 20;
    q.least = 24;
    q.end = 70;
    q.heights = near_heights;
    q.height_count = COUNT(near_heights);
    q.plainly = 40;
    wide = quilt(&q);
    pack_strip(pack, "cloud_wide_map", &wide, NEAR_PALETTE, CLOUD_LINES);
    q.piece = far_at;
    q.ctx = &far;
    q.art_wide = 2 * RACE_STRIP;
    q.high = far.strip.high;
    q.overlap = 14;
    q.least = 14;
    q.end = 44;
    q.heights = far_heights;
    q.height_count = COUNT(far_heights);
    q.plainly = 20;
    wide = quilt(&q);
    pack_strip(pack, "cloud_wide_far_map", &wide, FAR_PALETTE, CLOUD_LINES);
}

static void lands(const Program *program, Pack *pack)
{
    Bytes piece = program_piece(program, land), all = { 0 };
    int n;

    pack_bytes(pack, "flight_land_tiles", &piece, 64);
    for (n = 0; n < COUNT(night_maps); n++) {
        piece = program_piece(program, night_maps[n]);
        put_bytes(&all, piece.p, piece.n);
    }
    pack_bytes(pack, "flight_night_map", &all, 1);
    share("flight_day_map");                    /* it is the same in both, and takes a while */
    if (!program->rom->jp) {
        piece = program_piece(program, day_map);
        if (piece.n < SIDE * SIDE) {
            fail("the land's map is too short");
        }
        pack_raw(pack, "flight_day_map", planes_wider(piece.p, SIDE, LARGER, 2, 60), SIDE * LARGER * SIDE * LARGER, 1);
    }
    scene_pack_words(pack, "flight_night_colours", program_plain(program, night_colours, 256));
    all = (Bytes){ 0 };
    for (n = 0; n < COUNT(day_colours); n++) {
        piece = program_plain(program, day_colours[n], 256);
        put_bytes(&all, piece.p, piece.n);
    }
    scene_pack_words(pack, "flight_day_colours", all);
    scene_pack_words(pack, "flight_sprite_colours", program_plain(program, sprite_colours, 64));
    scene_pack_words(pack, "flight_more_colours", program_piece(program, more_colours));
}

/* The balloons that say that the game is ready, and more of the kind. */
static void ready(const Program *program, Pack *pack)
{
    Bytes piece = program_piece(program, balloons), tiles = scene_dots(piece.p, piece.n / 32 * 32, 4), ordered = { 0 };
    int starts[READY_PICTURES + 1], sizes[2 * READY_PICTURES], n;
    Parts lists[READY_PICTURES];

    piece = program_piece(program, balloon_order);
    for (n = 0; n < (int)piece.n; n++) {
        size_t at = 64 * (size_t)piece.p[n];

        if (at < tiles.n) {
            put_bytes(&ordered, tiles.p + at, 64);
        } else {                                /* some of the order's numbers lie behind the last tile: they are empty */
            put_zeros(&ordered, 64);
        }
    }
    pack_bytes(pack, "ready_tiles", &ordered, 64);
    for (n = 0; n < READY_PICTURES; n++) {
        const u8 *one = program_at(program, READY + 8 * n, 8);

        starts[n] = floor_div((int)le16(one) - READY_TILES, 32);
        sizes[2 * n] = (int)le16(one + 4);
        sizes[2 * n + 1] = (int)le16(one + 6);
        lists[n] = program_parts(program, program_own(program, (int)le16(one + 2)), PART_LARGE);
    }
    starts[n] = (int)piece.n;
    pack_u16(pack, "ready_tile_starts", starts, COUNT(starts));
    pack_u16(pack, "ready_sizes", sizes, COUNT(sizes));
    scene_pack_part_lists(pack, "ready_parts", lists, READY_PICTURES);
}

static void moon_and_clouds(const Program *program, Pack *pack)
{
    Bytes piece = program_piece(program, moon), out = { 0 };
    size_t n;

    for (n = 0; n < piece.n / 32 * 32; n++) {
        put_u8(&out, piece.p[n] & 15);
        put_u8(&out, piece.p[n] >> 4);
    }
    pack_bytes(pack, "moon_tiles", &out, 64);
    piece = program_piece(program, moon_map);
    pack_bytes(pack, "moon_map", &piece, 1);
    piece = program_piece(program, clouds);
    out = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "cloud_tiles", &out, 64);
    out = scene_map_cells(program_piece(program, near_map));
    pack_bytes(pack, "cloud_map", &out, 6);
    out = scene_map_cells(program_piece(program, far_map));
    pack_bytes(pack, "cloud_far_map", &out, 6);
    share_strip("cloud_wide_map");
    share_strip("cloud_wide_far_map");
    if (!program->rom->jp) {
        wide_clouds(program, pack);
    }
    scene_pack_words(pack, "cloud_colours", program_plain(program, cloud_colours, 96));
}

void build_scene_flight(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Bytes piece, out;
    Parts star;

    lands(&program, pack);
    piece = program_piece(&program, fireworks_at);
    out = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "firework_tiles", &out, 64);
    fireworks(&program, pack);
    ready(&program, pack);
    out = flyer_tiles(program_piece(&program, flyer));
    pack_bytes(pack, "flyer_tiles", &out, 64);
    scene_pack_words(pack, "flyer_colours", program_plain(&program, flyer_colours, 32));
    moon_and_clouds(&program, pack);

    piece = program_piece(&program, star_dust);         /* of 4 colours */
    out = scene_dots_of_four(piece.p, piece.n);
    pack_bytes(pack, "star_dust_tiles", &out, 64);
    scene_pack_words(pack, "falling_star_colours", program_plain(&program, star_colours, 32));
    scene_pack_words(pack, "star_dust_colours", program_plain(&program, dust_colours, 32));
    star = program_parts(&program, STAR, PART_SIGNED | PART_CLIPPED);
    scene_pack_parts(pack, "falling_star", star.p, star.n);
    program_pack_u8(&program, pack, "flight_names", NAMES, NAMES_END - NAMES);
}
