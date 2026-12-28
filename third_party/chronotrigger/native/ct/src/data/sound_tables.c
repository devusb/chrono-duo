/* sound_tables.c: the sections of sound_tables.h. */
#include "data/sound_tables.h"

const SoundEvent *sound_events;
const SoundSong *sound_songs;
u32 sound_song_count;
const SoundEffect (*sound_effects)[SOUND_EFFECTS];
const SoundInstrument *sound_instruments;
const s16 *sound_sample_values;
const u16 *note_pitches;
const u8 *vibrato_ranges;
const s8 (*sound_echo_filters)[ECHO_TAPS];
const SoundRequestData *short_song_requests;

void data_bind_sound(void)
{
    DATA_BIND(sound_events, "sound_events", 0);
    sound_songs = data_section("sound_songs", sizeof *sound_songs, 0, &sound_song_count);
    sound_effects = data_section("sound_effects", sizeof **sound_effects, SOUND_EFFECT_SETS * SOUND_EFFECTS, NULL);
    DATA_BIND(sound_instruments, "sound_instruments", SOUND_INSTRUMENTS);
    DATA_BIND(sound_sample_values, "sound_sample_values", 0);
    DATA_BIND(note_pitches, "note_pitches", SEMITONES);
    DATA_BIND(vibrato_ranges, "vibrato_ranges", SEMITONES);
    DATA_BIND(sound_echo_filters, "sound_echo_filters", ECHO_FILTERS);
    DATA_BIND(short_song_requests, "short_song_requests", SHORT_SONG_REQUESTS);
}
