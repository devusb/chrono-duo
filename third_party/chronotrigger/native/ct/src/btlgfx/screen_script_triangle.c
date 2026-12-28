/*
 * screen_script_triangle.c: opcodes of the screen's scripts for the two triangles that windows are cut to. Each has a
 * middle, three corners with a distance and an angle each, two angles that squeeze it, three that turn it in space,
 * and a scale. The first operand of nearly all of them is the triangle.
 */
#include <math.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

enum { CORNERS = 3, WHOLE = 255, MODEL = 0x0F, MODELS = 7 };

static ScreenTriangle *triangle_of(const u8 *operands) { return &screen_triangles[operands[0] & 1]; }

/* ---- drawing ---- */

/* The border of the original's screen that a corner lies on. The scripts put corners there only for light that comes in
   from beyond it. */
typedef enum Border { BORDER_NONE, BORDER_LEFT, BORDER_RIGHT, BORDER_TOP, BORDER_FOOT } Border;

static Border border_of(FinePoint corner)
{
    if (corner.x == 0) {
        return BORDER_LEFT;
    }
    if (corner.x == SCREEN_WIDTH - 1) {
        return BORDER_RIGHT;
    }
    if (corner.y == 0) {
        return BORDER_TOP;
    }
    return corner.y == SHAPES_FOOT ? BORDER_FOOT : BORDER_NONE;
}

/* A corner on a border moves out to the picture's, on in the direction from `from` to it. */
static FinePoint moved_out(FinePoint corner, FinePoint from, Border border)
{
    float x = border == BORDER_LEFT ? (float)battle_first_column() : (float)battle_last_column();
    float y = border == BORDER_TOP ? (float)battle_first_line() : (float)shapes_end();

    if (border == BORDER_LEFT || border == BORDER_RIGHT) {
        return (FinePoint){ x, corner.y + (x - corner.x) * BattleGfxSlope(corner.y - from.y, corner.x - from.x) };
    }
    return (FinePoint){ corner.x + (y - corner.y) * BattleGfxSlope(corner.x - from.x, corner.y - from.y), y };
}

/* The corners as they are drawn. A side that lies along the screen's border goes out to the picture's, and the two
   sides that meet it go on as they lean; a single corner there goes straight out. */
static void corners_in_picture(const FinePoint corners[CORNERS], FinePoint drawn[CORNERS])
{
    for (unsigned n = 0; n < CORNERS; n++) {
        unsigned next = (n + 1) % CORNERS, last = (n + 2) % CORNERS;
        Border border = border_of(corners[n]);
        bool with_next = border_of(corners[next]) == border, with_last = border_of(corners[last]) == border;

        if (border == BORDER_NONE || (with_next && with_last)) {
            drawn[n] = corners[n];
        } else if (with_next || with_last) {
            drawn[n] = moved_out(corners[n], corners[with_next ? last : next], border);
        } else {
            drawn[n] = moved_out(corners[n], corners[n], border);
        }
    }
}

/*
 * @routine CD:2952 BattleGfxScreenDrawTriangle
 * WHAT IT DOES: Draws a triangle with its corners as they are.
 */
void BattleGfxScreenDrawTriangle(ScreenScript *own, const u8 *operands)
{
    FinePoint drawn[CORNERS];

    (void)own;
    corners_in_picture(triangle_of(operands)->corners, drawn);
    BattleGfxDrawTriangle(operands[0] & 1, drawn);
}

/*
 * @routine CD:2173 BattleGfxScreenDrawScaledTriangle, CD:211B BattleGfxScaleFromMiddle, CD:238D BattleGfxScaleDivision
 * WHAT IT DOES: Draws a triangle with its scale: each corner is brought nearer to the middle.
 */
static void draw_scaled(unsigned number)
{
    const ScreenTriangle *triangle = &screen_triangles[number];
    float scale = (float)triangle->scale / WHOLE;
    FinePoint drawn[CORNERS];

    corners_in_picture(triangle->corners, drawn);
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        drawn[corner].x = triangle->x + (drawn[corner].x - triangle->x) * scale;
        drawn[corner].y = triangle->y + (drawn[corner].y - triangle->y) * scale;
    }
    BattleGfxDrawTriangle(number, drawn);
}

void BattleGfxScreenDrawScaledTriangle(ScreenScript *own, const u8 *operands)
{
    (void)own;
    draw_scaled(operands[0] & 1);
}

/*
 * @routine CD:1F47 BattleGfxScreenDrawBeamTriangle
 * WHAT IT DOES: Draws a beam that comes down from above between the first two corners of a triangle.
 */
void BattleGfxScreenDrawBeamTriangle(ScreenScript *own, const u8 *operands)
{
    (void)own;
    BattleGfxDrawFallingBeam(operands[0] & 1, triangle_of(operands)->corners);
}

/* ---- corners from the field ---- */

/*
 * @routine CD:18DF BattleGfxScreenTriangleOnTargets
 * WHAT IT DOES: Puts a triangle's corners on the first three points of the action.
 */
void BattleGfxScreenTriangleOnTargets(ScreenScript *own, const u8 *operands)
{
    (void)own;
    BattleGfxScreenKeepPoints(operands[0] & 1);
}

/*
 * @routine CD:20F3 BattleGfxScreenTriangleOnParty
 * WHAT IT DOES: Puts a triangle's corners on the three members of the party.
 */
void BattleGfxScreenTriangleOnParty(ScreenScript *own, const u8 *operands)
{
    (void)own;
    for (unsigned member = 0; member < CORNERS; member++) {
        triangle_of(operands)->corners[member] = (FinePoint){ figure_mover(member)->x, figure_mover(member)->y };
    }
}

/*
 * @routine CD:21C0 BattleGfxScreenTriangleMiddle, CD:238D BattleGfxScaleDivision
 * WHAT IT DOES: Works out the middle of a triangle from its corners, and sets its scale back to the whole.
 * HOW: The middle is where the lines cross that go from a corner to the middle of the side across from it: as far
 *   across and down as the three corners are on the average.
 */
void BattleGfxTriangleMiddle(unsigned number)
{
    ScreenTriangle *triangle = &screen_triangles[number];
    const FinePoint *corners = triangle->corners;

    triangle->scale = WHOLE;
    triangle->x = (s16)lroundf((corners[0].x + corners[1].x + corners[2].x) / CORNERS);
    triangle->y = (s16)lroundf((corners[0].y + corners[1].y + corners[2].y) / CORNERS);
}

void BattleGfxScreenTriangleMiddle(ScreenScript *own, const u8 *operands)
{
    (void)own;
    BattleGfxTriangleMiddle(operands[0] & 1);
}

/* ---- setting ---- */

/*
 * @routine CD:278E BattleGfxScreenTriangleSet
 * WHAT IT DOES: Sets a triangle with three equal sides, a corner to the left. Operands: the triangle, its middle across
 *   and down, its size.
 */
void BattleGfxScreenTriangleSet(ScreenScript *own, const u8 *operands)
{
    static const u8 angles[CORNERS] = { 0xC0, 0x15, 0x6A };     /* a third of the circle apart */
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    triangle->x = operands[1];
    triangle->y = operands[2];
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        triangle->distances[corner] = operands[3];
        triangle->angles[corner] = angles[corner];
    }
    triangle->squeeze_x = triangle->squeeze_y = QUARTER_TURN;   /* not squeezed */
}

/*
 * @routine CD:26E0 BattleGfxScreenTriangleCorners
 * WHAT IT DOES: Sets the shape of a triangle. Operands: the triangle, the angles of the three corners, their distances
 *   from the middle.
 */
void BattleGfxScreenTriangleCorners(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        triangle->angles[corner] = operands[1 + corner];
        triangle->distances[corner] = operands[1 + CORNERS + corner];
    }
}

/*
 * @routine CD:2660 BattleGfxScreenSolidSet
 * WHAT IT DOES: Sets the three angles by which a triangle is turned in space. Its depth goes to 0 and its scale to the
 *   whole.
 */
void BattleGfxScreenSolidSet(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    for (unsigned axis = 0; axis < COUNT(triangle->turns); axis++) {
        triangle->turns[axis] = operands[1 + axis];
    }
    triangle->depth = 0;
    triangle->scale = WHOLE;
}

/*
 * @routine CD:20D8 BattleGfxScreenTriangleScale
 * WHAT IT DOES: Changes a triangle's scale. Operands: the triangle, the number to add.
 */
void BattleGfxScreenTriangleScale(ScreenScript *own, const u8 *operands)
{
    (void)own;
    triangle_of(operands)->scale += operands[1];
}

/*
 * @routine CD:2690 BattleGfxScreenSaveTriangles, CD:26C0 BattleGfxScreenLoadTriangles
 * WHAT IT DOES: Puts both triangles away in one of eight places, or brings them back from it. The operand is the place.
 */
static void copy_triangles(ScreenTriangle to[2], const ScreenTriangle from[2])
{
    to[0] = from[0];
    to[1] = from[1];
}

void BattleGfxScreenSaveTriangles(ScreenScript *own, const u8 *operands)
{
    (void)own;
    copy_triangles(saved_triangles[operands[0] % SAVED_TRIANGLES], screen_triangles);
}

void BattleGfxScreenLoadTriangles(ScreenScript *own, const u8 *operands)
{
    (void)own;
    copy_triangles(screen_triangles, saved_triangles[operands[0] % SAVED_TRIANGLES]);
}

/* ---- in the plane ---- */

/*
 * @routine CD:28D2 BattleGfxFlatTriangle
 * WHAT IT DOES: Works out the corners of a triangle that is only turned and squeezed in the plane.
 * HOW: The angle counts from straight down: a cosine gives the way down, a sine the way across. Each direction is
 *   squeezed by the sine of an angle of its own.
 */
static void BattleGfxFlatTriangle(ScreenTriangle *triangle)
{
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        u8 angle = triangle->angles[corner], distance = triangle->distances[corner];

        triangle->corners[corner] = (FinePoint){
            triangle->x + BattleGfxSqueezedSine(angle, distance, triangle->squeeze_x),
            triangle->y + BattleGfxSqueezedSine((u8)(angle + QUARTER_TURN), distance, triangle->squeeze_y)
        };
    }
}

/*
 * @routine CD:2717 BattleGfxScreenTriangleMove
 * WHAT IT DOES: Moves, grows, squeezes and turns a triangle in the plane, and works out its corners. Operands: the
 *   triangle; numbers to add to the middle across and down, to the three distances, to the two angles of the squeeze
 *   and to the three corners' angles.
 */
void BattleGfxScreenTriangleMove(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    triangle->x += (s8)operands[1];
    triangle->y += (s8)operands[2];
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        triangle->distances[corner] += operands[3];
        triangle->angles[corner] += operands[6];
    }
    triangle->squeeze_x += operands[4];
    triangle->squeeze_y += operands[5];
    BattleGfxFlatTriangle(triangle);
}

/*
 * @routine CD:1D56 BattleGfxScreenTriangleGrow
 * WHAT IT DOES: Lets the three corners of a triangle move outwards up to a limit. Operands: the triangle, the limit,
 *   three steps. A corner whose next distance would not be below the limit stays where it is.
 */
void BattleGfxScreenTriangleGrow(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        u8 distance = (u8)(triangle->distances[corner] + operands[2 + corner]);

        if (distance < operands[1]) {
            triangle->distances[corner] = distance;
        }
    }
}

/* ---- in space ---- */

/* The corners from three points about the middle, which are turned by the triangle's angles. */
static void corner_from_point(ScreenTriangle *triangle, unsigned corner, SpacePoint point)
{
    SpacePoint turned = BattleGfxTurnPoint(point, triangle->turns);

    triangle->corners[corner] = (FinePoint){ triangle->x + turned.x, triangle->y + turned.y };
}

/*
 * @routine CD:2843 BattleGfxTurnTriangle, CD:28A1 BattleGfxTurnTriangleCorner
 * WHAT IT DOES: Works out where the corners of a triangle that is turned in space appear.
 * HOW: Each corner is given by its angle and distance in the plane, and the triangle's depth.
 */
static void BattleGfxTurnTriangle(ScreenTriangle *triangle)
{
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        u8 angle = triangle->angles[corner], distance = triangle->distances[corner];

        corner_from_point(triangle, corner, (SpacePoint){
            .x = BattleGfxHalfSine(angle, distance), .y = BattleGfxHalfSine((u8)(angle + QUARTER_TURN), distance),
            .depth = (s8)triangle->depth
        });
    }
}

/*
 * @routine CD:27CA BattleGfxScreenTriangleMoveSolid
 * WHAT IT DOES: Moves, grows and turns a triangle in space, and works out its corners. Operands: the triangle;
 *   numbers to add to the middle across, down and in depth, to the three distances, to the three turns and to the
 *   scale.
 */
void BattleGfxScreenTriangleMoveSolid(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    triangle->x += (s8)operands[1];
    triangle->y += (s8)operands[2];
    triangle->depth += operands[3];
    for (unsigned n = 0; n < CORNERS; n++) {
        triangle->distances[n] += operands[4];
        triangle->turns[n] += operands[5 + n];
    }
    triangle->scale += operands[8];
    BattleGfxTurnTriangle(triangle);
}

/*
 * @routine CD:1BCE BattleGfxScreenTriangleRock, CD:1BC0 BattleGfxSineOf
 * WHAT IT DOES: Lets a triangle rock in space about all three axes. Operands: the triangle, three speeds, three middle
 *   positions.
 * HOW: The three angles of the corners serve as clocks here: their sines, 32, 32 and 36 high, are added to the middle
 *   positions and give the three turns.
 */
void BattleGfxScreenTriangleRock(ScreenScript *own, const u8 *operands)
{
    static const u8 heights[CORNERS] = { 32, 32, 36 };
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    for (unsigned axis = 0; axis < CORNERS; axis++) {
        triangle->angles[axis] += operands[1 + axis];
        triangle->turns[axis] = (u8)(operands[4 + axis]
                                     + BattleGfxEffectSineTimes(triangle->angles[axis], heights[axis]));
    }
}

/*
 * @routine CD:1E45 BattleGfxScreenSolidTurn
 * WHAT IT DOES: Turns a triangle in space and moves it nearer or farther. Operands: the triangle, three angles and a
 *   depth to add.
 */
void BattleGfxScreenSolidTurn(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    for (unsigned axis = 0; axis < CORNERS; axis++) {
        triangle->turns[axis] += operands[1 + axis];
    }
    triangle->depth += operands[4];
}

/*
 * @routine CD:1EAA BattleGfxDrawSolid, CD:1EF7 BattleGfxTurnModelCorner
 * WHAT IT DOES: Works out where the three corners of a model in space appear, and draws the triangle with its scale.
 */
static void BattleGfxDrawSolid(unsigned number, unsigned model, int depth)
{
    if (model >= MODELS) {
        return;
    }
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        const ModelCorner *from = &triangle_models[model][corner];

        corner_from_point(&screen_triangles[number], corner,
                          (SpacePoint){ .x = from->across, .y = from->down, .depth = (float)(from->depth + depth) });
    }
    draw_scaled(number);
}

/*
 * @routine CD:1E7C BattleGfxScreenSolidModel
 * WHAT IT DOES: Draws a triangle as one of the models in space, with its depth added to the model's. The operand's
 *   lower half is the model's number, and its lowest bit the triangle as well.
 */
void BattleGfxScreenSolidModel(ScreenScript *own, const u8 *operands)
{
    (void)own;
    BattleGfxDrawSolid(operands[0] & 1, operands[0] & MODEL, (s8)triangle_of(operands)->depth);
}

/*
 * @routine CD:1E27 BattleGfxScreenSolidThirdModel
 * WHAT IT DOES: Draws a triangle as the third of the models in space.
 */
void BattleGfxScreenSolidThirdModel(ScreenScript *own, const u8 *operands)
{
    enum { THIRD_MODEL = 2 };

    (void)own;
    BattleGfxDrawSolid(operands[0] & 1, THIRD_MODEL, (s8)triangle_of(operands)->depth);
}

/*
 * @routine CD:1E91 BattleGfxScreenSolidSpin
 * WHAT IT DOES: Draws a triangle as a model in space that spins by itself. The operand is the triangle and the model,
 *   as in the opcode before.
 * HOW: The first angle goes on by 2 and the others by 1. No depth is added.
 */
void BattleGfxScreenSolidSpin(ScreenScript *own, const u8 *operands)
{
    ScreenTriangle *triangle = triangle_of(operands);

    (void)own;
    triangle->turns[0] += 2;
    triangle->turns[1]++;
    triangle->turns[2]++;
    BattleGfxDrawSolid(operands[0] & 1, operands[0] & MODEL, 0);
}
