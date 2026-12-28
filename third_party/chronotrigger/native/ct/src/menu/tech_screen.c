/* tech_screen.c: the technique screen itself: drawing and leaving it, and the hand on the list of techniques. */
#include "menu/menu_party.h"
#include "menu/menu_tech.h"

/*
 * @routine C2:B6AE MenuTechMarkKind
 * WHAT IT DOES: Marks which kind of technique the list shows: the signs of the three are dull but for the chosen one's.
 */
void MenuTechMarkKind(void)
{
    enum { COLUMN = 18, ROW = 3, WIDTH = 10, SIGN_APART = 4, SIGN_WIDTH = 2, DULL = 0x15, BRIGHT = 0x11 };

    MenuTextLineAttributes(menu_at(LAYER_1, COLUMN, ROW), WIDTH, DULL);
    MenuTextLineAttributes(menu_at(LAYER_1, COLUMN + tech_kind * SIGN_APART, ROW), SIGN_WIDTH, BRIGHT);
}

/* ---- the panel and the screen ---- */

/*
 * @routine C2:B8DA MenuTechDraw
 * WHAT IT DOES: Draws the techniques' panel for the first screen: the characters and the three kinds.
 * HOW: Whoever was remembered and is not in the party any more is the first again.
 */
void MenuTechDraw(void)
{
    enum { USABLE = 32, NEXT = 48, SIGNS_BRIGHT = 64, SIGNS_DULL = 80, HALF = 4, WHOLE = 8 };
    u8 last_scroll = members_shown_count > PARTY ? members_shown_count - PARTY : 0;

    MenuCommandsRun(LIST_TECH_SCREEN);
    if (tech_member_cursor >= party_count) {
        tech_member_cursor = 0;
    }
    if (tech_member_scroll > last_scroll) {
        tech_member_scroll = last_scroll;
    }
    MenuFigureColours();
    MenuFiguresTaskStart();
    MenuTechDrawMembers();
    MenuTechMarkKind();
    for (unsigned half = 0; half < WHOLE; half += HALF) {
        MenuColours(USABLE + half, menu_second_letter_colours, HALF);
        MenuColours(NEXT + half, menu_low_colours, HALF);
    }
    MenuColours(SIGNS_BRIGHT, menu_technique_colours, WHOLE);
    MenuColours(SIGNS_DULL, menu_second_technique_colours, WHOLE);
    menu_lines_on = TECH_LINES_PANEL;
    MenuBuildWindowShading();
    MenuShow(SHOW_LAYER_1_TEXT);
    MenuShow(SHOW_LAYER_2_SCREEN);
}

/*
 * @routine C2:B960 MenuTechClose
 * WHAT IT DOES: Makes the panel out of the technique screen when that is left.
 */
void MenuTechClose(void)
{
    menu_lines_on = TECH_LINES_PANEL;
    MenuFiguresTaskStart();
    MenuCommandsRun(LIST_TECH_CLOSED);
    MenuShow(SHOW_LAYER_1_TEXT);
}

/*
 * @routine C2:B979 MenuTechOpen
 * WHAT IT DOES: Opens the technique screen out of its panel, with the hand on the characters.
 * HOW: What was shown last is forgotten, so that everything is drawn. The techniques of three that take an accessory
 * are known while somebody wears it.
 */
void MenuTechOpen(void)
{
    enum { WORN = 0x80 };

    MenuCommandsRun(LIST_TECH_CHOOSE);
    menu_cursor = tech_member_cursor + TECH_MEMBER_PLACES;
    place_and_member_before = NO_ROW;
    help_text_anew = true;
    menu_lines_on = TECH_LINES_SCREEN;
    MenuMarkWornAccessories();
    for (unsigned n = 0; n < TRIPLES_WITH_STONES; n++) {
        tech_known[first_tech_of((u8)(TECH_GROUPS - TRIPLES_WITH_STONES + n))] = (game.accessories_worn[n] & WORN) != 0;
    }
    MenuShiftsOff(SHIFTS_SECOND, false);
    MenuShiftsOff(SHIFTS_SECOND, true);
    MenuShiftsOff(SHIFTS_THIRD, false);
    MenuShiftsOff(SHIFTS_THIRD, true);
    MenuTechPanelsRest();
    MenuStartScrollBar();
    MenuCursorShow();
    MenuShow(SHOW_LAYER_2_SCREEN);
    MenuShow(SHOW_LAYER_3_SCREEN);
}

/* ---- the hand on the list ---- */

/*
 * @routine C2:B72F MenuTechListScroll
 * WHAT IT DOES: Takes the list on by a row when the hand wants to leave it: gets the glide ready. False: the list ends
 * here, and nothing happens.
 * HOW: The row that comes in is written behind the last one. While the list jumps from row to row the glide is over at
 * once.
 */
static bool MenuTechListScroll(void)
{
    enum { LINES_OF_LIST = 6, FIRST_RUN = 1, COLUMN = 18, NEW_ROW = 24 };
    bool down = (pressed_directions & PRESSED_DOWN) != 0;

    if (down ? tech_list_scroll >= list_last_top : tech_list_scroll == 0) {
        return false;
    }
    list_slide.lines = LINES_OF_LIST;
    list_slide.first_run = FIRST_RUN;
    list_slide.rows = TECH_ROWS_IN_SIGHT;
    MenuListSlideStart();
    if (repeat_afresh) {
        list_slide.frames = 1;
    }
    tech_list_scroll += down ? 1 : -1;
    MenuTechWriteRow(menu_at(LAYER_1, COLUMN, NEW_ROW),
                     tech_list[tech_list_scroll + (down ? TECH_ROWS_IN_SIGHT - 1 : 0)]);
    MenuShow(SHOW_LAYER_1_TEXT);
    MenuCursorSound();
    return true;
}

/* A frame of the glide, in which the arrows go on by a position. False: the list has come to its place, and the hand is
   free again. */
static bool glide(void)
{
    list_slide.distance += list_slide.step;
    scroll_bar_position += list_slide.step > 0 ? 1 : -1;
    if (--list_slide.frames == 0) {
        MenuListSlideEnd();
        return false;
    }
    MenuListSlideShow();
    return true;
}

static void draw_at_scroll(void)
{
    scroll_bar_position = tech_list_scroll * TECH_BAR_POSITIONS;
    MenuTechListWrite();
}

/*
 * @routine C2:B6D3 MenuTechListStep
 * WHAT IT DOES: Moves the hand on the list of techniques, behind MenuReadButtons: by pages, by rows, and with the list
 * at its edges. Then shows what the one under it costs, who takes part and what it does.
 */
Flow MenuTechListStep(void)
{
    enum { MOVE, GLIDE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == MOVE) {
        member_row = tech_member_row();
        (void)MenuCopyChosenMember();
        list_top = tech_list_scroll;
        if (MenuPageList()) {
            tech_list_scroll = list_top;
            draw_at_scroll();
        } else if (MenuListEdge() && MenuTechListScroll()) {
            step->at = GLIDE;
        }
    }
    if (step->at == GLIDE) {
        if (glide()) {
            return flow_wait();
        }
        draw_at_scroll();
    }
    tech_first_cursor = menu_cursor;
    if (menu_cursor != cursor_before) {
        MenuCursorSound();
    }
    MenuTechShowPartners();
    MenuTechExplain();
    MenuTechShowMark();
    MenuShow(SHOW_LAYER_3_SCREEN);
    return flow_done();
}
