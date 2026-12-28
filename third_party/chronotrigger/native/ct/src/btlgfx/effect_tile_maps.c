/*
 * effect_tile_maps.c: the pictures of a screen effect on layer 3, and its colours.
 *
 * An effect has up to 24 pictures of 256 by 256 dots. The layer is four of them, quarters of a square of 512 dots that
 * goes round, and a script says which picture stands in which quarter. The original's screen saw 256 by 224 dots of it.
 *
 * A larger window sees more, and there the square alone is not enough: a mist that filled the screen would end at the
 * edge of its quarter, and a disc would come again beside itself. So the map is laid out anew for the place where the
 * layer stands (BattleGfxSpreadEffectPicture). What the original's screen shows is always the quarters as they are.
 * Past the quarters that it touches it goes by what lies at that side:
 *
 *  - Discs, lumps, bubbles and lightning have pictures of their own for the sides (effect_side_picture), made of the
 *    same art, so that nothing is seen twice. Those that drift by have some for all the way they go.
 *  - If the next quarter has the same picture, or one whose dots join it, that one follows, as it did.
 *  - A picture that fills its quarter, a "field", goes on to every edge of the window: repeated as it is when its two
 *    edges fit together, else mirrored, so that nothing breaks off. Some effects are fields whatever a single picture
 *    of theirs has at its edges, and some come from above or stand on the ground: `reaches` has those.
 *  - Any other picture is whole and alone: it is there once across, where the original's screen has it, and nowhere if
 *    that sees nothing of its quarter. Down the square goes round as it did, for no window is high enough to see a
 *    picture twice.
 *  - A field in the next quarter is not seen behind a picture that ends: some effect keeps it ready there, or has moved
 *    it out of sight to flicker.
 */
#include <string.h>

#include "btlgfx/btlgfx_screen.h"
#include "system/game.h"
#include "video/view.h"

enum { EMPTY_TILE = 0xEE };
static const Cell empty_cell = { .tile = EMPTY_TILE };

/* ---- the colours ---- */

/*
 * @routine CD:1004 BattleGfxLoadEffectColours
 * WHAT IT DOES: Loads the effect's colours, two sets of three: 25 to 27 and 29 to 31.
 */
void BattleGfxLoadEffectColours(void)
{
    enum { PALETTE = 4, COLOURS = 3 };

    for (unsigned n = 0; n < COUNT(screen_effect.colour_sets); n++) {
        u8 set = screen_effect.colour_sets[n];

        if (set == EFFECT_NONE) {
            continue;
        }
        for (unsigned colour = 0; colour < COLOURS; colour++) {
            unsigned number = EFFECT_COLOURS_FIRST + n * PALETTE + 1 + colour;

            screen_colours[number] = shown_colours[number] = effect_colours[set][colour];
        }
    }
}

/* ---- which picture stands where ---- */

enum {
    QUARTER = EFFECT_PICTURE_SIDE,      /* cells of 16 dots across, and down */
    CELL_DOTS = 16,
    QUARTER_DOTS = QUARTER * CELL_DOTS,
    MAP_COLUMNS = EFFECT_MAP_CELLS / 2, MAP_ROWS = EFFECT_PICTURE_ROWS / 2,     /* the map, in such cells */
    QUARTERS = 4
};

/* The cells that the original's screen touches, on a plane without an end on which the square stands over and over, and
   what the quarters have: what the map was laid out for. */
typedef struct Spread {
    s32 left, right, top, foot;
    u16 effect;
    u8 maps[QUARTERS];
    u8 sides;                           /* how many pictures there are for the sides of one, 0 when none are seen */
} Spread;
static Spread spread;
static bool is_spread, round_is_spread;     /* the second: for lines that come round too */

/*
 * @routine CD:1052 BattleGfxClearEffectMaps, CD:1061 BattleGfxClearEffectMapPart
 * WHAT IT DOES: Leaves all four quarters empty. The rows of the battle's own windows in the same map stay.
 */
void BattleGfxClearEffectMaps(void)
{
    memset(screen_effect.shown_map, MAP_NONE, sizeof screen_effect.shown_map);
    map_fill(&effect_layer_map, 0, 0, EFFECT_MAP_CELLS, EFFECT_PICTURE_ROWS, empty_cell);
    is_spread = false;
}

/*
 * WHAT IT DOES: Puts a picture into its quarter. The next one goes to the first quarter again, unless a script says
 *   otherwise. A number past the effect's pictures empties the quarter.
 */
void BattleGfxShowEffectMap(void)
{
    bool there = screen_effect.map < effect_records[screen_effect.number].maps;

    screen_effect.shown_map[screen_effect.map_quarter % QUARTERS] = there ? screen_effect.map : MAP_NONE;
    screen_effect.map_quarter = 0;
    screen_effect.map_waits = false;
}

/* ---- which effects go on ---- */

/* Where an effect's pictures go on though they do not fill their quarters. */
enum {
    REACHES_UP = 1, REACHES_DOWN = 2,
    REACHES_ALL = 4                     /* to every side, all its pictures alike, so that no picture of a movement is
                                           without what the others have beside the screen */
};
static const u8 reaches[] = {
    [0x00] = REACHES_ALL, [0x66] = REACHES_ALL,                         /* discs that burst */
    [0x02] = REACHES_ALL, [0x3E] = REACHES_ALL, [0x23] = REACHES_ALL,   /* nets of lightning */
    [0x22] = REACHES_ALL, [0x48] = REACHES_ALL,                         /* lightning all over the screen */
    [0x1C] = REACHES_ALL, [0x3F] = REACHES_ALL, [0x77] = REACHES_ALL,   /* a rain of lumps, and one that rises */
    [0x2B] = REACHES_ALL, [0x3A] = REACHES_ALL, [0x70] = REACHES_ALL,   /* bubbles */
    [0x6A] = REACHES_ALL,                                               /* a grid of small squares */
    [0x06] = REACHES_UP, [0x36] = REACHES_UP, [0x3C] = REACHES_UP,      /* whirlwinds */
    [0x1D] = REACHES_UP, [0x35] = REACHES_UP, [0x5B] = REACHES_UP,      /* beams from above */
    [0x63] = REACHES_UP, [0x83] = REACHES_UP,
    [0x45] = REACHES_UP, [0x5F] = REACHES_UP, [0x73] = REACHES_UP,      /* lightning that strikes somebody */
    [0x17] = REACHES_UP | REACHES_DOWN, [0x31] = REACHES_UP | REACHES_DOWN,     /* columns */
    [0x61] = REACHES_UP | REACHES_DOWN,
    [0x67] = REACHES_DOWN                                               /* pillars out of the ground */
};

static unsigned reach_of(unsigned effect) { return effect < COUNT(reaches) ? reaches[effect] : 0; }

/* ---- what a picture is like at its edges ---- */

typedef enum Side { SIDE_LEFT, SIDE_RIGHT, SIDE_HEAD, SIDE_FOOT, SIDES } Side;
static Side opposite(Side side) { return (Side)(side ^ 1); }

typedef struct Look {
    const EffectPicture *picture;       /* NULL: an empty quarter */
    u8 map;
    u8 rows;                            /* 16, or 15 for those whose last row is empty */
    bool touches[SIDES];                /* has dots at that edge */
    bool field;                         /* fills its quarter from side to side, and to the head or the foot, or belongs
                                           to an effect that reaches all sides */
    bool goes_on[SIDES];
    bool only_mirrored;                 /* one of several pictures that all go on in the same way */
    bool edges[SIDES][QUARTER_DOTS];    /* where, along the edge */
} Look;

static bool row_is_empty(const EffectPicture *shown, unsigned row)
{
    for (unsigned column = 0; column < QUARTER; column++) {
        if (shown->cells[row][column].tile != EMPTY_TILE) {
            return false;
        }
    }
    return true;
}

/* Which of a cell's four tiles is in its left or right and its upper or lower half. */
static u16 tile_of(Cell cell, unsigned right, unsigned lower)
{
    return (u16)(cell.tile + (cell.hflip ? 1 - right : right) + 16 * (cell.vflip ? 1 - lower : lower));
}

static bool has_dot(const EffectPicture *shown, unsigned x, unsigned y)
{
    Cell cell = shown->cells[y / CELL_DOTS][x / CELL_DOTS];
    unsigned column = x % 8, row = y % 8;
    const Tile *tile = tile_at(&effect_layer_tiles, tile_of(cell, x / 8 % 2, y / 8 % 2));

    return tile->dots[cell.vflip ? 7 - row : row][cell.hflip ? 7 - column : column] != 0;
}

static void look_at_edge(Look *look, Side side, unsigned length, unsigned last)
{
    for (unsigned n = 0; n < length; n++) {
        bool dot = side == SIDE_LEFT || side == SIDE_RIGHT ? has_dot(look->picture, last, n)
                                                           : has_dot(look->picture, n, last);

        look->edges[side][n] = dot;
        look->touches[side] |= dot;
    }
}

static void look_at(Look *look, u8 map)
{
    enum { ROWS_TO_FOOT = 15, ROWS_OF_RING = 14 };
    unsigned rows = QUARTER, reach = reach_of(screen_effect.number);
    bool all = (reach & REACHES_ALL) != 0;

    *look = (Look){ .map = map, .rows = QUARTER };
    if (map == MAP_NONE) {
        return;
    }
    look->picture = effect_picture(screen_effect.number, map);
    while (!all && rows > 0 && row_is_empty(look->picture, rows - 1)) {
        rows--;
    }
    look_at_edge(look, SIDE_LEFT, QUARTER_DOTS, 0);
    look_at_edge(look, SIDE_RIGHT, QUARTER_DOTS, QUARTER_DOTS - 1);
    if (rows != ROWS_OF_RING) {
        look_at_edge(look, SIDE_HEAD, QUARTER_DOTS, 0);
    }
    if (rows >= ROWS_TO_FOOT) {
        look->rows = (u8)rows;
        look_at_edge(look, SIDE_FOOT, QUARTER_DOTS, rows * CELL_DOTS - 1);
    }
    look->field = all || (look->touches[SIDE_LEFT] && look->touches[SIDE_RIGHT]
                          && (look->touches[SIDE_HEAD] || look->touches[SIDE_FOOT]));
    look->only_mirrored = all && effect_records[screen_effect.number].maps > 1;
    for (Side side = SIDE_LEFT; side < SIDES; side++) {
        look->goes_on[side] = all || (look->field && look->touches[side]);
    }
    look->goes_on[SIDE_HEAD] |= (reach & REACHES_UP) != 0;
    look->goes_on[SIDE_FOOT] |= (reach & REACHES_DOWN) != 0;
}

/* ---- how the picture goes on ---- */

typedef enum GoesOn {
    AS_IT_IS,                           /* the quarters follow each other as the square has them */
    WITH_NOTHING, REPEATED, MIRRORED
} GoesOn;

/* Whether most of the dots at two edges that meet have dots on the other side. */
static bool join(const Look *own, const Look *next, Side side)
{
    const bool *here = own->edges[side], *there = next->edges[opposite(side)];
    unsigned either = 0, both = 0;

    if ((side == SIDE_FOOT && own->rows != QUARTER) || (side == SIDE_HEAD && next->rows != QUARTER)) {
        return false;                   /* an empty row lies between them */
    }
    for (unsigned n = 0; n < QUARTER_DOTS; n++) {
        either += here[n] || there[n];
        both += here[n] && there[n];
    }
    return either != 0 && 2 * both >= either;
}

static GoesOn goes_on(const Look *own, const Look *next, Side side)
{
    if (own->map == next->map) {
        return AS_IT_IS;
    }
    if (!own->goes_on[side]) {
        return next->field ? WITH_NOTHING : AS_IT_IS;
    }
    if (join(own, next, side)) {
        return AS_IT_IS;
    }
    if (own->only_mirrored) {
        return MIRRORED;
    }
    return memcmp(own->edges[side], own->edges[opposite(side)], sizeof own->edges[side]) == 0 ? REPEATED : MIRRORED;
}

/* What lies behind each side: across for the upper and the lower quarters, down for the left and the right ones. */
typedef struct Layout {
    Look looks[QUARTERS];
    GoesOn past[SIDES][2];
} Layout;

static int quarter_of(int cell) { return cell >> 4; }       /* on the plane, below 0 too */

static const Look *look_in(const Layout *layout, int across, int down)
{
    return &layout->looks[(down & 1) * 2 + (across & 1)];
}

static void lay_out(Layout *layout, const Spread *now)
{
    int left = quarter_of(now->left), right = quarter_of(now->right);
    int top = quarter_of(now->top), foot = quarter_of(now->foot);

    for (unsigned n = 0; n < QUARTERS; n++) {
        look_at(&layout->looks[n], now->maps[n]);
    }
    for (int n = 0; n < 2; n++) {
        layout->past[SIDE_LEFT][n] = goes_on(look_in(layout, left, n), look_in(layout, left - 1, n), SIDE_LEFT);
        layout->past[SIDE_RIGHT][n] = goes_on(look_in(layout, right, n), look_in(layout, right + 1, n), SIDE_RIGHT);
        layout->past[SIDE_HEAD][n] = goes_on(look_in(layout, n, top), look_in(layout, n, top - 1), SIDE_HEAD);
        layout->past[SIDE_FOOT][n] = goes_on(look_in(layout, n, foot), look_in(layout, n, foot + 1), SIDE_FOOT);
    }
}

/* ---- the map ---- */

/* Where a cell of the plane has its picture from, one way: which quarter, which cell of that, and turned or not. */
typedef struct Source { int quarter; int cell; bool turned; } Source;

static Source as_it_is(int cell) { return (Source){ quarter_of(cell), cell & (QUARTER - 1), false }; }

/* The same for a cell past a picture of `size` cells in a quarter that is repeated or mirrored over and over. */
static Source gone_on(int cell, int quarter, int size, GoesOn how)
{
    int round = how == MIRRORED ? 2 * size : size;
    int within = (cell - quarter * QUARTER) % round;

    if (within < 0) {
        within += round;
    }
    if (within >= size) {
        return (Source){ quarter, round - 1 - within, true };
    }
    return (Source){ quarter, within, false };
}

/* The picture's cell for a cell of the plane. A picture that is no field is there once across, or with `comes_round`
   every 512 dots. */
static Cell cell_of(const Layout *layout, const Spread *now, int x, int y, bool comes_round)
{
    bool left = quarter_of(x) < quarter_of(now->left), right = quarter_of(x) > quarter_of(now->right);
    bool above = quarter_of(y) < quarter_of(now->top), below = quarter_of(y) > quarter_of(now->foot);
    Side side = left ? SIDE_LEFT : SIDE_RIGHT, end = above ? SIDE_HEAD : SIDE_FOOT;
    int near_x = quarter_of(left ? now->left : right ? now->right : x);
    int near_y = quarter_of(above ? now->top : below ? now->foot : y);
    GoesOn across = left || right ? layout->past[side][near_y & 1] : AS_IT_IS, down = AS_IT_IS;
    Source from_x, from_y;
    int column = across == AS_IT_IS ? quarter_of(x) : near_x;
    const Look *look = look_in(layout, column, near_y);
    Cell cell;

    /* The empty last row of a picture of fifteen belongs to what follows, once the screen does not show it. */
    if (y > now->foot && quarter_of(y) == quarter_of(now->foot) && (y & (QUARTER - 1)) >= look->rows
        && layout->past[SIDE_FOOT][column & 1] >= REPEATED) {
        below = true;
    }
    if (above || below) {
        down = layout->past[end][column & 1];
    }
    if ((above || below) && down == AS_IT_IS && (left || right)) {
        across = layout->past[side][quarter_of(y) & 1];     /* another picture is there, which goes on in its own way */
    }
    if (across == WITH_NOTHING || down == WITH_NOTHING) {
        return empty_cell;
    }
    column = across == AS_IT_IS ? quarter_of(x) : near_x;
    look = look_in(layout, column, down == AS_IT_IS ? quarter_of(y) : near_y);
    if (look->picture == NULL) {
        return empty_cell;
    }
    if (!look->field && (left || right) && !comes_round) {
        return empty_cell;              /* the quarters that the screen touches have it, or it is not to be seen */
    }
    from_x = across == AS_IT_IS ? as_it_is(x) : gone_on(x, near_x, QUARTER, across);
    from_y = down == AS_IT_IS ? as_it_is(y) : gone_on(y, near_y, look->rows, down);
    cell = look->picture->cells[from_y.cell][from_x.cell];
    cell.hflip ^= from_x.turned;
    cell.vflip ^= from_y.turned;
    return cell;
}

/* The same for an effect that has pictures for its sides: the plane has its picture once, and those beside it. Nothing
   is there while the screen sees none of a quarter with a picture, for so an effect flickers. */
static Cell side_cell_of(const Layout *layout, const Spread *now, int x, int y)
{
    bool above = quarter_of(y) < quarter_of(now->top), below = quarter_of(y) > quarter_of(now->foot);
    int near_y = quarter_of(above ? now->top : below ? now->foot : y), number = quarter_of(x);
    int column = look_in(layout, quarter_of(now->left), near_y)->picture != NULL ? quarter_of(now->left)
                                                                                : quarter_of(now->right);
    const Look *look = look_in(layout, column, near_y);
    const EffectPicture *picture = look->picture;
    GoesOn down = above || below ? layout->past[above ? SIDE_HEAD : SIDE_FOOT][column & 1] : AS_IT_IS;
    Source from = as_it_is(y);
    Cell cell;

    if (picture == NULL || down == WITH_NOTHING) {
        return empty_cell;
    }
    if (down != AS_IT_IS) {
        from = gone_on(y, near_y, look->rows, down);
    } else if (above || below) {
        look = look_in(layout, column, quarter_of(y));
        picture = look->picture;
    }
    if (picture == NULL) {
        return empty_cell;
    }
    if (number != 0) {
        unsigned side = number < 0 ? 0 : 1 + (unsigned)(number - 1) % (now->sides - 1u);

        picture = effect_side_picture(now->effect, look->map, side);
    }
    cell = picture->cells[from.cell][x & (QUARTER - 1)];
    cell.vflip ^= from.turned;
    return cell;
}

/* A cell of 16 dots into the map, which has tiles of 8. */
static void put_cell(unsigned column, unsigned row, Cell cell)
{
    for (unsigned part = 0; part < 4; part++) {
        Cell *place = map_at(&effect_layer_map, 2 * column + part % 2, 2 * row + part / 2);

        *place = cell;
        place->tile = tile_of(cell, part % 2, part / 2);
    }
}

static bool same_spread(const Spread *one, const Spread *other)
{
    return one->left == other->left && one->right == other->right && one->top == other->top && one->foot == other->foot
        && one->effect == other->effect && one->sides == other->sides && memcmp(one->maps, other->maps, sizeof one->maps) == 0;
}

/*
 * WHAT IT DOES: Lays the effect's picture out over layer 3's map, round the place where the layer stands.
 * HOW: Each cell of the map stands for that one of the cells of the plane, 2048 dots apart across and 512 down, which
 *   is nearest to the middle of the screen. It is all done again only when the layer has come to other cells or shows
 *   other pictures. Lines that an effect sends round and round have the picture a second time, from EFFECT_ROUND_ROWS
 *   on.
 */
void BattleGfxSpreadEffectPicture(int across, int down, bool comes_round)
{
    Spread now = {
        .left = across >> 4, .right = (across + SCREEN_WIDTH - 1) >> 4,
        .top = (down + 1) >> 4, .foot = (down + SCREEN_LINES) >> 4, .effect = screen_effect.number
    };
    int first_x = now.left + QUARTER / 2 - MAP_COLUMNS / 2, first_y = now.top + QUARTER / 2 - 1 - MAP_ROWS / 2;
    Layout layout;

    memcpy(now.maps, screen_effect.shown_map, sizeof now.maps);
    if (view.margin > 0 && !comes_round) {
        now.sides = (u8)effect_sides(screen_effect.number);
    }
    if (is_spread && (round_is_spread || !comes_round) && same_spread(&now, &spread)) {
        return;
    }
    lay_out(&layout, &now);
    for (int y = first_y; y < first_y + MAP_ROWS; y++) {
        for (int x = first_x; x < first_x + MAP_COLUMNS; x++) {
            unsigned column = (unsigned)x & (MAP_COLUMNS - 1), row = (unsigned)y & (MAP_ROWS - 1);

            put_cell(column, row, now.sides != 0 ? side_cell_of(&layout, &now, x, y)
                                                 : cell_of(&layout, &now, x, y, false));
            if (comes_round) {
                put_cell(column, EFFECT_ROUND_ROWS / 2 + row, cell_of(&layout, &now, x, y, true));
            }
        }
    }
    map_changed(&effect_layer_map, 0, EFFECT_PICTURE_ROWS);
    if (comes_round) {
        map_changed(&effect_layer_map, EFFECT_ROUND_ROWS, EFFECT_PICTURE_ROWS);
    }
    spread = now;
    is_spread = true;
    round_is_spread = comes_round;
}
