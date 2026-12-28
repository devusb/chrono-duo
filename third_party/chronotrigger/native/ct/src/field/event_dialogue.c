/*
 * event_dialogue.c: event commands that show a text in the dialogue window, with or without a choice of answers, and
 * wait until it has been read.
 *
 * While the window is in use, by this object or another, the command is looked at again each frame. A mark of the
 * object's own says that the text under way is its own: when the window is closed again and the mark is there, the text
 * has been read.
 */
#include "field/field_events.h"
#include "field/field_frame.h"

/*
 * @routine C0:3557 EventSetText
 * WHAT IT DOES: Command $B8: says which list the texts of this place are in. Without it an object that is to say
 *   something stays at that command for good.
 */
EventNext EventSetText(u16 at)
{
    dialogue.list = EventByte((u16)(at + 1));
    return event_go_on((u16)(at + 4));
}

/* A text can be shown, or the one that was shown has been read. */
static bool window_is_free(void)
{
    return dialogue.list != NO_DIALOGUE_LIST && dialogue.step == DIALOGUE_NONE;
}

static EventNext show_text(u16 at, DialoguePlace place)
{
    FieldObject *object = OBJECT_NOW;

    if (!window_is_free()) {
        return event_stop(at);
    }
    if (object->text_shown) {
        object->text_shown = false;
        return event_go_on((u16)(at + 2));
    }
    object->text_shown = true;
    FieldDialogueStart(EventByte((u16)(at + 1)), false, place);
    return event_stop(at);
}

/*
 * @routine C0:3570 EventShowText
 * WHAT IT DOES: Command $BB: shows a text in the window, whose place is left to the game.
 */
EventNext EventShowText(u16 at)
{
    return show_text(at, DIALOGUE_BY_GAME);
}

/*
 * @routine C0:35B5 EventShowTextTop
 * WHAT IT DOES: Command $C1: shows a text in the window at the top of the screen.
 */
EventNext EventShowTextTop(u16 at)
{
    return show_text(at, DIALOGUE_TOP);
}

/*
 * @routine C0:35FC EventShowTextBottom
 * WHAT IT DOES: Command $C2: shows a text in the window at the bottom of the screen.
 */
EventNext EventShowTextBottom(u16 at)
{
    return show_text(at, DIALOGUE_BOTTOM);
}

/*
 * @routine C0:3674 EventStartAsking
 * WHAT IT DOES: The common part of the commands for a text with a choice. The number of the answer is kept with the
 *   object, where the script can look at it.
 * HOW: The command's third byte has the lines the answers stand on, the last in bits 0 and 1, the first in bits 2 and
 *   3.
 */
static EventNext ask(u16 at, DialoguePlace place)
{
    FieldObject *object = OBJECT_NOW;
    u8 lines = EventByte((u16)(at + 2));

    if (!window_is_free()) {
        return event_stop(at);
    }
    if (object->text_shown) {
        object->text_shown = false;
        event_low_byte(&object->result, dialogue.answer);
        dialogue.choice = CHOICE_NONE;
        return event_go_on((u16)(at + 3));
    }
    object->text_shown = true;
    dialogue.last_line = lines & 3;
    dialogue.first_line = (lines >> 2) & 3;
    dialogue.choice = CHOICE_WANTED;
    FieldDialogueStart(EventByte((u16)(at + 1)), false, place);
    return event_stop(at);
}

/*
 * @routine C0:3643 EventAsk
 * WHAT IT DOES: Command $C0: shows a text with a choice of answers and waits for the player's.
 */
EventNext EventAsk(u16 at)
{
    return ask(at, DIALOGUE_BY_GAME);
}

/*
 * @routine C0:36AA EventAskTop
 * WHAT IT DOES: Command $C3: the same in the window at the top of the screen.
 */
EventNext EventAskTop(u16 at)
{
    return ask(at, DIALOGUE_TOP);
}

/*
 * @routine C0:36DD EventAskBottom
 * WHAT IT DOES: Command $C4: the same in the window at the bottom of the screen.
 */
EventNext EventAskBottom(u16 at)
{
    return ask(at, DIALOGUE_BOTTOM);
}
