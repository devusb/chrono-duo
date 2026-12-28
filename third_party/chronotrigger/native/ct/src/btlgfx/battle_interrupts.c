/* battle_interrupts.c: the frame of a battle: the buttons, all that goes on by itself, and then the picture of it. */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "field/field.h"
#include "menu/menu.h"

/*
 * @routine D1:E77C BattleGfxBlankInterrupt, D1:FE97 BattleGfxLineInterrupt, D1:F4C0 BattleGfxLeavingInterrupt
 * WHAT IT DOES: A frame of the battle, before the rules and the menus have their turn.
 * HOW: The buttons are read and the frame's work is done, by how far the battle's screen is. The time of a message goes
 *   on. The place's own moving tiles go a step on in every other frame. Last the picture is laid out as all of that has
 *   left it.
 */
void BattleGfxFrameWork(void)
{
    MenuReadPad();
    play_time_goes_on();
    BattleGfxFrameByKind();
    battle_screen.frames++;
    BattleGfxMessageTimeStep();
    if (battle_screen.stage == STAGE_LEAVING || battle_screen.frames % 2 != 0) {
        FieldMoveTiles();
    }
    BattleGfxOwnColours();
    BattleGfxShowScreen();
}
