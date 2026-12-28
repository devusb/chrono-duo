/* sound_effects.c: the menus' own sound effects: one for the hand, one for a choice, and those that screens name. */
#include "menu/menu_core.h"
#include "sound/sound.h"

/* Effects sound beside each other; only the same one is held back for a moment, so that it does not begin twice at
   once. */
enum { PAUSE_FRAMES = 3, MIDDLE = 0x80 };
u8 effect_pause;
static u8 effect_last;

/*
 * @routine C2:EB08 MenuSoundRequest
 * WHAT IT DOES: Plays an effect in the middle between left and right, unless it was played a moment ago.
 */
static void MenuSoundRequest(SoundCommand command, u8 effect)
{
    if (effect_pause != 0 && effect == effect_last) {
        return;
    }
    effect_last = effect;
    effect_pause = PAUSE_FRAMES;
    SoundRequest(command, effect, MIDDLE, 0);
}

/*
 * @routine C2:EB03 MenuSoundPlay
 * @routine C2:EABA MenuSound
 * WHAT IT DOES: Plays an effect.
 */
void MenuSoundPlay(u8 effect)
{
    MenuSoundRequest(SOUND_EFFECT, effect);
}

/*
 * @routine C2:EAF9 MenuSoundLowerVoices
 * WHAT IT DOES: Plays an effect at once beside another one.
 */
void MenuSoundLowerVoices(u8 effect)
{
    effect_pause = 0;
    MenuSoundRequest(SOUND_EFFECT_LOWER, effect);
}

/*
 * @routine C2:EAC2 MenuCursorSound
 * WHAT IT DOES: Plays the sound of the hand, effect 0.
 */
void MenuCursorSound(void)
{
    MenuSoundPlay(0);
}

/*
 * @routine C2:EACC MenuSoundOne
 * WHAT IT DOES: Plays effect 1: a way back, or something that is not to be had.
 */
void MenuSoundOne(void)
{
    MenuSoundPlay(1);
}
