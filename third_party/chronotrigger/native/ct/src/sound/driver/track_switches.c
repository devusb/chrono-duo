/*
 * track_switches.c: the commands that switch something on for a track's voice
 * and do more than that.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:1A78 SetNoiseFrequency
 * WHAT IT DOES: Sets how high the noise is, 0 to 31, or adds to it: one rate for the song and one for each effect.
 * HOW: What is added starts again from 0 after 31, which moves it down. An effect that does not say a rate has the last
 * that any other has set.
 */
void SetNoiseFrequency(const Track *track, u8 rate, bool add)
{
    enum { RATES = 32 };
    u8 *now = &song.noise_rate;

    if (track->layer != SONG) {
        now = &effect_slots[(track->voice - SYNTH_SONG_VOICES) / SYNTH_EFFECT_VOICES].noise_rate;
    }
    *now = (u8)((add ? *now + rate : rate) % RATES);
    if (track->layer != SONG) {
        effect_noise_rate = *now;
    }
}

/*
 * @routine SPC:1A98 PitchModOn
 * WHAT IT DOES: Lets the voice below a track bend its pitch. Of an effect only the upper voice can be bent.
 */
void PitchModOn(Track *track)
{
    if (track->layer == SONG || (track->voice - SYNTH_SONG_VOICES) % SYNTH_EFFECT_VOICES != 0) {
        track->pitch_mod = true;
    }
}

/*
 * @routine SPC:1B72 SlurOn
 * WHAT IT DOES: Starts a slur: the notes run into each other and only the first is struck.
 */
void SlurOn(Track *track)
{
    track->slur = true;
    track->slurred = false;
}

/*
 * @routine SPC:1B86 EndSlurAndRoll
 * WHAT IT DOES: Ends a slur and a roll, so that the last note is let go.
 */
void EndSlurAndRoll(Track *track)
{
    track->slur = false;
    track->roll = false;
}
