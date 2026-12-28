/* effect_waits.c: frames that pass while the battle's menus go on, and the sounds that effects ask for. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "sound/sound.h"

/*
 * @routine CD:3B5F BattleGfxPlayAskedSound
 * WHAT IT DOES: Plays the sound that an effect has asked for, if there is one.
 */
void BattleGfxPlayAskedSound(void)
{
    if (!screen_effect.sound_waits) {
        return;
    }
    screen_effect.sound_waits = false;
    BattleGfxPlaySound(screen_effect.sound, screen_effect.sound_place);
}

/*
 * @routine CD:3B71 BattleGfxPlaySound
 * WHAT IT DOES: Plays a sound of the battle's at a place between the speakers.
 */
void BattleGfxPlaySound(u8 sound, u8 place)
{
    SoundRequest(SOUND_EFFECT, sound, place, 0);
}

/*
 * @routine CD:3E75 BattleGfxWaitFrameWithMenus
 * WHAT IT DOES: Lets a frame pass and then gives the menus their turn, if it is time for it.
 */
Flow BattleGfxWaitFrameWithMenus(void)
{
    enum { WAIT, MENUS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WAIT:
        step->at = MENUS;
        return flow_wait();
    case MENUS:
        BattleGfxMenuStep();
    }
    return flow_done();
}

/*
 * @routine CD:3E3B BattleGfxWaitFrames
 * WHAT IT DOES: Lets a number of frames pass while the menus go on.
 */
Flow BattleGfxWaitFrames(unsigned frames)
{
    enum { START, WAITING, NONE_IS = 256 };
    struct { u16 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->left = (u16)(frames == 0 ? NONE_IS : frames);
        step->at = WAITING;
        // fall through
    case WAITING:
        while (k->left != 0) {
            if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->left--;
        }
    }
    return flow_done();
}
