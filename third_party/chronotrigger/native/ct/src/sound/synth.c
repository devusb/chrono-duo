/*
 * synth.c: the voices and their mix (synth.h). A voice reads its sample at a
 * place between two values, smoothed over four of them by a bell curve, the
 * soft top the samples were made for. It starts at a sample's second value: a
 * high note that skips every other one sounds of those it meets. It goes into
 * the mix and, if it is routed there, into the echo. That puts it down for as
 * many frames later as the echo is long. What a frame has waiting passes a
 * filter of eight taps, is heard at a volume of its own and goes in again.
 */
#include "sound/synth.h"

#include <math.h>
#include <string.h>

#include "system/state.h"

typedef enum Stage { SILENT, RISING, FALLING, SUSTAINED, LET_GO } Stage;

typedef struct SynthVoice {
    SynthSample sample;
    u32 at;                     /* the place in the sample, and how far on to the next value */
    float between;
    float ahead;                /* how far it is past the start of the last four values it took (held_rate) */
    float rate, next_rate;
    u32 rate_after;             /* frames until the next rate takes the place of this one; 0: there is none */
    float volume[2];
    SynthEnvelope envelope;
    float level;                /* the envelope's now */
    Stage stage;
    bool noise, echo, bent;
} SynthVoice;

enum { SMOOTHING = 256, SMOOTHED = 4, ECHO_LONGEST = 15 * 512, ECHO_ROOM = ECHO_LONGEST + 1, ECHO_TAPPED = 8 };
#define LET_GO_STEP (1.0f / 256.0f)     /* 8 ms, for a note and for all of it */
#define HOLD_STEP LET_GO_STEP

static SynthVoice voices[SYNTH_VOICES];
STATE_LINKS(voices, sample.values);
static bool group_sounds[SYNTH_GROUPS];         /* a voice of it may still sound */
static float main_volume;
static bool held;
static float open;                              /* 1, or on the way to 0 when it is held and back */

/* Of the values before, at, and two after a place in a sample, by how far on it is. */
static float weights[SMOOTHING][SMOOTHED];
static bool weights_made;

typedef struct Noise {
    u32 bits;                                   /* 15 that feed on themselves */
    float step, due;
} Noise;
static Noise noises[SYNTH_GROUPS];

static float echo_line[ECHO_ROOM][2];           /* what is to be heard, a ring from echo_at on */
static u32 echo_frames, echo_at;
static float echo_heard[ECHO_TAPPED][2];        /* the line's last eight frames, from echo_newest back */
static unsigned echo_newest;
static float echo_taps[ECHO_TAPPED], echo_volume, echo_feedback;

/* How many frames lie between two steps of an envelope or of the noise, by rate; 0 for never. */
static const u16 rate_frames[32] = {
    0, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80,
    64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1
};

/* A fall takes a 256th of the level at each step of its rate. */
static float fall_at(unsigned rate)
{
    return rate_frames[rate] == 0 ? 0.0f : 1.0f / (256.0f * rate_frames[rate]);
}

SynthEnvelope synth_envelope_of(u8 attack, u8 decay, u8 sustain_level, u8 sustain_rate)
{
    enum { FASTEST_ATTACK = 15 };
    SynthEnvelope envelope;

    envelope.rise = attack == FASTEST_ATTACK ? 0.5f : 1.0f / (64.0f * rate_frames[attack * 2 + 1]);
    envelope.fall = fall_at(decay * 2u + 16);
    envelope.sustain = (float)(sustain_level + 1) / 8.0f;
    envelope.held_fall = fall_at(sustain_rate);
    return envelope;
}

static void make_weights(void)
{
    for (unsigned i = 0; i < SMOOTHING; i++) {
        float on = (float)i / SMOOTHING;
        float sum = 0.0f;

        for (int k = 0; k < SMOOTHED; k++) {
            float distance = on - (float)(k - 1);

            weights[i][k] = expf(-1.26f * distance * distance);
            sum += weights[i][k];
        }
        for (int k = 0; k < SMOOTHED; k++) {
            weights[i][k] /= sum;
        }
    }
    weights_made = true;
}

static u32 next_noise_bits(u32 bits)
{
    return bits >> 1 | ((bits ^ bits >> 1) & 1) << 14;
}

/* Each group's noise starts at another place of the long row that all of them go round, and none at its beginning: the
   first values there only grow smaller, and a short effect would be over before there is much to hear. The original
   had one noise that never stopped, so that an effect came upon it anywhere. */
static void start_noises(void)
{
    enum { APART = 61 };
    u32 bits = 0x4000;

    for (unsigned group = 0; group < SYNTH_GROUPS; group++) {
        for (unsigned i = 0; i < APART; i++) {
            bits = next_noise_bits(bits);
        }
        noises[group] = (Noise){ .bits = bits };
    }
}

void synth_reset(void)
{
    if (!weights_made) {
        make_weights();
    }
    memset(voices, 0, sizeof voices);
    memset(group_sounds, 0, sizeof group_sounds);
    main_volume = 0.0f;
    held = false;
    open = 1.0f;
    start_noises();
    echo_volume = 0.0f;
    echo_feedback = 0.0f;
    memset(echo_taps, 0, sizeof echo_taps);
    memset(echo_line, 0, sizeof echo_line);
    memset(echo_heard, 0, sizeof echo_heard);
    echo_at = 0;
    synth_echo_length(0);
}

/* The voices of a group, from the first to before the last. */
static unsigned first_voice(unsigned group)
{
    return group == 0 ? 0 : SYNTH_SONG_VOICES + (group - 1) * SYNTH_EFFECT_VOICES;
}

static unsigned group_of(unsigned v)
{
    return v < SYNTH_SONG_VOICES ? 0 : 1 + (v - SYNTH_SONG_VOICES) / SYNTH_EFFECT_VOICES;
}

/* The next rate becomes the present one, if there is one. */
static void take_next_rate(SynthVoice *voice)
{
    if (voice->rate_after != 0) {
        voice->rate_after = 0;
        voice->rate = voice->next_rate;
    }
}

void synth_key_on(unsigned v, SynthSample sample)
{
    SynthVoice *voice = &voices[v];

    voice->sample = sample;
    voice->at = sample.length > 1 ? 1 : 0;
    voice->between = 0.0f;
    voice->ahead = 0.0f;
    take_next_rate(voice);
    voice->level = 0.0f;
    voice->stage = sample.values == NULL ? SILENT : RISING;
    group_sounds[group_of(v)] = true;
}

void synth_key_off(unsigned v)
{
    if (voices[v].stage != SILENT) {
        voices[v].stage = LET_GO;
    }
}

void synth_envelope(unsigned v, SynthEnvelope envelope)
{
    voices[v].envelope = envelope;
}

bool synth_sounds(unsigned v)
{
    return voices[v].stage != SILENT;
}

void synth_hold(bool on)
{
    held = on;
}

void synth_shut(void)
{
    open = 0.0f;
}

void synth_rate(unsigned v, float rate, u32 after)
{
    SynthVoice *voice = &voices[v];

    take_next_rate(voice);
    if (after == 0 || voice->stage == SILENT) {
        voice->rate = rate;
    } else {
        voice->next_rate = rate;
        voice->rate_after = after;
    }
}

void synth_volume(unsigned v, float left, float right)
{
    voices[v].volume[0] = left;
    voices[v].volume[1] = right;
}

void synth_route(unsigned v, bool noise, bool echo, bool bent)
{
    voices[v].noise = noise;
    voices[v].echo = echo;
    voices[v].bent = bent;
}

void synth_main_volume(float volume)
{
    main_volume = volume;
}

void synth_noise_rate(unsigned group, u8 rate)
{
    noises[group].step = rate_frames[rate] == 0 ? 0.0f : 1.0f / rate_frames[rate];
}

void synth_echo_length(u32 frames)
{
    echo_frames = frames > ECHO_LONGEST ? ECHO_LONGEST : frames == 0 ? 1 : frames;
}

void synth_echo(float volume, float feedback, const float taps[8])
{
    echo_volume = volume;
    echo_feedback = feedback;
    memcpy(echo_taps, taps, sizeof echo_taps);
}

static float within_one(float value)
{
    return value < -1.0f ? -1.0f : value > 1.0f ? 1.0f : value;
}

/* The next value of the noise, or the same one again until its rate asks for another. */
static float next_noise(Noise *noise)
{
    noise->due += noise->step;
    if (noise->due >= 1.0f) {
        noise->due -= 1.0f;
        noise->bits = next_noise_bits(noise->bits);
    }
    return (float)(noise->bits >= 0x4000 ? (s32)noise->bits - 0x8000 : (s32)noise->bits) / 0x4000;
}

/* What a fall takes off a level in one frame. The quieter a note, the more even its fall, so that it does end. */
static float fallen(float level, float part)
{
    return level - (level + 1.0f / 16.0f) * part;
}

/* One frame of a voice's envelope. */
static void step_envelope(SynthVoice *voice)
{
    if (voice->stage == LET_GO) {
        voice->level -= LET_GO_STEP;
        if (voice->level <= 0.0f) {
            voice->level = 0.0f;
            voice->stage = SILENT;
        }
        return;
    }
    switch (voice->stage) {
    case RISING:
        voice->level += voice->envelope.rise;
        if (voice->level >= 1.0f) {
            voice->level = 1.0f;
            voice->stage = FALLING;
        }
        break;
    case FALLING:
        if (voice->level <= voice->envelope.sustain) {
            voice->stage = SUSTAINED;
        }
        voice->level = fallen(voice->level, voice->stage == FALLING ? voice->envelope.fall : voice->envelope.held_fall);
        break;
    default:
        voice->level = fallen(voice->level, voice->envelope.held_fall);
        break;
    }
    if (voice->level < 0.0f) {
        voice->level = 0.0f;
    }
}

/* Moves a voice on in its sample; one that does not loop falls silent at its end, noise or not. */
static void step_place(SynthVoice *voice, float rate)
{
    const SynthSample *sample = &voice->sample;
    u32 whole;

    voice->between += rate;
    whole = (u32)voice->between;
    voice->between -= (float)whole;
    voice->at += whole;
    if (voice->at < sample->length) {
        return;
    }
    if (sample->loop < sample->length) {
        voice->at = sample->loop + (voice->at - sample->length) % (sample->length - sample->loop);
    } else {
        voice->at = 0;
        voice->stage = SILENT;
    }
}

/* The rate of a voice bent by what the one below gives: as far down as to stand still, and up to twice as fast. The
   bend goes in steps, each rounded down. That is a little flat on the whole, and two voices at the same pitch drift
   apart by it, which is the sound of some effects. */
static float bent_rate(float rate, float below)
{
    const float bend_steps = 1024.0f, rate_steps = 4096.0f;
    float bend = floorf(below * bend_steps) / bend_steps;

    return rate + floorf(rate * bend * rate_steps) / rate_steps;
}

/* How far a voice goes on in this frame. Its sample came in fours, one four a frame at the most, and it could run ahead
   into the next: so a bend may take it past four values in a frame, but not for long. */
static float held_rate(SynthVoice *voice, float rate)
{
    const float four = 4.0f, most = 8.0f - 1.0f / 4096.0f;
    float from = voice->ahead >= four ? voice->ahead - four : voice->ahead;

    voice->ahead = from + rate > most ? most : from + rate;
    return voice->ahead - from;
}

/* One frame of a voice before its volumes. `below` is what the voice below gave in this frame. */
static float step_voice(SynthVoice *voice, float noise, float below)
{
    float value, rate;

    if (voice->rate_after == 1) {
        take_next_rate(voice);
    } else if (voice->rate_after != 0) {
        voice->rate_after--;
    }
    step_envelope(voice);
    if (voice->noise) {
        value = noise;
    } else {
        const s16 *values = voice->sample.values + voice->at;
        const float *weight = weights[(unsigned)(voice->between * SMOOTHING) % SMOOTHING];

        value = (weight[0] * values[-1] + weight[1] * values[0] + weight[2] * values[1] + weight[3] * values[2])
                / 32768.0f;
    }
    value *= voice->level;
    rate = voice->bent ? bent_rate(voice->rate, below) : voice->rate;
    step_place(voice, held_rate(voice, rate));
    return value;
}

/* One frame of the echo on one side: what is heard of it. `in` is what the voices send it. */
static float step_echo(unsigned side, float in)
{
    float *later = &echo_line[(echo_at + echo_frames) % ECHO_ROOM][side];
    float heard = 0.0f;

    echo_heard[echo_newest][side] = echo_line[echo_at][side];
    echo_line[echo_at][side] = 0.0f;
    for (unsigned tap = 0; tap < ECHO_TAPPED; tap++) {
        heard += echo_heard[(echo_newest + 1 + tap) % ECHO_TAPPED][side] * echo_taps[tap];
    }
    heard = within_one(heard);
    *later = within_one(*later + in + heard * echo_feedback);     /* there is something when it was longer before */
    return heard;
}

static bool still_sounds(unsigned group)
{
    for (unsigned v = first_voice(group); v < first_voice(group + 1); v++) {
        if (voices[v].stage != SILENT) {
            return true;
        }
    }
    return false;
}

/* One frame of a group, added to the mix and to what goes into the echo. */
static void step_group(unsigned group, float mix[2], float into_echo[2])
{
    float dry[2] = { 0.0f, 0.0f }, wet[2] = { 0.0f, 0.0f };
    float noise = next_noise(&noises[group]);
    float out = 0.0f;           /* of the voice before in this frame, for the one it bends */

    for (unsigned v = first_voice(group); v < first_voice(group + 1); v++) {
        SynthVoice *voice = &voices[v];

        out = voice->stage == SILENT ? 0.0f : step_voice(voice, noise, out);
        for (unsigned side = 0; side < 2; side++) {
            float part = out * voice->volume[side];

            dry[side] = within_one(dry[side] + part);
            if (voice->echo) {
                wet[side] = within_one(wet[side] + part);
            }
        }
    }
    for (unsigned side = 0; side < 2; side++) {
        mix[side] += dry[side];
        into_echo[side] += wet[side];
    }
}

/* One frame of the fade that holds it or lets it go on. False when all stands still. */
static bool step_hold(void)
{
    if (held) {
        open = open > HOLD_STEP ? open - HOLD_STEP : 0.0f;
        return open > 0.0f;
    }
    open = open < 1.0f ? open + HOLD_STEP : 1.0f;
    return true;
}

void synth_render(float *lr, u32 frames)
{
    u16 sounding[SYNTH_GROUPS]; /* a note only starts between two calls */
    unsigned count = 0;

    for (unsigned group = 0; group < SYNTH_GROUPS; group++) {
        group_sounds[group] = group_sounds[group] && still_sounds(group);
        if (group_sounds[group]) {
            sounding[count] = (u16)group;
            count++;
        }
    }
    for (u32 frame = 0; frame < frames; frame++) {
        float mix[2] = { 0.0f, 0.0f }, into_echo[2] = { 0.0f, 0.0f };

        if (!step_hold()) {
            return;
        }
        for (unsigned i = 0; i < count; i++) {
            step_group(sounding[i], mix, into_echo);
        }
        echo_newest = (echo_newest + 1) % ECHO_TAPPED;
        for (unsigned side = 0; side < 2; side++) {
            float out = mix[side] * main_volume + step_echo(side, into_echo[side]) * echo_volume;

            lr[2 * frame + side] += out * open;
        }
        echo_at = (echo_at + 1) % ECHO_ROOM;
    }
}
