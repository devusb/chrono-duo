/*
 * songs.c: starting a song, and keeping one aside to go back to.
 */
#include "sound/driver/driver.h"

u8 song_now;
u8 song_loaded;
u8 song_level;

static u8 song_number;                  /* the last one started, unless it was stopped: the one that can be kept */
static Song saved_song;
static u8 saved_number;                 /* or SOUND_NO_SONG */

void ForgetSongs(void)
{
    song_now = SOUND_NO_SONG;
    song_number = SOUND_NO_SONG;
    saved_number = SOUND_NO_SONG;
}

/* The song's voices are let go. The one kept aside stays kept, and so does what can be kept. */
void StopSong(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        track->plays = false;
        track->key_off = true;
        track->key_on = false;
        track->echo = false;
        track->noise = false;
        track->pitch_mod = false;
    }
    song_now = SOUND_NO_SONG;
}

/*
 * @routine SPC:13A9 SaveSong
 * WHAT IT DOES: Keeps the song now playing aside, so that the one about to start, a battle's, can give way to it again.
 * Any song kept before is lost.
 */
static void SaveSong(void)
{
    saved_number = song_number;
    saved_song = song;
}

/*
 * @routine SPC:13E5 RestoreSong
 * WHAT IT DOES: Brings back the song that was kept, and fades it in from a sixteenth of the full volume.
 */
static void RestoreSong(void)
{
    enum { FADE_FROM = 0x10, FADE_STEPS = 16 };

    saved_number = SOUND_NO_SONG;
    song = saved_song;
    fade_set(&mix.volumes[SONG], FADE_FROM);
    fade_start(&mix.volumes[SONG], SOUND_FULL, FADE_STEPS);
}

static bool song_plays(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        if (song.tracks[v].plays) {
            return true;
        }
    }
    return false;
}

/* A song goes on where it was kept. It was kept in the middle of a tick, so every wait is one longer. The notes that
   sounded are struck again; their volumes come up with the first step of the fade. */
static void resume_song(void)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        track->wait++;
        WriteInstrument(track);
        synth_volume(track->voice, 0.0f, 0.0f);
        WriteVoicePitch(track);
        track->key_on = track->sounds;
        track->key_off = false;
        track->volume_changed = track->plays;
    }
}

/*
 * @routine SPC:0CF6 ResetTrack
 * WHAT IT DOES: Makes a track ready for new events: no loops, slides, vibrato, tremolo or wandering, no detune or
 * transposition. The next tick reads its first event.
 * HOW: An end of a loop without a start is passed over: there is a loop on its last pass in every place for one.
 * Volume, side, octave and instrument stay what they were.
 */
void ResetTrack(Track *track, u32 first_event)
{
    enum { RANGE_BEFORE_A_NOTE = 0x1000 };

    track->next = first_event;
    track->wait = 1;
    track->loop = LOOP_SLOTS - 1;
    for (unsigned i = 0; i < LOOP_SLOTS; i++) {
        track->loops[i] = (Loop){ .start = first_event, .passes_left = 1, .pass = 1 };
    }
    track->slide_way = 0;
    track->slide_step = 0;
    track->vibrato.depth = 0;
    track->tremolo.depth = 0;
    StopPanLoop(track);
    track->detune = 0;
    track->transpose = 0;
    track->vibrato_range = RANGE_BEFORE_A_NOTE;
}

/* A song from its beginning. What it does not set itself is as the song before left it: the volumes and sides of its
   tracks, the echo, and the fades of these. */
static void begin_song(u8 number, bool second_part)
{
    enum { START_TEMPO = 1, CLOCK_ABOUT_TO_TICK = 0xFF, BELOW_WHOLE = 0xFF };
    const u32 *first_events = sound_songs[number].tracks[second_part ? 1 : 0];

    song.tempo.level = START_TEMPO * 256 | (song.tempo.level & BELOW_WHOLE);
    song.clock = CLOCK_ABOUT_TO_TICK;
    song.mark = 0;
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        track->plays = first_events[v] != NO_TRACK;
        track->sounds = false;
        track->hold = false;
        track->slur = false;
        track->roll = false;
        track->percussion = false;
        track->noise = false;
        track->pitch_mod = false;
        track->echo = false;
        track->volume_changed = false;
        if (track->plays) {
            ResetTrack(track, first_events[v]);
            track->expression = SOUND_FULL;
        }
    }
}

/*
 * @routine SPC:0BE6 StartSong
 * WHAT IT DOES: Silences everything and starts a song, or goes on with the one kept aside when that is the one asked
 * for.
 * HOW: Effects and fast forward are over, and the set of effects is the one the game wanted last. A kept song that had
 * no track left starts anew. The volume the game has set stays, and so does a pause.
 */
static void StartSong(u8 number, bool second_part)
{
    const SoundSong *data = &sound_songs[number];
    bool resumed = false;

    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        Track *track = &song.tracks[v];

        synth_key_off(track->voice);
        track->key_on = false;
        track->key_off = false;
        track->pitch_changed = false;
    }
    EndEffects();
    mix.effect_set = mix.wanted_set;
    mix.fast = false;
    song_level = 0;
    song_number = number;
    song_loaded = number;
    SetOtherSample(0);
    song.volume = data->volume;
    SetEchoDelay(data->echo_length);

    if (saved_number == number) {
        RestoreSong();
        resumed = song_plays();
    }
    if (resumed) {
        resume_song();
    } else {
        begin_song(number, second_part);
    }
}

/*
 * @routine SPC:0D29 AnswerSong
 * @routine SPC:0BDB PlaySong
 * @routine SPC:0BE3 PlaySongPart2
 * @routine SPC:0BD8 SaveAndPlaySong
 * @routine SPC:0BE0 SaveAndPlaySongPart2
 * WHAT IT DOES: Starts a song from its first or its second set of tracks, and before that keeps the one now playing
 * aside if asked to. When it is playing already it goes on where it is, and nothing else happens.
 */
void PlaySong(u8 number, bool second_part, bool keep_before)
{
    if (number == song_now) {
        return;
    }
    song_now = number;
    if (keep_before) {
        SaveSong();
    }
    StartSong(number, second_part);
}
