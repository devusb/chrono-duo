/*
 * sound.h: what the game asks of the sound program, and what it hears back.
 *
 * The sound program itself is the music code on the audio thread (sound/driver/) with the synthesizer it plays
 * (sound/synth.h). A request is a message to it: it never waits, and there is nothing to be waited for after it. What
 * the game asks of the song's state is right at once after a request, before the sound has got to it.
 */
#ifndef CT_SOUND_H
#define CT_SOUND_H

#include "system/types.h"

/*
 * The commands, by the numbers that the game's scripts and tables hold; any other does nothing. Behind each is what its
 * values are, in their order; one that is not named means nothing and is 0. Times are in steps of 36.75 ms, 0 at once.
 */
typedef enum SoundCommand {
    /* A song plays from its beginning, unless it is the one that is playing: then that goes on. Its volume and echo
       are its own, by a table. It ends all effects that sound. */
    SOUND_SONG = 0x10,                  /* song */
    SOUND_SONG_SECOND_PART = 0x11,      /* song: by its second set of tracks, for a few another way in */
    /* The same, but the song that plays now is kept as it stands. When it is asked for again, by any of the four, it
       goes on from there, and rises to full volume. One song at a time is kept, until it is taken up again or the
       music is stopped. */
    SOUND_SONG_KEEP = 0x14,             /* song */
    SOUND_SONG_SECOND_PART_KEEP = 0x15, /* song */

    /* Two lines of effects, each with a volume of its own. An effect started again begins anew; one that goes on for
       ever ends with the next one on its line, or with SOUND_NO_EFFECT there, which ends all of that line. */
    SOUND_EFFECT = 0x18,                /* effect, side: 0 left, SOUND_MIDDLE, 0xFF right */
    SOUND_EFFECT_LOWER = 0x19,          /* the same on the lower line */

    SOUND_SONG_SHORT = 0x30,            /* to 0x3F: short for songs 0 to 15 */
    SOUND_EFFECT_SET = 0x70,            /* which set of effects the numbers mean from now on: SoundEffectSet */
    SOUND_OTHER_SAMPLE = 0x71,          /* sample, from 1: it takes the place of the song's first one */

    SOUND_VOLUME = 0x80,                /* time, volume: of the song and of both lines of effects */
    SOUND_SONG_VOLUME = 0x81,           /* time, volume: at the end of a fade to 0 the song stops */
    SOUND_EFFECT_VOLUME = 0x82,         /* time, volume: at the end of a fade to 0 that line's effects stop */
    SOUND_EFFECT_LOWER_VOLUME = 0x83,   /* the same for the lower line */
    SOUND_TEMPO_AND_PITCH = 0x85,       /* time, ratio: both together, as a record that turns faster or slower */
    SOUND_TEMPO = 0x86,                 /* time, ratio: 0 as written, to 0x7F faster, 0xFF down to 0x80 (half) slower */
    SOUND_PITCH = 0x87,                 /* time, ratio: the same for the song's pitch */
    SOUND_SONG_LEVEL = 0x88,            /* 0 to 15: how far things have come, for the songs that follow it */
    SOUND_EFFECT_PITCH = 0x89,          /* of SOUND_EFFECT's line: 0 as written, 0x80 twice as high */
    SOUND_LOUD = 0x8E,                  /* not 0: all about twice as loud */

    SOUND_STOP_ALL = 0xF0,
    SOUND_STOP_SONG = 0xF1,
    SOUND_STOP_EFFECTS = 0xF2,          /* 0: SOUND_EFFECT's line, 1: the lower one */
    SOUND_MONO = 0xF3,                  /* 0 stereo, else mono */
    SOUND_MUTE_ONLY = 0xF4,             /* a bit for each of the song's tracks: these are silent, and no others */
    SOUND_PAUSE = 0xF5,                 /* not 0: everything is held where it is; 0: it goes on */
    SOUND_FAST = 0xF6,                  /* not 0: everything as fast as it will go, as the fast staff roll has it */
    SOUND_UNMUTE = 0xF8,                /* a bit for each track: these are heard again */
    SOUND_MUTE = 0xF9,                  /* a bit for each track: these are silent too */
    SOUND_ECHO_LENGTH = 0xFC            /* 0 to 15 times 16 ms */
} SoundCommand;

enum {
    SOUND_NO_SONG = 0xFF, SOUND_NO_EFFECT = 0xFF,
    SOUND_MIDDLE = 0x80,
    SOUND_FULL = 0xFF                   /* a volume */
};

/* The game has two sets of effects under the same numbers. */
typedef enum SoundEffectSet { SOUND_SET_OF_PLACES, SOUND_SET_OF_BATTLES } SoundEffectSet;

/* A request as the game's scripts and tables hold it. */
typedef struct SoundRequestData { u8 command, values[3]; } SoundRequestData;

/* At power on: the sound program's start, silent. */
void SoundStart(void);
/* Carries out one request (SoundDoorRequest and the four bytes the original put down for it). */
void SoundRequest(u8 command, u8 value_1, u8 value_2, u8 value_3);
/* The same for where the original spoke to the sound program itself, past its own sound routines (SceneSoundDirect and
   its like). It takes no song, no set of effects and no sample: those do nothing here. */
void SoundSendDirect(u8 command, u8 value_1, u8 value_2, u8 value_3);
/* The set of effects that comes with the next song that starts (song_change_mark). SOUND_EFFECT_SET changes it at
   once. */
void SoundWantEffectSet(SoundEffectSet set);

/* ---- what the game hears back ---- */

u8 SoundFadeLeft(void);                 /* steps left of a fade of the song's volume, 0 when there is none (APUIO1) */
u8 SoundSongMark(void);                 /* the last mark the song has passed, 0 to 15 (APUIO2, its low half) */
bool SoundSongPlays(void);              /* a song has a track that still plays (APUIO3, its low half not 0) */
u8 SoundSongVoices(void);               /* a bit for each track of the song that still plays */
u8 SoundEffectLines(void);              /* bit 0: an effect sounds on SOUND_EFFECT's line, bit 1: on the lower one
                                           (APUIO3, its high half) */

/* ---- for the shell ---- */

void SoundPlayAnew(void);               /* the song last asked for begins anew, with nothing else heard and no pause */

/* The music code, for system/main.c. The rules run a step every 5.25 ms, 190.5 times a second. sound_mix counts the
   steps in the frames it makes, so that they are exact; sound_tick only takes the game's requests, about as often. The
   queue has room for 4096 of them from one sound_tick to the next, where the game sends a few in a frame, and it is
   emptied also when there is nothing to hear it with. So none is lost. */
enum { SOUND_TICK_HZ = 190, SOUND_QUEUE_BYTES = 65536 };
void sound_tick(void);
void sound_mix(float *lr, u32 frames);  /* the rules and the synthesizer they play, added into the engine's stream */

#endif
