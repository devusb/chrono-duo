/* scene_race.c: the bike race: the bikes from all sides, the road and the land round it, what stands on the horizon, and
 * the gauges. The console showed the same few dots of the land and of the horizon again and again; scene_planes.c makes
 * more of them, and for a wide window, which shows much of the horizon at once, scene_quilt.c. */
#include "scene_planes.h"
#include "scene_program.h"
#include "scene_quilt.h"
#include "scene_race.h"
#include "scene_race_land.h"

static const Piece bikes_at = { 0x06, 0x06 }, wheels_at = { 0x09, 0x09 }, rival_at = { 0x0C, 0x0C }, colours_at = { 0x0F, 0x0F };
static const Piece sprites_at = { 0x12, 0x12 }, land_at = { 0x15, 0x15 }, land_maps[] = { { 0x18, 0x18 }, { 0x1B, 0x1B } };
static const Piece city_at = { 0x1E, 0x1E }, sky_at = { 0x21, 0x21 }, mountains_at = { 0x24, 0x24 };
static const Piece small_tiles = { 0x27, 0x27 }, large_tiles = { 0x2A, 0x2A };
enum {
    LAND_WIDE = 64, LAND_HIGH = 128, NO_ROAD_FROM = 64, WORLD = 512,    /* the road is in the upper half alone */
    PLAIN_SIDE = 2, PLAIN_TRIES = 40,

    /* places of the bikes' pictures as the console laid them out: lines of 64 dots, half of them used */
    ROOM = 0x10000, LINE = 64, SIDE = 32,
    AT_BIKES = 0x0A00, AT_SECOND = 0x3800, AT_RIVAL = 0x8A00,
    RIVAL_SIDE = 24, RIVAL_LINES = 24,
    PLAYER_PICTURES = 0x528B, PLAYER_SIZES = 0x52EB, RIVAL_PICTURES = 0x51B1, WAYS = 8,

    STRIP = RACE_STRIP, LONG = 256,             /* cells: a layer's map, and what is made of it */
    CITY_FIRST = 1, CITY_ROWS = 2, MOUNTAIN_ROWS = 3, SKY_ROWS = 12, CLOUD_ROWS = 5,
    PLAIN_COLUMNS = 6,                          /* the sky's lower rows come round after so many or fewer */
    BLOCK = 16,                                 /* cells: a row of the tiles that figures are made of */
    CITY_FITS = 170, MOUNTAINS_FIT = 170, CLOUDS_FIT = 215,
    SKY_MOVES = 26, SKY_STAYS = 44,             /* the sky's lines above the first can lie lower, those from the second on not */

    LARGE = 0x5395, SMALL = 0x53AE, EQUAL_DIGITS = 0x4772, EQUAL_DIGITS_COUNT = 11
};
static const int boosts_at[] = { 0x5385, 0x5389 }, markers_at[] = { 0x5391, 0x538D }, steer_at[] = { 0x4319, 0x4329 };
static const struct { int tile, to; } second_wheels[] = {
    { 0, 0x3808 }, { 0, 0x3E08 }, { 1, 0x4408 }, { 2, 0x4C0C }, { 3, 0x520C },
};
static const struct { int source, copy, count; } mirrors[] = {  /* pictures of 24 lines */
    { 0x0A00, 0x5A00, 3 }, { 0x2C00, 0x6C00, 2 }, { 0x3800, 0x7800, 3 }, { 0x8A00, 0xAE00, 4 },
};
/* for a wide window, in dots: what would be known again, and how far apart it is at least: the dome and the round tower,
 * the large and the small rays of light */
static const Seldom city_seldom[] = { { 44, 66, 330 }, { 90, 100, 170 } }, sky_seldom[] = { { 0, 46, 760 }, { 82, 98, 310 } };

/* ---- bikes ---- */

/* Rows of dots, as many as a row of tiles has, as tiles. */
static void put_block(Bytes *out, const u8 *rows, int step, int wide, int high)
{
    int top, column, line;

    for (top = 0; top < high; top += 8) {
        for (column = 0; column < wide; column += 8) {
            for (line = 0; line < 8; line++) {
                put_bytes(out, rows + (top + line) * step + column, 8);
            }
        }
    }
}

static void lay_in(u8 *room, int at, const Bytes *piece)
{
    if (piece->n > (size_t)(ROOM - at)) {
        fail("the bikes' pictures are too many");
    }
    memcpy(room + at, piece->p, piece->n);
}

/* All pictures of the bikes with their second wheels, a place a dot. Those that were made by turning others about are left
 * out: `picture` turns them. */
static u8 *bike_lines(const Program *program)
{
    u8 *room = NEW(u8, ROOM + SIDE * LINE);
    Bytes bikes = program_piece(program, bikes_at), wheels = program_piece(program, wheels_at);
    Bytes rival = program_piece(program, rival_at);
    int n, line;

    lay_in(room, AT_BIKES, &bikes);
    lay_in(room, AT_SECOND, &bikes);
    lay_in(room, AT_RIVAL, &rival);
    if (wheels.n < 4 * 64) {
        fail("the bikes' second wheels are too few");
    }
    for (n = 0; n < COUNT(second_wheels); n++) {
        for (line = 0; line < 8; line++) {
            memcpy(room + second_wheels[n].to + LINE * line, wheels.p + 64 * second_wheels[n].tile + 8 * line, 8);
        }
    }
    return room;
}

/* One of them as a square of SIDE dots, in its middle. */
static void picture(const u8 *room, int place, int lines, int wide, u8 *out)
{
    bool mirrored = false;
    int beside = (SIDE - wide) / 2, n, line, x;

    for (n = 0; n < COUNT(mirrors); n++) {
        if (mirrors[n].copy <= place && place < mirrors[n].copy + mirrors[n].count * 24 * LINE) {
            place += mirrors[n].source - mirrors[n].copy;
            mirrored = true;
        }
    }
    memset(out, 0, SIDE * SIDE);
    for (line = 0; line < lines && line < SIDE; line++) {
        for (x = 0; x < wide; x++) {
            out[line * SIDE + beside + (mirrored ? wide - 1 - x : x)] = room[place + LINE * line + x];
        }
    }
}

static void bikes(const Program *program, Pack *pack)
{
    const u8 *room = bike_lines(program);
    Blocks pictures = { 0 };
    Bytes out = { 0 };
    u8 *rows = NEW(u8, SIDE * BLOCK * 8);
    int which[6 * WAYS], n, line, one;

    for (n = 0; n < 6 * WAYS; n++) {
        int bytes = program_u16(program, PLAYER_SIZES + 2 * (n % WAYS));

        picture(room, program_u16(program, PLAYER_PICTURES + 2 * n), (bytes + LINE - 1) / LINE, SIDE, rows);
        which[n] = block_number(&pictures, rows, SIDE * SIDE);
    }
    pack_u8(pack, "race_player_pictures", which, 6 * WAYS);
    for (n = 0; n < 2 * WAYS; n++) {
        picture(room, program_u16(program, RIVAL_PICTURES + 2 * n), RIVAL_LINES, RIVAL_SIDE, rows);
        which[n] = block_number(&pictures, rows, SIDE * SIDE);
    }
    pack_u8(pack, "race_rival_pictures", which, 2 * WAYS);

    /* the squares as tiles, BLOCK in a row */
    for (n = 0; n < pictures.n; n += BLOCK * 8 / SIDE) {
        memset(rows, 0, SIDE * BLOCK * 8);
        for (one = 0; one < BLOCK * 8 / SIDE && n + one < pictures.n; one++) {
            for (line = 0; line < SIDE; line++) {
                memcpy(rows + line * BLOCK * 8 + one * SIDE, pictures.p[n + one].data + line * SIDE, SIDE);
            }
        }
        put_block(&out, rows, BLOCK * 8, BLOCK * 8, SIDE);
    }
    pack_bytes(pack, "race_bike_tiles", &out, 64);
}

/* ---- the horizon ---- */

Strip race_strip(const Ints *cells, int first, int count, const Bytes *tiles, int palette)
{
    Strip out = { NEW(u8, 8 * STRIP * 8 * count), 8 * STRIP, 8 * count };
    int line, n, x;

    if (cells->n < STRIP * (first + count)) {
        fail("a strip of the horizon is too short");
    }
    for (line = 0; line < 8 * count; line++) {
        for (n = 0; n < STRIP; n++) {
            int cell = cells->p[STRIP * (first + line / 8) + n];
            size_t at = (size_t)(64 * (cell & 0x3FF) + 8 * (cell & 0x8000 ? 7 - line % 8 : line % 8));

            if (at + 8 > tiles->n) {
                fail("a strip of the horizon has no tile %d", cell & 0x3FF);
            }
            for (x = 0; x < 8; x++) {
                int dot = tiles->p[at + (size_t)(cell & 0x4000 ? 7 - x : x)];

                out.dots[line * out.wide + 8 * n + x] = (u8)(dot ? (cell >> 10 & 7) * palette + dot : 0);
            }
        }
    }
    return out;
}

int *race_colour_of(const Ints *colours)
{
    int *out = NEW(int, 256), n;

    for (n = 0; n < 256; n++) {
        out[n] = n && n < colours->n ? colours->p[n] : -1;
    }
    return out;
}

/* A strip that is LONG cells long, by the numbers of the cells' columns in the old one. */
static int *longer(const Strip *strip, const Ints *colours, int most)
{
    const int *colour_of = race_colour_of(colours);
    int *first = NEW(int, STRIP * strip->high), *last = NEW(int, STRIP * strip->high), n, row;

    for (n = 0; n < STRIP; n++) {
        for (row = 0; row < strip->high; row++) {
            first[n * strip->high + row] = colour_of[strip->dots[row * strip->wide + 8 * n]];
            last[n * strip->high + row] = colour_of[strip->dots[row * strip->wide + 8 * n + 7]];
        }
    }
    return planes_panorama(first, last, strip->high, STRIP, LONG, most);
}

/* The horizon's art: its tiles of 16 colours, the small ones first, and those of 4 colours. */
typedef struct Horizon { Bytes tiles, few; Ints city, mountains, sky; } Horizon;

static Horizon horizon_art(const Program *program)
{
    Bytes small = program_piece(program, small_tiles), large = program_piece(program, large_tiles), all = { 0 };
    Horizon h;

    if (small.n > BLOCK * 32) {
        fail("the horizon's small tiles are too many");
    }
    put_bytes(&all, small.p, small.n);
    put_zeros(&all, BLOCK * 32 - small.n);
    put_bytes(&all, large.p, large.n);
    h.tiles = scene_dots(all.p, all.n / 32 * 32, 4);
    h.few = scene_dots_of_four(small.p, small.n);
    h.city = scene_words(program_piece(program, city_at));
    h.mountains = scene_words(program_piece(program, mountains_at));
    h.sky = scene_words(program_piece(program, sky_at));
    return h;
}

/* A strip as tiles, block after block. */
static void pack_city(Pack *pack, const char *name, const Strip *city)
{
    Bytes out = { 0 };
    int at;

    for (at = 0; at < city->wide; at += 8 * BLOCK) {
        put_block(&out, city->dots + at, city->wide, 8 * BLOCK, city->high);
    }
    pack_bytes(pack, name, &out, 64);
}

static void horizon(const Horizon *h, Pack *pack, const Ints *colours)
{
    Strip strip = race_strip(&h->city, CITY_FIRST, CITY_ROWS, &h->tiles, 16);
    Strip city = { NEW(u8, 8 * LONG * strip.high), 8 * LONG, strip.high };
    const int *order = longer(&strip, colours, CITY_FITS);
    Bytes cells = { 0 };
    int row, n;

    for (row = 0; row < city.high; row++) {
        for (n = 0; n < LONG; n++) {
            memcpy(city.dots + row * city.wide + 8 * n, strip.dots + row * strip.wide + 8 * order[n], 8);
        }
    }
    pack_city(pack, "race_city_tiles", &city);

    strip = race_strip(&h->mountains, 0, MOUNTAIN_ROWS, &h->few, 4);
    order = longer(&strip, colours, MOUNTAINS_FIT);
    pack_bytes(pack, "race_mountain_tiles", &h->few, 64);
    for (row = 0; row < MOUNTAIN_ROWS; row++) {
        for (n = 0; n < LONG; n++) {
            put_cell(&cells, h->mountains.p[STRIP * row + order[n]]);
        }
    }
    pack_bytes(pack, "race_mountains", &cells, 6);

    strip = race_strip(&h->sky, 0, CLOUD_ROWS, &h->tiles, 16);
    order = longer(&strip, colours, CLOUDS_FIT);
    pack_bytes(pack, "race_sky_tiles", &h->tiles, 64);
    if (h->sky.n < STRIP * SKY_ROWS) {
        fail("the race's sky is too short");
    }
    cells = (Bytes){ 0 };
    for (row = 0; row < SKY_ROWS; row++) {
        for (n = 0; n < LONG; n++) {
            put_cell(&cells, h->sky.p[STRIP * row + (row < CLOUD_ROWS ? order[n] : n % PLAIN_COLUMNS)]);
        }
    }
    pack_bytes(pack, "race_sky", &cells, 6);
}

/* The clouds lie lower, what is between them and the light below is pressed together. */
static void sky_at_height(void *ctx, int x, int height, u8 *column)
{
    const Strip *sky = ctx;
    int y;

    for (y = 0; y < sky->high; y++) {
        int from = y;

        if (y < SKY_MOVES + height) {
            from = MAX(y - height, 0);
        } else if (y < SKY_STAYS) {
            from = SKY_MOVES + (y - SKY_MOVES - height) * (SKY_STAYS - SKY_MOVES) / (SKY_STAYS - SKY_MOVES - height);
        }
        column[y] = sky->dots[from * sky->wide + x];
    }
}

static void wide_horizon(const Horizon *h, Pack *pack, const Ints *colours)
{
    static const int city_heights[] = { 0, 0, 1, 2, 3 }, mountain_heights[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 },
        sky_heights[] = { 0, 2, 4, 6, 8 };
    Strip art = race_strip(&h->city, CITY_FIRST, CITY_ROWS, &h->tiles, 16), wide;
    Quilt q = { 0 };

    q.colour_of = race_colour_of(colours);
    q.length = 8 * LONG;
    q.number = 1;
    q.ctx = &art;
    q.piece = quilt_lowered;
    q.art_wide = 8 * STRIP / 2;
    q.high = art.high;
    q.overlap = 12;
    q.least = 16;
    q.end = 40;
    q.heights = city_heights;
    q.height_count = COUNT(city_heights);
    q.seldom = city_seldom;
    q.seldom_count = COUNT(city_seldom);
    q.plainly = 30;
    wide = quilt(&q);
    pack_city(pack, "race_wide_city_tiles", &wide);

    art = race_strip(&h->mountains, 0, MOUNTAIN_ROWS, &h->few, 4);
    q.art_wide = 8 * STRIP / 4;
    q.high = art.high;
    q.overlap = 16;
    q.least = 12;
    q.end = 40;
    q.heights = mountain_heights;
    q.height_count = COUNT(mountain_heights);
    q.seldom = NULL;
    q.seldom_count = 0;
    q.plainly = 10;
    wide = quilt(&q);
    pack_strip(pack, "race_wide_mountains", &wide, 0, 4);

    art = race_strip(&h->sky, 0, SKY_ROWS, &h->tiles, 16);
    q.piece = sky_at_height;
    q.art_wide = 8 * STRIP / 2;
    q.high = art.high;
    q.overlap = 8;
    q.least = 8;
    q.end = 46;
    q.heights = sky_heights;
    q.height_count = COUNT(sky_heights);
    q.seldom = sky_seldom;
    q.seldom_count = COUNT(sky_seldom);
    q.plainly = 40;
    wide = quilt(&q);
    pack_strip(pack, "race_wide_sky", &wide, 0, 256);
}

/* ---- the land ---- */

static void lands(const Program *program, Pack *pack, const Bytes *tiles)
{
    Bytes land = { 0 }, made = { 0 };
    const int *cells;
    int n;

    for (n = 0; n < COUNT(land_maps); n++) {
        Bytes piece = program_piece(program, land_maps[n]);

        put_bytes(&land, piece.p, MIN(piece.n, LAND_WIDE * LAND_HIGH / 2));
    }
    if (land.n != LAND_WIDE * LAND_HIGH) {
        fail("the race's land is too small");
    }
    pack_raw(pack, "race_land", planes_world(land.p, LAND_WIDE, LAND_HIGH, NO_ROAD_FROM, WORLD, WORLD, PLAIN_SIDE, PLAIN_TRIES),
             WORLD * WORLD, 1);
    cells = race_wide_land(land.p, tiles, WORLD, &made);
    pack_u16(pack, "race_wide_land", cells, WORLD * WORLD);
    pack_bytes(pack, "race_wide_land_tiles", &made, 64);
}

static void single_parts(const Program *program, Pack *pack, const char *name, const int *places, int count)
{
    Parts parts = { 0 };
    int n;

    for (n = 0; n < count; n++) {
        *ADD(&parts) = program_part(program, places[n], 0);
    }
    scene_pack_parts(pack, name, parts.p, parts.n);
}

void build_scene_race(const Rom *rom, Pack *pack)
{
    Program program = program_open(rom);
    Bytes piece = program_piece(&program, colours_at), out = { 0 };
    Ints colours = scene_words(piece);
    Horizon art;
    Parts parts;
    int n;

    scene_pack_words(pack, "race_colours", piece);
    piece = program_piece(&program, land_at);
    pack_bytes(pack, "race_land_tiles", &piece, 64);
    share("race_land");                         /* it is the same in both, and takes a while */
    if (!rom->jp) {
        lands(&program, pack, &piece);
    }
    share("race_wide_land");
    share("race_wide_land_tiles");
    art = horizon_art(&program);
    horizon(&art, pack, &colours);
    share("race_wide_city_tiles");
    share_strip("race_wide_mountains");
    share_strip("race_wide_sky");
    if (!rom->jp) {
        wide_horizon(&art, pack, &colours);
    }
    bikes(&program, pack);
    piece = program_piece(&program, sprites_at);
    out = scene_dots(piece.p, piece.n, 4);
    pack_bytes(pack, "race_sprite_tiles", &out, 64);
    parts = program_parts(&program, LARGE, PART_LARGE);
    scene_pack_parts(pack, "race_large_parts", parts.p, parts.n);
    parts = program_parts(&program, SMALL, 0);
    scene_pack_parts(pack, "race_small_parts", parts.p, parts.n);
    single_parts(&program, pack, "race_boosts", boosts_at, COUNT(boosts_at));
    single_parts(&program, pack, "race_markers", markers_at, COUNT(markers_at));
    out = (Bytes){ 0 };
    for (n = 0; n < COUNT(steer_at); n++) {
        put_bytes(&out, program_at(&program, steer_at[n], 2 * WAYS), 2 * WAYS);
    }
    pack_bytes(pack, "race_steer_buttons", &out, 2);
    program_pack_u16(&program, pack, "race_equal_digits", EQUAL_DIGITS, EQUAL_DIGITS_COUNT);
}
