/*
 * song_fades.c: what a song sets for itself as a whole and fades in music
 * ticks: its tempo and the echo.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:04C7 StepSongFades
 * @routine SPC:1722 SetTempo
 * @routine SPC:1732 FadeTempo
 * @routine SPC:1791 SetEchoVolume
 * @routine SPC:179A FadeEchoVolume
 * WHAT IT DOES: One music tick of the song's fades: tempo, echo volume, echo feedback, echo filter.
 */
void StepSongFades(void)
{
    fade_tick(&song.tempo);
    fade_tick(&song.echo_volume);
    fade_tick(&song.echo_feedback);
    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        fade_tick(&song.echo_filter[tap]);
    }
}

/*
 * @routine SPC:1751 SetSongVolume
 * WHAT IT DOES: Sets the volume of the whole song, in place of the one it was started with.
 */
void SetSongVolume(u8 volume)
{
    song.volume = volume;
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        song.tracks[v].volume_changed = true;
    }
}

/*
 * @routine SPC:1805 FadeEchoFeedback
 * WHAT IT DOES: Sets how much of the echo comes back into it, over some ticks or at once for 0.
 * HOW: Set at once, it keeps what it had below a whole, which a later fade goes on from.
 */
void FadeEchoFeedback(u8 ticks, s8 value)
{
    enum { BELOW_WHOLE = 0xFF };
    int below = song.echo_feedback.level & BELOW_WHOLE;

    fade_start(&song.echo_feedback, value, ticks);
    if (ticks == 0) {
        song.echo_feedback.level += below;
    }
}

/*
 * @routine SPC:1826 FadeEchoFilter
 * WHAT IT DOES: Chooses one of the four echo filters, over some ticks from the one before, or at once for 0.
 */
void FadeEchoFilter(u8 ticks, u8 filter)
{
    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        fade_start_from_whole(&song.echo_filter[tap], sound_echo_filters[filter][tap], ticks);
    }
}
