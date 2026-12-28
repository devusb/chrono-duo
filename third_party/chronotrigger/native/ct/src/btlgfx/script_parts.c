/*
 * script_parts.c: the animation scripts of a battle: how their sixteen parts are run, and the commands that end a part,
 * wait, and call one piece of a script from another.
 */
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"

/* From here on a number ends the part's frame and nothing else. */
enum { FIRST_FRAME_END = 0xDB };

/* All commands by their numbers. A number that is not here ends the action. */
static ScriptCommand *const commands[FIRST_FRAME_END] = {
    [0x00] = BattleGfxScriptEndPart, [0x01] = BattleGfxScriptEndAction, [0x02] = BattleGfxScriptPlay,
    [0x03] = BattleGfxScriptPlayOnce, [0x04] = BattleGfxScriptShowFirst, [0x05] = BattleGfxScriptShowFirst,
    [0x06] = BattleGfxScriptShowFirst, [0x07] = BattleGfxScriptOwnSpeed, [0x08] = BattleGfxScriptSpeed,
    [0x09] = BattleGfxScriptSpeed, [0x0A] = BattleGfxScriptSpeed, [0x0B] = BattleGfxScriptSpeed,
    [0x0C] = BattleGfxScriptSpeed, [0x0D] = BattleGfxScriptSpeed, [0x0E] = BattleGfxScriptSpeed,
    [0x0F] = BattleGfxScriptSpeed, [0x10] = BattleGfxScriptGoTo, [0x11] = BattleGfxScriptGoToMark,
    [0x12] = BattleGfxScriptGoToPoint, [0x13] = BattleGfxScriptCurveTo, [0x14] = BattleGfxScriptCurveToMark,
    [0x15] = BattleGfxScriptCurveToPoint, [0x16] = BattleGfxScriptWalkRoundTo,
    [0x17] = BattleGfxScriptWalkRoundToMark, [0x18] = BattleGfxScriptWalkRoundToPoint, [0x19] = BattleGfxScriptPutAt,
    [0x1A] = BattleGfxScriptPutAtMark, [0x1B] = BattleGfxScriptPutAtPoint, [0x1C] = BattleGfxScriptFollow,
    [0x1D] = BattleGfxScriptFollowNobody, [0x1E] = BattleGfxScriptCall, [0x1F] = BattleGfxScriptReturn,
    [0x20] = BattleGfxScriptWait, [0x21] = BattleGfxScriptReturnIfZero, [0x22] = BattleGfxScriptWaitVariable,
    [0x23] = BattleGfxScriptWaitFirst, [0x24] = BattleGfxScriptWaitSecond, [0x25] = BattleGfxScriptEndIfNoTarget,
    [0x26] = BattleGfxScriptShowStep, [0x27] = BattleGfxScriptInFront, [0x28] = BattleGfxScriptInRow,
    [0x29] = BattleGfxScriptHide, [0x2A] = BattleGfxScriptUnhide, [0x2B] = BattleGfxScriptClearShift,
    [0x2C] = BattleGfxScriptAppear, [0x2D] = BattleGfxScriptStopSceneryColours,
    [0x2E] = BattleGfxScriptStartSceneryColours, [0x30] = BattleGfxScriptSetVariable,
    [0x31] = BattleGfxScriptSetFirst, [0x32] = BattleGfxScriptSetSecond, [0x33] = BattleGfxScriptMarkPoint,
    [0x34] = BattleGfxScriptCountUpVariable, [0x35] = BattleGfxScriptCountUpFirst,
    [0x36] = BattleGfxScriptCountUpSecond, [0x37] = BattleGfxScriptCountDownVariable,
    [0x38] = BattleGfxScriptCountDownFirst, [0x39] = BattleGfxScriptCountDownSecond,
    [0x3A] = BattleGfxScriptAddToVariable, [0x3B] = BattleGfxScriptAddToFirst,
    [0x3C] = BattleGfxScriptAddVariableToFirst, [0x3D] = BattleGfxScriptEffectPoint,
    [0x3E] = BattleGfxScriptEffectPoint, [0x3F] = BattleGfxScriptEffectPoint, [0x40] = BattleGfxScriptEffectPoint,
    [0x41] = BattleGfxScriptCopyVariable, [0x42] = BattleGfxScriptKeepFirst, [0x43] = BattleGfxScriptMarkBeside,
    [0x44] = BattleGfxScriptMarkHere, [0x45] = BattleGfxScriptEffectPoint, [0x46] = BattleGfxScriptEffectPoint,
    [0x47] = BattleGfxScriptTieEffectPoint, [0x48] = BattleGfxScriptTieEffectPoint, [0x49] = BattleGfxScriptAddWithin,
    [0x4A] = BattleGfxScriptSwapSecond, [0x4D] = BattleGfxScriptSwapSecond, [0x4E] = BattleGfxScriptSwapThird,
    [0x4F] = BattleGfxScriptSwapFourth, [0x50] = BattleGfxScriptNumbers, [0x51] = BattleGfxScriptNumbers,
    [0x52] = BattleGfxScriptNumbers, [0x53] = BattleGfxScriptNumbers, [0x54] = BattleGfxScriptNumbers,
    [0x55] = BattleGfxScriptNumbers, [0x5D] = BattleGfxScriptComeBack, [0x5E] = BattleGfxScriptGoAway,
    [0x5F] = BattleGfxScriptSkipByte, [0x60] = BattleGfxScriptColours, [0x61] = BattleGfxScriptStartColourLoop,
    [0x62] = BattleGfxScriptStartColourLoop, [0x63] = BattleGfxScriptStartColourLoop,
    [0x64] = BattleGfxScriptStartColourLoop, [0x65] = BattleGfxScriptStopColourLoop,
    [0x66] = BattleGfxScriptStopColourLoop, [0x67] = BattleGfxScriptStopColourLoop,
    [0x68] = BattleGfxScriptStopColourLoop, [0x69] = BattleGfxScriptColourFighters,
    [0x6A] = BattleGfxScriptOwnColours, [0x6B] = BattleGfxScriptStartColourRound, [0x6C] = BattleGfxScriptFlicker,
    [0x6D] = BattleGfxScriptStopColourRound, [0x6E] = BattleGfxScriptShowAllSprites,
    [0x6F] = BattleGfxScriptHideAllSprites, [0x70] = BattleGfxScriptShowSprite, [0x71] = BattleGfxScriptHideSprite,
    [0x72] = BattleGfxScriptTurn, [0x73] = BattleGfxScriptSpriteBefore, [0x74] = BattleGfxScriptSpriteBehind,
    [0x75] = BattleGfxScriptHeadAs, [0x76] = BattleGfxScriptHeadAlong, [0x77] = BattleGfxScriptHeadAside,
    [0x78] = BattleGfxScriptSound, [0x79] = BattleGfxScriptSound, [0x7A] = BattleGfxScriptSoundAtPoint,
    [0x7B] = BattleGfxScriptSoundAtPoint, [0x7C] = BattleGfxScriptWeaponSound,
    [0x7D] = BattleGfxScriptWeaponSecondSound, [0x80] = BattleGfxScriptShakeScreen,
    [0x81] = BattleGfxScriptTieEffectPoint, [0x82] = BattleGfxScriptTieEffectPoint,
    [0x83] = BattleGfxScriptTieEffectPoint, [0x84] = BattleGfxScriptTieEffectPoint, [0x85] = BattleGfxScriptHead,
    [0x98] = BattleGfxScriptLeapPoint, [0x99] = BattleGfxScriptLeapMemory, [0x9A] = BattleGfxScriptDipPoint,
    [0x9B] = BattleGfxScriptDipMemory, [0x9C] = BattleGfxScriptLeapPoint, [0x9D] = BattleGfxScriptLeapMemory,
    [0xA2] = BattleGfxScriptWalkOn, [0xA4] = BattleGfxScriptAfterImages, [0xA5] = BattleGfxScriptAfterImagesEnd,
    [0xA8] = BattleGfxScriptWalkSteps, [0xA9] = BattleGfxScriptWalkStepsFree, [0xC0] = BattleGfxScriptCirclePoint,
    [0xC1] = BattleGfxScriptCircleMemory, [0xC2] = BattleGfxScriptEllipsePoint, [0xC3] = BattleGfxScriptEllipseMemory,
    [0xC4] = BattleGfxScriptShiftDown, [0xC5] = BattleGfxScriptShiftBack, [0xD0] = BattleGfxScriptFigureMarkAdd,
    [0xD1] = BattleGfxScriptFigureMarkClear, [0xD2] = BattleGfxScriptHighLeap, [0xD3] = BattleGfxScriptDashToPeak,
    [0xD4] = BattleGfxScriptLeapWait, [0xD5] = BattleGfxScriptDashWait, [0xD6] = BattleGfxScriptMoveUntilDone,
    [0xD7] = BattleGfxScriptRememberWayPoint, [0xD8] = BattleGfxScriptShake, [0xD9] = BattleGfxScriptSetPriority,
    [0xDA] = BattleGfxScriptResetPriority
};

/*
 * @routine C1:4C9E BattleGfxRunScriptPart, C1:75BB BattleGfxScriptAdvance
 * WHAT IT DOES: Runs one part of a script until a command says that it is enough for this frame. A part that waits only
 *   counts down.
 */
static void BattleGfxRunScriptPart(unsigned number)
{
    ScriptPart *part = &script.parts[number];

    if (part->wait != 0) {
        part->wait--;
        return;
    }
    do {
        const u8 *command = &action_scripts[part->place];
        ScriptCommand *routine = BattleGfxScriptEndAction;

        script.run_on = false;
        if (command[0] >= FIRST_FRAME_END) {
            return;
        }
        if (commands[command[0]] != NULL) {
            routine = commands[command[0]];
        }
        part->place += routine(number, command);
    } while (script.run_on);
}

static bool others_are_hit(void)
{
    for (unsigned fighter = 0; fighter < FIGHTERS; fighter++) {
        if (battle_action.other_targets[fighter]) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:4BBE BattleGfxRunScriptParts
 * WHAT IT DOES: Gives every part of the action's script that is under way its turn in this frame.
 * HOW: The parts for single fighters come first, then the one for all targets if there are any behind the first, then
 *   those for the sprites, which stand still while the numbers are up.
 */
void BattleGfxRunScriptParts(void)
{
    for (unsigned part = PART_ACTOR; part <= PART_TARGETS; part++) {
        if (script.parts[part].active && (part != PART_TARGETS || others_are_hit())) {
            BattleGfxRunScriptPart(part);
        }
    }
    if (action_show.numbers_shown) {
        return;
    }
    for (unsigned part = PART_SPRITES; part < SCRIPT_PARTS; part++) {
        if (script.parts[part].active) {
            BattleGfxRunScriptPart(part);
        }
    }
}

/* ---- commands ---- */

/*
 * @routine C1:4CF0 BattleGfxScriptEndPart
 * WHAT IT DOES: Ends this part: it gets no more turns.
 */
u8 BattleGfxScriptEndPart(unsigned part, const u8 *command)
{
    (void)command;
    script.parts[part].active = false;
    return 0;
}

/*
 * @routine C1:4CF7 BattleGfxScriptEndAction
 * WHAT IT DOES: Ends the whole animation, once the numbers over the fighters are gone.
 */
u8 BattleGfxScriptEndAction(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    if (!action_show.numbers_shown) {
        action_show.ended = true;
    }
    return 0;
}

/*
 * @routine C1:56CC BattleGfxScriptCall
 * WHAT IT DOES: Runs a piece of script that is kept for all: the operand is its number. There is one place to return
 *   to, so a piece does not call another.
 */
u8 BattleGfxScriptCall(unsigned part, const u8 *command)
{
    enum { LENGTH = 2 };

    script.parts[part].return_place = script.parts[part].place + LENGTH;
    script.parts[part].place = script_common_pieces[command[1]];
    script.run_on = true;
    return 0;
}

/*
 * @routine C1:56FB BattleGfxScriptReturn
 * WHAT IT DOES: Goes back to behind the call of a common piece.
 */
u8 BattleGfxScriptReturn(unsigned part, const u8 *command)
{
    (void)command;
    script.parts[part].place = script.parts[part].return_place;
    script.run_on = true;
    return 0;
}

/*
 * @routine C1:5714 BattleGfxScriptWait
 * WHAT IT DOES: Waits as many frames as the operand says.
 */
u8 BattleGfxScriptWait(unsigned part, const u8 *command)
{
    script.parts[part].wait = command[1];
    return 2;
}

/*
 * @routine C1:5722 BattleGfxScriptReturnIfZero
 * WHAT IT DOES: Goes back from a common piece if the fourth number is 0; else the next command has its turn in the next
 *   frame.
 */
u8 BattleGfxScriptReturnIfZero(unsigned part, const u8 *command)
{
    return script.mark_y == 0 ? BattleGfxScriptReturn(part, command) : 1;
}

/* Goes on at once if what was waited for has come, else stays at the command. */
static u8 wait_until(bool come, u8 length)
{
    if (!come) {
        return 0;
    }
    script.run_on = true;
    return length;
}

/*
 * @routine C1:572C BattleGfxScriptWaitVariable
 * WHAT IT DOES: Waits until a variable, the first operand, has the value of the second. The parts of a script keep time
 *   with each other this way.
 */
u8 BattleGfxScriptWaitVariable(unsigned part, const u8 *command)
{
    (void)part;
    return wait_until((u8)script_number(command[1]) == command[2], 3);
}

/*
 * @routine C1:5743 BattleGfxScriptWaitFirst
 * WHAT IT DOES: Waits until the first number has the operand's value.
 */
u8 BattleGfxScriptWaitFirst(unsigned part, const u8 *command)
{
    (void)part;
    return wait_until(script.first == command[1], 2);
}

/*
 * @routine C1:5756 BattleGfxScriptWaitSecond
 * WHAT IT DOES: Waits until the second number has the operand's value.
 */
u8 BattleGfxScriptWaitSecond(unsigned part, const u8 *command)
{
    (void)part;
    return wait_until(script.second == command[1], 2);
}

/*
 * @routine C1:5769 BattleGfxScriptEndIfNoTarget
 * WHAT IT DOES: Ends this part if there are not so many targets behind the first as the operand asks for, so that only
 *   as many sprites fly as there are enemies to hit.
 */
u8 BattleGfxScriptEndIfNoTarget(unsigned part, const u8 *command)
{
    if (script_actor(PART_TARGETS + command[1]) == FIGHTER_NONE) {
        return BattleGfxScriptEndPart(part, command);
    }
    script.run_on = true;
    return 2;
}

/*
 * @routine C1:5D18 BattleGfxScriptSkipByte
 * WHAT IT DOES: Does nothing for a frame and passes over an operand.
 */
u8 BattleGfxScriptSkipByte(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return 2;
}
