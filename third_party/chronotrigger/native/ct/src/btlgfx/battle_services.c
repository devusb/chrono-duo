/* battle_services.c: what the battle's rules ask of the display, by the names of btlgfx.h, where it takes more than one
   part of the display or goes by another name there. The others are where their work is done. */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"

/*
 * @routine C1:0023 BattleGfxStart
 * WHAT IT DOES: Sets up the whole display of a battle and brings it up: the records, the panel, everybody's place and
 *   first picture. The command windows open, and the party makes ready.
 */
Flow BattleGfxStart(void)
{
    enum { SET_UP, WINDOWS_OPEN, PARTY_READY };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case SET_UP:
        BattleGfxStartRecords();
        BattleGfxDrawPanel();
        BattleGfxShowWindowText(PAGE_PANEL);
        BattleGfxFindAllBoxes();
        BattleGfxStartSprites();
        BattleGfxDrawAllFighters();
        BattleGfxScreenLive();
        BattleGfxOpenWindows();
        step->at = WINDOWS_OPEN;
        return flow_wait();
    case WINDOWS_OPEN:
        if (!BattleGfxWindowsStandStill()) {
            return flow_wait();
        }
        step->at = PARTY_READY;
        // fall through
    case PARTY_READY:
        if (BattleGfxPartyReadyPose() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:006D BattleGfxClearFallen
 * WHAT IT DOES: The enemies that the rules have found beaten vanish from the field.
 */
Flow BattleGfxClearFallen(void)
{
    return BattleGfxRemoveFallen();
}
