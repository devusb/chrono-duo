/*
 * voices.c: what a voice sounds like between its notes: volume, side and
 * pitch as fades, slides, vibrato, tremolo and wandering move them.
 */
#include "sound/driver/driver.h"

/* One tick of a pitch slide. */
static void step_slide(Track *track)
{
    enum { PITCH_BITS = 0xFFFFFF };

    if (track->slide_step == 0) {
        return;
    }
    track->pitch = (track->pitch + (u32)track->slide_step) & PITCH_BITS;
    track->slide_ticks--;
    if (track->slide_ticks == 0) {
        track->slide_step = 0;
    }
    track->pitch_changed = true;
}

/* One tick of a track that wanders, which turns round at the end of its time. */
static void step_pan_loop(Track *track)
{
    PanLoop *loop = &track->pan_loop;
    int before = loop->level >> 8;

    if (!loop->on) {
        return;
    }
    loop->level = (s16)(loop->level + loop->step);
    if (loop->level >> 8 != before) {
        track->volume_changed = true;
    }
    loop->timer--;
    if (loop->timer == 0) {
        loop->timer = loop->rate;
        loop->step = (s16)-loop->step;
    }
}

/*
 * @routine SPC:07AF StepTrackFades
 * WHAT IT DOES: One tick of everything that moves in a track by itself: the delays of vibrato and tremolo, the fades of
 * volume and side, the pitch slide, the wandering.
 */
void StepTrackFades(Track *track)
{
    if (track->vibrato.delay_left != 0) {
        track->vibrato.delay_left--;
    }
    if (track->tremolo.delay_left != 0) {
        track->tremolo.delay_left--;
    }
    if (fade_tick(&track->volume)) {
        track->volume_changed = true;
    }
    if (fade_tick(&track->pan)) {
        track->volume_changed = true;
    }
    step_slide(track);
    step_pan_loop(track);
}

/*
 * @routine SPC:0ADE TurnLfo
 * WHAT IT DOES: Turns a vibrato or tremolo round at the end of a swing, and lets one that still grows get deeper.
 * HOW: The first two shapes swing up from the note and back, or down and back, and grow by a quarter on the turns that
 * leave the note. The third grows on every turn, to twice its step, which takes it from one side of the note to the
 * other. Without a delay it has nothing to grow by, and swings like the first, which can be heard and is kept.
 */
static void TurnLfo(Lfo *lfo)
{
    int next = -lfo->step_now;
    int quarter = next < 0 ? -(lfo->step / 4) : lfo->step / 4;

    if (lfo->growth != 0) {
        lfo->growth--;
        if (lfo->shape == LFO_BOTH || (next < 0) == (lfo->shape == LFO_DOWN)) {
            next += quarter;
        }
    }
    lfo->step_now = (s16)next;
}

/* One step of the vibrato and what it adds to the pitch: so many 256ths of its range. At the very top of the full depth
   it turns over to as much below the note, a snap that is part of how it sounds. */
static void step_vibrato(Track *track)
{
    Lfo *vibrato = &track->vibrato;
    int before = vibrato->level >> 8;

    vibrato->level = (s16)(vibrato->level + vibrato->step_now);
    if (vibrato->level >> 8 != before) {
        int part = (s16)(vibrato->level * 2) >> 8;

        track->vibrato_pitch = (s16)(track->vibrato_range * part >> 8);
        track->pitch_changed = true;
    }
    vibrato->timer--;
    if (vibrato->timer == 0) {
        vibrato->timer = vibrato->rate;
        TurnLfo(vibrato);
    }
}

/* One step of the tremolo. */
static void step_tremolo(Track *track)
{
    Lfo *tremolo = &track->tremolo;
    int before = tremolo->level >> 8;

    tremolo->level = (s16)(tremolo->level + tremolo->step_now);
    if (tremolo->level >> 8 != before) {
        track->volume_changed = true;
    }
    tremolo->timer--;
    if (tremolo->timer == 0) {
        tremolo->timer = tremolo->rate;
        TurnLfo(tremolo);
    }
}

static int within(int value, int most)
{
    return value < 0 ? 0 : value > most ? most : value;
}

/*
 * @routine SPC:12DE AddPan
 * WHAT IT DOES: Where a track stands, from 0 left to 255 right: its own place, moved by its wandering no further than
 * the end.
 */
static int AddPan(const Track *track)
{
    enum { RIGHT = 0xFF };

    return within(fade_value(&track->pan) + (track->pan_loop.level >> 8), RIGHT);
}

/* How loud a track is: its volume, its tremolo, and the volumes over it. A tremolo can take it past 127. */
static int volume_of(const Track *track)
{
    int volume = fade_value(&track->volume);
    int tremolo = track->tremolo.level >> 8;

    if (tremolo > 0) {
        volume += 2 * tremolo * volume >> 8;
    } else if (tremolo < 0) {
        volume = volume * (256 + 2 * tremolo) >> 8;
    }
    volume = volume * fade_value(&mix.volumes[track->layer]) >> 8;
    if (track->layer != SONG) {
        return volume;
    }
    if (mix.muted >> track->voice & 1) {
        return 0;
    }
    volume = volume * track->expression >> 8;
    return volume * song.volume >> 8;
}

/*
 * @routine SPC:09F6 WriteVoice
 * WHAT IT DOES: Works out how loud a voice is on the left and on the right. Mono plays both sides alike.
 * HOW: A side past 127 starts again from the other end: the voice is turned over there.
 */
static void WriteVoice(const Track *track)
{
    enum { WHOLE = 0xFF, MONO = 0x80 };
    int left = mix.mono ? MONO : WHOLE - AddPan(track);
    int volume = volume_of(track);

    synth_volume(track->voice, (float)(s8)(volume * left >> 8) / 128.0f,
                 (float)(s8)(volume * (WHOLE - left) >> 8) / 128.0f);
}

/*
 * @routine SPC:0903 UpdateVoice
 * WHAT IT DOES: One step of a sounding voice: moves its vibrato and tremolo once their delays are over, and works out
 * its volume and pitch if they have changed.
 */
void UpdateVoice(Track *track)
{
    if (track->vibrato.depth != 0 && track->vibrato.delay_left == 0) {
        step_vibrato(track);
    }
    if (track->tremolo.depth != 0 && track->tremolo.delay_left == 0) {
        step_tremolo(track);
    }
    if (track->volume_changed) {
        WriteVoice(track);
    }
    if (track->pitch_changed) {
        WriteVoicePitch(track);
    }
}
