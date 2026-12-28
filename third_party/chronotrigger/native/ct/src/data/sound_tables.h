/*
 * sound_tables.h: the songs, the effects and the instruments they play, made
 * by tools/convert/sound.py.
 */
#ifndef CT_SOUND_TABLES_H
#define CT_SOUND_TABLES_H

#include "data/data.h"
#include "sound/sound.h"

/* ---- tracks: what each voice plays, one event after the other ---- */

/* The kinds, in the order of KINDS in sound.py. The first four are what a note can run into. */
typedef enum SoundEventKind {
    EVENT_NOTE,                 /* value: semitone 0 to 11 of the track's octave, or a drum; ticks: how long */
    EVENT_TIE,                  /* ticks: the note goes on so much longer */
    EVENT_REST,                 /* ticks */
    EVENT_END,                  /* of the track */
    EVENT_VOLUME,               /* value: 0 to 127 */
    EVENT_VOLUME_FADE,          /* ticks, value */
    EVENT_PAN,                  /* value: 0 left, 128 middle, 254 right */
    EVENT_PAN_FADE,             /* ticks, value */
    EVENT_SLIDE,                /* the next note slides: ticks less one, value: semitones, signed */
    EVENT_VIBRATO,              /* ticks: before it sets in, for an effect how far it reaches; rate, value, shape:
                                   struct Lfo's */
    EVENT_VIBRATO_OFF,
    EVENT_TREMOLO,              /* ticks: before it sets in; rate, value, shape */
    EVENT_TREMOLO_OFF,
    EVENT_PAN_LOOP,             /* ticks: a swing, less one; value: how far, signed */
    EVENT_PAN_LOOP_OFF,
    EVENT_NOISE_RATE,           /* value: 0 to 31 */
    EVENT_NOISE_RATE_STEP,      /* value: so much is added, and after 31 comes 0 */
    EVENT_NOISE,                /* value: 1 on, 0 off */
    EVENT_PITCH_MOD,            /* value: 1 on, 0 off */
    EVENT_ECHO,                 /* value: 1 on, 0 off */
    EVENT_OCTAVE,               /* value: its first semitone */
    EVENT_OCTAVE_STEP,          /* value: semitones, signed */
    EVENT_TRANSPOSE,            /* value: semitones, signed */
    EVENT_TRANSPOSE_STEP,       /* value: semitones, signed */
    EVENT_DETUNE,               /* value: signed */
    EVENT_INSTRUMENT,           /* value: an instrument as tracks count them, below */
    EVENT_ATTACK,               /* value: 0 to 15 */
    EVENT_DECAY,                /* value: 0 to 7 */
    EVENT_SUSTAIN_LEVEL,        /* value: 0 to 7 */
    EVENT_SUSTAIN_RATE,         /* value: 0 to 31 */
    EVENT_ENVELOPE_RESET,       /* the instrument's own again */
    EVENT_LOOP_START,           /* value: how many times it is played, 0 for ever */
    EVENT_LOOP_END,
    EVENT_SLUR_ON,
    EVENT_SLUR_OFF,
    EVENT_ROLL_ON,
    EVENT_ROLL_OFF,
    EVENT_LENGTH,               /* ticks: of the next note, tie or rest, whatever that says itself */
    EVENT_EFFECT_TRACK,         /* target: goes on with an effect's track */
    EVENT_TEMPO,                /* value */
    EVENT_TEMPO_FADE,           /* ticks, value */
    EVENT_ECHO_VOLUME,          /* value: signed */
    EVENT_ECHO_VOLUME_FADE,     /* ticks, value: signed */
    EVENT_SONG_VOLUME,          /* value */
    EVENT_JUMP_ON_PASS,         /* value: the loop's pass; target */
    EVENT_JUMP,                 /* target */
    EVENT_ECHO_FEEDBACK,        /* ticks, value: signed */
    EVENT_ECHO_FILTER,          /* ticks, value: in sound_echo_filters */
    EVENT_MARK,                 /* value: 0 to 15 */
    EVENT_JUMP_AT_LEVEL,        /* value: the song's level that takes it; target */
    EVENT_PERCUSSION,           /* value: 1 the notes are drums, 0 they are notes */
    EVENT_EXPRESSION            /* value: 0 to 254 */
} SoundEventKind;

typedef struct SoundEvent {
    u32 target;                 /* another event, by its number */
    u8 kind;
    u8 value, ticks, rate, shape;
} SoundEvent;
_Static_assert(sizeof(SoundEvent) == 12, "SoundEvent");
extern const SoundEvent *sound_events;  /* of all songs and effects; the first is an end */

enum { FIRST_EVENT_IS_AN_END = 0 };
#define NO_TRACK 0xFFFFFFFFu            /* in place of a track's first event */

/* One of the twelve drums a song's percussion tracks play. */
typedef struct SoundDrum {
    u8 instrument, note;
    u8 pan;
    u8 placed;                  /* not 0: it moves the track to its pan */
} SoundDrum;

/* A song has two sets of tracks, the second another way into the same music; for most songs they are the same. */
enum { SONG_TRACKS = 8, SONG_PARTS = 2, SONG_SAMPLES = 16, SONG_DRUMS = 12 };
typedef struct SoundSong {
    u32 tracks[SONG_PARTS][SONG_TRACKS];    /* first events */
    u8 samples[SONG_SAMPLES];               /* its own instruments, from 1; 0 for none */
    SoundDrum drums[SONG_DRUMS];
    u8 volume;
    u8 echo_length;                         /* times 16 ms */
} SoundSong;
_Static_assert(sizeof(SoundSong) == 132, "SoundSong");
extern const SoundSong *sound_songs;
extern u32 sound_song_count;

enum { SOUND_EFFECT_SETS = 2, SOUND_EFFECTS = 256, EFFECT_PARTS = 2 };
typedef struct SoundEffect {
    u32 tracks[EFFECT_PARTS];
    u8 endless;                 /* it plays until something else ends it */
} SoundEffect;
_Static_assert(sizeof(SoundEffect) == 12, "SoundEffect");
extern const SoundEffect (*sound_effects)[SOUND_EFFECTS];       /* by the set */

/* ---- instruments ---- */

/* As tracks count them: those that are always there, the pulse wave that moves by itself, and the song's own. */
enum { FIXED_INSTRUMENTS = 9, INSTRUMENT_PULSE = 16, INSTRUMENT_OF_SONG = 32 };
/* In sound_instruments the pulse wave stands behind the fixed ones and the songs' samples follow, in their own order.
   */
enum { SOUND_SAMPLES = 62, SOUND_INSTRUMENTS = FIXED_INSTRUMENTS + 1 + SOUND_SAMPLES };

typedef struct SoundInstrument {
    u32 start, length, loop;    /* its sound in sound_sample_values; its end goes back to loop, `length` for none */
    u16 tuning;                 /* what a note's pitch is multiplied by, in 65536ths; below a half one is added */
    u8 attack, decay, sustain_level, sustain_rate;      /* its envelope: 0 to 15, 0 to 7, 0 to 7, 0 to 31 */
} SoundInstrument;
_Static_assert(sizeof(SoundInstrument) == 20, "SoundInstrument");
extern const SoundInstrument *sound_instruments;

/* 16-bit sound. Each instrument has one more value before its start and three after its end, for the smoothing. */
enum { SAMPLE_BEFORE = 1, SAMPLE_AFTER = 3 };
extern const s16 *sound_sample_values;

enum { SEMITONES = 12 };
extern const u16 *note_pitches;         /* of the semitones of octave 4; 4096 plays a sample at the engine's rate */
extern const u8 *vibrato_ranges;        /* how far a vibrato of so many semitones, less one, moves a pitch, in 256ths
                                           of it; 0: all of it */

enum { ECHO_FILTERS = 4, ECHO_TAPS = 8 };
extern const s8 (*sound_echo_filters)[ECHO_TAPS];   /* the oldest sound first, 128 for all of it */

/* ---- the game's requests ---- */

enum { SHORT_SONG_REQUESTS = 16 };
extern const SoundRequestData *short_song_requests; /* what the commands from SOUND_SONG_SHORT on stand for */

#endif
