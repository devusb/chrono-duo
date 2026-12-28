/*
 * echo_delay.c: how long the echo takes to come back.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:132E SetEchoDelay
 * WHAT IT DOES: Gives the echo another length, 0 to 15 times 16 ms; 0 is a single frame.
 * HOW: What is on its way in it is still heard, at its own time.
 */
void SetEchoDelay(u8 length)
{
    enum { FRAMES = 512 };

    if (length != mix.echo_length) {
        mix.echo_length = length;
        synth_echo_length(length * (u32)FRAMES);
    }
}
