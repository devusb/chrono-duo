/* screen_script.c: the effects that go over the whole screen, and how their scripts run. Two of them go side by side,
   each with a pace of its own.

   A byte below 0x7F shows one of the effect's pictures and ends the step, 0x7F only ends it, 0xFF ends the script. All
   others are opcodes, with their operands behind them, and are done one after the other until something ends the
   step. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

enum { STEP_ENDS = 0x7F, OPCODES = 0x80, SCRIPT_ENDS = 0xFF };

/* ---- the opcodes ---- */

static ScreenOpcode *const opcodes[SCREEN_OPCODES] = {
    /* 00 */ BattleGfxScreenSpecial, BattleGfxScreenSetSpeed, BattleGfxScreenMoveLayer, BattleGfxScreenLoopStart,
    /* 04 */ BattleGfxScreenLoopEnd, BattleGfxScreenFrameLoopStart, BattleGfxScreenFrameLoopEnd, BattleGfxScreenLayout,
    /* 08 */ BattleGfxScreenClearWindow, BattleGfxScreenCircleMove, BattleGfxScreenCircleSet,
    /* 0B */ BattleGfxScreenDrawCircle, NULL, NULL, BattleGfxScreenColorChange, BattleGfxScreenWave,
    /* 10 */ BattleGfxScreenMosaicStep, BattleGfxScreenCall, BattleGfxScreenReturn, BattleGfxScreenLayersAndMath,
    /* 14 */ BattleGfxScreenWindowsBg12, BattleGfxScreenWindowsBg34, BattleGfxScreenWindowsSprites,
    /* 17 */ BattleGfxScreenTurningLine, BattleGfxScreenWindowLogic, BattleGfxScreenWindowLogicSprites,
    /* 1A */ BattleGfxScreenMathControl, BattleGfxScreenMathLayers, BattleGfxScreenFixedColor,
    /* 1D */ BattleGfxScreenMainLayers, NULL, NULL,
    /* 20 */ BattleGfxScreenSubWindowLayers, BattleGfxScreenDrawTriangle, BattleGfxScreenTriangleSet,
    /* 23 */ BattleGfxScreenTriangleMove, BattleGfxScreenTriangleCorners, BattleGfxScreenSaveTriangles,
    /* 26 */ BattleGfxScreenLoadTriangles, BattleGfxScreenSolidSet, BattleGfxScreenTriangleMoveSolid,
    /* 29 */ BattleGfxScreenBackUntilVariable, BattleGfxScreenPinToTarget, BattleGfxScreenCircleOnTarget,
    /* 2C */ BattleGfxScreenBeamAlongSecondPair, BattleGfxScreenTriangleMiddle, BattleGfxScreenDrawScaledTriangle,
    /* 2F */ BattleGfxScreenTriangleOnParty,
    /* 30 */ BattleGfxScreenMode, BattleGfxScreenTriangleScale, BattleGfxScreenKeepWindow, BattleGfxScreenRipple,
    /* 34 */ BattleGfxScreenPinToTriangle, BattleGfxScreenDrawSquare, NULL, BattleGfxScreenMapPlace,
    /* 38 */ BattleGfxScreenDrawBeamTriangle, BattleGfxScreenColors, BattleGfxScreenSolidSpin,
    /* 3B */ BattleGfxScreenSolidModel, BattleGfxScreenSolidTurn, BattleGfxScreenCircleStyle,
    /* 3E */ BattleGfxScreenSolidThirdModel, BattleGfxScreenBackWhileColors,
    /* 40 */ BattleGfxScreenShake, NULL, BattleGfxScreenTriangleGrow, BattleGfxScreenCountLast,
    /* 44 */ BattleGfxScreenSpiral, BattleGfxScreenCircleTarget, BattleGfxScreenTriangleRock, NULL,
    /* 48 */ BattleGfxScreenToEnemyHeight, BattleGfxScreenFightersOtherPalettes, BattleGfxScreenJump,
    /* 4B */ BattleGfxScreenJumpIfSpecialEnemy, NULL, BattleGfxScreenStartSwing, BattleGfxScreenSwingStep, NULL,
    /* 50 */ BattleGfxScreenJumpByLowNibble, BattleGfxScreenJumpByHighNibble, BattleGfxScreenColorsFromVariable,
    /* 53 */ BattleGfxScreenCircleGrow, BattleGfxScreenCircleShrink, BattleGfxScreenBackUntilGone,
    /* 56 */ BattleGfxScreenBackUntilWide, BattleGfxScreenScatter, BattleGfxScreenAddToVariable,
    /* 59 */ BattleGfxScreenBeamBetweenPoints, BattleGfxScreenConeToTarget, NULL, BattleGfxScreenSound,
    /* 5D */ BattleGfxScreenTriangleOnTargetsFar, BattleGfxScreenHoldFighters, BattleGfxScreenPinAtRandom,
    /* 60 */ BattleGfxScreenKeepSprites, BattleGfxScreenSwapSpritePalettes, NULL, BattleGfxScreenTriangleOnTargets,
    /* 64 */ BattleGfxScreenSoundAtPoint, BattleGfxScreenCountUp, BattleGfxScreenHoldColorCycles,
    /* 67 */ BattleGfxScreenSplitLines, BattleGfxScreenBandHeight, BattleGfxScreenBandWidth,
    /* 6A */ BattleGfxScreenBackdropColor, BattleGfxScreenSwirl, BattleGfxScreenStretch, BattleGfxScreenDriftWave,
    /* 6E */ BattleGfxScreenCurtain, BattleGfxScreenColorsCount,
    /* 70 */ BattleGfxScreenRadiusFromVariable, BattleGfxScreenBackWhileLoading, BattleGfxScreenLoadGraphics,
    /* 73 */ BattleGfxScreenSwirlRunning, BattleGfxScreenSwayingBeam, BattleGfxScreenLayerMask,
    /* 76 */ BattleGfxScreenBackUntilSignal, NULL, BattleGfxScreenCopyColor, NULL
};

/*
 * @routine CD:16A6 BattleGfxScreenScriptOpcode
 * WHAT IT DOES: Does the opcode that the script stands behind, and has the script go on behind its operands or where
 *   the opcode sends it.
 */
static void BattleGfxScreenScriptOpcode(ScreenScript *own, unsigned opcode)
{
    const u8 *operands = &screen_script_code[own->place];

    own->place += screen_opcode_operands[opcode];
    if (opcodes[opcode] != NULL) {
        opcodes[opcode](own, operands);
    }
}

/*
 * @routine CD:1654 BattleGfxScreenScriptStep
 * WHAT IT DOES: Runs a script up to the end of its step.
 * HOW: A picture is noted for the end of the frame's scripts: where both show one, the later is seen.
 */
static void BattleGfxScreenScriptStep(ScreenScript *own)
{
    for (;;) {
        u8 code = screen_script_code[own->place];

        if (code == SCRIPT_ENDS) {
            own->running = false;
            return;
        }
        own->place++;
        if (code == STEP_ENDS) {
            return;
        }
        if (code < OPCODES) {
            screen_effect.map = (u8)(code + own->frame_offset);
            screen_effect.map_waits = true;
            return;
        }
        BattleGfxScreenScriptOpcode(own, code - OPCODES);
    }
}

/* ---- the scripts ---- */

/*
 * @routine CD:15D5 BattleGfxStartScreenScript
 * WHAT IT DOES: Starts one of the two scripts of an effect. Its first byte is the number of frames that a step lasts;
 *   the first step is done at once.
 */
void BattleGfxStartScreenScript(unsigned script_number, ScreenScript *record)
{
    enum { PACE = 0x0F };
    u32 start = screen_script_starts[script_number];

    record->step_frames = screen_script_code[start] & PACE;
    record->place = start + 1;
    record->countdown = 1;
    record->running = true;
}

/*
 * @routine CD:1609 BattleGfxRunScreenScripts
 * WHAT IT DOES: The frame's work on an effect: gives each script whose time has come its next step, and ends the effect
 *   when both have ended.
 * HOW: The layers' ways are set back first: an opcode that makes them wave does so anew each time. A script that ends
 *   in this frame is counted in the next one.
 */
void BattleGfxRunScreenScripts(void)
{
    unsigned ended = 0;

    if (screen_effect.layers_to_restore || !screen_effect.running) {
        return;
    }
    scroll_way = BattleGfxEffectUsesLayers() ? SCROLL_EFFECT : SCROLL_PLACE;
    for (unsigned n = 0; n < SCREEN_SCRIPTS; n++) {
        ScreenScript *own = &screen_scripts[n];

        if (!own->running) {
            ended++;
        } else if (--own->countdown == 0) {
            own->countdown = own->step_frames;
            BattleGfxScreenScriptStep(own);
        }
    }
    if (screen_effect.map_waits) {
        BattleGfxShowEffectMap();
    }
    if (ended == SCREEN_SCRIPTS) {
        screen_effect.running = false;
        screen_effect.layers_to_restore = true;
    }
}

/* ---- the pace, the place of a picture, the variables ---- */

/*
 * @routine CD:2DCB BattleGfxScreenSetSpeed
 * WHAT IT DOES: Sets how many frames each step of the script lasts from now on, this one included.
 */
void BattleGfxScreenSetSpeed(ScreenScript *own, const u8 *operands)
{
    own->step_frames = own->countdown = operands[0];
}

/*
 * @routine CD:1F4D BattleGfxScreenMapPlace
 * WHAT IT DOES: Chooses the quarter of the layer that the next picture goes to. The ones after it go to the first
 *   again.
 */
void BattleGfxScreenMapPlace(ScreenScript *own, const u8 *operands)
{
    (void)own;
    screen_effect.map_quarter = operands[0];
}

static void add_to_variable(unsigned variable, unsigned number)
{
    script.variables[variable] = (u8)((unsigned)script.variables[variable] + number);
}

/*
 * @routine CD:18C8 BattleGfxScreenCountUp
 * WHAT IT DOES: Adds 1 to one of the variables that are shared with the action's animation script.
 */
void BattleGfxScreenCountUp(ScreenScript *own, const u8 *operands)
{
    (void)own;
    add_to_variable(operands[0] % SCRIPT_VARIABLES, 1);
}

/*
 * @routine CD:19C2 BattleGfxScreenAddToVariable
 * WHAT IT DOES: Adds a number to one of the shared variables, or clears it, when the first operand has its top bit set.
 */
void BattleGfxScreenAddToVariable(ScreenScript *own, const u8 *operands)
{
    enum { CLEARS = 0x80 };
    unsigned variable = operands[0] % SCRIPT_VARIABLES;

    (void)own;
    if (operands[0] & CLEARS) {
        script.variables[variable] = 0;
    } else {
        add_to_variable(variable, operands[1]);
    }
}

/*
 * @routine CD:1D4D BattleGfxScreenCountLast
 * WHAT IT DOES: Adds 1 to variable 15: animation scripts that wait for it go on.
 */
void BattleGfxScreenCountLast(ScreenScript *own, const u8 *operands)
{
    enum { LAST = 15 };

    (void)own;
    (void)operands;
    add_to_variable(LAST, 1);
}
