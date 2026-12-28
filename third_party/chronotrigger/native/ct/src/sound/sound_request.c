/* sound_request.c: the game's requests for sound, and what it is told of the song that plays. */
#include "nshvc/nshvc.h"
#include "data/sound_tables.h"
#include "sound/message.h"

enum { SHORT_SONGS_END = SOUND_SONG_SHORT + SHORT_SONG_REQUESTS, HALF = 0x0F };

/* The music's volume when a song that was kept comes back, and the steps it rises in (RestoreSong). */
enum { KEPT_SONG_VOLUME = 0x10, KEPT_SONG_STEPS = 16 };

static u16 messages_sent;
static SoundOutlook outlook;

/* The sound's own answer once it has carried out all that was asked, and until then what is to be expected. */
SoundOutlook SoundOutlookNow(void)
{
    SoundAnswer answer = atomic_load(&sound_answer);
    SoundOutlook now = outlook;

    if (answer.taken == messages_sent) {
        now.answer = answer;
    }
    return now;
}

u16 SoundMessagesSent(void)
{
    return messages_sent;
}

void SoundExpect(SoundOutlook expected)
{
    outlook = expected;
}

/* What a song makes of it. One that plays goes on as it is, the one kept aside goes on from where it stood, and any
   other begins. */
static void expect_song(SoundOutlook *now, const SoundMessage *message)
{
    const SoundSong *song = &sound_songs[message->sound];

    if (now->answer.song == message->sound) {
        return;
    }
    if (message->keep_before) {
        now->kept = now->loaded;
        now->kept_mark = now->answer.mark;
        now->kept_voices = now->answer.voices;
    }
    now->loaded = message->sound;
    now->set = now->wanted_set;
    now->answer.song = message->sound;
    now->answer.lines = 0;
    if (now->kept == message->sound) {
        now->kept = SOUND_NO_SONG;
        now->answer.volume = KEPT_SONG_VOLUME;
        now->answer.fade_left = KEPT_SONG_STEPS;
        if (now->kept_voices != 0) {
            now->answer.mark = now->kept_mark;
            now->answer.voices = now->kept_voices;
            return;
        }
    }
    now->answer.mark = 0;
    now->answer.voices = 0;
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        if (song->tracks[message->second_part ? 1 : 0][v] != NO_TRACK) {
            now->answer.voices |= (u8)(1u << v);
        }
    }
}

static void expect_effect(SoundOutlook *now, const SoundMessage *message)
{
    const SoundEffect *effect = &sound_effects[now->set][message->sound];

    if (effect->tracks[0] != NO_TRACK || effect->tracks[1] != NO_TRACK) {
        now->answer.lines |= message->layers;
    }
}

/* What a message changes of it. */
static void expect(SoundOutlook *now, const SoundMessage *message)
{
    switch ((SoundMessageKind)message->kind) {
    case MESSAGE_START:
        *now = (SoundOutlook){ .answer = { .song = SOUND_NO_SONG, .volume = SOUND_FULL }, .loaded = SOUND_NO_SONG,
                               .kept = SOUND_NO_SONG };
        break;
    case MESSAGE_SONG:
        expect_song(now, message);
        break;
    case MESSAGE_EFFECT:
        expect_effect(now, message);
        break;
    case MESSAGE_EFFECT_SET:
        now->wanted_set = message->sound;
        if (message->on) {
            now->set = message->sound;
        }
        break;
    case MESSAGE_VOLUME:
        if (message->layers & LAYER_SONG) {
            now->answer.fade_left = message->value == now->answer.volume ? 0 : message->ticks;
            if (now->answer.fade_left == 0) {
                now->answer.volume = message->value;
            }
        }
        break;
    case MESSAGE_STOP:
        if (message->layers & LAYER_SONG) {
            now->answer.song = SOUND_NO_SONG;
            now->answer.voices = 0;
            now->loaded = SOUND_NO_SONG;
            now->kept = SOUND_NO_SONG;
        }
        break;
    default:
        break;
    }
}

void SoundSend(SoundMessage message)
{
    outlook = SoundOutlookNow();
    expect(&outlook, &message);
    messages_sent++;
    message.number = messages_sent;
    nshvc_music_send(&message, sizeof message);
}

/* The message that a command stands for which needs nothing but its values. Numbers without a meaning have none. */
static bool message_of(u8 command, u8 value_1, u8 value_2, SoundMessage *message)
{
    *message = (SoundMessage){ .value = value_1, .on = value_1 != 0 };
    switch (command) {
    case SOUND_EFFECT:
    case SOUND_EFFECT_LOWER:
        message->kind = MESSAGE_EFFECT;
        message->layers = command == SOUND_EFFECT ? LAYER_EFFECTS : LAYER_LOWER_EFFECTS;
        message->sound = value_1;
        message->value = value_2;
        return true;
    case SOUND_VOLUME:
    case SOUND_SONG_VOLUME:
    case SOUND_EFFECT_VOLUME:
    case SOUND_EFFECT_LOWER_VOLUME:
        message->kind = MESSAGE_VOLUME;
        message->layers = command == SOUND_VOLUME ? ALL_LAYERS
                        : command == SOUND_SONG_VOLUME ? LAYER_SONG
                        : command == SOUND_EFFECT_VOLUME ? LAYER_EFFECTS : LAYER_LOWER_EFFECTS;
        message->ticks = value_1;
        message->value = value_2;
        return true;
    case SOUND_TEMPO_AND_PITCH:
    case SOUND_TEMPO:
    case SOUND_PITCH:
        message->kind = MESSAGE_RATIO;
        message->tempo = command != SOUND_PITCH;
        message->pitch = command != SOUND_TEMPO;
        message->ticks = value_1;
        message->value = value_2;
        return true;
    case SOUND_SONG_LEVEL:
        message->kind = MESSAGE_LEVEL;
        message->value = value_1 & HALF;
        return true;
    case SOUND_EFFECT_PITCH:
        message->kind = MESSAGE_EFFECT_PITCH;
        return true;
    case SOUND_LOUD:
        message->kind = MESSAGE_LOUD;
        return true;
    case SOUND_STOP_ALL:
        message->kind = MESSAGE_STOP;
        message->layers = ALL_LAYERS;
        return true;
    case SOUND_STOP_SONG:
        message->kind = MESSAGE_STOP;
        message->layers = LAYER_SONG;
        return true;
    case SOUND_STOP_EFFECTS:
        message->kind = MESSAGE_STOP;
        message->layers = value_1 & 1 ? LAYER_LOWER_EFFECTS : LAYER_EFFECTS;
        return true;
    case SOUND_MONO:
        message->kind = MESSAGE_MONO;
        return true;
    case SOUND_MUTE_ONLY:
        message->kind = MESSAGE_MUTE_ONLY;
        return true;
    case SOUND_PAUSE:
        message->kind = MESSAGE_PAUSE;
        return true;
    case SOUND_FAST:
        message->kind = MESSAGE_FAST;
        return true;
    case SOUND_UNMUTE:
        message->kind = MESSAGE_UNMUTE;
        return true;
    case SOUND_MUTE:
        message->kind = MESSAGE_MUTE;
        return true;
    case SOUND_ECHO_LENGTH:
        message->kind = MESSAGE_ECHO_LENGTH;
        message->value = value_1 & HALF;
        return true;
    default:
        return false;
    }
}

/*
 * @routine C7:061C SoundSendCommand
 * WHAT IT DOES: Sends a command that needs nothing of the game's own records: an effect, a fade, a setting.
 */
void SoundSendDirect(u8 command, u8 value_1, u8 value_2, u8 value_3)
{
    SoundMessage message;

    (void)value_3;                      /* part of every request the game holds, without a meaning */
    if (!message_of(command, value_1, value_2, &message)) {
        return;
    }
    if (message.kind == MESSAGE_STOP && (message.layers & LAYER_SONG)) {
        SoundForgetSong();
    }
    SoundSend(message);
}

/*
 * @routine C7:08E3 SoundChangeEffects
 * WHAT IT DOES: Takes the other set of effects, if it is not there already, while the music plays on.
 */
static void SoundChangeEffects(SoundEffectSet set)
{
    if (set != SoundOutlookNow().set) {
        SoundSend((SoundMessage){ .kind = MESSAGE_EFFECT_SET, .sound = (u8)set, .on = true });
    }
}

void SoundWantEffectSet(SoundEffectSet set)
{
    if (set != SoundOutlookNow().wanted_set) {
        SoundSend((SoundMessage){ .kind = MESSAGE_EFFECT_SET, .sound = (u8)set });
    }
}

/*
 * @routine C7:0004 SoundDoorRequest
 * @routine C7:0140 SoundRequest
 * @routine C7:0155 SoundTakeRequest
 * @routine C7:0192 SoundRequestDone
 * @routine C7:071D SoundSongByNumber
 * WHAT IT DOES: Carries out a request for sound.
 * HOW: The commands from SOUND_SONG_SHORT on stand for whole requests of a table, for the first sixteen songs.
 */
void SoundRequest(u8 command, u8 value_1, u8 value_2, u8 value_3)
{
    if (command >= SOUND_SONG_SHORT && command < SHORT_SONGS_END) {
        const SoundRequestData *request = &short_song_requests[command - SOUND_SONG_SHORT];

        SoundRequest(request->command, request->values[0], request->values[1], request->values[2]);
        return;
    }
    switch (command) {
    case SOUND_SONG:
    case SOUND_SONG_SECOND_PART:
    case SOUND_SONG_KEEP:
    case SOUND_SONG_SECOND_PART_KEEP:
        SoundPlaySong(value_1, command == SOUND_SONG_SECOND_PART || command == SOUND_SONG_SECOND_PART_KEEP,
                      command == SOUND_SONG_KEEP || command == SOUND_SONG_SECOND_PART_KEEP);
        break;
    case SOUND_EFFECT_SET:
        SoundChangeEffects(value_1 != 0 ? SOUND_SET_OF_BATTLES : SOUND_SET_OF_PLACES);
        break;
    case SOUND_OTHER_SAMPLE:
        SoundSend((SoundMessage){ .kind = MESSAGE_OTHER_SAMPLE, .sound = value_1 });
        break;
    default:
        SoundSendDirect(command, value_1, value_2, value_3);
        break;
    }
}

u8 SoundFadeLeft(void)
{
    return SoundOutlookNow().answer.fade_left;
}

u8 SoundSongMark(void)
{
    return SoundOutlookNow().answer.mark;
}

u8 SoundSongVoices(void)
{
    return SoundOutlookNow().answer.voices;
}

bool SoundSongPlays(void)
{
    return SoundSongVoices() != 0;
}

u8 SoundEffectLines(void)
{
    return (u8)((SoundOutlookNow().answer.lines & (LAYER_EFFECTS | LAYER_LOWER_EFFECTS)) / LAYER_EFFECTS);
}
