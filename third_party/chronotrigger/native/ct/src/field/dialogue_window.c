/*
 * dialogue_window.c: the course of the dialogue window: it opens, a text is written into it letter by letter, it waits
 * for the button or for a while, turns to the next page, lets an answer be chosen, and closes. How it looks is in
 * window_tile_map.c, choice_pointer.c, dialogue_shades.c and screen_lines.c.
 */
#include "data/field_scripts_tables.h"
#include "data/touch_texts.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "input/touch.h"
#include "menu/menu.h"

enum { LAST_LINE = DIALOGUE_LINES - 1, UNROLLED_A_FRAME = 4 };

static u8 touches_seen;                 /* touch_choice().number, when it was last looked at */

/* ---- a choice ---- */

/* The hand one line on or back; it goes round between the first and the last answer. */
static void move_hand(int way)
{
    int line = dialogue.hand_line + way;

    if (line > dialogue.last_line) {
        line = dialogue.first_line;
    } else if (line < dialogue.first_line) {
        line = dialogue.last_line;
    }
    dialogue.hand_line = (u8)line;
}

/* A finger moves the hand to the answer that it is on. True when it has been lifted there: that one is taken. */
static bool touch_moves_hand(void)
{
    TouchChoice touch = touch_choice();
    int answers = dialogue.last_line - dialogue.first_line + 1;
    bool taken = touch.number != touches_seen && touch.taken >= 0 && touch.taken < answers;

    touches_seen = touch.number;
    if (taken) {
        dialogue.hand_line = (u8)(dialogue.first_line + touch.taken);
    } else if (touch.on >= 0 && touch.on < answers) {
        dialogue.hand_line = (u8)(dialogue.first_line + touch.on);
    }
    return taken;
}

static void choose(void)
{
    if (touch_moves_hand()) {
        dialogue.choice = CHOICE_MADE;
    } else if (pad_pressed & BUTTON_DOWN) {
        move_hand(1);
    } else if (pad_pressed & BUTTON_UP) {
        move_hand(-1);
    } else if (buttons.held & WORK_CONFIRM) {
        dialogue.choice = CHOICE_MADE;
    }
}

/*
 * @routine C0:1ADF FieldMoveChoice
 * WHAT IT DOES: Moves the hand of a choice with the pad or a finger, and takes the answer. Before and after the choice
 *   the button only lets a waiting text go on.
 */
void FieldMoveChoice(void)
{
    if (dialogue.choice == CHOICE_OPEN) {
        choose();
        return;
    }
    if (dialogue.choice == CHOICE_MADE && dialogue.hand_line < DIALOGUE_LINES) {
        dialogue.answer = dialogue.hand_line;
        dialogue.hand_line = NO_HAND;
    }
    if (buttons.pressed & WORK_CONFIRM) {
        dialogue.wait = 0;
    }
}

/* ---- the text ---- */

/* The tiles of the line that is written. */
static void aim_at_line(void)
{
    dialogue.writer.canvas = (TextCanvas){
        .tiles = &field_over_tiles, .first = (u16)(FIELD_OVER_LETTERS + 2 * SCREEN_COLUMNS * dialogue.line),
        .row_apart = SCREEN_COLUMNS, .columns = SCREEN_COLUMNS
    };
}

/*
 * @routine C0:20F2 FieldStartText
 * WHAT IT DOES: Gets the text program going on a new text: one of the list that the place's script has named, or one of
 *   the field's own about a chest. The numbers that the text puts in are there already.
 */
static void start_text(void)
{
    u16 number = dialogue.text;
    const BlockSet *texts = dialogue.own_text
        ? &chest_texts : touch_text(&dialogue_texts[dialogue.list % DIALOGUE_LISTS], &number);

    aim_at_line();
    dialogue.writer.margin = TEXT_MARGIN_WINDOW;
    dialogue.writer.letters_a_step = 1;
    TextStart(&dialogue.writer, texts, number);
}

/* The text begins a new line, whose old letters go. */
static void start_line(unsigned line)
{
    dialogue.line = (u8)line;
    aim_at_line();
    TextCanvasClear(&dialogue.writer.canvas);
}

/* What the text's last stop asks for: the window waits, or goes on writing. */
static void obey_stop(void)
{
    enum { FRAMES_A_UNIT = 15 };
    const TextWriter *writer = &dialogue.writer;

    switch (writer->stop) {
    case TEXT_OVER:
    case TEXT_PAGE_WAITS:
    case TEXT_PAGE_WAITS_INDENTED:
    case TEXT_LINE_WAITS:
    case TEXT_LINE_WAITS_INDENTED:
        dialogue.wait = FOR_THE_BUTTON;
        dialogue.step = DIALOGUE_WAITS;
        break;
    case TEXT_PAGE_ENDS:
    case TEXT_PAGE_ENDS_INDENTED:
        dialogue.step = DIALOGUE_WAITS;
        break;
    case TEXT_PAUSE:
        if (writer->pause != 0) {
            dialogue.wait = writer->pause * FRAMES_A_UNIT;
        }
        dialogue.step = DIALOGUE_WAITS;
        break;
    case TEXT_LINE_ENDS:
    case TEXT_LINE_ENDS_INDENTED:
        if (dialogue.line == LAST_LINE) {
            dialogue.step = DIALOGUE_WAITS;
        }
        break;
    default:
        break;
    }
}

/*
 * @routine C0:2126 FieldWriteText
 * WHAT IT DOES: Writes the next letter of the text into the window and decides whether to go on or to wait.
 * HOW: If the last stop ended a line, a new one is started first, after the last line the first again. An ended text
 *   and most stops wait for the button, those within a page too that ask for it; others go right on to the next line,
 *   or stand for as long as the text says. A stop on the last line waits in any case, with the count it finds.
 */
static void write_text(void)
{
    u8 stop = dialogue.writer.stop;

    if (stop == TEXT_OVER || (stop == TEXT_PAUSE && dialogue.writer.pause == 0)) {
        return;
    }
    if (text_new_page(stop)) {
        start_line(0);
    } else if (text_new_line(stop)) {
        start_line(dialogue.line == LAST_LINE ? 0 : dialogue.line + 1u);
    }
    TextStep(&dialogue.writer);
    obey_stop();
}

/* ---- waiting ---- */

/* The text has waited long enough: what comes next depends on why it stopped. */
static void go_on_after_wait(void)
{
    u8 stop = dialogue.writer.stop;

    if (text_new_page(stop)) {
        dialogue.step = DIALOGUE_NEXT_PAGE;
    } else if (text_new_line(stop)) {
        dialogue.step = dialogue.line == LAST_LINE ? DIALOGUE_NEXT_PAGE : DIALOGUE_WRITES;
    } else if (stop == TEXT_PAUSE && dialogue.writer.pause != 0) {
        dialogue.step = DIALOGUE_WRITES;
    } else {
        dialogue.step = DIALOGUE_ROLLS_UP;
    }
}

/* The text stands still. When all of it is there a choice opens, and only its answer ends the wait. */
static void wait_with_text(void)
{
    if (dialogue.choice == CHOICE_OPEN) {
        return;
    }
    if (dialogue.choice == CHOICE_WANTED && dialogue.writer.stop == TEXT_OVER) {
        dialogue.hand_line = dialogue.first_line;
        dialogue.choice = CHOICE_OPEN;
        touches_seen = touch_choice().number;
        return;
    }
    if (dialogue.choice == CHOICE_MADE || dialogue.wait == 0) {
        go_on_after_wait();
    } else if (dialogue.wait != FOR_THE_BUTTON) {
        dialogue.wait--;
    }
}

/* ---- the window ---- */

/* The window appears, at the side that is asked for, or away from the speaker. One who has not been seen has no side: then
   it is the foot. */
static void place_window(void)
{
    enum { LOWER_HALF = 0x80 };

    dialogue.place = dialogue.place_wanted;
    if (dialogue.place == DIALOGUE_BY_GAME) {
        const FieldObject *speaker = dialogue.speaker < FIELD_OBJECTS ? &field_objects[dialogue.speaker] : NULL;

        dialogue.place = speaker != NULL && speaker->seen_y & LOWER_HALF ? DIALOGUE_TOP : DIALOGUE_BOTTOM;
    }
    dialogue.open_lines = 0;
    dialogue.line = 0;
    start_text();
}

/* Unrolls the window a little further. True when it is open. */
static bool unroll(void)
{
    int lines = dialogue.open_lines + UNROLLED_A_FRAME;

    dialogue.open_lines = (u8)(lines < DIALOGUE_OPEN_LINES ? lines : DIALOGUE_OPEN_LINES);
    return dialogue.open_lines == DIALOGUE_OPEN_LINES;
}

/* Rolls it up as far. False when nothing of it was left. */
static bool roll_up(void)
{
    if (dialogue.open_lines < UNROLLED_A_FRAME) {
        return false;
    }
    dialogue.open_lines -= UNROLLED_A_FRAME;
    return true;
}

/* The window and the hand are gone. What is asked for besides stays. */
static void close_window(void)
{
    dialogue.step = DIALOGUE_NONE;
    dialogue.place = 0;
    dialogue.open_lines = 0;
    dialogue.own_text = false;
}

/*
 * @routine C0:1F87 FieldRunTextWindow
 * WHAT IT DOES: One frame of the dialogue window: opening, writing, waiting, the next page, closing.
 * HOW: The window unrolls four lines a frame to each side of its middle, the text is written, and then the wait goes on
 *   until its count runs out or the button is pressed. If the text has more, the next line or a cleared window follows,
 *   else the window rolls up.
 */
void FieldRunTextWindow(void)
{
    switch ((DialogueStep)dialogue.step) {
    case DIALOGUE_NONE:
        break;
    case DIALOGUE_OPENS:
        WindowClearLetters();
        dialogue.step = DIALOGUE_UNROLLS;
        break;
    case DIALOGUE_UNROLLS:
        if (!dialogue_is_open()) {
            place_window();
        } else if (unroll()) {
            dialogue.step = DIALOGUE_WRITES;
            write_text();
        }
        break;
    case DIALOGUE_WRITES:
        write_text();
        break;
    case DIALOGUE_WAITS:
        wait_with_text();
        break;
    case DIALOGUE_NEXT_PAGE:
        WindowClearLetters();
        dialogue.line = LAST_LINE;      /* the text's next line is the first */
        dialogue.step = DIALOGUE_WRITES;
        break;
    case DIALOGUE_ROLLS_UP:
        if (!roll_up()) {
            close_window();
        }
        break;
    }
}

/* ---- for others ---- */

/* A text for the object whose turn it is; the leader speaks what the game itself says of a chest. */
void FieldDialogueStart(u8 text, bool own_text, DialoguePlace place)
{
    dialogue.text = text;
    dialogue.own_text = own_text;
    dialogue.place_wanted = (u8)place;
    dialogue.speaker = current_object;
    dialogue.hand_line = NO_HAND;
    if (!own_text) {
        dialogue.writer.item = (u8)event_variables[0];
    }
    dialogue.step = DIALOGUE_OPENS;
}

void FieldDialogueClose(void)
{
    close_window();
    dialogue.hand_line = NO_HAND;
}

void FieldDialogueAgain(void)
{
    dialogue.step = DIALOGUE_OPENS;
    dialogue.place = 0;
    dialogue.open_lines = 0;
    dialogue.hand_line = NO_HAND;
    if (dialogue.choice == CHOICE_OPEN) {
        dialogue.choice = CHOICE_WANTED;
    }
}
