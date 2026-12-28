/*
 * event_sound.c: event commands for music and sound effects. The object is done for this frame after each.
 */
#include "field/field_events.h"
#include "sound/sound.h"

/*
 * @routine C0:3C11 EventPlayEffect
 * WHAT IT DOES: Command $E8: plays a sound effect in the middle between left and right.
 */
EventNext EventPlayEffect(u16 at)
{
    SoundRequest(SOUND_EFFECT, EventByte((u16)(at + 1)), SOUND_MIDDLE, 0);
    return event_stop((u16)(at + 2));
}

/*
 * @routine C0:3C2F EventPlayMusic
 * WHAT IT DOES: Command $EA: starts a piece of music.
 */
EventNext EventPlayMusic(u16 at)
{
    game.song = EventByte((u16)(at + 1));
    SoundRequest(SOUND_SONG, game.song, SOUND_FULL, 0);
    return event_stop((u16)(at + 2));
}

/*
 * @routine C0:3C4C EventMusicVolume
 * WHAT IT DOES: Command $EB: changes the volume of the music to that of the second byte, over the time of the first.
 *   The effects are at full volume from then on.
 */
EventNext EventMusicVolume(u16 at)
{
    SoundRequest(SOUND_SONG_VOLUME, EventByte((u16)(at + 1)), EventByte((u16)(at + 2)), 0xFF);
    SoundRequest(SOUND_EFFECT_VOLUME, 0, SOUND_FULL, 0);
    SoundRequest(SOUND_EFFECT_LOWER_VOLUME, 0, SOUND_FULL, 0);
    return event_stop((u16)(at + 3));
}

/*
 * @routine C0:3C98 EventSoundCommand
 * WHAT IT DOES: Command $EC: any SoundCommand, with its first two values.
 */
EventNext EventSoundCommand(u16 at)
{
    SoundRequest(EventByte((u16)(at + 1)), EventByte((u16)(at + 2)), EventByte((u16)(at + 3)), 0);
    return event_stop((u16)(at + 4));
}

/*
 * @routine C0:3CBC EventWaitMusicFade
 * WHAT IT DOES: Command $ED: waits until the music's change of volume is over.
 */
EventNext EventWaitMusicFade(u16 at)
{
    return event_stop(SoundFadeLeft() == 0 ? (u16)(at + 1) : at);
}

/*
 * @routine C0:3CC5 EventWaitMusic
 * WHAT IT DOES: Command $EE: waits until the music is over, that is until the song's first four tracks are silent.
 */
EventNext EventWaitMusic(u16 at)
{
    enum { FIRST_FOUR = 0x0F };

    return event_stop((SoundSongVoices() & FIRST_FOUR) == 0 ? (u16)(at + 1) : at);
}
