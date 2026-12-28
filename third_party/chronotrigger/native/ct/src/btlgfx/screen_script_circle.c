/*
 * screen_script_circle.c: opcodes of the screen's scripts for the two circles that windows are cut to, each with a
 * middle, a radius and a style of its own.
 *
 * A circle is drawn from its equation, for each row of dots at its upper and its lower edge, so it is round in the
 * window's own dots. As in the original it is a dot wider than twice its radius, since its middle column belongs to it.
 */
#include <math.h>

#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/* For each circle: whether it covers the original's whole screen, and the greatest radius it had meanwhile. */
static struct { bool covers; u8 most; } openings[2];

/* ---- setting and moving ---- */

/*
 * @routine CD:182A BattleGfxScreenRadiusFromVariable
 * WHAT IT DOES: Gives a circle the radius that an animation script counts up in the last of the shared variables.
 */
void BattleGfxScreenRadiusFromVariable(ScreenScript *own, const u8 *operands)
{
    enum { RADIUS = 15 };

    (void)own;
    screen_circles[operands[0] & 1].radius = (u8)script.variables[RADIUS];
}

/*
 * @routine CD:1A8B BattleGfxScreenCircleShrink
 * WHAT IT DOES: Makes a circle smaller, down to nothing. The step is one of the shared variables.
 */
void BattleGfxScreenCircleShrink(ScreenScript *own, const u8 *operands)
{
    enum { STEP = 9 };
    ScreenCircle *circle = &screen_circles[operands[0] & 1];
    int radius = circle->radius - script.variables[STEP];

    (void)own;
    circle->radius = (u8)(radius < 0 ? 0 : radius);
}

/*
 * @routine CD:1A9C BattleGfxScreenCircleGrow
 * WHAT IT DOES: Makes a circle larger, up to its full radius. That and the step are shared variables.
 */
void BattleGfxScreenCircleGrow(ScreenScript *own, const u8 *operands)
{
    enum { STEP = 12, FULL = 14 };
    ScreenCircle *circle = &screen_circles[operands[0] & 1];
    int radius = circle->radius + script.variables[STEP];

    (void)own;
    circle->radius = (u8)(radius < script.variables[FULL] ? radius : script.variables[FULL]);
}

/*
 * @routine CD:1E36 BattleGfxScreenCircleStyle
 * WHAT IT DOES: Chooses how a circle is drawn. Operand: the style in the upper half, the circle in the lowest bit.
 */
void BattleGfxScreenCircleStyle(ScreenScript *own, const u8 *operands)
{
    (void)own;
    screen_circles[operands[0] & 1].style = operands[0] >> 4;
}

/*
 * @routine CD:24F3 BattleGfxScreenCircleOnTarget
 * WHAT IT DOES: Puts a circle's middle on one of the action's points. Operand: the point, and in the top bit the
 *   circle.
 * HOW: The first two points are kept in the picture before that.
 */
void BattleGfxScreenCircleOnTarget(ScreenScript *own, const u8 *operands)
{
    enum { WHICH_POINT = 0x7F };
    ScreenCircle *circle = &screen_circles[operands[0] >> 7];
    unsigned point = operands[0] & WHICH_POINT;

    (void)own;
    BattleGfxKeepFirstPairOnScreen();
    if (point < ACTION_POINTS) {
        circle->x = action_show.points[point].x;
        circle->y = action_show.points[point].y;
    }
}

/*
 * @routine CD:2FBC BattleGfxScreenCircleMove
 * WHAT IT DOES: Moves a circle and changes its radius. Operands: the circle; numbers to add to its middle across and
 *   down, which stays above line 212, and to its radius.
 */
void BattleGfxScreenCircleMove(ScreenScript *own, const u8 *operands)
{
    ScreenCircle *circle = &screen_circles[operands[0] & 1];

    (void)own;
    circle->x += (s8)operands[1];
    circle->y += (s8)operands[2];
    if (circle->y >= SHAPES_FOOT) {
        circle->y = SHAPES_FOOT - 1;
    }
    circle->radius = (u8)(circle->radius + operands[3]);
}

/*
 * @routine CD:2FED BattleGfxScreenCircleSet
 * WHAT IT DOES: Sets a circle. Operands: the style in the upper half and the circle in the lowest bit; the middle
 *   across and down; the radius.
 */
void BattleGfxScreenCircleSet(ScreenScript *own, const u8 *operands)
{
    (void)own;
    screen_circles[operands[0] & 1] = (ScreenCircle){
        .x = operands[1], .y = operands[2], .radius = operands[3], .style = operands[0] >> 4
    };
    openings[operands[0] & 1].covers = false;
}

/* ---- drawing ---- */

/* The six ways to draw a circle: how many times its radius it reaches to each side, above its middle and below it. */
typedef struct CircleForm {
    float across, up, down;
    bool column;                        /* in place of its upper half all above the middle, as wide as it is there */
} CircleForm;

/*
 * @routine CD:33B5 BattleGfxCircleStyleRound, CD:33BB BattleGfxCircleStyleFlat, CD:33C1 BattleGfxCircleStyleColumn,
 *   CD:33C7 BattleGfxCircleStyleTall, CD:33CD BattleGfxCircleStyleWide, CD:33D3 BattleGfxCircleStyleLarge
 */
static const CircleForm forms[] = {
    { .across = 1, .up = 1, .down = 1 },                    /* round */
    { .across = 1, .up = 1, .down = 0.5f },                 /* the lower half half as high */
    { .across = 1, .up = 1, .down = 0.5f, .column = true }, /* light from above, with a rounded foot */
    { .across = 1, .up = 2, .down = 2 },                    /* tall */
    { .across = 2, .up = 1, .down = 1 },                    /* wide */
    { .across = 2, .up = 2, .down = 2 }                     /* twice as large */
};

/* A circle as it is drawn: its middle and how far it reaches, in dots. */
typedef struct Oval { float x, y, across, up, down; bool column; } Oval;

/* How many times larger the oval had to be to reach a point: 1 or less when it covers it. */
static float times_to_reach(const Oval *oval, float x, float y)
{
    float across = (x - oval->x) / oval->across;
    float down = (y - oval->y) / (y < oval->y ? oval->up : oval->down);

    if (oval->column && y < oval->y) {
        down = 0;
    }
    return sqrtf(across * across + down * down);
}

/* The same for all of a picture: its corners are the furthest. */
static float times_to_cover(const Oval *oval, int left, int top, int right, int end)
{
    float upper = fmaxf(times_to_reach(oval, (float)left, (float)top), times_to_reach(oval, (float)right, (float)top));
    float lower = fmaxf(times_to_reach(oval, (float)left, (float)end), times_to_reach(oval, (float)right, (float)end));

    return fmaxf(upper, lower);
}

/*
 * How many times larger a circle is drawn than its radius says: 1, but for one that covers the whole of the original's
 * screen. It is to uncover, or to darken, everything, so it covers a wide or a tall picture too. The scripts end as
 * soon as the screen is covered, so the whole picture is with the same step. When such a circle closes, it comes in
 * from the picture's corners, evenly, and has its own size again when it leaves the screen's.
 */
static float growth(unsigned number, u8 radius, const Oval *oval)
{
    enum { LAST_LINES = 222 };          /* so many lines the original's circles could cover */
    float screen = times_to_cover(oval, 0, 0, SCREEN_WIDTH, LAST_LINES);
    float whole = fmaxf(times_to_cover(oval, battle_first_column(), battle_first_line(), battle_last_column() + 1,
                                       battle_last_line() + 1), 1);
    float leaves_at;

    if (screen > 1) {
        openings[number].covers = false;
        return 1;
    }
    if (!openings[number].covers || radius >= openings[number].most) {
        openings[number].covers = true;
        openings[number].most = radius;
        return whole;
    }
    leaves_at = radius * screen;
    return 1 + (whole - 1) * (radius - leaves_at) / (openings[number].most - leaves_at);
}

/* How far the oval reaches at a height. */
static WindowEdge edges_at(const Oval *oval, float height)
{
    float down = fminf(fabsf(height - oval->y) / (height < oval->y ? oval->up : oval->down), 1);
    float half = oval->across * sqrtf(1 - down * down);

    if (oval->column && height < oval->y) {
        half = oval->across;
    }
    return (WindowEdge){ oval->x - half, oval->x + half };
}

/*
 * @routine CD:3189 BattleGfxDrawCircle, CD:31AA BattleGfxCircleWidths, CD:31FE BattleGfxCircleEdges,
 *   CD:3273 BattleGfxFlatCircleEdges, CD:3337 BattleGfxWideCircleEdges, CD:33D9 BattleGfxCopyTallCircle,
 *   CD:347D BattleGfxCopyColumn, CD:352D BattleGfxCopyFlatCircle, CD:35A5 BattleGfxCopyCircle
 * WHAT IT DOES: Draws one of the two circles in its style, each with the window of its number. One without a radius
 *   is not drawn: the window stays as it is, and so do its rows above and below the circle.
 * HOW: A radius goes round at 128, where the circle begins with nothing again.
 */
static void BattleGfxDrawCircle(unsigned number)
{
    enum { RADIUS_ROUND = 128 };
    const ScreenCircle *circle = &screen_circles[number];
    const u8 radius = circle->radius % RADIUS_ROUND;
    const CircleForm *form;
    Oval oval;
    float times;
    int first, end;

    if (radius == 0 || circle->style >= COUNT(forms)) {
        return;
    }
    form = &forms[circle->style];
    oval = (Oval){
        .x = circle->x + 0.5f, .y = circle->y, .across = form->across * radius + 0.5f,
        .up = form->up * radius, .down = form->down * radius, .column = form->column
    };
    times = growth(number, radius, &oval);
    oval.across *= times;
    oval.up *= times;
    oval.down *= times;

    first = oval.column ? battle_first_line() : (int)roundf(oval.y - oval.up);
    first = first > battle_first_line() ? first : battle_first_line();
    end = (int)roundf(oval.y + oval.down);
    end = end <= battle_last_line() ? end : battle_last_line() + 1;
    for (int line = first; line < end; line++) {
        *window_row(number, line) = (WindowRow){ edges_at(&oval, (float)line), edges_at(&oval, (float)(line + 1)) };
    }
}

/*
 * @routine CD:2FB7 BattleGfxScreenDrawCircle
 * WHAT IT DOES: Draws a circle in its style.
 */
void BattleGfxScreenDrawCircle(ScreenScript *own, const u8 *operands)
{
    (void)own;
    BattleGfxDrawCircle(operands[0] & 1);
}

/*
 * @routine CD:1F53 BattleGfxScreenDrawSquare
 * WHAT IT DOES: Draws a square with a circle's middle and radius. With a radius of 0 nothing is drawn.
 * HOW: Which circle's middle and radius it has across the operand says. The rows it stands on are the first circle's,
 *   and so is the window: the scripts were made with it so. A side at the edge of the screen goes on to the picture's.
 */
void BattleGfxScreenDrawSquare(ScreenScript *own, const u8 *operands)
{
    const ScreenCircle *across = &screen_circles[operands[0] & 1], *down = &screen_circles[0];
    int first = down->y - down->radius, end = down->y + down->radius;

    (void)own;
    if (across->radius == 0) {
        return;
    }
    if (first <= 0) {
        first = battle_first_line();
    }
    if (end >= SHAPES_FOOT && end < shapes_end()) {
        end = shapes_end();
    }
    window_rows_fill(0, first, end,
                     window_dots(across->x - across->radius, across->x + across->radius));
}
