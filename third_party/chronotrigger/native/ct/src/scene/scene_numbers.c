/* scene_numbers.c: the scenes' arithmetic. */
#include "scene/scene_state.h"

/*
 * @routine 7E:3465 SceneSine
 * WHAT IT DOES: The sine of an angle, times 255.
 * HOW: A table of a whole turn of sizes without sign; the first half turn is the negative one here.
 */
s16 SceneSine(int angle)
{
    unsigned at = (unsigned)angle & (TURN - 1);
    s16 size = scene_sines[at];

    return at < HALF_TURN ? (s16)-size : size;
}

/*
 * @routine 7E:3461 SceneCosine
 * WHAT IT DOES: The cosine of an angle, times 255.
 */
s16 SceneCosine(int angle)
{
    return SceneSine(angle + QUARTER_TURN);
}

/*
 * @routine 7E:3209 SceneDivide
 * @routine 7E:32E2 SceneDivideHighByte
 * @routine 7E:339F SceneDivideLong
 * WHAT IT DOES: A quotient without sign. The original had one long division for each size of number; by 0 all its bits
 * came out set, which some views at their very start rely on.
 */
u32 SceneDivide(u32 number, u32 by)
{
    return by != 0 ? number / by : 0xFFFF;
}

/*
 * @routine 7E:34FB SceneSquareRoot
 * WHAT IT DOES: The square root of a number.
 * HOW: The original took 0, 0, 1, 1, 2, 2 and so on away until there was no more to take, which comes to the largest n
 * with n times n + 1 not above the number.
 */
u16 SceneSquareRoot(u32 number)
{
    u32 root = 0;

    while ((root + 1) * (root + 1) + root + 1 <= number) {
        root++;
    }
    return (u16)root;
}

bool SceneStepTo(s16 *number, s16 goal)
{
    if (*number != goal) {
        *number = (s16)(*number + (*number < goal ? 1 : -1));
    }
    return *number == goal;
}
