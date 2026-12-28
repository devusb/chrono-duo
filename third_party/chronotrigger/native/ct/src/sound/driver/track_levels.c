/*
 * track_levels.c: the commands for a track's volume and where it stands
 * between left and right.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:1757 SetExpression
 * WHAT IT DOES: Sets the second volume of a song's track, for swells inside the volume it has.
 */
void SetExpression(Track *track, u8 value)
{
    track->expression = value;
    track->volume_changed = true;
}

/*
 * @routine SPC:1770 FadeTrackVolume
 * @routine SPC:175F SetTrackVolume
 * WHAT IT DOES: Brings a track's volume to a new one, 0 to 127, over some ticks, or at once for 0.
 */
void FadeTrackVolume(Track *track, u8 ticks, u8 value)
{
    fade_start(&track->volume, value, ticks);
    if (ticks == 0) {
        track->volume_changed = true;
    }
}

/*
 * @routine SPC:17CE FadeTrackPan
 * @routine SPC:17BA SetTrackPan
 * WHAT IT DOES: Moves a track to another place between left, 0, and right, 254, over some ticks, or at once for 0.
 * An effect stays where it was started.
 */
void FadeTrackPan(Track *track, u8 ticks, u8 value)
{
    if (track->layer != SONG) {
        return;
    }
    fade_start(&track->pan, value, ticks);
    if (ticks == 0) {
        track->volume_changed = true;
    }
}
