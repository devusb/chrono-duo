/* equip_opening.c: how the parts of the equipment screen open and close: windows that glide in and out, with their
   shading. */
#include "menu/menu_gear.h"

enum {
    WINDOW_COLUMN = 2, WINDOW_COLUMNS = 12,     /* the windows at the left */
    SCREEN_WINDOW_COLUMNS = 28,         /* and the one with the help over the whole width */
    CHOICE_LINES = 6,                   /* which of menu_lines says what shows where */
    LINES_GLIDING = 0x65,
    WINDOW_IN_PLACE = 255,              /* the scroll of SHIFTS_FIRST where its window stands still */
    GLIDE_STEP = 6, GLIDE_FRAMES = 24, FRAMES_A_ROW = 8, ROW_LINES = GLIDE_STEP * FRAMES_A_ROW,
    MARGIN_LINES = 16, WINDOWS_LINES = 192      /* above the characters' windows, and those themselves */
};

static void shift_windows(ShiftRow row, s16 scroll)
{
    MenuShiftColumns(row, false, WINDOW_COLUMN, WINDOW_COLUMNS, SHOW_1 | SHOW_2, scroll);
}

/* ---- the list ---- */

/* The list's window and the help's as they are on the way. */
typedef struct ListGlide { s16 list, help; } ListGlide;
enum { HELP_RUN = 3, BEFORE_HELP_RUN = 2 };     /* of slide_table: the lines of the help's window, and those over it */

/*
 * @routine C2:A518 MenuEquipListStep
 * WHAT IT DOES: One step of the list's window gliding in or out, and with it the lines in which the help's window is
 * seen.
 */
static void MenuEquipListStep(ListGlide *glide, int by)
{
    glide->list = (s16)(glide->list + by);
    glide->help = (s16)(glide->help + by);
    shift_windows(SHIFTS_FIRST, glide->list);
    MenuShiftColumns(SHIFTS_SECOND, false, WINDOW_COLUMN, SCREEN_WINDOW_COLUMNS, SHOW_2, glide->help);
    slide_table.run[BEFORE_HELP_RUN].lines -= by;
    slide_table.run[HELP_RUN].lines += by;
    menu_lines[CHOICE_LINES].runs = slide_table;
    menu_lines_on = LINES_GLIDING;
    scroll_bar_off = true;
}

enum { LIST_STEP = 4, HELP_LINES_SEEN = 32 };

/*
 * @routine C2:A4AF MenuEquipListIn
 * WHAT IT DOES: Lets the window with the list of things glide up, and the help's window in from below.
 */
Flow MenuEquipListIn(void)
{
    enum { BEGIN, GLIDING };
    enum { HELP_AWAY = 0x2F, LINES_BEFORE = 112 };
    ListGlide *glide;
    FlowStep *step = FLOW_ENTER(glide);

    if (step->at == BEGIN) {
        MenuCommandsRun(LIST_EQUIP_LIST_GLIDES);
        MenuShow(SHOW_LAYER_2_SCREEN);
        MenuShow(SHOW_LAYER_1_LOWER);
        *glide = (ListGlide){ .list = WINDOW_IN_PLACE, .help = HELP_AWAY };
        slide_table.run[BEFORE_HELP_RUN].lines = LINES_BEFORE;
        slide_table.run[HELP_RUN] = (LineRun){ .lines = 0, .value = { SCROLL_SHIFTS_SECOND } };
        step->at = GLIDING;
    }
    MenuEquipListStep(glide, LIST_STEP);
    return slide_table.run[HELP_RUN].lines < HELP_LINES_SEEN ? flow_wait() : flow_done();
}

/*
 * @routine C2:A697 MenuEquipListOut
 * WHAT IT DOES: Lets the window with the list of things glide out, the way it came in.
 */
static Flow MenuEquipListOut(void)
{
    enum { BEGIN, GLIDING };
    enum { LIST_OPEN = 0x11F, HELP_OPEN = 0x4F };
    ListGlide *glide;
    FlowStep *step = FLOW_ENTER(glide);

    if (step->at == BEGIN) {
        MenuCommandsRun(LIST_EQUIP_PLACES_AGAIN);
        MenuShow(SHOW_LAYER_1_TEXT);
        MenuShow(SHOW_LAYER_2_SCREEN);
        *glide = (ListGlide){ .list = LIST_OPEN, .help = HELP_OPEN };
        step->at = GLIDING;
    }
    MenuEquipListStep(glide, -LIST_STEP);
    return slide_table.run[HELP_RUN].lines != 0 ? flow_wait() : flow_done();
}

/*
 * @routine C2:A64D MenuEquipCloseList
 * WHAT IT DOES: Closes the list of things and goes back to the four places.
 * HOW: The character's values are drawn as they are now, for he may wear something else, and with them how few hit
 * points are few. Then the window glides out and the list is shown beside the places.
 */
Flow MenuEquipCloseList(void)
{
    enum { BEGIN, GLIDING };
    enum { LINES_OPEN = 0x45 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BEGIN:
        MenuShowMemberValues();
        MenuCountLowHitPoints();
        MenuDrawMemberWindow(menu_at(LAYER_1, 0, 0));
        MenuEquipMarkPlace();
        step->at = GLIDING;
        /* fall through */
    case GLIDING:
        if (MenuEquipListOut() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        MenuEquipPreviewList();
        MenuEquipHandPlaces(false);
        MenuShiftColumns(SHIFTS_FIRST, false, WINDOW_COLUMN, WINDOW_COLUMNS, SHOW_2, WINDOW_IN_PLACE);
        menu_lines[CHOICE_LINES].runs = slide_table_before;
        menu_lines_on = LINES_OPEN;
    }
    return flow_done();
}

/* ---- the characters ---- */

/* What shows where below the margin, written anew in each frame: strips of lines, each with its row of columns. */
static void add_strip(unsigned lines, s16 shifts)
{
    RunList *runs = &menu_lines[CHOICE_LINES].runs;

    if (lines != 0) {
        runs->run[runs->count++] = (LineRun){ .lines = (u8)lines, .value = { shifts } };
    }
}

static void begin_strips(void)
{
    menu_lines[CHOICE_LINES].runs.count = 0;
    add_strip(MARGIN_LINES, SCROLL_TOP);
}

/* The windows on their way: the scroll of the two that are seen, and the heights of the strips. */
typedef struct MemberGlide {
    s16 places, member;                 /* the places' windows, and the character's */
    u8 member_step;                     /* lines a frame that the character's goes, now */
    u8 change;                          /* the frame in which it begins, or comes to a stand */
    u8 frames;
    u8 member_lines, gap_lines, places_lines;   /* of the strips, from the top down */
} MemberGlide;

/*
 * @routine C2:A7B7 MenuEquipUpStep
 * @routine C2:AA19 MenuAddStrip
 * @routine C2:AA23 MenuAddStripPart
 * WHAT IT DOES: One frame of the chosen window gliding up, with the places' windows coming from below: up to four
 * strips and the rest of the screen.
 */
static void MenuEquipUpStep(MemberGlide *glide)
{
    enum { ALL_LINES = WINDOWS_LINES + MARGIN_LINES, MOST_PLACES_LINES = WINDOWS_LINES - ROW_LINES };
    bool gap_closes = false;

    glide->places += GLIDE_STEP;
    glide->member += glide->member_step;
    shift_windows(SHIFTS_FIRST, glide->places);
    shift_windows(SHIFTS_SECOND, glide->member);

    if (glide->places_lines < MOST_PLACES_LINES) {
        glide->places_lines += GLIDE_STEP;
        gap_closes = glide->gap_lines != 0;
    }
    if (gap_closes) {
        glide->gap_lines -= GLIDE_STEP;
    } else {
        glide->member_lines -= GLIDE_STEP;
    }
    begin_strips();
    add_strip(glide->member_lines, SCROLL_SHIFTS_SECOND);
    add_strip(glide->gap_lines, SCROLL_SHIFTS_THIRD);
    add_strip(glide->places_lines, SCROLL_SHIFTS_FIRST);
    add_strip(ALL_LINES - glide->member_lines - glide->gap_lines - glide->places_lines, SCROLL_SHIFTS_THIRD);
}

/*
 * @routine C2:A71E MenuEquipMemberUp
 * WHAT IT DOES: Lets the chosen character's window glide up to the first place while the others leave.
 * HOW: 24 frames. The lower the window stood the sooner it moves: for the eight frames of each row it has to go it is
 * moved, the rest of the time it stands still and only the others go.
 */
Flow MenuEquipMemberUp(void)
{
    enum { BEGIN, GLIDING };
    enum { PLACES_AWAY = WINDOW_IN_PLACE - GLIDE_FRAMES * GLIDE_STEP };
    MemberGlide *glide;
    FlowStep *step = FLOW_ENTER(glide);

    if (step->at == BEGIN) {
        MenuCommandsRun(LIST_EQUIP_ONE_MEMBER);
        MenuShow(SHOW_LAYER_1_LOWER);
        MenuShow(SHOW_LAYER_2_LOWER);
        *glide = (MemberGlide){
            .places = PLACES_AWAY, .member = SCROLL_TOP,
            .change = (u8)(FRAMES_A_ROW * (MEMBERS_IN_SIGHT - member_cursor)),
            .member_lines = WINDOWS_LINES - ROW_LINES, .gap_lines = ROW_LINES
        };
        shift_windows(SHIFTS_FIRST, glide->places);
        scroll_bar_off = true;
        step->at = GLIDING;
        return flow_wait();
    }
    cursor_hidden = true;
    MenuEquipUpStep(glide);
    menu_lines_on = LINES_GLIDING;
    glide->frames++;
    if (glide->frames >= glide->change) {
        glide->member_step = GLIDE_STEP;
    }
    return glide->frames < GLIDE_FRAMES ? flow_wait() : flow_done();
}

/*
 * @routine C2:A970 MenuEquipDownStep
 * WHAT IT DOES: One frame of the character's window gliding back, and the places' windows with it.
 */
static void MenuEquipDownStep(MemberGlide *glide)
{
    glide->places -= GLIDE_STEP;
    glide->member -= glide->member_step;
    glide->member_lines += GLIDE_STEP;
    shift_windows(SHIFTS_FIRST, glide->places);
    shift_windows(SHIFTS_SECOND, glide->member);
}

static void down_strips(const MemberGlide *glide)
{
    begin_strips();
    add_strip(glide->member_lines, SCROLL_SHIFTS_SECOND);
    add_strip(WINDOWS_LINES - glide->member_lines, SCROLL_SHIFTS_FIRST);
    add_strip(MARGIN_LINES, SCROLL_SHIFTS_THIRD);
}

/*
 * @routine C2:A85C MenuEquipMemberDown
 * WHAT IT DOES: Lets the character's window glide back to its row while the others come again.
 * HOW: All three windows are drawn, with the chosen one shifted so that it still stands at the first place. Then the
 * way up is gone backwards in 24 frames.
 */
Flow MenuEquipMemberDown(void)
{
    enum { BEGIN, GLIDING };
    enum { NAME_ROW_OF_PLACES = 9, LINE_ROWS = 2 };
    MemberGlide *glide;
    FlowStep *step = FLOW_ENTER(glide);

    if (step->at == BEGIN) {
        MenuCommandsRun(LIST_EQUIP_MEMBERS);
        MenuFillBox(menu_at(LAYER_1, WINDOW_COLUMN, NAME_ROW_OF_PLACES), WINDOW_COLUMNS, LINE_ROWS, (Cell){ 0 });
        MenuDrawMembers();
        MenuMarkMember();
        MenuShiftsOff(SHIFTS_SECOND, false);
        MenuShow(SHOW_LAYER_1_LOWER);
        MenuShow(SHOW_LAYER_1_TEXT);
        *glide = (MemberGlide){
            .places = WINDOW_IN_PLACE, .member = (s16)(ROW_LINES * member_cursor + SCROLL_TOP),
            .member_step = member_cursor != 0 ? GLIDE_STEP : 0, .change = (u8)(FRAMES_A_ROW * member_cursor),
            .member_lines = ROW_LINES
        };
        shift_windows(SHIFTS_FIRST, glide->places);
        shift_windows(SHIFTS_SECOND, glide->member);
        down_strips(glide);
        scroll_bar_off = true;
        menu_lines_on = LINES_GLIDING;
        step->at = GLIDING;
        return flow_wait();
    }
    cursor_hidden = true;
    MenuEquipDownStep(glide);
    down_strips(glide);
    menu_lines_on = LINES_GLIDING;
    glide->frames++;
    if (glide->frames >= glide->change) {
        glide->member_step = 0;
    }
    return glide->frames < GLIDE_FRAMES ? flow_wait() : flow_done();
}
