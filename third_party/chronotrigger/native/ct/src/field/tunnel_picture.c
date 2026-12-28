/*
 * tunnel_picture.c: what the flight through the tunnel of light is made of (tunnel_scene.c): a floor and a ceiling of
 * coloured waves that run away toward the middle line, a star of rays that stands before them, and the colours that
 * move in both.
 *
 * The ground is a plane in depth, drawn at the window's own resolution, and its far end is worked out for each edge of
 * each row, however many the window has. The star is drawn once, a quarter of it, and shown turned four ways; it
 * reaches past the game's own screen as far as a wide or a tall window goes.
 */
#include <math.h>

#include "data/field_numbers_tables.h"
#include "data/field_screen_tables.h"
#include "field/field_frame.h"
#include "video/picture.h"

enum {
    MIDDLE_COLUMN = 128, MIDDLE_LINE = 112,
    GROUND_CELLS = 128, GROUND_ROWS_AGAIN = 64,         /* after which the ground comes round */
    GROUND_TILES = 128,                 /* one for each colour of the ground: the latter half of them is black */
    STAR_COLOURS = 128,                 /* the sprites' first palette */
    STAR_TURN = 15                      /* the colours of the star that go round */
};

/* The star's quarter: blocks of 8 by 8 tiles, each a sprite. In a set a sprite's rows of tiles are 16 apart. */
enum {
    BLOCK_TILES = 8, BLOCK_DOTS = 64, BLOCKS_ACROSS = 8, BLOCKS_DOWN = 5, BLOCKS = BLOCKS_ACROSS * BLOCKS_DOWN,
    TILES_A_ROW = 16, BLOCK_PAIR_TILES = BLOCK_TILES * TILES_A_ROW,
    STAR_WIDTH = BLOCKS_ACROSS * BLOCK_DOTS, STAR_HEIGHT = BLOCKS_DOWN * BLOCK_DOTS
};

static TileSet ground_tiles = TILES(256, GROUND_TILES);
static TileMap ground_map = MAP(GROUND_CELLS, GROUND_CELLS);
static TileSet star_tiles = TILES(16, BLOCKS / 2 * BLOCK_PAIR_TILES);

/* The sine as a number from 0 to 255. */
static unsigned sine_from_0(unsigned angle)
{
    return (unsigned)(sine_table[angle & 0xFF] + 0x80);
}

/* ---- the ground ---- */

/*
 * @routine FD:F1ED FieldTunnelMakeGround, FD:F204 FieldTunnelGroundRows
 * WHAT IT DOES: Builds the ground: slanting bands that swing from side to side. Each tile is all of one colour, so the
 *   map is a picture of colours, and each row of it counts through all of them from a start that follows a sine.
 */
static void make_ground(void)
{
    enum { ANGLE_A_ROW = 4 };

    for (unsigned colour = 0; colour < GROUND_TILES; colour++) {
        Tile *tile = tile_at(&ground_tiles, colour);

        for (unsigned y = 0; y < 8; y++) {
            for (unsigned x = 0; x < 8; x++) {
                tile->dots[y][x] = (u8)colour;
            }
        }
    }
    tiles_changed(&ground_tiles, 0, GROUND_TILES);
    for (unsigned row = 0; row < GROUND_CELLS; row++) {
        unsigned first = sine_from_0(row % GROUND_ROWS_AGAIN * ANGLE_A_ROW) / 2;

        for (unsigned column = 0; column < GROUND_CELLS; column++) {
            map_put(&ground_map, column, row, (Cell){ .tile = (u16)((first + column) % GROUND_TILES) });
        }
    }
}

/*
 * @routine FD:ED89 FieldTunnelMakeLines, FD:EF23 FieldTunnelLineSize
 * WHAT IT DOES: How many dots of the ground a column of the screen shows on the edge above a row: the fewer, the nearer
 *   it is.
 * HOW: The size is a number over the distance, which falls evenly from the picture's edges to its middle line and is
 *   not quite nothing there. So the ground goes on above and below the game's own screen by the same rule.
 */
static float ground_size(int edge)
{
    const float most = 65535.0f * 255.0f / 16384.0f, distance = 240.0f, fall = 1.75f;
    const float above = 15.5f, below = 239.5f;
    float way = edge < MIDDLE_LINE ? (float)edge + above : below - (float)edge;

    return most / (distance - fall * way);
}

/*
 * @routine FD:DCBD FieldTunnelMove
 * WHAT IT DOES: The ground as it lies in a frame: the ceiling has come four dots nearer in each, and the floor as many
 *   the other way.
 * HOW: The two meet in the middle line, where one edge belongs to both. The ground comes round, so the floor is taken
 *   at that turn of it that lies next to the ceiling.
 */
static void show_ground(unsigned frame)
{
    const float again = GROUND_ROWS_AGAIN * 8, dots_a_frame = 4.0f;
    int first = picture_first_line(), end = picture_last_line() + 1;
    GroundEdge *edges = picture_ground(&ground_tiles, &ground_map, first, end);
    float ceiling = MIDDLE_LINE + dots_a_frame * (float)frame, floor_at = -dots_a_frame * (float)(frame + 1);

    floor_at += again * roundf((ceiling - floor_at) / again);
    for (int edge = first; edge <= end; edge++) {
        float size = ground_size(edge);

        edges[edge] = (GroundEdge){
            .x = MIDDLE_COLUMN - size * (MIDDLE_COLUMN + 0.5f),
            .y = size * ((float)(edge - MIDDLE_LINE) + 0.5f) + (edge < MIDDLE_LINE ? ceiling : floor_at),
            .across_x = size, .across_y = 0.0f
        };
    }
}

/* ---- the star ---- */

static unsigned block_first_tile(unsigned block)
{
    return block / 2 * BLOCK_PAIR_TILES + block % 2 * BLOCK_TILES;
}

/*
 * @routine FD:ECD5 FieldTunnelStarDot
 * WHAT IT DOES: Draws one dot of the star's quarter.
 */
static void star_dot(unsigned x, unsigned y, unsigned colour)
{
    unsigned block = y / BLOCK_DOTS * BLOCKS_ACROSS + x / BLOCK_DOTS;
    unsigned tile = block_first_tile(block) + y % BLOCK_DOTS / 8 * TILES_A_ROW + x % BLOCK_DOTS / 8;

    tile_at(&star_tiles, tile)->dots[y % 8][x % 8] = (u8)colour;
}

/*
 * WHAT IT DOES: Draws one ray of the star, from the middle outward.
 * HOW: The colour goes on along the ray, ever more slowly, as far as the original's quarter went. Beyond it goes on as
 *   fast as it was there, but not so slowly that the light would not be seen to run any more.
 */
static void draw_ray(unsigned angle)
{
    enum { QUARTER_TURN = 0x40, PARTS = 256, OWN_DOTS = 128, SLOWEST = 0x20, COLOURS = 16 };
    unsigned step_x = (unsigned)sine_table[angle], step_y = (unsigned)sine_table[angle + QUARTER_TURN];
    unsigned x = 0, y = 0, colour = PARTS;
    int speed = PARTS + (int)(sine_from_0((angle + QUARTER_TURN) * 16) / 8);

    while (x < STAR_WIDTH * PARTS && y < STAR_HEIGHT * PARTS) {
        star_dot(x / PARTS, y / PARTS, COLOURS - colour / PARTS % COLOURS);
        colour = (colour + (unsigned)speed) & 0xFFFF;
        if (colour / PARTS % COLOURS == 0) {
            colour += PARTS;            /* the first colour of a palette is none */
        }
        if (x < OWN_DOTS * PARTS && y < OWN_DOTS * PARTS) {
            speed--;
        } else if (speed > -SLOWEST && speed < SLOWEST) {
            speed = speed < 0 ? -SLOWEST : SLOWEST;
        }
        x += step_x;
        y += step_y;
    }
}

static void put_block(Sprite *sprite, unsigned block, bool left, bool up)
{
    int x = (int)(block % BLOCKS_ACROSS) * BLOCK_DOTS, y = (int)(block / BLOCKS_ACROSS) * BLOCK_DOTS;

    *sprite = (Sprite){
        .x = (s16)(MIDDLE_COLUMN + (left ? -x - BLOCK_DOTS : x)), .y = (s16)(MIDDLE_LINE + (up ? -y - BLOCK_DOTS : y)),
        .tile = (u16)block_first_tile(block), .priority = 3, .hflip = left, .vflip = up,
        .shown = true, .wide = BLOCK_TILES, .high = BLOCK_TILES
    };
}

/* The star, 65 rays to a quarter, and its sprites. */
static void make_star(void)
{
    enum { RAYS = 65, WAYS = 4 };

    tiles_clear(&star_tiles, 0, star_tiles.count);
    for (unsigned angle = 0; angle < RAYS; angle++) {
        draw_ray(angle);
    }
    tiles_changed(&star_tiles, 0, star_tiles.count);
    for (unsigned n = 0; n < BLOCKS * WAYS; n++) {
        put_block(&picture.sprites[n], n / WAYS, n & 1, n & 2);
    }
}

/* ---- the colours ---- */

/*
 * @routine FD:EF6F FieldTunnelMakeColours, FD:F123 FieldTunnelTintGround
 * WHAT IT DOES: The colours of the ground in a frame: blue that swells and fades, and in its bright waves a tint that
 *   goes from red to green and back.
 */
static void show_ground_colours(unsigned frame)
{
    enum { FIRST_TINTED = 16, BLUE = 0x7C00 };

    for (unsigned n = 0; n < TUNNEL_GROUND_COLOURS; n++) {
        picture.colours[n] = (u16)(tunnel_ground_blues[n] << 10 | tunnel_ground_reds[n]);
    }
    for (unsigned n = 0; n < TUNNEL_TINTS; n++) {
        u16 *colour = &picture.colours[FIRST_TINTED + n];
        unsigned red = sine_from_0(frame) * tunnel_tint_shades[n] >> 8;
        unsigned green = sine_from_0(~frame) * tunnel_tint_shades[n] >> 8;

        *colour = (u16)((*colour & BLUE) | green << 5 | red);
    }
}

/*
 * @routine FD:DD65 FieldTunnelTurnStar
 * WHAT IT DOES: The star's colours in a frame: 15 steps of blue that go round by two in each, so that light runs along
 *   its rays.
 */
static void show_star_colours(unsigned frame)
{
    for (unsigned n = 0; n < STAR_TURN; n++) {
        picture.colours[STAR_COLOURS + 1 + n] = (u16)(tunnel_star_blues[1 + (n + 2 * frame) % STAR_TURN] << 10);
    }
}

/* ---- the whole ---- */

/*
 * WHAT IT DOES: Sets the tunnel's picture up: the ground on the main screen, and the star on the other one, which is
 *   mixed with it, half of each. It stays black until it is shown.
 */
void TunnelPictureMake(void)
{
    enum { MODE = 3 };

    picture_reset();
    picture.wide = true;
    picture.tall = true;
    picture.mode = MODE;
    picture.sprite_tiles = &star_tiles;
    picture.sub = SHOW_SPRITES;
    picture.math_with_sub = true;
    picture.math_half = true;
    picture.math_layers = SHOW_1;
    make_ground();
    make_star();
}

void TunnelPictureShow(unsigned frame)
{
    show_ground(frame);
    show_ground_colours(frame);
    show_star_colours(frame);
}
