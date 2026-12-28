/*
 * commands.c: what the game asks for, but for the songs, the effects and the
 * settings that fade.
 */
#include "sound/driver/driver.h"
#include "sound/sound_state.h"

/*
 * @routine SPC:0F17 StopMusic
 * WHAT IT DOES: Stops the music. No song plays or is kept aside from here on.
 */
void StopMusic(void)
{
    StopSong();
    ForgetSongs();
}

/*
 * @routine SPC:0F0E StopSounds
 * @routine SPC:0F3C StopEffects
 * WHAT IT DOES: Stops the music, the effects of either line, or more of them.
 */
static void StopSounds(unsigned layers)
{
    if (layers & LAYER_SONG) {
        StopMusic();
    }
    if (layers & LAYER_EFFECTS) {
        StopEffects(UPPER_EFFECTS);
    }
    if (layers & LAYER_LOWER_EFFECTS) {
        StopEffects(LOWER_EFFECTS);
    }
}

/* The volumes of all voices are to be worked out again. */
static void change_all_volumes(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].volume_changed = true;
    }
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        for (unsigned part = 0; part < EFFECT_PARTS; part++) {
            effect_slots[i].tracks[part].volume_changed = true;
        }
    }
}

/*
 * @routine SPC:0FBE PauseSounds
 * WHAT IT DOES: Holds all sound where it is, or lets it go on.
 * HOW: No track moves, and every note, its sample and the echo stand still, to go on from the same place.
 */
static void PauseSounds(bool on)
{
    mix.paused = on;
    synth_hold(on);
}

/*
 * @routine SPC:0F00 SetMono
 * WHAT IT DOES: Chooses mono or stereo sound, the player's setting.
 */
static void SetMono(bool on)
{
    mix.mono = on;
    change_all_volumes();
}

/*
 * @routine SPC:0FA5 SetMutedVoices
 * @routine SPC:0FAC UnmuteVoices
 * @routine SPC:0FB5 MuteVoices
 * WHAT IT DOES: Silences tracks of the song while they play on, or lets them be heard again.
 */
static void SetMutedVoices(u8 muted)
{
    mix.muted = muted;
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].volume_changed = true;
    }
}

/*
 * @routine SPC:129D SetFastForward
 * WHAT IT DOES: Runs music and effects as fast as they will go, or at their own speed again.
 * HOW: Each step is as short as its work, and a tick of both. A song that starts ends the second but not the first, so
 * that the staff roll's music plays more than twice as fast as it is written.
 */
static void SetFastForward(bool on)
{
    mix.fast = on;
    mix.short_steps = on;
}

/*
 * @routine SPC:0BAC RunCommand
 * @routine SPC:0DFB RunControlCommand
 * @routine SPC:0EE6 SetLoudness
 * @routine SPC:12B6 SetSongLevel
 * WHAT IT DOES: Carries out one message of the game's.
 */
void RunMessage(const SoundMessage *message)
{
    switch ((SoundMessageKind)message->kind) {
    case MESSAGE_START:
        DriverStart();
        break;
    case MESSAGE_SONG:
        PlaySong(message->sound, message->second_part, message->keep_before);
        break;
    case MESSAGE_EFFECT:
        StartEffect(message->sound, message->layers & LAYER_EFFECTS ? UPPER_EFFECTS : LOWER_EFFECTS, message->value);
        break;
    case MESSAGE_EFFECT_SET:
        mix.wanted_set = message->sound;
        if (message->on) {
            ChangeEffects(message->sound);
        }
        break;
    case MESSAGE_OTHER_SAMPLE:
        SetOtherSample(message->sound);
        break;
    case MESSAGE_VOLUME:
        SetVolumes(message->layers, message->ticks, message->value);
        break;
    case MESSAGE_RATIO:
        if (message->pitch) {
            SetPitchScale(message->ticks, (s8)message->value);
        }
        if (message->tempo) {
            SetTempoScale(message->ticks, (s8)message->value);
        }
        break;
    case MESSAGE_LEVEL:
        song_level = message->value;
        break;
    case MESSAGE_EFFECT_PITCH:
        SetEffectPitch(message->value);
        break;
    case MESSAGE_LOUD:
        mix.loud = message->on;
        break;
    case MESSAGE_STOP:
        StopSounds(message->layers);
        break;
    case MESSAGE_MONO:
        SetMono(message->on);
        break;
    case MESSAGE_MUTE_ONLY:
        SetMutedVoices(message->value);
        break;
    case MESSAGE_MUTE:
        SetMutedVoices(mix.muted | message->value);
        break;
    case MESSAGE_UNMUTE:
        SetMutedVoices((u8)(mix.muted & ~message->value));
        break;
    case MESSAGE_PAUSE:
        PauseSounds(message->on);
        if (message->on) {
            sound_state_hold(message->number);
        }
        break;
    case MESSAGE_FAST:
        SetFastForward(message->on);
        break;
    case MESSAGE_ECHO_LENGTH:
        SetEchoDelay(message->value);
        break;
    case MESSAGE_TAKE_UP:
        sound_state_take_up();
        synth_shut();
        break;
    }
}
