/*
 * script_variables.c: the animation scripts' commands that count and add. The parts of a script share the variables and
 * four numbers, of which the third and the fourth are also the place that it has marked. All of them hold 0 to 255 and
 * begin again behind that. Some numbers of variables stand for other things (script_number).
 */
#include "btlgfx/btlgfx_scripts.h"

/* All of these commands let the next one follow at once. */
static u8 go_on(u8 length)
{
    script.run_on = true;
    return length;
}

/* ---- setting ---- */

/*
 * @routine C1:58EC BattleGfxScriptSetVariable
 * WHAT IT DOES: Sets a variable, the first operand, to the second.
 */
u8 BattleGfxScriptSetVariable(unsigned part, const u8 *command)
{
    (void)part;
    script_number_set(command[1], command[2]);
    return go_on(3);
}

/*
 * @routine C1:58FE BattleGfxScriptSetFirst
 * WHAT IT DOES: Sets the first number.
 */
u8 BattleGfxScriptSetFirst(unsigned part, const u8 *command)
{
    (void)part;
    script.first = command[1];
    return go_on(2);
}

/*
 * @routine C1:590C BattleGfxScriptSetSecond
 * WHAT IT DOES: Sets the second number.
 */
u8 BattleGfxScriptSetSecond(unsigned part, const u8 *command)
{
    (void)part;
    script.second = command[1];
    return go_on(2);
}

/*
 * @routine C1:59E4 BattleGfxScriptCopyVariable
 * WHAT IT DOES: Copies a variable, the first operand, to another.
 */
u8 BattleGfxScriptCopyVariable(unsigned part, const u8 *command)
{
    (void)part;
    script_number_set(command[2], script_number(command[1]));
    return go_on(3);
}

/*
 * @routine C1:59FA BattleGfxScriptKeepFirst
 * WHAT IT DOES: Copies the first number to a variable.
 */
u8 BattleGfxScriptKeepFirst(unsigned part, const u8 *command)
{
    (void)part;
    script_number_set(command[1], script.first);
    return go_on(2);
}

/* ---- counting ---- */

/*
 * @routine C1:5931 BattleGfxScriptCountUpVariable
 * WHAT IT DOES: Adds 1 to a variable.
 */
u8 BattleGfxScriptCountUpVariable(unsigned part, const u8 *command)
{
    (void)part;
    script_number_set(command[1], (u8)(script_number(command[1]) + 1));
    return go_on(2);
}

/*
 * @routine C1:5940 BattleGfxScriptCountUpFirst
 * WHAT IT DOES: Adds 1 to the first number.
 */
u8 BattleGfxScriptCountUpFirst(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    script.first++;
    return go_on(1);
}

/*
 * @routine C1:594B BattleGfxScriptCountUpSecond
 * WHAT IT DOES: Adds 1 to the second number.
 */
u8 BattleGfxScriptCountUpSecond(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    script.second++;
    return go_on(1);
}

/*
 * @routine C1:5956 BattleGfxScriptCountDownVariable
 * WHAT IT DOES: Takes 1 from a variable.
 */
u8 BattleGfxScriptCountDownVariable(unsigned part, const u8 *command)
{
    (void)part;
    script_number_set(command[1], (u8)(script_number(command[1]) - 1));
    return go_on(2);
}

/*
 * @routine C1:5965 BattleGfxScriptCountDownFirst
 * WHAT IT DOES: Takes 1 from the first number.
 */
u8 BattleGfxScriptCountDownFirst(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    script.first--;
    return go_on(1);
}

/*
 * @routine C1:5970 BattleGfxScriptCountDownSecond
 * WHAT IT DOES: Takes 1 from the second number.
 */
u8 BattleGfxScriptCountDownSecond(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    script.second--;
    return go_on(1);
}

/* ---- adding ---- */

/*
 * @routine C1:597B BattleGfxScriptAddToVariable
 * WHAT IT DOES: Adds the second operand to a variable, the first.
 */
u8 BattleGfxScriptAddToVariable(unsigned part, const u8 *command)
{
    (void)part;
    script_number_set(command[1], (u8)(script_number(command[1]) + command[2]));
    return go_on(3);
}

/*
 * @routine C1:5991 BattleGfxScriptAddToFirst
 * WHAT IT DOES: Adds the operand to the first number.
 */
u8 BattleGfxScriptAddToFirst(unsigned part, const u8 *command)
{
    (void)part;
    script.first += command[1];
    return go_on(2);
}

/*
 * @routine C1:59A3 BattleGfxScriptAddVariableToFirst
 * WHAT IT DOES: Adds a variable to the first number.
 */
u8 BattleGfxScriptAddVariableToFirst(unsigned part, const u8 *command)
{
    (void)part;
    script.first += (u8)script_number(command[1]);
    return go_on(2);
}

/*
 * @routine C1:5A70 BattleGfxScriptAddWithin
 * WHAT IT DOES: Adds the second operand, which may be below 0, to a variable, the first, without going past 0 or 255.
 */
u8 BattleGfxScriptAddWithin(unsigned part, const u8 *command)
{
    int sum = script_number(command[1]) + (s8)command[2];

    (void)part;
    script_number_set(command[1], (s16)(sum < 0 ? 0 : sum > 255 ? 255 : sum));
    return go_on(3);
}

/* ---- exchanging ---- */

/*
 * @routine C1:5A99 BattleGfxScriptSwapSecond
 * WHAT IT DOES: Exchanges the first and the second number. Two commands do this.
 */
u8 BattleGfxScriptSwapSecond(unsigned part, const u8 *command)
{
    u8 first = script.first;

    (void)part;
    (void)command;
    script.first = script.second;
    script.second = first;
    return go_on(1);
}

static void swap_first_with(s16 *other)
{
    u8 first = script.first;

    script.first = (u8)*other;
    *other = first;
}

/*
 * @routine C1:5AAF BattleGfxScriptSwapThird
 * WHAT IT DOES: Exchanges the first number and the third, how far across the marked place is.
 */
u8 BattleGfxScriptSwapThird(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    swap_first_with(&script.mark_x);
    return go_on(1);
}

/*
 * @routine C1:5AC5 BattleGfxScriptSwapFourth
 * WHAT IT DOES: Exchanges the first number and the fourth, how far down the marked place is.
 */
u8 BattleGfxScriptSwapFourth(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    swap_first_with(&script.mark_y);
    return go_on(1);
}
