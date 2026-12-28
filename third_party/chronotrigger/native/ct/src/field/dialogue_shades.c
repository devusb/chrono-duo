/* dialogue_shades.c: the shaded ground of the dialogue window: a grey for each of its lines, light above the middle and
   dark below. */
#include "field/field_frame.h"

/*
 * @routine FD:D52D FieldMakeDialogueShades
 * WHAT IT DOES: What is mixed into one line of the window as far as it is open: the lightest grey at its top fades to
 *   nothing at the middle, then the darkness grows to its foot.
 * HOW: Half the window has eight shades of five lines each. A window that is not wide open yet shows the shades round
 *   the middle. Its last line, the frame's edge, has none.
 */
DialogueShade FieldDialogueShade(int line)
{
    enum { SHADES = 8, SHADE_LINES = DIALOGUE_OPEN_LINES / SHADES };
    int at = DIALOGUE_OPEN_LINES - dialogue.open_lines + line;

    if (line == 2 * dialogue.open_lines - 1) {
        return (DialogueShade){ 0 };
    }
    if (at < DIALOGUE_OPEN_LINES) {
        return (DialogueShade){ .strength = (u8)(SHADES - at / SHADE_LINES) };
    }
    return (DialogueShade){ .strength = (u8)((at - DIALOGUE_OPEN_LINES) / SHADE_LINES), .subtract = true };
}
