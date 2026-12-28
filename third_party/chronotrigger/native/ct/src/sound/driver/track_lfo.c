/*
 * track_lfo.c: the commands for vibrato, tremolo and the wandering from side
 * to side.
 */
#include "sound/driver/driver.h"

enum { GROWTH = 7 };                    /* turns until one that set in late is at its full depth */

/*
 * @routine SPC:18DE WorkOutLfoStep
 * WHAT IT DOES: Takes over what an event says of a vibrato or tremolo, and works out what it moves by each step.
 * HOW: Its depth is covered from one turn to the next. The step can be quartered and is never 0.
 */
static void WorkOutLfoStep(Lfo *lfo, const SoundEvent *event)
{
    int steps = event->rate == 0 ? 256 : event->rate;
    int quarter = event->value * 256 / steps / 4;

    lfo->depth = event->value;
    lfo->shape = event->shape;
    lfo->delay = event->ticks;
    lfo->rate = event->rate;
    lfo->step = (s16)(4 * (quarter == 0 ? 1 : quarter));
}

/*
 * @routine SPC:1908 StartLfo
 * WHAT IT DOES: Starts a vibrato or tremolo from the note, once its delay is over, downwards if that is its shape. One
 * with a delay sets in with a quarter of its step, and grows over its first turns.
 */
static void StartLfo(Lfo *lfo)
{
    lfo->level = 0;
    lfo->timer = lfo->rate;
    lfo->delay_left = lfo->delay;
    lfo->growth = lfo->delay == 0 ? 0 : GROWTH;
    lfo->step_now = (s16)(lfo->delay == 0 ? lfo->step : lfo->step / 4);
    if (lfo->shape == LFO_DOWN) {
        lfo->step_now = (s16)-lfo->step_now;
    }
}

/*
 * @routine SPC:18A2 RestartVibrato
 * WHAT IT DOES: Starts a track's vibrato from the note, as every new note does.
 */
void RestartVibrato(Track *track)
{
    track->vibrato_pitch = 0;
    StartLfo(&track->vibrato);
}

/*
 * @routine SPC:186E SetVibrato
 * WHAT IT DOES: Gives a track's notes a vibrato, from now on.
 * HOW: The song's is a semitone wide at the most and has a delay. An effect's sets in at once, and what is the delay of
 * the others says how far it reaches.
 */
void SetVibrato(Track *track, const SoundEvent *event)
{
    WorkOutLfoStep(&track->vibrato, event);
    if (track->layer != SONG) {
        track->vibrato.delay = 0;
        track->vibrato_reach = event->ticks % SEMITONES;
    }
    RestartVibrato(track);
}

/*
 * @routine SPC:192E StopVibrato
 * WHAT IT DOES: Ends a track's vibrato.
 */
void StopVibrato(Track *track)
{
    track->vibrato.depth = 0;
    track->vibrato_pitch = 0;
}

/*
 * @routine SPC:1960 RestartTremolo
 * WHAT IT DOES: Starts a track's tremolo from the full volume, as every new note does.
 */
void RestartTremolo(Track *track)
{
    StartLfo(&track->tremolo);
}

/*
 * @routine SPC:1938 SetTremolo
 * WHAT IT DOES: Gives a track's notes a tremolo, from now on.
 */
void SetTremolo(Track *track, const SoundEvent *event)
{
    WorkOutLfoStep(&track->tremolo, event);
    RestartTremolo(track);
}

/*
 * @routine SPC:198E StopTremolo
 * WHAT IT DOES: Ends a track's tremolo.
 */
void StopTremolo(Track *track)
{
    track->tremolo.depth = 0;
    track->tremolo.level = 0;
}

/*
 * @routine SPC:1998 SetPanLoop
 * WHAT IT DOES: Makes a track wander from side to side: a swing takes about one tick more than `ticks`, an even
 * number.
 * HOW: The first swing sets out from the middle and is half as long. A negative depth starts it to the left. The
 * longest swing, of 256 ticks, goes half as far as the others.
 */
void SetPanLoop(Track *track, u8 ticks, s8 depth)
{
    enum { LONGEST = 256 };
    PanLoop *loop = &track->pan_loop;
    int swing = (ticks + 1) & ~1;
    int far = depth < 0 ? -depth - 1 : depth;

    if (swing == 0) {
        swing = 2;
    }
    if (swing == LONGEST) {
        loop->step = (s16)far;
    } else {
        loop->step = (s16)(far * 256 / (swing / 2));
        if (loop->step == 0) {
            loop->step = 1;
        }
    }
    if (depth < 0) {
        loop->step = (s16)-loop->step;
    }
    loop->rate = (u8)swing;             /* 0 for the longest, 256 */
    loop->timer = (u8)(swing / 2);
    loop->level = 0;
    loop->on = depth != 0;
}

/*
 * @routine SPC:19EE StopPanLoop
 * WHAT IT DOES: Brings a wandering track back to its place, which is heard with its next change of volume.
 */
void StopPanLoop(Track *track)
{
    track->pan_loop.on = false;
    track->pan_loop.level = 0;
}
