/* script_branches.c: the commands of the worlds' scripts that jump when a value is this or that. */
#include "world/world_scripts.h"

static WorldScriptGoes jump_if(WorldObject *object, const WorldStep *step, bool jumps)
{
    if (!jumps) {
        return SCRIPT_GOES_ON;
    }
    object->step = step->to;
    return SCRIPT_JUMPED;
}

static s32 asked_value(const WorldObject *object, const WorldStep *step)
{
    return WorldValueGet(object, (WorldValue)step->what);
}

/*
 * @routine C2:1375 WorldScriptLoop
 *
 * WHAT IT DOES: Takes 1 from a value, and jumps until it is 0.
 */
WorldScriptGoes WorldStepLoop(WorldObject *object, const WorldStep *step)
{
    WorldValueSet(object, (WorldValue)step->what, asked_value(object, step) - 1);
    return jump_if(object, step, asked_value(object, step) != 0);
}

/*
 * @routine C2:1398 WorldScriptIfFieldZero
 * @routine C2:13FC WorldScriptIfField
 * @routine C2:1469 WorldScriptIfByteZero
 * @routine C2:14D2 WorldScriptIfByte
 *
 * WHAT IT DOES: Jumps if a value is a certain number.
 */
WorldScriptGoes WorldStepIf(WorldObject *object, const WorldStep *step)
{
    return jump_if(object, step, asked_value(object, step) == step->x);
}

/*
 * @routine C2:13B8 WorldScriptIfFieldNotZero
 * @routine C2:13D8 WorldScriptIfFieldNot
 * @routine C2:148B WorldScriptIfByteNotZero
 * @routine C2:14AD WorldScriptIfByteNot
 *
 * WHAT IT DOES: Jumps if a value is not a certain number.
 */
WorldScriptGoes WorldStepIfNot(WorldObject *object, const WorldStep *step)
{
    return jump_if(object, step, asked_value(object, step) != step->x);
}

/*
 * @routine C2:1420 WorldScriptIfFieldBits
 * @routine C2:14F7 WorldScriptIfByteBits
 *
 * WHAT IT DOES: Jumps if a value has any of some bits.
 */
WorldScriptGoes WorldStepIfBits(WorldObject *object, const WorldStep *step)
{
    return jump_if(object, step, (asked_value(object, step) & step->x) != 0);
}

/*
 * @routine C2:151C WorldScriptIfNoByteBits
 *
 * WHAT IT DOES: Jumps if a value has none of some bits.
 */
WorldScriptGoes WorldStepIfNoBits(WorldObject *object, const WorldStep *step)
{
    return jump_if(object, step, (asked_value(object, step) & step->x) == 0);
}

/*
 * @routine C2:1541 WorldScriptIfByteBelow
 *
 * WHAT IT DOES: Jumps if a value is less than a number.
 */
WorldScriptGoes WorldStepIfBelow(WorldObject *object, const WorldStep *step)
{
    return jump_if(object, step, asked_value(object, step) < step->x);
}

/*
 * @routine C2:1566 WorldScriptIfByteFrom
 *
 * WHAT IT DOES: Jumps if a value is a number or more.
 */
WorldScriptGoes WorldStepIfFrom(WorldObject *object, const WorldStep *step)
{
    return jump_if(object, step, asked_value(object, step) >= step->x);
}
