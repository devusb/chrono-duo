/*
 * message.h: what passes between the game's side of the sound and the music
 * code: requests as messages one way, and one small answer the other.
 */
#ifndef CT_SOUND_MESSAGE_H
#define CT_SOUND_MESSAGE_H

#include <stdatomic.h>

#include "sound/sound.h"
#include "system/types.h"

/* What has a volume of its own: the song, and the two lines of effects. A bit for each. */
enum {
    LAYER_SONG = 1, LAYER_EFFECTS = 2, LAYER_LOWER_EFFECTS = 4,
    ALL_LAYERS = LAYER_SONG | LAYER_EFFECTS | LAYER_LOWER_EFFECTS
};

typedef enum SoundMessageKind {
    MESSAGE_START,              /* everything anew and silent */
    MESSAGE_SONG,               /* sound: the song; second_part, keep_before */
    MESSAGE_EFFECT,             /* sound: the effect; layers: its line; value: its side */
    MESSAGE_EFFECT_SET,         /* sound: SoundEffectSet; on: at once, else with the next song */
    MESSAGE_OTHER_SAMPLE,       /* sound: the sample, from 1, that takes the place of the song's first */
    MESSAGE_VOLUME,             /* layers; ticks, value */
    MESSAGE_RATIO,              /* tempo, pitch: which of them; ticks, value: struct Mix's ratios */
    MESSAGE_LEVEL,              /* value: how far things have come, 0 to 15 */
    MESSAGE_EFFECT_PITCH,       /* value: of the upper line */
    MESSAGE_LOUD,               /* on: about twice as loud */
    MESSAGE_STOP,               /* layers */
    MESSAGE_MONO,               /* on: mono, else stereo */
    MESSAGE_MUTE_ONLY,          /* value: a bit for each of the song's tracks: these are silent and no others */
    MESSAGE_MUTE,               /* value: these too */
    MESSAGE_UNMUTE,             /* value: these no longer */
    MESSAGE_PAUSE,              /* on, or go on */
    MESSAGE_FAST,               /* on: as fast as it will go */
    MESSAGE_ECHO_LENGTH,        /* value: times 16 ms */
    MESSAGE_TAKE_UP             /* it goes on from another state of its own (sound/sound_state.h) */
} SoundMessageKind;

typedef struct SoundMessage {
    u16 number;                 /* counts the messages, so that the answer can say which it has seen */
    u8 kind;
    u8 layers;
    u8 sound;
    u8 ticks;                   /* a change's time, in steps of 36.75 ms; 0 at once */
    u8 value;
    bool on;
    bool second_part;           /* the song's second set of tracks */
    bool keep_before;           /* keep the song now playing, to go on with later */
    bool tempo, pitch;
} SoundMessage;

/* What the music code tells the game, brought up to date every step. */
typedef struct SoundAnswer {
    u16 taken;                  /* the last message it has carried out */
    u8 song;                    /* the song that plays, or SOUND_NO_SONG */
    u8 voices;                  /* a bit for each track the song still plays */
    u8 mark;                    /* the last mark the song has passed */
    u8 volume;                  /* the song's, as the game has set it */
    u8 fade_left;               /* steps left of a fade of that */
    u8 lines;                   /* LAYER_EFFECTS, LAYER_LOWER_EFFECTS: an effect sounds there */
} SoundAnswer;
_Static_assert(sizeof(SoundAnswer) == 8, "read and written whole");
extern _Atomic SoundAnswer sound_answer;

/* ---- the game's side ---- */

/* What the game knows of the sound without asking: the answer to be expected, and what is needed to work out the next.
   */
typedef struct SoundOutlook {
    SoundAnswer answer;         /* once the last message is carried out */
    u8 loaded;                  /* the last song that has begun, unless it was stopped, or SOUND_NO_SONG */
    u8 kept;                    /* the song kept aside, or SOUND_NO_SONG, and how it stood */
    u8 kept_mark, kept_voices;
    u8 set;                     /* the effects that can be asked for: SoundEffectSet */
    u8 wanted_set;              /* those from the next song on */
    u8 unused[2];
} SoundOutlook;
_Static_assert(sizeof(SoundOutlook) == 16, "a whole number of 8 bytes, for the quick save");

void SoundSend(SoundMessage message);   /* gives it its number and sends it */
u16 SoundMessagesSent(void);            /* the number of the last one */
SoundOutlook SoundOutlookNow(void);     /* as it is once all messages are carried out */
void SoundExpect(SoundOutlook outlook); /* what the last message makes of it */

void SoundForgetSong(void);             /* no song is asked for, as at power on */
void SoundPlaySong(u8 song, bool second_part, bool keep_before);

#endif
