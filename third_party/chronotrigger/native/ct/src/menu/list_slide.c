/* list_slide.c: a list that slides up or down by a row: the runs of lines that show it on the way. */
#include "menu/menu_core.h"

ListSlide list_slide;

/* The rows as they are at rest, with one more at each end for the row that comes in. */
enum { ROW_LINES = 12, ROW_DOTS = 16, ROW_GAP = ROW_DOTS - ROW_LINES };
static LineRun rows_kept[LINE_RUNS];

/*
 * @routine C2:EB9B MenuListSlideStart
 * WHAT IT DOES: Gets a list ready to slide by a row, up or down as the pad was pressed.
 * HOW: Of the 16 dots of a row 12 are seen, so each row's scroll is 4 more than that of the row before. The row that
 * comes in is drawn behind the last: from below it follows that one, from above it is shown before the first.
 */
void MenuListSlideStart(void)
{
    enum { SPEED = 3, FRAMES = 4, HELD_WAIT = 5 };
    const RunList *now = &menu_lines[list_slide.lines].runs;
    unsigned rows = list_slide.rows;
    bool down = (pressed_directions & PRESSED_DOWN) != 0;

    slide_table_before = *now;
    for (unsigned row = 0; row < rows; row++) {
        rows_kept[1 + row] = now->run[list_slide.first_run + row];
    }
    rows_kept[0] = (LineRun){
        .lines = ROW_LINES, .value = { (s16)(rows_kept[1].value[0] + (s16)rows * ROW_DOTS + ROW_LINES) }
    };
    rows_kept[rows + 1] = (LineRun){ .lines = ROW_LINES, .value = { (s16)(rows_kept[rows].value[0] + ROW_GAP) } };

    list_slide.first_entry = down;
    list_slide.distance = 0;
    list_slide.step = down ? SPEED : -SPEED;
    list_slide.frames = FRAMES;
    if (button_repeat_wait == HELD_WAIT) {
        button_repeat_wait--;
    }
}

/*
 * @routine C2:EB1F MenuListSlideStep
 * WHAT IT DOES: Shows a sliding list at its present distance.
 * HOW: Of the first row only the lines are there that have not gone past, or have come in, and the last one has what is
 * left. One that has gone past wholly is not there any more.
 */
void MenuListSlideShow(void)
{
    RunList *to = &menu_lines[list_slide.lines].runs;
    const RunList *before = &slide_table_before;
    unsigned entry = list_slide.first_entry, at = list_slide.first_run;
    unsigned lines_first = list_slide.distance < 0 ? (unsigned)-list_slide.distance
                                                   : (unsigned)(ROW_LINES - list_slide.distance);

    if (lines_first == 0) {
        entry++;
        lines_first = ROW_LINES;
    }
    for (unsigned n = 0; n <= list_slide.rows && entry + n <= list_slide.rows + 1u && at < LINE_RUNS; n++) {
        LineRun run = rows_kept[entry + n];

        run.value[0] = (s16)(run.value[0] + list_slide.distance);
        run.lines = (u8)(n == 0 ? lines_first : n == list_slide.rows ? ROW_LINES - lines_first : ROW_LINES);
        if (run.lines != 0) {
            to->run[at++] = run;
        }
    }
    for (unsigned n = list_slide.first_run + list_slide.rows; n < before->count && at < LINE_RUNS; n++) {
        to->run[at++] = before->run[n];
    }
    to->count = (u8)at;
}

void MenuListSlideEnd(void)
{
    menu_lines[list_slide.lines].runs = slide_table_before;
}

/* The whole of it, for a screen that has nothing else to move meanwhile. The fourth step brings the list to rest, and
   that is not waited for: the wait of a held direction is over in the very next frame, which has to be one that reads
   the pad. While the list jumps from row to row it is at rest at once. */
Flow MenuListSlide(void)
{
    enum { BEGIN, SLIDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BEGIN:
        MenuListSlideStart();
        if (repeat_afresh) {
            list_slide.frames = 1;
        }
        step->at = SLIDING;
        /* fall through */
    case SLIDING:
        if (--list_slide.frames != 0) {
            list_slide.distance += list_slide.step;
            MenuListSlideShow();
            return flow_wait();
        }
        MenuListSlideEnd();
    }
    return flow_done();
}
