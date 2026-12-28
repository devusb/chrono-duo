/*
 * synth.h: the game's own synthesizer: voices that play 16-bit samples at a
 * rate, shaped by an envelope and a volume for each side, and an echo. It is
 * all on the audio thread, and mixes into the engine's stream.
 */
#ifndef CT_SYNTH_H
#define CT_SYNTH_H

#include "nshvc/nshvc.h"
#include "system/types.h"

/*
 * The voices stand in groups: the first is the song's eight, each of the others an effect's two. A voice can bend the
 * pitch of the one above it in its group. A group has a noise of its own, and is held within the loudest a stream can
 * be by itself, so that nothing one group does is heard in another.
 *
 * There is a group for each of the 256 effects on each of the game's two lines. An effect started again on its line
 * takes its own place, and the two sets of effects are never there together, so they cannot run out.
 */
enum { SYNTH_HZ = NSHVC_SOUND_HZ };
enum { SYNTH_SONG_VOICES = 8, SYNTH_EFFECTS = 2 * 256, SYNTH_EFFECT_VOICES = 2 };
enum { SYNTH_GROUPS = 1 + SYNTH_EFFECTS, SYNTH_VOICES = SYNTH_SONG_VOICES + SYNTH_EFFECTS * SYNTH_EFFECT_VOICES };

/* Sound values, with one more before the first and three after the last that the smoothing reads. The end goes back to
   `loop`, or, when that is `length`, stops the voice. */
typedef struct SynthSample { const s16 *values; u32 length, loop; } SynthSample;

/* How a note's level moves, from 0 to 1: up to the top, down to `sustain`, then on down more slowly until it is let go.
   `rise` is added each frame; a fall takes its part of the level each frame. */
typedef struct SynthEnvelope { float rise, fall, sustain, held_fall; } SynthEnvelope;

/* The envelope that an instrument's four numbers stand for: 0 to 15, 0 to 7, 0 to 7, 0 to 31. */
SynthEnvelope synth_envelope_of(u8 attack, u8 decay, u8 sustain_level, u8 sustain_rate);

void synth_reset(void);                                 /* all voices silent, no echo, every setting 0 */
void synth_key_on(unsigned v, SynthSample sample);      /* a note from its start; no values: silence */
void synth_key_off(unsigned v);                         /* the note is let go: 8 ms from full to nothing */
void synth_envelope(unsigned v, SynthEnvelope envelope);
bool synth_sounds(unsigned v);                          /* its note has not died away */
void synth_rate(unsigned v, float rate, u32 after);     /* sample values a frame, so many frames from now; at once when
                                                           the voice is silent */
void synth_volume(unsigned v, float left, float right);
void synth_route(unsigned v, bool noise, bool echo, bool bent);     /* noise in place of the sample; into the echo;
                                                                       its rate bent by the voice below */

void synth_main_volume(float volume);
void synth_noise_rate(unsigned group, u8 rate);         /* 0 to 31, from standing still to a new value every frame */
void synth_echo_length(u32 frames);                     /* for what goes in from now on; what is in it is still heard */
void synth_echo(float volume, float feedback, const float taps[8]);     /* the filter's taps, the oldest sound first */

void synth_hold(bool on);                               /* all of it stands still, faded out and in within 8 ms */
void synth_shut(void);                                  /* it was held long ago: nothing is left to fade out */

void synth_render(float *lr, u32 frames);               /* added to lr */

#endif
