/*
 * screen_fades.c: the two changes of the whole picture that a script orders and that then go on by themselves: its
 * brightness, and the strength of the colour mixed into it.
 */
#include "field/field_frame.h"
#include "field/field_video.h"

/* Whether a fade's next step is due. */
static bool step_is_due(ScreenFade *fade)
{
    if (fade->left != 0) {
        fade->left--;
        return false;
    }
    fade->left = fade->frames;
    return true;
}

/*
 * @routine C0:1F24 FieldFadeBrightness
 * WHAT IT DOES: Moves the picture's brightness a step towards the goal. The fade is over when it is there, or when it
 *   comes down to 0.
 */
void FieldFadeBrightness(void)
{
    if (field_screen.brightness != brightness_fade.goal) {
        if (!step_is_due(&brightness_fade)) {
            return;
        }
        if (field_screen.brightness < brightness_fade.goal) {
            field_screen.brightness++;
            return;
        }
        field_screen.brightness--;
        if (field_screen.brightness != 0) {
            return;
        }
    }
    brightness_fade.goes_on = false;
}

/*
 * @routine C0:1F5A FieldFadeColour
 * WHAT IT DOES: Moves the strength of the colour that is mixed into the picture a step towards the goal.
 */
void FieldFadeColour(void)
{
    if (field_screen.tint.strength == tint_fade.goal) {
        tint_fade.goes_on = false;
        return;
    }
    if (step_is_due(&tint_fade)) {
        field_screen.tint.strength += field_screen.tint.strength < tint_fade.goal ? 1 : -1;
    }
}
