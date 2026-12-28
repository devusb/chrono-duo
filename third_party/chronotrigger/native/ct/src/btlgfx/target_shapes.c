/* target_shapes.c: areas on the battlefield: who stands in a row, a triangle, a line or a circle. The area is
   search_area; whom it holds goes into a list, those that it was laid by at the front. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"

/* Is he there, not held back, not fallen, and does he take part? */
static bool can_be_hit(unsigned fighter)
{
    return figures[fighter].present && figures[fighter].hiding != FIGURE_KEPT_BACK && !figures[fighter].is_out
        && !(fighter < MEMBERS && member_sits_out[fighter]);
}

typedef bool IsInside(const void *area, Point place);

/* All of one side who stand in an area, from the list's second place on: the first is left for the one that the area
   was laid by, who is not looked at himself. */
static void list_those_inside(u8 list[FIGHTERS + 1], bool of_members, u8 left_out, IsInside *is_inside,
                              const void *area)
{
    unsigned found = 1;

    for (unsigned n = 0; n < FIGHTERS + 1; n++) {
        list[n] = FIGHTER_NONE;
    }
    for (unsigned n = of_members ? 0 : FIRST_ENEMY; n < (of_members ? (unsigned)MEMBERS : (unsigned)FIGHTERS); n++) {
        if (n != left_out && can_be_hit(n) && is_inside(area, mover_place(figure_mover(n)))) {
            list[found++] = (u8)n;
        }
    }
}

static unsigned list_length(const u8 list[FIGHTERS + 1])
{
    unsigned length = 0;

    while (list[length] != FIGHTER_NONE) {
        length++;
    }
    return length;
}

static unsigned empty_list(u8 list[FIGHTERS + 1])
{
    for (unsigned n = 0; n < FIGHTERS + 1; n++) {
        list[n] = FIGHTER_NONE;
    }
    return 0;
}

/* ---- a row ---- */

static bool is_in_row(const void *area, Point place)
{
    enum { REACH = 32 };
    int height = *(const s16 *)area;

    return place.y >= height - REACH && place.y <= height + REACH;
}

/*
 * @routine C1:2332 BattleGfxFindInRow
 * WHAT IT DOES: Lists those who stand at about the same height as a certain fighter, from 32 dots above him to 32
 *   below. He himself is always the first.
 */
unsigned BattleGfxFindInRow(u8 list[FIGHTERS + 1])
{
    u8 middle = search_area.fighters[0];

    if (middle >= FIGHTERS) {
        return empty_list(list);
    }
    list_those_inside(list, search_area.of_members, middle, is_in_row, &figure_mover(middle)->y);
    list[0] = middle;
    return list_length(list);
}

/* ---- ways seen from a point ---- */

/* A part of the full turn, as it is seen from a point: from one angle on, growing, to the other. */
typedef struct Sector { Point from; u8 first, last; } Sector;

static bool is_in_sector(const Sector *sector, Point place)
{
    u8 angle = BattleGfxAngleBetween(sector->from, place);

    if (sector->last < sector->first) {
        return angle <= sector->last || angle >= sector->first;
    }
    return angle >= sector->first && angle <= sector->last;
}

typedef struct Sectors { Sector each[3]; unsigned count; } Sectors;

static bool is_in_sectors(const void *area, Point place)
{
    const Sectors *sectors = area;

    for (unsigned n = 0; n < sectors->count; n++) {
        if (!is_in_sector(&sectors->each[n], place)) {
            return false;
        }
    }
    return true;
}

/* ---- a triangle ---- */

static void swap_points(Point *one, Point *other)
{
    Point kept = *one;

    *one = *other;
    *other = kept;
}

/* Puts the three corners in order: the leftmost is the third and the rightmost the second; then, by their heights, so
   that going round them is always the same way. */
static void order_corners(Point *a, Point *b, Point *c)
{
    if (c->x >= a->x) {
        swap_points(c, a);
    }
    if (c->x >= b->x) {
        swap_points(c, b);
    }
    if (a->x >= b->x) {
        swap_points(a, b);
    }
    if (c->x == a->x) {
        if (c->y < a->y) {
            swap_points(c, a);
        }
    } else if (a->x == b->x) {
        if (b->y < a->y) {
            swap_points(b, a);
        }
    } else if (a->y > b->y || a->y > c->y) {
        swap_points(c, b);
    }
}

static Sector corner_sector(Point corner, Point first, Point last)
{
    return (Sector){ corner, BattleGfxAngleBetween(corner, first), BattleGfxAngleBetween(corner, last) };
}

/*
 * @routine C1:23A4 BattleGfxFindInTriangle
 * WHAT IT DOES: Lists the enemies who stand inside the triangle whose corners are the three members of the party.
 * HOW: The corners are put in order by where they lie across the screen. An enemy is inside if, seen from every corner,
 *   it is between the two others.
 */
unsigned BattleGfxFindInTriangle(u8 list[FIGHTERS + 1])
{
    Point a = mover_place(figure_mover(0)), b = mover_place(figure_mover(1)), c = mover_place(figure_mover(2));
    Sectors sides;

    order_corners(&a, &b, &c);
    sides = (Sectors){ { corner_sector(a, b, c), corner_sector(b, c, a), corner_sector(c, a, b) }, 3 };
    list_those_inside(list, false, FIGHTER_NONE, is_in_sectors, &sides);
    BattleGfxCloseListGap(list);
    return list_length(list);
}

/* ---- a line ---- */

static Point point_beside(Point place, u8 angle, int far)
{
    return (Point){
        (s16)(place.x + BattleGfxSineTimes((u8)(angle + QUARTER_TURN), far)),
        (s16)(place.y + BattleGfxSineTimes(angle, far))
    };
}

/*
 * @routine C1:25A3 BattleGfxFindInLine
 * WHAT IT DOES: Lists those who stand on a line from one fighter through another, or between the two.
 * HOW: Two points are set out to either side of the line at half its width: both beside the first fighter for a line
 *   that goes on for ever, one beside each for an area that ends at the second. From each point there is a quarter turn
 *   within which a fighter must be seen; he must be in both. The fighter aimed at comes first in the list.
 */
unsigned BattleGfxFindInLine(u8 list[FIGHTERS + 1])
{
    enum { SIZE_STEP = 8 };
    u8 one = search_area.fighters[0], other = search_area.fighters[1];
    int half_width = search_area.size * SIZE_STEP;
    Point from, to;
    Sectors edges = { .count = 2 };
    u8 angle;

    if (one >= FIGHTERS || other >= FIGHTERS) {
        return empty_list(list);
    }
    from = mover_place(figure_mover(one));
    to = mover_place(figure_mover(other));
    angle = BattleGfxAngleBetween(from, to);
    edges.each[0] = (Sector){
        point_beside(from, (u8)(angle - QUARTER_TURN), half_width), angle, (u8)(angle + QUARTER_TURN)
    };
    if (search_area.ends_at_second) {
        edges.each[1] = (Sector){
            point_beside(to, (u8)(angle + QUARTER_TURN), half_width), (u8)(angle + HALF_TURN),
            (u8)(angle - QUARTER_TURN)
        };
    } else {
        edges.each[1] = (Sector){
            point_beside(from, (u8)(angle + QUARTER_TURN), half_width), (u8)(angle - QUARTER_TURN), angle
        };
    }
    list_those_inside(list, search_area.of_members, other, is_in_sectors, &edges);
    BattleGfxPutMiddleFirst(list, other);
    return list_length(list);
}

/* ---- a circle ---- */

/* How many squares of 16 dots lie between two places, one way: no more than the field has. */
static int squares_apart(int one, int other)
{
    enum { FURTHEST = 15 };
    int squares = (one >> 4) - (other >> 4);

    squares = squares < 0 ? -squares : squares;
    return squares > FURTHEST ? FURTHEST : squares;
}

/* The sum of the squares is one byte in the original, so that some who stand in opposite corners of the field count as
   near. Whom an attack hits hangs on that, and it stays. */
static bool is_in_circle(const void *area, Point place)
{
    const Point *middle = area;
    int across = squares_apart(place.x, middle->x), down = squares_apart(place.y, middle->y);

    return (u8)(across * across + down * down) <= search_area.size;
}

/*
 * @routine C1:2701 BattleGfxFindInCircle
 * WHAT IT DOES: Lists those who stand near a certain fighter, who comes first if he is of the side looked for.
 * HOW: Both places are taken in steps of 16 dots; the two differences squared are not to be above the area's size.
 */
unsigned BattleGfxFindInCircle(u8 list[FIGHTERS + 1])
{
    u8 fighter = search_area.fighters[0];
    Point middle;

    if (fighter >= FIGHTERS) {
        return empty_list(list);
    }
    middle = mover_place(figure_mover(fighter));
    list_those_inside(list, search_area.of_members, fighter, is_in_circle, &middle);
    BattleGfxPutMiddleFirst(list, fighter);
    return list_length(list);
}
