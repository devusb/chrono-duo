/*
 * sound_fades.c: how a level fades, and what the game itself sets and fades:
 * the three volumes, and the song's speed and pitch.
 */
#include "sound/driver/driver.h"

void fade_set(Fade *fade, int value)
{
    fade->level = value * 256;
    fade->ticks_left = 0;
}

/*
 * @routine SPC:0E5F FadeStep
 * WHAT IT DOES: Starts a fade from where a level is now. One that would end where it stands is dropped.
 * HOW: Each tick adds the way over the time, rounded towards nothing in 256ths. So a fade upwards can end one
 * short of the value asked for, and stays there.
 */
void fade_start(Fade *fade, int value, u8 ticks)
{
    int way = value - fade_value(fade);

    if (ticks == 0) {
        fade_set(fade, value);
        return;
    }
    fade->ticks_left = way == 0 ? 0 : ticks;
    fade->step = way * 256 / ticks;
}

void fade_start_from_whole(Fade *fade, int value, u8 ticks)
{
    fade->level = fade_value(fade) * 256;
    fade_start(fade, value, ticks);
}

bool fade_tick(Fade *fade)
{
    int before = fade_value(fade);

    if (fade->ticks_left == 0) {
        return false;
    }
    fade->ticks_left--;
    fade->level += fade->step;
    return fade_value(fade) != before;
}

/* The volumes of a line's effects are to be worked out again, and those of the song's tracks from one on: the last two
   of the eight with the upper line, the two before them with the lower. */
static void change_effect_volumes(Layer line)
{
    enum { UPPER_TRACK = 6, LOWER_TRACK = 4, OF_A_LINE = 2 };
    unsigned first = line == UPPER_EFFECTS ? UPPER_TRACK : LOWER_TRACK;

    for (unsigned v = first; v < first + OF_A_LINE; v++) {
        song.tracks[v].volume_changed = true;
    }
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        if (effect_slots[i].layer == line) {
            for (unsigned part = 0; part < EFFECT_PARTS; part++) {
                effect_slots[i].tracks[part].volume_changed = true;
            }
        }
    }
}

/*
 * @routine SPC:0E11 SetAllVolumes
 * @routine SPC:0E1A SetMusicVolume
 * @routine SPC:0E22 SetUpperVolume
 * @routine SPC:0E2A SetLowerVolume
 * @routine SPC:0E2F SetLayerVolume
 * WHAT IT DOES: Brings the volume of the song, of either line of effects, or of more of them to a new one, over some
 * steps or at once for 0.
 * HOW: The song's last track hears of a volume set at once only with its next change, or when the upper line's volume
 * is set with it: an original slip that can be heard.
 */
void SetVolumes(unsigned layers, u8 ticks, u8 value)
{
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        if (layers >> layer & 1) {
            fade_start_from_whole(&mix.volumes[layer], value, ticks);
        }
    }
    if (layers & LAYER_SONG) {
        for (unsigned v = 0; v < SONG_TRACKS - 1; v++) {
            song.tracks[v].volume_changed = true;
        }
    }
    if (layers & LAYER_EFFECTS) {
        change_effect_volumes(UPPER_EFFECTS);
    }
    if (layers & LAYER_LOWER_EFFECTS) {
        change_effect_volumes(LOWER_EFFECTS);
    }
}

/*
 * @routine SPC:0E82 SetTempoScale
 * WHAT IT DOES: Speeds the song up or slows it down, from half to nearly double.
 */
void SetTempoScale(u8 ticks, s8 ratio)
{
    fade_start_from_whole(&mix.tempo_ratio, ratio, ticks);
}

static void change_song_pitches(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].pitch_changed = true;
    }
}

/*
 * @routine SPC:0EAA SetPitchScale
 * @routine SPC:0E7F SetTempoAndPitchScale
 * WHAT IT DOES: Raises or lowers the pitch of the whole song, up to an octave either way.
 */
void SetPitchScale(u8 ticks, s8 ratio)
{
    fade_start_from_whole(&mix.pitch_ratio, ratio, ticks);
    change_song_pitches();
}

/*
 * @routine SPC:0ED6 SetEffectPitch
 * WHAT IT DOES: Raises the pitch of the upper line's effects, for a sound that follows something in the game.
 */
void SetEffectPitch(u8 ratio)
{
    if (ratio == mix.effect_pitch) {
        return;
    }
    mix.effect_pitch = ratio;
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        if (effect_slots[i].layer == UPPER_EFFECTS) {
            for (unsigned part = 0; part < EFFECT_PARTS; part++) {
                effect_slots[i].tracks[part].pitch_changed = true;
            }
        }
    }
}

/* One step of a layer's fade. True when it has just come to its end in silence. */
static bool step_layer(Layer layer)
{
    Fade *volume = &mix.volumes[layer];

    if (volume->ticks_left == 0) {
        return false;
    }
    if (fade_tick(volume)) {
        if (layer == SONG) {
            for (unsigned v = 0; v < SONG_TRACKS; v++) {
                song.tracks[v].volume_changed = true;
            }
        } else {
            change_effect_volumes(layer);
        }
    }
    return volume->ticks_left == 0 && fade_value(volume) == 0;
}

/*
 * @routine SPC:1492 StepSoundFades
 * WHAT IT DOES: One step of every fade the game has started.
 * HOW: What has faded to silence is stopped, and its volume stays there. A song kept aside stays kept.
 */
void StepSoundFades(void)
{
    if (step_layer(SONG)) {
        StopSong();
    }
    if (step_layer(UPPER_EFFECTS)) {
        StopEffects(UPPER_EFFECTS);
    }
    if (step_layer(LOWER_EFFECTS)) {
        StopEffects(LOWER_EFFECTS);
    }
    fade_tick(&mix.tempo_ratio);
    if (fade_tick(&mix.pitch_ratio)) {
        change_song_pitches();
    }
}
