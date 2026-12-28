/* sound_start.c: the sound at power on. */
#include "sound/message.h"

/*
 * @routine C7:0038 SoundStart
 * @routine C7:0000 SoundDoorStart
 * WHAT IT DOES: Starts the sound anew: silent, no song playing or kept, and the effects of the places.
 */
void SoundStart(void)
{
    SoundForgetSong();
    SoundSend((SoundMessage){ .kind = MESSAGE_START });
}
