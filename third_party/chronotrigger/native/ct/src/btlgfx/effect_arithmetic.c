/*
 * effect_arithmetic.c: sines and cosines times a size, and the turning of a point in space by three angles, for the
 * effects over the whole screen.
 *
 * Angles go 256 to the circle: 0 to the right, 64 down. What moves a layer goes by the battle's table of sines and by
 * whole dots; the corners of shapes, which are drawn in the window's own dots, by true sines and with their fractions.
 */
#include <math.h>
#include <stdlib.h>

#include "btlgfx/btlgfx_screen.h"

/*
 * @routine CD:3C00 BattleGfxEffectSineTimes, CD:3C58 BattleGfxStartSine
 * WHAT IT DOES: A sine times a size, in whole dots. The size has a sign: from 128 on it is below 0.
 * HOW: The table has no signs. The product is cut down without its sign and gets it back afterwards.
 */
s8 BattleGfxEffectSineTimes(u8 angle, u8 size)
{
    int plain = battle_sines[angle] * abs((s8)size) >> 8;
    bool negative = (angle >= HALF_TURN) != ((s8)size < 0);

    return (s8)(negative ? -plain : plain);
}

/*
 * @routine CD:3BFD BattleGfxEffectCosineTimes, CD:3C55 BattleGfxStartCosine
 * WHAT IT DOES: A cosine times a size: the sine a quarter turn on.
 */
s8 BattleGfxEffectCosineTimes(u8 angle, u8 size)
{
    return BattleGfxEffectSineTimes((u8)(angle + QUARTER_TURN), size);
}

float shape_sine(u8 angle)
{
    static const float half_circle = 3.14159265f;

    return sinf((float)angle * half_circle / HALF_TURN);
}

static float shape_cosine(u8 angle)
{
    return shape_sine((u8)(angle + QUARTER_TURN));
}

/*
 * @routine CD:3C8F BattleGfxTurnPoint
 * WHAT IT DOES: Turns a point in space about the three axes, one after the other.
 * HOW: Each turn changes two of the three coordinates: across and depth by the second angle, down and depth by the
 *   first, across and down by the third.
 */
SpacePoint BattleGfxTurnPoint(SpacePoint point, const u8 turns[3])
{
    float sine = shape_sine(turns[1]), cosine = shape_cosine(turns[1]);
    SpacePoint turned = {
        .x = cosine * point.x + sine * point.depth, .y = point.y, .depth = cosine * point.depth - sine * point.x
    };
    SpacePoint before = turned;

    sine = shape_sine(turns[0]);
    cosine = shape_cosine(turns[0]);
    turned.y = cosine * before.y - sine * before.depth;
    turned.depth = cosine * before.depth + sine * before.y;
    before = turned;

    sine = shape_sine(turns[2]);
    cosine = shape_cosine(turns[2]);
    turned.x = cosine * before.x - sine * before.y;
    turned.y = cosine * before.y + sine * before.x;
    return turned;
}

/*
 * @routine CD:3D90 BattleGfxHalfSine
 * WHAT IT DOES: Half a sine times a distance: scripts give a triangle's distances twice as large as they are.
 */
float BattleGfxHalfSine(u8 angle, float distance)
{
    return shape_sine(angle) * distance / 2;
}

/*
 * @routine CD:3DC3 BattleGfxSqueezedSine
 * WHAT IT DOES: The same made smaller by the sine of a second angle, whose sign does not count.
 */
float BattleGfxSqueezedSine(u8 angle, float distance, u8 squeeze)
{
    return BattleGfxHalfSine(angle, distance) * fabsf(shape_sine(squeeze));
}
