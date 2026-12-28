/*
 * track_notes.c: the commands that change how a track's notes are played:
 * slides, instrument and envelope.
 */
#include "sound/driver/driver.h"

static u8 other_sample;                 /* what stands in for the song's first one, from 1; 0 for none */

/*
 * @routine SPC:17F2 SetSlide
 * WHAT IT DOES: Makes the next note or tie slide to another pitch, `semitones` off, over one tick more than `ticks`.
 */
void SetSlide(Track *track, u8 ticks, s8 semitones)
{
    track->slide_ticks = (u16)(ticks + 1);
    track->slide_way = semitones;
}

/* One of the songs' samples, by its number from 1. */
static const SoundInstrument *sample_instrument(u8 sample)
{
    if (sample == 0 || sample > SOUND_SAMPLES) {
        return NULL;
    }
    return &sound_instruments[FIXED_INSTRUMENTS + sample];
}

/* An effect can ask for the song's instruments as well, whichever these are. */
const SoundInstrument *instrument_of(u8 number)
{
    u8 own = (u8)(number - INSTRUMENT_OF_SONG);

    if (number < FIXED_INSTRUMENTS) {
        return &sound_instruments[number];
    }
    if (number == INSTRUMENT_PULSE) {
        return &sound_instruments[FIXED_INSTRUMENTS];
    }
    if (number < INSTRUMENT_OF_SONG || own >= SONG_SAMPLES || song_loaded == SOUND_NO_SONG) {
        return NULL;
    }
    if (own == 0 && other_sample != 0) {
        return sample_instrument(other_sample);
    }
    return sample_instrument(sound_songs[song_loaded].samples[own]);
}

/*
 * @routine C7:0755 SoundOtherSample
 * WHAT IT DOES: Puts another sample in the place of the song's first one, while the song plays on.
 * HOW: Notes that sound go on with the one they were struck with.
 */
void SetOtherSample(u8 sample)
{
    if (sample <= SOUND_SAMPLES) {
        other_sample = sample;
    }
}

static Envelope own_envelope(const SoundInstrument *instrument)
{
    return (Envelope){ instrument->attack, instrument->decay, instrument->sustain_level, instrument->sustain_rate };
}

/*
 * @routine SPC:1ACF SetInstrument
 * WHAT IT DOES: Gives a track an instrument, with its tuning and its envelope. It is heard from the next note on.
 */
void SetInstrument(Track *track, u8 number)
{
    const SoundInstrument *instrument = instrument_of(number);

    track->instrument = number;
    if (instrument != NULL) {
        track->tuning = instrument->tuning;
        track->envelope = own_envelope(instrument);
    }
}

/*
 * @routine SPC:1AED WriteInstrument
 * WHAT IT DOES: Gives a track's instrument to its voice: the envelope at once, the sample as the note is struck.
 */
void WriteInstrument(const Track *track)
{
    WriteEnvelope(track);
}

/*
 * @routine SPC:1B0C WriteEnvelope
 * @routine SPC:1AFC SetAttack
 * @routine SPC:1B2A SetDecay
 * @routine SPC:1B3D SetSustainLevel
 * @routine SPC:1B4F SetSustainRate
 * WHAT IT DOES: Gives a track's envelope to its voice, where the note that sounds follows it at once.
 */
void WriteEnvelope(const Track *track)
{
    const Envelope *envelope = &track->envelope;

    synth_envelope(track->voice, synth_envelope_of(envelope->attack, envelope->decay, envelope->sustain_level,
                                                   envelope->sustain_rate));
}

/*
 * @routine SPC:1B5F ResetEnvelope
 * WHAT IT DOES: Gives a track its instrument's own envelope back.
 */
void ResetEnvelope(Track *track)
{
    const SoundInstrument *instrument = instrument_of(track->instrument);

    if (instrument != NULL) {
        track->envelope = own_envelope(instrument);
        WriteEnvelope(track);
    }
}
