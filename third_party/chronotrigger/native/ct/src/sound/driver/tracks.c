/*
 * tracks.c: reading a track's events: notes, rests, ties and commands, and
 * whether a note is held into the next.
 */
#include "sound/driver/driver.h"

/* What the original took over an event (count_work): any, what comes with a note, and each command before it. */
enum {
    CLOCKS_OF_EVENT = 95, CLOCKS_OF_NOTE = 520, CLOCKS_OF_LOOK_AHEAD = 105, CLOCKS_OF_COMMAND = 140,
    CLOCKS_OF_DRUM = 115, CLOCKS_OF_VIBRATO_START = 175, CLOCKS_OF_TREMOLO_START = 100, CLOCKS_OF_SLIDE_START = 400
};

/* True when the note under way in a slur goes on into this one, which is then not struck. The slur's first note is
   struck; in a roll all are. */
static bool slurred_on(Track *track)
{
    bool under_way = track->slurred;

    if (track->roll || !track->slur) {
        return false;
    }
    track->slurred = true;
    return under_way;
}

/* Whether the note in hand is held into the next event: a tie holds it, a note does in a slur or a roll, and a rest or
   the track's end puts an end to both. */
static void hold_note(Track *track, SoundEventKind next)
{
    if (next == EVENT_TIE) {
        track->hold = true;
    } else if (next == EVENT_NOTE) {
        track->hold = track->slur || track->roll;
    } else {
        EndSlurAndRoll(track);
        track->hold = false;
    }
}

/* How far the vibrato moves the note's pitch at its full depth. */
static void set_vibrato_range(Track *track)
{
    u16 pitch = (u16)(track->pitch >> 8);
    u8 part = vibrato_ranges[track->vibrato_reach];

    track->vibrato_range = part == 0 ? pitch : (u16)(pitch * part >> 8);
}

/*
 * @routine SPC:0720 SetDrum
 * WHAT IT DOES: Turns a track's voice into one of the song's twelve drums, so that one track can play them all: its
 * instrument, the note it is played at, and for most the place where it stands. Gives back the note.
 */
static u8 SetDrum(Track *track, u8 number)
{
    const SoundDrum *drum = &sound_songs[song_loaded].drums[number];

    if (drum->placed) {
        track->pan.level = drum->pan * 256 | (track->pan.level & 0xFF);
    }
    SetInstrument(track, drum->instrument);
    return drum->note;
}

/* A new note: its pitch, its vibrato and tremolo from the start, and the voice struck, unless a slur carries it. */
static void start_note(Track *track, u8 semitone)
{
    enum { NOTE_OF_OCTAVE_0 = -10 };
    int note = track->percussion ? SetDrum(track, semitone) : track->octave + semitone;

    count_work(track, CLOCKS_OF_NOTE + (track->percussion ? CLOCKS_OF_DRUM : 0)
                      + (track->vibrato.depth != 0 ? CLOCKS_OF_VIBRATO_START : 0)
                      + (track->tremolo.depth != 0 ? CLOCKS_OF_TREMOLO_START : 0));
    /* Beyond the highest notes the count starts again from the lowest. */
    track->note = (u8)(note + track->transpose + NOTE_OF_OCTAVE_0);
    track->pitch = (u32)WorkOutPitch(track) << 8;
    if (track->vibrato.depth != 0) {
        RestartVibrato(track);
        set_vibrato_range(track);
    }
    if (track->tremolo.depth != 0) {
        RestartTremolo(track);
    }
    track->vibrato_pitch = 0;
    track->tremolo.level = 0;
    track->slide_step = 0;

    track->sounds = true;
    if (!slurred_on(track)) {
        track->key_on = true;
    }
    track->volume_changed = true;
    track->pitch_changed = true;
    WriteInstrument(track);
}

/* Starts the slide the track has asked for, from the pitch now to that of the note some semitones off. */
static void start_slide(Track *track)
{
    s32 way;

    if (track->slide_way == 0) {
        return;
    }
    count_work(track, CLOCKS_OF_SLIDE_START);
    track->note = (u8)(track->note + track->slide_way);
    way = (s32)WorkOutPitch(track) - (s32)(track->pitch >> 8);
    track->slide_step = way * 256 / track->slide_ticks;
    track->slide_way = 0;
    track->pitch &= ~0xFFu;
}

/*
 * @routine SPC:073D RunTrackCommand
 * @routine SPC:0753 ReadTrackByte
 * @routine SPC:12DD NoCommand
 * @routine SPC:17FD AddTranspose
 * @routine SPC:1801 SetTranspose
 * @routine SPC:19FA RaiseOctave
 * @routine SPC:1A04 LowerOctave
 * @routine SPC:1A0E SetOctave
 * @routine SPC:1A15 EchoOn
 * @routine SPC:1A2C EchoOff
 * @routine SPC:1A3C NoiseOn
 * @routine SPC:1A68 NoiseOff
 * @routine SPC:1AB5 PitchModOff
 * @routine SPC:1AC5 PercussionOn
 * @routine SPC:1AC9 PercussionOff
 * @routine SPC:1B9A RollOn
 * @routine SPC:1BA8 PlayEffectTrack1
 * @routine SPC:1BAC PlayEffectTrack2
 * @routine SPC:1BAE GoToEffectTrack
 * @routine SPC:1BEE JumpTrack
 * @routine SPC:1CEF SetNoteLength
 * @routine SPC:1CF2 SetDetune
 * @routine SPC:1CF6 SetSongMark
 * @routine SPC:1D4A EndTrack
 * WHAT IT DOES: Carries out an event that is not a note, tie or rest. False when it was the end of the track.
 * HOW: The ends of a slur and of a roll do nothing here: FindNextNote has seen them during the note before.
 */
static bool RunTrackCommand(Track *track, const SoundEvent *event)
{
    switch ((SoundEventKind)event->kind) {
    case EVENT_NOTE:
    case EVENT_TIE:
    case EVENT_REST:
    case EVENT_SLUR_OFF:
    case EVENT_ROLL_OFF:
        break;
    case EVENT_END:
        StopTrack(track);
        return false;

    case EVENT_VOLUME:
    case EVENT_VOLUME_FADE:
        FadeTrackVolume(track, event->ticks, event->value);
        break;
    case EVENT_EXPRESSION:
        SetExpression(track, event->value);
        break;
    case EVENT_PAN:
    case EVENT_PAN_FADE:
        FadeTrackPan(track, event->ticks, event->value);
        break;
    case EVENT_PAN_LOOP:
        SetPanLoop(track, event->ticks, (s8)event->value);
        break;
    case EVENT_PAN_LOOP_OFF:
        StopPanLoop(track);
        break;

    case EVENT_SLIDE:
        SetSlide(track, event->ticks, (s8)event->value);
        break;
    case EVENT_VIBRATO:
        SetVibrato(track, event);
        break;
    case EVENT_VIBRATO_OFF:
        StopVibrato(track);
        break;
    case EVENT_TREMOLO:
        SetTremolo(track, event);
        break;
    case EVENT_TREMOLO_OFF:
        StopTremolo(track);
        break;

    case EVENT_NOISE_RATE:
        SetNoiseFrequency(track, event->value, false);
        break;
    case EVENT_NOISE_RATE_STEP:
        SetNoiseFrequency(track, event->value, true);
        break;
    case EVENT_NOISE:
        track->noise = event->value != 0;
        break;
    case EVENT_PITCH_MOD:
        if (event->value != 0) {
            PitchModOn(track);
        } else {
            track->pitch_mod = false;
        }
        break;
    case EVENT_ECHO:
        track->echo = event->value != 0;
        break;
    case EVENT_PERCUSSION:
        track->percussion = event->value != 0;
        break;

    case EVENT_OCTAVE:
        track->octave = event->value;
        break;
    case EVENT_OCTAVE_STEP:
        track->octave = (u8)(track->octave + event->value);
        break;
    case EVENT_TRANSPOSE:
        track->transpose = (s8)event->value;
        break;
    case EVENT_TRANSPOSE_STEP:
        track->transpose = (s8)(track->transpose + (s8)event->value);
        break;
    case EVENT_DETUNE:
        track->detune = (s8)event->value;
        break;
    case EVENT_LENGTH:
        track->wait = event->ticks;
        break;

    case EVENT_INSTRUMENT:
        SetInstrument(track, event->value);
        break;
    case EVENT_ATTACK:
        track->envelope.attack = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_DECAY:
        track->envelope.decay = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_SUSTAIN_LEVEL:
        track->envelope.sustain_level = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_SUSTAIN_RATE:
        track->envelope.sustain_rate = event->value;
        WriteEnvelope(track);
        break;
    case EVENT_ENVELOPE_RESET:
        ResetEnvelope(track);
        break;

    case EVENT_SLUR_ON:
        SlurOn(track);
        break;
    case EVENT_ROLL_ON:
        track->roll = true;
        break;

    case EVENT_LOOP_START:
        StartLoop(track, event->value);
        break;
    case EVENT_LOOP_END:
        EndLoop(track);
        break;
    case EVENT_JUMP:
    case EVENT_EFFECT_TRACK:
        track->next = event->target;
        break;
    case EVENT_JUMP_ON_PASS:
        JumpOnPass(track, event);
        break;
    case EVENT_JUMP_AT_LEVEL:
        JumpAtLevel(track, event);
        break;

    case EVENT_TEMPO:
    case EVENT_TEMPO_FADE:
        fade_start(&song.tempo, event->value, event->ticks);
        break;
    case EVENT_ECHO_VOLUME:
    case EVENT_ECHO_VOLUME_FADE:
        fade_start(&song.echo_volume, (s8)event->value, event->ticks);
        break;
    case EVENT_ECHO_FEEDBACK:
        FadeEchoFeedback(event->ticks, (s8)event->value);
        break;
    case EVENT_ECHO_FILTER:
        FadeEchoFilter(event->ticks, event->value);
        break;
    case EVENT_SONG_VOLUME:
        SetSongVolume(event->value);
        break;
    case EVENT_MARK:
        song.mark = event->value;
        break;
    }
    return true;
}

/*
 * @routine SPC:0507 StepTrack
 * WHAT IT DOES: Reads a track on when its last event has run out: carries out every command up to the next note, tie or
 * rest and starts that.
 * HOW: A note's own length counts unless a command has just set one.
 */
void StepTrack(Track *track)
{
    const SoundEvent *event;

    for (;;) {
        event = &sound_events[track->next];
        track->next++;
        if (event->kind <= EVENT_REST) {
            break;
        }
        count_work(track, CLOCKS_OF_COMMAND);
        if (!RunTrackCommand(track, event)) {
            return;
        }
    }
    if (track->wait == 0) {
        track->wait = event->ticks;
    }
    count_work(track, CLOCKS_OF_EVENT);
    if (event->kind == EVENT_REST) {
        return;
    }
    count_work(track, CLOCKS_OF_LOOK_AHEAD);
    if (event->kind == EVENT_NOTE) {
        start_note(track, event->value);
    }
    hold_note(track, FindNextNote(track));
    start_slide(track);
}

/*
 * @routine SPC:1D4C StopTrack
 * WHAT IT DOES: Takes a track out of play. With the song's last one no song is playing any more, and the same one can
 * be started again.
 */
void StopTrack(Track *track)
{
    bool any = false;

    track->plays = false;
    track->noise = false;
    track->pitch_mod = false;
    track->echo = false;
    if (track->layer != SONG) {
        return;
    }
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        any = any || song.tracks[v].plays;
    }
    if (!any) {
        song_now = SOUND_NO_SONG;
    }
}
