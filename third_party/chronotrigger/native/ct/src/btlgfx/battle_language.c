/* battle_language.c: the battle's windows put into the other language while the battle goes on (system/language.h). */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "system/language.h"

/* The panel is there, no list is open, nobody is being aimed at, and no text is shown that would stay in the one
   language: an explanation can go, but what the battle or an enemy says is read to its end. */
static bool windows_rest(void)
{
    bool said = battle_screen.band_shown && (message_band.speech_shown || message_band.subject == HELP_NONE);

    return battle_screen.stage == STAGE_WHOLE && BattleGfxWindowsStandStill() && !action_show.playing
        && !figure_show.battle_over && battle_menu.level == LEVEL_COMMANDS && !battle_menu.put_aside
        && !battle_targets.picking && !said;
}

void BattleGfxLanguage(void)
{
    if (!windows_rest() || !language_may_change()) {
        return;
    }
    language_change();
    battle_screen.band_shown = message_band.timed = false;
    message_band.subject = HELP_NONE;
    BattleGfxLoadLetters();
    BattleGfxClearMessage();
    BattleGfxClearWindows();
    BattleGfxMakeNames();
    BattleGfxListTechniques();
    battle_menu.drawn = WINDOW_DRAW_AGAIN;
    BattleGfxDrawMenu();
}
