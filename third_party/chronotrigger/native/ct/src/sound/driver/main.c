/*
 * main.c: the driver's start, its steps, and the clocks that make music and
 * effect ticks of them.
 */
#include <string.h>

#include "sound/driver/driver.h"
#include "sound/sound.h"

enum { STEP_FRAMES = 168 };              /* 5.25 ms by the clock the samples were made for, 32 a ms */
enum { FADE_STEPS = 7, EFFECT_TEMPO = 0x81, START_ECHO_LENGTH = 5 };
#define MAIN_VOLUME (64.0f / 128.0f)
#define MAIN_VOLUME_LOUD (127.0f / 128.0f)

/* The pulse wave: silence, then two rounds of its period, the second of which is gone round in. */
enum { PULSE_LEAD = 16, PULSE_PERIOD = 64, PULSE_LENGTH = PULSE_LEAD + 2 * PULSE_PERIOD, PULSE_MOVES = 32 };

Song song;
Mix mix;
s16 pulse_wave[SAMPLE_BEFORE + PULSE_LENGTH + SAMPLE_AFTER];

static bool started;
static u16 last_message;
static u32 frames_left;                 /* to the next step */
static u32 work;                        /* of the present step */
static u32 below_a_frame;               /* what the steps before left below a whole frame */
static u32 late;                        /* so long after a beat of the steps' clock the present step began */
static u8 fade_divider;                 /* steps to the next one of the game's fades */
static u8 effect_clock;                 /* an effect tick each time it runs over */
static u8 pulse_at;                     /* the value of the pulse wave to turn round next */

/*
 * @routine SPC:0200 DriverStart
 * WHAT IT DOES: Starts everything anew: no song playing or kept, all voices silent, all three volumes full.
 */
void DriverStart(void)
{
    const SoundInstrument *pulse = &sound_instruments[FIXED_INSTRUMENTS];

    song = (Song){ 0 };
    for (u8 v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].voice = v;
        song.tracks[v].layer = SONG;
    }
    ForgetSongs();
    ForgetEffects();
    mix = (Mix){ .echo_length = START_ECHO_LENGTH };
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        fade_set(&mix.volumes[layer], SOUND_FULL);
    }
    memcpy(pulse_wave, sound_sample_values + pulse->start - SAMPLE_BEFORE, sizeof pulse_wave);
    pulse_at = 0;
    frames_left = 0;
    work = 0;
    below_a_frame = 0;
    late = 0;
    fade_divider = FADE_STEPS;
    effect_clock = 0;

    synth_reset();
    synth_echo_length(START_ECHO_LENGTH * 512);
    started = true;
}

/* What the game can ask about: how the song stands, and which lines have an effect. */
static void answer_game(void)
{
    SoundAnswer answer = {
        .taken = last_message, .song = song_now, .mark = song.mark, .volume = (u8)fade_value(&mix.volumes[SONG]),
        .fade_left = mix.volumes[SONG].ticks_left
    };

    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        if (song.tracks[v].plays) {
            answer.voices |= (u8)(1u << v);
        }
    }
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        if (slot_plays(&effect_slots[i])) {
            answer.lines |= (u8)(1u << effect_slots[i].layer);
        }
    }
    atomic_store(&sound_answer, answer);
}

/* The echo's volume. The loud mode doubles it. From 64 on that is more than a volume can be, and starts again from the
   other end: such an echo is turned over. */
static s8 echo_level(void)
{
    enum { LOUDEST = 0x7F };
    s8 level = (s8)fade_value(&song.echo_volume);

    if (!mix.loud) {
        return level;
    }
    return level < 0 ? LOUDEST : (s8)(level * 2);
}

/* Hands a track's voice what the last step decided. */
static void play_track(Track *track)
{
    synth_route(track->voice, track->noise, track->echo, track->pitch_mod);
    if (track->key_on) {
        const SoundInstrument *instrument = instrument_of(track->instrument);
        SynthSample sample = { NULL, 0, 0 };

        if (instrument != NULL) {
            const s16 *values = track->instrument == INSTRUMENT_PULSE ? pulse_wave + SAMPLE_BEFORE
                                                                      : sound_sample_values + instrument->start;

            sample = (SynthSample){ values, instrument->length, instrument->loop };
        }
        synth_key_on(track->voice, sample);
    }
    if (track->key_off) {
        synth_key_off(track->voice);
    }
    track->key_on = false;
    track->key_off = false;
}

/*
 * @routine SPC:1A21 UpdateEcho
 * @routine SPC:1A48 UpdateNoise
 * @routine SPC:1AAA UpdatePitchMod
 * WHAT IT DOES: Hands the synthesizer what the last step decided: the echo, what goes through it, the noise, the notes
 * struck and the notes let go.
 * HOW: The song has a noise of its own, and so has each effect.
 */
static void play_step(void)
{
    float taps[ECHO_TAPS];

    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        taps[tap] = (float)(s8)fade_value(&song.echo_filter[tap]) / 128.0f;
    }
    synth_main_volume(mix.loud ? MAIN_VOLUME_LOUD : MAIN_VOLUME);
    synth_echo((float)echo_level() / 128.0f, (float)(s8)fade_value(&song.echo_feedback) / 128.0f, taps);

    synth_noise_rate(0, song.noise_rate);
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        play_track(&song.tracks[v]);
    }
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        EffectSlot *slot = &effect_slots[i];

        if (!slot->active) {
            continue;
        }
        synth_noise_rate(1 + i, slot->noise_rate);
        for (unsigned part = 0; part < EFFECT_PARTS; part++) {
            play_track(&slot->tracks[part]);
        }
        slot->active = slot_plays(slot);
    }
}

/* Adds the song's tempo to its clock; true when a music tick is due. The game can speed it up, to no more than 255, or
   slow it down, to no less than 1. */
static bool music_tick_due(void)
{
    int tempo = (u8)fade_value(&song.tempo);
    int ratio = fade_value(&mix.tempo_ratio);

    if (ratio > 0) {
        tempo += 2 * (tempo * ratio >> 8);
        tempo = tempo > 0xFF ? 0xFF : tempo;
    } else if (ratio < 0) {
        tempo = tempo * (256 + ratio) >> 8;
        tempo = tempo == 0 ? 1 : tempo;
    }
    tempo += song.clock;
    song.clock = (u8)tempo;
    return tempo > 0xFF;
}

/*
 * What the song's work in a step took the sound processor is counted here, in its clocks, 32 to a frame. The songs'
 * pace hangs on it. A step waits for the next beat of a clock, 5.25 ms apart. After a long step the next begins at
 * once, and catches up; but where two beats and more had gone by they counted for one, and so the songs with the most
 * going on are played a little slower than they are written, and one with everything moving at once clearly
 * so for some seconds. The staff roll's fast way leaves that clock at its shortest when a song begins, so
 * that a step is just as long as its work, and the music more than twice as fast as it is written, a little slower
 * where more of it goes on.
 * The effects are left out of that, so that they never hold the song up.
 */
enum {
    CLOCKS_OF_FRAME = 32,
    CLOCKS_OF_STEP = 1000,      /* what every step has: the registers, the answer, the clocks, the pulse wave */
    /* a music tick, and in it each track; its events are counted where they are read (tracks.c) */
    CLOCKS_OF_TICK = 80, CLOCKS_OF_TRACK = 172,
    CLOCKS_OF_FADE = 55, CLOCKS_OF_SLIDE = 65, CLOCKS_OF_PAN_LOOP = 80,
    /* each voice in each step: more when any voice has something new, and most for what it has itself */
    CLOCKS_OF_VOICE = 90, CLOCKS_OF_NEWS = 40, CLOCKS_OF_VOLUME = 240, CLOCKS_OF_PITCH = 148,
    CLOCKS_OF_TREMOLO = 91, CLOCKS_OF_TREMOLO_VOLUME = 22, CLOCKS_OF_VIBRATO = 87, CLOCKS_OF_VIBRATO_PITCH = 97,
    CLOCKS_OF_TURN = 135        /* where a swing of either ends: with the fastest, in each step */
};
static bool news;               /* a voice so far has another volume or pitch in this step */

void count_work(const Track *track, u32 clocks)
{
    if (track->layer == SONG) {
        work += clocks;
    }
}

/* For an effect it is only how far its lower voice was behind the upper one. */
u32 frames_into_step(const Track *track)
{
    enum { ONE_VOICE = CLOCKS_OF_VOICE + CLOCKS_OF_NEWS + CLOCKS_OF_VOLUME + CLOCKS_OF_PITCH };

    if (track->layer == SONG) {
        return work / CLOCKS_OF_FRAME;
    }
    return (track->voice - SYNTH_SONG_VOICES) % SYNTH_EFFECT_VOICES == 0 ? ONE_VOICE / CLOCKS_OF_FRAME : 0;
}

/* One tick of one track: its next event when the wait is over. Two ticks before that the note is let go, unless it is
   held. */
static void tick_track(Track *track)
{
    enum { LAST_WAIT = 2 };

    if (!track->plays) {
        return;
    }
    count_work(track, CLOCKS_OF_TRACK);
    track->wait--;
    if (track->wait == 0) {
        StepTrack(track);
        if (!track->plays) {
            return;
        }
    } else if (track->wait == LAST_WAIT && !track->hold) {
        track->sounds = false;
        track->key_off = true;
    }
    count_work(track, (track->volume.ticks_left != 0 ? CLOCKS_OF_FADE : 0)
                      + (track->pan.ticks_left != 0 ? CLOCKS_OF_FADE : 0)
                      + (track->slide_step != 0 ? CLOCKS_OF_SLIDE : 0) + (track->pan_loop.on ? CLOCKS_OF_PAN_LOOP : 0));
    StepTrackFades(track);
}

/*
 * @routine SPC:0377 TickTracks
 * WHAT IT DOES: Makes music and effect ticks out of the steps: the song runs at its own tempo, the effects at a fixed
 * one, about every second step. Fast forward makes every step a tick of both.
 */
static void TickTracks(void)
{
    if (mix.fast || music_tick_due()) {
        work += CLOCKS_OF_TICK;
        for (unsigned v = 0; v < SONG_TRACKS; v++) {
            tick_track(&song.tracks[v]);
        }
        StepSongFades();
    }
    if (!mix.fast) {
        unsigned clock = effect_clock + EFFECT_TEMPO;

        effect_clock = (u8)clock;
        if (clock <= 0xFF) {
            return;
        }
    }
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        for (unsigned part = 0; effect_slots[i].active && part < EFFECT_PARTS; part++) {
            tick_track(&effect_slots[i].tracks[part]);
        }
    }
}

/* What it took to work out a voice of the song, and to send what is new of it. */
static void count_voice(const Track *track)
{
    bool swings = track->vibrato.depth != 0 && track->vibrato.delay_left == 0;
    bool trembles = track->tremolo.depth != 0 && track->tremolo.delay_left == 0;

    news = news || track->volume_changed || track->pitch_changed;
    count_work(track, CLOCKS_OF_VOICE + (news ? CLOCKS_OF_NEWS : 0) + (track->volume_changed ? CLOCKS_OF_VOLUME : 0)
                      + (track->pitch_changed ? CLOCKS_OF_PITCH : 0) + (trembles ? CLOCKS_OF_TREMOLO : 0)
                      + (trembles && track->volume_changed ? CLOCKS_OF_TREMOLO_VOLUME : 0)
                      + (trembles && track->tremolo.timer == track->tremolo.rate ? CLOCKS_OF_TURN : 0)
                      + (swings ? CLOCKS_OF_VIBRATO : 0)
                      + (swings && track->pitch_changed ? CLOCKS_OF_VIBRATO_PITCH : 0)
                      + (swings && track->vibrato.timer == track->vibrato.rate ? CLOCKS_OF_TURN : 0));
}

/* What a track's voice sounds like from now on. Changes on one that has no note are forgotten. */
static void update_track(Track *track)
{
    if (track->plays && track->sounds) {
        UpdateVoice(track);
        count_voice(track);
    }
    track->volume_changed = false;
    track->pitch_changed = false;
}

/* Turns one value of the pulse wave from high to low or back, in both rounds and where the second runs into the next.
   */
static void turn_pulse(unsigned at)
{
    const unsigned places[] = { PULSE_LEAD + at, PULSE_LEAD + PULSE_PERIOD + at, PULSE_LENGTH + at };
    s16 high = pulse_wave[SAMPLE_BEFORE + PULSE_LENGTH - 1];

    for (unsigned i = 0; i < 3; i++) {
        if (places[i] < PULSE_LENGTH + SAMPLE_AFTER) {
            s16 *value = &pulse_wave[SAMPLE_BEFORE + places[i]];

            *value = (s16)(high - *value);
        }
    }
}

/*
 * @routine SPC:0B5C StepPulseWave
 * WHAT IT DOES: Changes the driver's own pulse wave a little every step, so that its instrument has a tone that moves
 * by itself.
 * HOW: Each step turns one of the first half of its values from high to low, one after the other, and the next time
 * through back to high, so that the pulse grows narrower and wider. The last is done together with the first of the
 * next round, which therefore starts at the second.
 */
static void StepPulseWave(void)
{
    if (pulse_at == PULSE_MOVES - 1) {
        turn_pulse(0);
    }
    turn_pulse(pulse_at);
    pulse_at++;
    if (pulse_at == PULSE_MOVES) {
        pulse_at = 1;
    }
}

/*
 * @routine SPC:0299 MainLoop
 * WHAT IT DOES: One step: hands the synthesizer what the step before decided, tells the game how the song stands, moves
 * the tracks on and works out what the voices should sound like next.
 * HOW: The game's fades go on every seventh step.
 */
static void MainLoop(void)
{
    play_step();
    answer_game();
    work += CLOCKS_OF_STEP;
    fade_divider--;
    if (fade_divider == 0) {
        fade_divider = FADE_STEPS;
        StepSoundFades();
    }
    TickTracks();
    news = false;
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        news = news || song.tracks[v].volume_changed || song.tracks[v].pitch_changed;
    }
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        update_track(&song.tracks[v]);
    }
    for (unsigned i = 0; i < SYNTH_EFFECTS; i++) {
        for (unsigned part = 0; effect_slots[i].active && part < EFFECT_PARTS; part++) {
            update_track(&effect_slots[i].tracks[part]);
        }
    }
    StepPulseWave();
}

/* How long the step lasts that has just been worked out: to the next beat, or as long as its work if that is longer. */
static u32 step_frames(void)
{
    enum { CLOCKS_OF_BEAT = STEP_FRAMES * CLOCKS_OF_FRAME };
    u32 clocks = work, frames;

    if (!mix.short_steps) {
        u32 end = late + work;

        clocks = end < CLOCKS_OF_BEAT ? CLOCKS_OF_BEAT - late : work;
        late = end < CLOCKS_OF_BEAT ? 0 : end % CLOCKS_OF_BEAT;
    }
    clocks += below_a_frame;
    frames = clocks / CLOCKS_OF_FRAME;
    below_a_frame = clocks % CLOCKS_OF_FRAME;
    work = 0;
    return frames;
}

/*
 * @routine SPC:0B96 PollCommand
 * WHAT IT DOES: Carries out what the game has asked for since the last time, in order.
 */
void sound_tick(void)
{
    SoundMessage message;

    while (nshvc_music_receive(&message, sizeof message) != 0) {
        RunMessage(&message);
        last_message = message.number;
    }
    if (started) {
        answer_game();
    }
}

void sound_mix(float *lr, u32 frames)
{
    if (!started) {
        return;
    }
    if (mix.paused) {                   /* what was decided before is still done; no step begins */
        play_step();
        synth_render(lr, frames);
        return;
    }
    while (frames != 0) {
        u32 part;

        if (frames_left == 0) {
            MainLoop();
            frames_left = step_frames();
        }
        part = frames < frames_left ? frames : frames_left;
        synth_render(lr, part);
        lr += 2 * part;
        frames -= part;
        frames_left -= part;
    }
}
