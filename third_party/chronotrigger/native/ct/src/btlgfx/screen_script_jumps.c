/*
 * screen_script_jumps.c: opcodes of the screen's scripts that go on somewhere else: jumps, loops and calls.
 *
 * Most jumps go a few bytes back to a step that has been done, and so make a loop that waits for something. A place
 * that is jumped to is a word, counted from the beginning of all scripts.
 */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

static u16 place_at(const u8 *operand) { return (u16)(operand[0] | operand[1] << 8); }

static u8 variable(u8 operand) { return (u8)script.variables[operand % SCRIPT_VARIABLES]; }

/* ---- waiting ---- */

/*
 * @routine CD:17E5 BattleGfxScreenBackUntilSignal
 * WHAT IT DOES: Goes back until the signal comes that the other script or a special effect gives. The signal is over
 *   then.
 */
void BattleGfxScreenBackUntilSignal(ScreenScript *own, const u8 *operands)
{
    if (!screen_effect.signal) {
        screen_go_back(own, operands, operands[0]);
    }
    screen_effect.signal = false;
}

/*
 * @routine CD:1813 BattleGfxScreenBackWhileLoading
 * WHAT IT DOES: Goes back while the living background has not got the picture yet that a script has asked for.
 */
void BattleGfxScreenBackWhileLoading(ScreenScript *own, const u8 *operands)
{
    if (living_scene.asked) {
        screen_go_back(own, operands, operands[0]);
    }
}

/*
 * @routine CD:1A66 BattleGfxScreenBackUntilWide, CD:1A51 BattleGfxScreenGoBack
 * WHAT IT DOES: Goes back until a circle, the first operand, has grown to its full radius, which is a shared variable.
 */
void BattleGfxScreenBackUntilWide(ScreenScript *own, const u8 *operands)
{
    enum { FULL = 14 };

    if (screen_circles[operands[0] & 1].radius != variable(FULL)) {
        screen_go_back(own, operands, operands[1]);
    }
}

/*
 * @routine CD:1A7A BattleGfxScreenBackUntilGone
 * WHAT IT DOES: Goes back until a circle, the first operand, has shrunk to nothing.
 */
void BattleGfxScreenBackUntilGone(ScreenScript *own, const u8 *operands)
{
    if (screen_circles[operands[0] & 1].radius != 0) {
        screen_go_back(own, operands, operands[1]);
    }
}

/*
 * @routine CD:1E07 BattleGfxScreenBackWhileColors
 * WHAT IT DOES: Goes back while one of the battle's own changes of colours still runs.
 */
void BattleGfxScreenBackWhileColors(ScreenScript *own, const u8 *operands)
{
    for (unsigned n = BATTLE_MOVES; n < MOVING_COLOURS; n++) {
        if (moving_colours[n].kind != COLOURS_REST) {
            screen_go_back(own, operands, operands[0]);
            return;
        }
    }
}

/*
 * @routine CD:2518 BattleGfxScreenBackUntilVariable
 * WHAT IT DOES: Goes back until a shared variable, the first operand, is no longer 0: so the screen waits for the
 *   action's animation script.
 */
void BattleGfxScreenBackUntilVariable(ScreenScript *own, const u8 *operands)
{
    if (variable(operands[0]) == 0) {
        screen_go_back(own, operands, operands[1]);
    }
}

/* ---- jumps ---- */

/*
 * @routine CD:1B6D BattleGfxScreenJump
 * WHAT IT DOES: Goes on at a place.
 */
void BattleGfxScreenJump(ScreenScript *own, const u8 *operands)
{
    own->place = place_at(operands);
}

/*
 * @routine CD:1B5E BattleGfxScreenJumpIfSpecialEnemy
 * WHAT IT DOES: Goes on at a place if the battle has a special enemy of the first kind, whose colours lie among the
 *   place's.
 */
void BattleGfxScreenJumpIfSpecialEnemy(ScreenScript *own, const u8 *operands)
{
    enum { COLOURS_AMONG_THE_PLACE = 1 };

    if (special_enemy.kind == COLOURS_AMONG_THE_PLACE) {
        BattleGfxScreenJump(own, operands);
    }
}

/* Goes on at one of the places that are listed behind the operand. */
static void BattleGfxScreenJumpFromList(ScreenScript *own, const u8 *operands, unsigned entry)
{
    own->place = place_at(&operands[1 + 2 * entry]);
}

/*
 * @routine CD:1ACB BattleGfxScreenJumpByLowNibble, CD:1AD4 BattleGfxScreenJumpFromList
 * WHAT IT DOES: Goes on at one of a list of places, by the lower half of a shared variable.
 */
void BattleGfxScreenJumpByLowNibble(ScreenScript *own, const u8 *operands)
{
    BattleGfxScreenJumpFromList(own, operands, variable(operands[0]) & 0x0F);
}

/*
 * @routine CD:1ABE BattleGfxScreenJumpByHighNibble
 * WHAT IT DOES: The same by the upper half of the variable.
 */
void BattleGfxScreenJumpByHighNibble(ScreenScript *own, const u8 *operands)
{
    BattleGfxScreenJumpFromList(own, operands, variable(operands[0]) >> 4);
}

/* ---- loops ---- */

/*
 * @routine CD:2EA2 BattleGfxScreenLoopStart
 * WHAT IT DOES: Begins a loop that is done once more than the operand says. A script has one loop at a time.
 */
void BattleGfxScreenLoopStart(ScreenScript *own, const u8 *operands)
{
    own->loop_count = (u8)(operands[0] + 1);
    own->loop_start = own->place;
}

/* Whether the loop goes round once more. */
static bool loop_goes_on(ScreenScript *own)
{
    if (--own->loop_count == 0) {
        return false;
    }
    own->place = own->loop_start;
    return true;
}

/*
 * @routine CD:2EB5 BattleGfxScreenLoopEnd
 * WHAT IT DOES: The end of a loop: goes back to its beginning as long as rounds are left.
 */
void BattleGfxScreenLoopEnd(ScreenScript *own, const u8 *operands)
{
    (void)operands;
    (void)loop_goes_on(own);
}

/*
 * @routine CD:2EC8 BattleGfxScreenFrameLoopStart
 * WHAT IT DOES: Begins a loop that shows the next of the effect's pictures in each round.
 */
void BattleGfxScreenFrameLoopStart(ScreenScript *own, const u8 *operands)
{
    BattleGfxScreenLoopStart(own, operands);
    own->frame_offset = 0;
}

/*
 * @routine CD:2EDE BattleGfxScreenFrameLoopEnd
 * WHAT IT DOES: The end of such a loop. Behind it the pictures have their own numbers again.
 */
void BattleGfxScreenFrameLoopEnd(ScreenScript *own, const u8 *operands)
{
    (void)operands;
    own->frame_offset = loop_goes_on(own) ? own->frame_offset + 1 : 0;
}

/* ---- calls ---- */

/*
 * @routine CD:2F4E BattleGfxScreenCall
 * WHAT IT DOES: Does a piece that scripts share. Such a piece does not call another.
 */
void BattleGfxScreenCall(ScreenScript *own, const u8 *operands)
{
    own->return_place = own->place;
    own->place = place_at(operands);
}

/*
 * @routine CD:2F61 BattleGfxScreenReturn
 * WHAT IT DOES: Goes back behind the last call.
 */
void BattleGfxScreenReturn(ScreenScript *own, const u8 *operands)
{
    (void)operands;
    own->place = own->return_place;
}
