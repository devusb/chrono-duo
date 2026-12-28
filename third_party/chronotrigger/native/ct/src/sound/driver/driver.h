/*
 * driver.h: the rules of the music and the effects, on the audio thread.
 *
 * A song has eight tracks, each with a voice of its own. An effect has two, with voices of its own as well: no effect
 * takes one from the song or from another effect. The game starts them on two lines, the upper and the lower, that have
 * a volume each.
 *
 * Everything runs in steps of 5.25 ms. Music ticks and effect ticks are counted out of them, each at a tempo of its
 * own.
 */
#ifndef CT_SOUND_DRIVER_H
#define CT_SOUND_DRIVER_H

#include "data/sound_tables.h"
#include "sound/message.h"
#include "sound/synth.h"
#include "system/types.h"

/* ---- levels that fade ---- */

/* A level in 256ths and what a fade adds to it each tick. */
typedef struct Fade { s32 level, step; u8 ticks_left; } Fade;

static inline int fade_value(const Fade *fade) { return fade->level >> 8; }     /* whole, rounded down */

void fade_set(Fade *fade, int value);               /* at once; a fade under way is over */
void fade_start(Fade *fade, int value, u8 ticks);   /* 0 ticks: at once */
void fade_start_from_whole(Fade *fade, int value, u8 ticks);    /* the same, from its whole part */
bool fade_tick(Fade *fade);                         /* one tick, if there is a fade; true when the whole part changed */

/* ---- tracks ---- */

typedef struct Envelope { u8 attack, decay, sustain_level, sustain_rate; } Envelope;    /* as in SoundInstrument */

/* A place the track goes back to. */
typedef struct Loop {
    u32 start;
    u8 passes_left;             /* 0: for ever */
    u8 pass;                    /* the one it is in, from 1 */
} Loop;

/* Which way a vibrato or tremolo swings from the note. */
typedef enum LfoShape { LFO_UP, LFO_DOWN, LFO_BOTH } LfoShape;

typedef struct Lfo {
    u8 depth;                   /* 1 to 64; 0: none */
    u8 shape;                   /* LfoShape */
    u8 delay, delay_left;       /* ticks from a note until it sets in */
    u8 rate, timer;             /* steps from one turn to the next; 0 counts as 256 */
    u8 growth;                  /* turns until it is at its full depth */
    s16 step, step_now;         /* what a step moves it by at full depth, and now; in 256ths */
    s16 level;                  /* in 256ths */
} Lfo;

/* A track's wandering between left and right. */
typedef struct PanLoop {
    bool on;
    u8 rate, timer;             /* ticks from one turn to the next; 0 counts as 256 */
    s16 step, level;            /* in 256ths */
} PanLoop;

/* What a track belongs to; each has a volume the game sets. The bits of message.h are these, in the same order. */
typedef enum Layer { SONG, UPPER_EFFECTS, LOWER_EFFECTS, LAYERS } Layer;

enum { LOOP_SLOTS = 4 };

typedef struct Track {
    u16 voice;                  /* of the synthesizer */
    u8 layer;                   /* Layer */
    bool plays;

    u32 next;                   /* its next event */
    u8 wait;                    /* ticks to that */
    u8 loop;                    /* the loop it is in; the four are used in a ring */
    Loop loops[LOOP_SLOTS];

    u8 octave;                  /* its first semitone */
    s8 transpose, detune;
    u8 instrument;              /* as tracks count them */
    u16 tuning;
    Envelope envelope;

    u8 note;                    /* the semitone that sounds */
    u32 pitch;                  /* its pitch in 256ths, 24 bits */
    s8 slide_way;               /* semitones that the next note slides by; 0: none */
    u16 slide_ticks;            /* the time of the slide */
    s32 slide_step;             /* what it adds to the pitch each tick */

    Fade volume, pan;
    u8 expression;              /* a second volume, of a song's track */
    PanLoop pan_loop;
    Lfo vibrato, tremolo;
    u8 vibrato_reach;           /* semitones it swings by at the most, less one */
    u16 vibrato_range;          /* the same as a part of the note's pitch */
    s16 vibrato_pitch;          /* what the vibrato adds to the pitch */

    bool sounds;                /* it has a note under way that has not been let go */
    bool hold;                  /* the note goes on into the next event */
    bool slur, slurred;         /* notes run into each other; the first of them has been struck */
    bool roll;                  /* notes are struck but not let go */
    bool percussion;            /* its notes are the song's drums */
    bool noise, pitch_mod, echo;

    /* its voice's work until the next step */
    bool key_on, key_off;
    bool volume_changed, pitch_changed;
} Track;

/* ---- the song ---- */

/* All that is kept when a song is put aside. */
typedef struct Song {
    Track tracks[SONG_TRACKS];
    Fade tempo;                 /* what a step adds to the clock */
    u8 clock;                   /* a music tick each time it runs over 255 */
    u8 volume;
    u8 noise_rate;
    u8 mark;                    /* tells the game that the song has come to a place */
    Fade echo_volume, echo_feedback, echo_filter[ECHO_TAPS];    /* 128 is all of the sound */
} Song;
extern Song song;

extern u8 song_now;             /* the song that has a track playing, or SOUND_NO_SONG */
extern u8 song_loaded;          /* the last song started, still so when it has stopped: its samples are there */
extern u8 song_level;           /* how far things have come in the game, 0 to 15, for the song's jumps */

/* ---- the effects ---- */

/* Every effect has a slot on each line, so that none ever waits for one or gives way for want of one. */
typedef struct EffectSlot {
    Track tracks[EFFECT_PARTS]; /* the second can be bent by the first */
    u8 layer;                   /* its line */
    bool active;                /* a track plays, or its end is still to be handed to the voices */
    bool endless;
    u8 noise_rate;
} EffectSlot;
_Static_assert(SYNTH_EFFECTS == (LAYERS - UPPER_EFFECTS) * SOUND_EFFECTS, "a slot for every effect on every line");
extern EffectSlot effect_slots[SYNTH_EFFECTS];
extern u8 effect_noise_rate;    /* the one an effect starts with: the last that any has set */

static inline bool slot_plays(const EffectSlot *slot) { return slot->tracks[0].plays || slot->tracks[1].plays; }

/* ---- what the game sets ---- */

/* A ratio is 0 for the song as it is written; above that twice its 256ths are added, below that its 256ths are taken
   away. */
typedef struct Mix {
    Fade volumes[LAYERS];
    Fade tempo_ratio, pitch_ratio;
    u8 effect_pitch;            /* what is added to the upper effects' pitch, in 128ths of it */
    u8 effect_set, wanted_set;  /* SoundEffectSet: the present one, and the one that comes with the next song */
    u8 muted;                   /* a bit for each silent track of the song */
    u8 echo_length;             /* times 16 ms */
    bool mono, loud;
    bool paused;                /* nothing moves */
    bool fast;                  /* every step is a tick of the music and of the effects */
    bool short_steps;           /* steps are as short as their work lets them be */
} Mix;
extern Mix mix;

/* ---- the routines, by file ---- */

/* main.c */
void DriverStart(void);
extern s16 pulse_wave[];        /* the instrument that moves by itself: its values, with SAMPLE_BEFORE before them */

/* commands.c */
void RunMessage(const SoundMessage *message);
void StopMusic(void);

/* songs.c */
void PlaySong(u8 number, bool second_part, bool keep_before);
void StopSong(void);
void ForgetSongs(void);
void ResetTrack(Track *track, u32 first_event);

/* effects.c */
void StartEffect(u8 number, Layer line, u8 side);
void StopEffects(Layer line);
void ChangeEffects(u8 set);
void ForgetEffects(void);
void EndEffects(void);

/* tracks.c */
void count_work(const Track *track, u32 clocks);         /* what the original took over a part of a step (main.c) */
u32 frames_into_step(const Track *track);               /* when in a step the original came to the track's voice */
void StepTrack(Track *track);
void StopTrack(Track *track);

/* track_jumps.c */
void JumpOnPass(Track *track, const SoundEvent *event);
void StartLoop(Track *track, u8 passes);
void EndLoop(Track *track);
void JumpAtLevel(Track *track, const SoundEvent *event);
SoundEventKind FindNextNote(Track *track);

/* track_notes.c */
const SoundInstrument *instrument_of(u8 number);        /* NULL for one that is not there */
void SetOtherSample(u8 sample);         /* 0: the song's own again */
void SetSlide(Track *track, u8 ticks, s8 semitones);
void SetInstrument(Track *track, u8 instrument);
void WriteInstrument(const Track *track);
void WriteEnvelope(const Track *track);
void ResetEnvelope(Track *track);

/* track_levels.c */
void FadeTrackVolume(Track *track, u8 ticks, u8 value);
void FadeTrackPan(Track *track, u8 ticks, u8 value);
void SetExpression(Track *track, u8 value);

/* track_lfo.c */
void SetVibrato(Track *track, const SoundEvent *event);
void RestartVibrato(Track *track);
void StopVibrato(Track *track);
void SetTremolo(Track *track, const SoundEvent *event);
void RestartTremolo(Track *track);
void StopTremolo(Track *track);
void SetPanLoop(Track *track, u8 ticks, s8 depth);
void StopPanLoop(Track *track);

/* track_switches.c */
void SetNoiseFrequency(const Track *track, u8 rate, bool add);
void PitchModOn(Track *track);
void SlurOn(Track *track);
void EndSlurAndRoll(Track *track);

/* pitch.c */
u16 WorkOutPitch(const Track *track);
void WriteVoicePitch(const Track *track);

/* voices.c */
void StepTrackFades(Track *track);
void UpdateVoice(Track *track);

/* echo_delay.c */
void SetEchoDelay(u8 length);

/* song_fades.c */
void StepSongFades(void);
void SetSongVolume(u8 volume);
void FadeEchoFeedback(u8 ticks, s8 value);
void FadeEchoFilter(u8 ticks, u8 filter);

/* sound_fades.c, with the fades above */
void SetVolumes(unsigned layers, u8 ticks, u8 value);
void SetTempoScale(u8 ticks, s8 ratio);
void SetPitchScale(u8 ticks, s8 ratio);
void SetEffectPitch(u8 ratio);
void StepSoundFades(void);

#endif
