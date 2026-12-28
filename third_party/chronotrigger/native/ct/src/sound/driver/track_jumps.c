/*
 * track_jumps.c: loops and jumps in a track, and the look ahead along them.
 *
 * A track has four places for loops and uses them in a ring, so a fifth inside
 * the others would take the first one's.
 */
#include "sound/driver/driver.h"

/* The loop around this one. */
static u8 loop_around(u8 loop)
{
    return (u8)((loop + LOOP_SLOTS - 1) % LOOP_SLOTS);
}

/*
 * @routine SPC:1C64 StartLoop
 * WHAT IT DOES: Starts a loop: what follows is played `passes` times, or for ever for 0.
 */
void StartLoop(Track *track, u8 passes)
{
    track->loop = (u8)((track->loop + 1) % LOOP_SLOTS);
    track->loops[track->loop] = (Loop){ .start = track->next, .passes_left = passes, .pass = 1 };
}

/*
 * @routine SPC:1C94 EndLoop
 * WHAT IT DOES: The end of a loop: goes back, or on after the last pass.
 */
void EndLoop(Track *track)
{
    Loop *loop = &track->loops[track->loop];

    loop->pass++;
    if (loop->passes_left == 1) {
        track->loop = loop_around(track->loop);
        return;
    }
    if (loop->passes_left != 0) {
        loop->passes_left--;
    }
    track->next = loop->start;
}

/*
 * @routine SPC:1C09 JumpOnPass
 * WHAT IT DOES: Leaves a loop for another place on a given pass, for repeats with different endings.
 * HOW: On the loop's last pass that is the end of it. On an earlier one the loop is still there, and its end can come
 * later at the other place.
 */
void JumpOnPass(Track *track, const SoundEvent *event)
{
    const Loop *loop = &track->loops[track->loop];

    if (loop->pass != event->value) {
        return;
    }
    if (loop->passes_left == 1) {
        track->loop = loop_around(track->loop);
    }
    track->next = event->target;
}

/*
 * @routine SPC:1CFB JumpAtLevel
 * WHAT IT DOES: Goes on somewhere else once things in the game have come to a given level, and else plays on.
 */
void JumpAtLevel(Track *track, const SoundEvent *event)
{
    if (song_level >= event->value) {
        track->next = event->target;
    }
}

/*
 * @routine SPC:075E FindNextNote
 * @routine SPC:1BD9 PeekEffectTrack1
 * @routine SPC:1BDD PeekEffectTrack2
 * @routine SPC:1BE1 PeekEffectTrack
 * @routine SPC:1BFC PeekJump
 * @routine SPC:1C39 PeekJumpOnPass
 * @routine SPC:1CC9 PeekEndLoop
 * @routine SPC:1D2A PeekJumpAtLevel
 * WHAT IT DOES: Looks ahead in a track for its next note, tie, rest or end without playing anything, so that the note
 * in hand knows how it will end.
 * HOW: Loops and jumps are followed as they will go. A slur or a roll that starts or ends on the way ends the one under
 * way now, so that its last note is let go. So does a new instrument, and the look ahead goes no further than that: it
 * takes it for a note, so that a tie behind it does not hold the note in hand. That can be heard, and is kept.
 */
SoundEventKind FindNextNote(Track *track)
{
    enum { CLOCKS_OF_COMMAND_AHEAD = 65 };
    u32 at = track->next;
    u8 in_loop = track->loop;

    for (;;) {
        const SoundEvent *event = &sound_events[at];
        const Loop *loop = &track->loops[in_loop];

        at++;
        count_work(track, event->kind > EVENT_REST ? CLOCKS_OF_COMMAND_AHEAD : 0);
        switch ((SoundEventKind)event->kind) {
        case EVENT_NOTE:
        case EVENT_TIE:
        case EVENT_REST:
        case EVENT_END:
            return (SoundEventKind)event->kind;
        case EVENT_INSTRUMENT:
            EndSlurAndRoll(track);
            return EVENT_NOTE;
        case EVENT_SLUR_ON:
        case EVENT_SLUR_OFF:
        case EVENT_ROLL_ON:
        case EVENT_ROLL_OFF:
            EndSlurAndRoll(track);
            break;
        case EVENT_JUMP:
        case EVENT_EFFECT_TRACK:
            at = event->target;
            break;
        case EVENT_JUMP_AT_LEVEL:
            if (song_level >= event->value) {
                at = event->target;
            }
            break;
        case EVENT_LOOP_END:
            if (loop->passes_left == 1) {
                in_loop = loop_around(in_loop);
            } else {
                at = loop->start;
            }
            break;
        case EVENT_JUMP_ON_PASS:
            if (loop->pass == event->value) {
                at = event->target;
                if (loop->passes_left == 1) {
                    in_loop = loop_around(in_loop);
                }
            }
            break;
        default:
            break;
        }
    }
}
