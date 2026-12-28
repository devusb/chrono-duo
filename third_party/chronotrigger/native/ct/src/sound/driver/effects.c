/*
 * effects.c: the game's effects. Each has a slot with two tracks and voices of
 * its own, on each of the two lines that the game has for them.
 *
 * An effect that comes to an end by itself is left to it, whatever starts after
 * it. One that would go on for ever is ended by the next one on its line, which
 * is what the game counts on, and one that is started again starts anew.
 */
#include "sound/driver/driver.h"

EffectSlot effect_slots[SYNTH_EFFECTS];
u8 effect_noise_rate;

/* The slots of the upper line's effects by their numbers, then those of the lower line's. */
static EffectSlot *slots_of(Layer line)
{
    return &effect_slots[(line - UPPER_EFFECTS) * SOUND_EFFECTS];
}

void ForgetEffects(void)
{
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        EffectSlot *slot = &effect_slots[i];

        *slot = (EffectSlot){ .layer = (u8)(UPPER_EFFECTS + i / SOUND_EFFECTS) };
        for (unsigned part = 0; part < EFFECT_PARTS; part++) {
            slot->tracks[part].voice = (u16)(SYNTH_SONG_VOICES + i * SYNTH_EFFECT_VOICES + part);
            slot->tracks[part].layer = slot->layer;
        }
    }
    effect_noise_rate = 0;
}

/* Ends an effect at once and lets its voices go. */
static void end_effect(EffectSlot *slot)
{
    for (unsigned part = 0; part < EFFECT_PARTS; part++) {
        Track *track = &slot->tracks[part];

        if (track->plays) {
            StopTrack(track);
            track->sounds = false;
            track->hold = false;
            track->slur = false;
            track->roll = false;
            track->volume_changed = false;
            track->pitch_changed = false;
            track->key_on = false;
            track->key_off = true;
        }
    }
}

void EndEffects(void)
{
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        end_effect(&effect_slots[i]);
    }
}

/* A track of an effect from its first event: a little over half its volume, on the side given, in octave 6 with
   instrument 2. */
static void begin_track(Track *track, u32 first_event, u8 wait, u8 side)
{
    enum { VOLUME = 0x46, OCTAVE = 6 * SEMITONES, INSTRUMENT = 2 };

    ResetTrack(track, first_event);
    track->wait = wait;
    fade_set(&track->volume, VOLUME);
    fade_set(&track->pan, side);
    track->octave = OCTAVE;
    SetInstrument(track, INSTRUMENT);
    track->plays = true;
}

/*
 * @routine SPC:0D5B StartEffect
 * @routine SPC:0D45 PlayUpperEffect
 * @routine SPC:0D51 PlayLowerEffect
 * WHAT IT DOES: Starts an effect on one of the two lines. One without tracks ends all that sound on its line.
 * HOW: The second track gets the upper voice of the slot, which the first can bend. A track without a second one gets
 * the upper voice itself. It begins with the next tick, or, when its own voices still sound, one later, by which they
 * have fallen silent. One that starts while the sound is paused is heard when that goes on.
 */
void StartEffect(u8 number, Layer line, u8 side)
{
    const SoundEffect *effect = &sound_effects[mix.effect_set][number];
    bool none = effect->tracks[0] == NO_TRACK && effect->tracks[1] == NO_TRACK;
    unsigned upper = EFFECT_PARTS - 1;
    EffectSlot *slot = &slots_of(line)[number];
    u8 wait = 1;

    for (unsigned i = 0; i < SOUND_EFFECTS; i++) {
        EffectSlot *other = &slots_of(line)[i];

        if (none || other->endless) {
            end_effect(other);
        }
    }
    if (none) {
        return;
    }
    end_effect(slot);
    for (unsigned part = 0; part < EFFECT_PARTS; part++) {
        if (synth_sounds(slot->tracks[part].voice)) {
            slot->tracks[part].key_off = true;
            wait = 2;
        }
    }
    slot->active = true;
    slot->endless = effect->endless != 0;
    slot->noise_rate = effect_noise_rate;
    if (effect->tracks[1] != NO_TRACK) {
        begin_track(&slot->tracks[upper], effect->tracks[1], wait, side);
        upper--;
    }
    if (effect->tracks[0] != NO_TRACK) {
        begin_track(&slot->tracks[upper], effect->tracks[0], wait, side);
    }
}

/*
 * @routine SPC:0F3F StopUpperEffects
 * @routine SPC:0F71 StopLowerEffects
 * WHAT IT DOES: Stops the effects of a line: their voices are let go, and their tracks come to their end two ticks
 * later.
 */
void StopEffects(Layer line)
{
    enum { LAST_WAIT = 2 };

    for (unsigned i = 0; i < SOUND_EFFECTS; i++) {
        for (unsigned part = 0; part < EFFECT_PARTS; part++) {
            Track *track = &slots_of(line)[i].tracks[part];

            if (track->plays) {
                track->key_off = true;
                track->key_on = false;
                track->sounds = false;
                track->volume_changed = false;
                track->pitch_changed = false;
                track->next = FIRST_EVENT_IS_AN_END;
                track->wait = LAST_WAIT;
            }
        }
    }
}

/* The other set of effects takes the place of this one, whose effects are over. */
void ChangeEffects(u8 set)
{
    EndEffects();
    mix.effect_set = set;
}
