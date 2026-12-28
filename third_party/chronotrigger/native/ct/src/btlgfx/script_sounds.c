/* script_sounds.c: the animation scripts' commands that play sounds, and the one that shakes the screen. */
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"
#include "sound/sound.h"

/* Commands come in pairs, the even one for the sound effects' upper line and the odd one for the lower. */
static void play(u8 command, u8 sound, u8 place)
{
    if ((command & 1) == 0) {
        BattleGfxPlaySound(sound, place);
    } else {
        SoundRequest(SOUND_EFFECT_LOWER, sound, place, 0);
    }
}

/* Where between left and right a sound is that comes from so far across. */
static u8 sound_place(int across)
{
    return (u8)(across < 0 ? 0 : across > 255 ? 255 : across);
}

/*
 * @routine C1:619E BattleGfxScriptSound
 * WHAT IT DOES: Two commands that play a sound in the middle, one on each line.
 */
u8 BattleGfxScriptSound(unsigned part, const u8 *command)
{
    (void)part;
    play(command[0], command[1], SOUND_MIDDLE);
    script.run_on = true;
    return 2;
}

/*
 * @routine C1:61C1 BattleGfxScriptSoundAtPoint
 * WHAT IT DOES: Two commands that play a sound, the first operand, where the point is that the second one names.
 */
u8 BattleGfxScriptSoundAtPoint(unsigned part, const u8 *command)
{
    play(command[0], command[1], sound_place(BattleGfxScriptPoint(command[2], script_mover(part)).x));
    script.run_on = true;
    return 3;
}

/*
 * @routine C1:61FD BattleGfxScriptSoundOfActor
 * WHAT IT DOES: Plays one of the two sounds of the attacker's weapon where the attacker is.
 */
static u8 play_weapon(unsigned which)
{
    BattleGfxPlaySound(weapon_sounds[action_show.weapon][which], sound_place(figure_mover(action_show.actor)->x));
    script.run_on = true;
    return 1;
}

/*
 * @routine C1:61EB BattleGfxScriptWeaponSound
 * WHAT IT DOES: Plays the first sound of the attacker's weapon.
 */
u8 BattleGfxScriptWeaponSound(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return play_weapon(0);
}

/*
 * @routine C1:61F5 BattleGfxScriptWeaponSecondSound
 * WHAT IT DOES: Plays the second sound of the attacker's weapon.
 */
u8 BattleGfxScriptWeaponSecondSound(unsigned part, const u8 *command)
{
    (void)part;
    (void)command;
    return play_weapon(1);
}

/*
 * @routine C1:621B BattleGfxScriptShakeScreen
 * WHAT IT DOES: Shakes the screen. The lower half of the first operand says how many bytes the order has, itself among
 *   them.
 */
u8 BattleGfxScriptShakeScreen(unsigned part, const u8 *command)
{
    u8 order[5] = { 0 };
    unsigned count = command[1] & 0x0F;

    (void)part;
    for (unsigned n = 0; n < count && n < COUNT(order); n++) {
        order[n] = command[1 + n];
    }
    BattleGfxScreenOrder(order);
    return (u8)(count + 1);
}
