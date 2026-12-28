/*
 * screen_script_layers.c: opcodes of the screen's scripts for how the layers are shown: which there are, how they are
 * mixed, where windows cut them, the mosaic, and single colours.
 *
 * Several operands lose the layers that scripts may not switch on (look_layers_allowed), so that a script can leave
 * one out for the effects it runs on. An operand that is a set of bits has them as the console's register did
 * (look_take_... of btlgfx_screen_state.c).
 */
#include "btlgfx/btlgfx_screen.h"
#include "system/game.h"

static u8 allowed(u8 layers) { return layers & look_layers_allowed; }

/* ---- single colours ---- */

static void set_colour(u8 number, u16 meant, u16 shown)
{
    FieldColourSet(number, meant, true);
    FieldColourSet(number, shown, false);
}

/*
 * @routine CD:17BE BattleGfxScreenCopyColor
 * WHAT IT DOES: Gives one colour, the second operand, the value of another, the first.
 */
void BattleGfxScreenCopyColor(ScreenScript *own, const u8 *operands)
{
    (void)own;
    set_colour(operands[1], screen_colours[operands[0]], shown_colours[operands[0]]);
}

/*
 * @routine CD:1864 BattleGfxScreenBackdropColor
 * WHAT IT DOES: Sets the colour that is seen where no layer has a dot.
 */
void BattleGfxScreenBackdropColor(ScreenScript *own, const u8 *operands)
{
    u16 colour = (u16)(operands[0] | operands[1] << 8);

    (void)own;
    set_colour(0, colour, colour);
}

/* ---- the layers ---- */

/*
 * @routine CD:17FF BattleGfxScreenLayerMask
 * WHAT IT DOES: Says which layers the opcodes behind this one may switch on.
 */
void BattleGfxScreenLayerMask(ScreenScript *own, const u8 *operands)
{
    (void)own;
    look_layers_allowed = operands[0];
}

/*
 * @routine CD:3032 BattleGfxScreenMainLayers
 * WHAT IT DOES: Sets the layers that are seen.
 */
void BattleGfxScreenMainLayers(ScreenScript *own, const u8 *operands)
{
    (void)own;
    battle_look.main = allowed(operands[0]);
}

/*
 * @routine CD:20ED BattleGfxScreenMode
 * WHAT IT DOES: Sets whether the effect's layer lies over everything else or behind the place.
 */
void BattleGfxScreenMode(ScreenScript *own, const u8 *operands)
{
    enum { IN_FRONT = 0x08 };

    (void)own;
    battle_look.layer_3_front = (operands[0] & IN_FRONT) != 0;
}

/*
 * @routine CD:2EF7 BattleGfxScreenMosaicStep
 * WHAT IT DOES: Makes the blocks of the mosaic larger or smaller.
 * HOW: The upper half of the operand names the layers, the lower half is the change. The top bit makes them smaller.
 */
void BattleGfxScreenMosaicStep(ScreenScript *own, const u8 *operands)
{
    enum { SMALLER = 0x80, LARGEST = 15 };
    int change = operands[0] & 0x0F;
    int size = battle_look.mosaic + (operands[0] & SMALLER ? -change : change);

    (void)own;
    battle_look.mosaic = (u8)(size < 0 ? 0 : size > LARGEST ? LARGEST : size);
    battle_look.mosaic_layers = operands[0] >> 4 & (SHOW_1 | SHOW_2 | SHOW_3);
}

/* ---- mixing ---- */

/*
 * @routine CD:2F6E BattleGfxScreenLayersAndMath
 * WHAT IT DOES: Sets the layers of the sub screen, where the mixing is done, and what is mixed.
 */
void BattleGfxScreenLayersAndMath(ScreenScript *own, const u8 *operands)
{
    (void)own;
    battle_look.sub = operands[0];
    look_take_control(operands[1]);
    look_take_math(allowed(operands[2]));
}

/*
 * @routine CD:308C BattleGfxScreenMathControl
 * WHAT IT DOES: Sets where the mixing is done, and whether with the sub screen or the fixed colour.
 */
void BattleGfxScreenMathControl(ScreenScript *own, const u8 *operands)
{
    (void)own;
    look_take_control(operands[0]);
}

/*
 * @routine CD:3083 BattleGfxScreenMathLayers
 * WHAT IT DOES: Sets the layers that are mixed, and whether it adds, takes away or halves.
 */
void BattleGfxScreenMathLayers(ScreenScript *own, const u8 *operands)
{
    (void)own;
    look_take_math(allowed(operands[0]));
}

/*
 * @routine CD:303B BattleGfxScreenFixedColor
 * WHAT IT DOES: Sets the fixed colour that is mixed in, or makes it stronger or weaker.
 * HOW: The second operand is the change. When it is 0 the first is the colour; else the colour's parts stay.
 */
void BattleGfxScreenFixedColor(ScreenScript *own, const u8 *operands)
{
    enum { STRONGEST = 31 };
    int change = (s8)operands[1], strength = battle_look.tint.strength + change;

    (void)own;
    if (change == 0) {
        look_take_tint(operands[0]);
        return;
    }
    battle_look.tint.strength = (u8)(strength < 0 ? 0 : strength > STRONGEST ? STRONGEST : strength);
}

/* ---- windows ---- */

/*
 * @routine CD:2F8B BattleGfxScreenWindowsBg12
 * WHAT IT DOES: Sets what the windows do to layers 1 and 2.
 * HOW: When layer 1 goes by the second window, both windows are empty where no effect draws them, otherwise they are
 *   as large as the picture there.
 */
void BattleGfxScreenWindowsBg12(ScreenScript *own, const u8 *operands)
{
    enum { LAYER_1_BY_SECOND = 0x08 };

    (void)own;
    battle_look.rest[0] = battle_look.rest[1] = operands[0] & LAYER_1_BY_SECOND ? EDGE_NOTHING : EDGE_WHOLE;
    look_take_windows(LAYER_1, operands[0]);
}

/*
 * @routine CD:2FAB BattleGfxScreenWindowsBg34
 * WHAT IT DOES: Sets what the windows do to the effect's layer.
 */
void BattleGfxScreenWindowsBg34(ScreenScript *own, const u8 *operands)
{
    (void)own;
    look_take_windows(LAYER_3, operands[0]);
}

/*
 * @routine CD:2FB1 BattleGfxScreenWindowsSprites
 * WHAT IT DOES: Sets what the windows do to the sprites and to the mixing.
 */
void BattleGfxScreenWindowsSprites(ScreenScript *own, const u8 *operands)
{
    (void)own;
    look_take_windows(LAYER_SPRITES, operands[0]);
}

/* How the two windows make one: two bits for each of so many layers. */
static void join_windows(unsigned first_layer, unsigned layers, u8 ways)
{
    static const u8 joins[] = { NSHVC_WIN_OR, NSHVC_WIN_AND, NSHVC_WIN_XOR, NSHVC_WIN_XNOR };

    for (unsigned n = 0; n < layers; n++) {
        battle_look.window_join[first_layer + n] = joins[ways >> 2 * n & 3];
    }
}

/*
 * @routine CD:3092 BattleGfxScreenWindowLogic
 * WHAT IT DOES: Sets how the two windows are joined on the layers.
 * HOW: Where no effect draws them the first window is empty when it is joined the last way on layer 3, else as large as
 *   the picture. The top bit makes the second one empty there: it was the screen's last column alone, which in a wide
 *   picture would be a line across the place.
 */
void BattleGfxScreenWindowLogic(ScreenScript *own, const u8 *operands)
{
    enum { SECOND_IS_EMPTY = 0x80, LAYER_3_LAST_WAY = 0x30 };
    bool second_empty = (operands[0] & SECOND_IS_EMPTY) != 0;

    (void)own;
    if (!second_empty && (operands[0] & LAYER_3_LAST_WAY) == LAYER_3_LAST_WAY) {
        battle_look.rest[0] = EDGE_NOTHING;
    } else {
        battle_look.rest[0] = EDGE_WHOLE;
    }
    if (second_empty) {
        battle_look.rest[1] = EDGE_NOTHING;
    }
    join_windows(LAYER_1, FIELD_LAYERS, operands[0]);
}

/*
 * @routine CD:30B8 BattleGfxScreenWindowLogicSprites
 * WHAT IT DOES: Sets how the two windows are joined on the sprites and for the mixing.
 */
void BattleGfxScreenWindowLogicSprites(ScreenScript *own, const u8 *operands)
{
    (void)own;
    join_windows(LAYER_SPRITES, 2, operands[0]);
}

/*
 * @routine CD:3017 BattleGfxScreenSubWindowLayers
 * WHAT IT DOES: Sets the layers of the sub screen that the windows cut.
 */
void BattleGfxScreenSubWindowLayers(ScreenScript *own, const u8 *operands)
{
    (void)own;
    battle_look.window_sub = allowed(operands[0]);
}
