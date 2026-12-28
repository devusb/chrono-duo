/*
 * battle_touch.c: a battle played by touch (input/touch_game.h).
 *
 * What the pad reaches with the hand is touched itself. A finger takes the hand along, and what is under it when it is
 * lifted is chosen; lifted beside everything it chooses nothing.
 *   commands   the command, in anybody's window. Whoever else has a window is touched too, on the field or on the line
 *              of the panel: then the menu is theirs. A touch on an enemy begins an attack with the hand at that one
 *   lists      the line. A finger that goes up or down takes the list along, and a quick one leaves it rolling
 *   targets    the enemy or the member, or the member's line. Where others stand in an area round the one that is aimed
 *              at, a touch only aims, so that the hands show who all of them are; one more on the same fighter, or the
 *              button for it, strikes. A group that is as it is wants a touch on any of it. A touch on the windows
 *              behind the choice gives it up and does what it does there
 *   the rest   a message that waits is read with a touch on its band, or anywhere while nobody has a window
 *
 * It leads the menu's own cursors and adds the button that says yes there to the presses. The menu's next turn, every
 * fourth frame, does the rest with its own sounds and rules (menu_input.c); until then no finger moves anything more.
 * Windows stand in the middle of the picture; whoever fights stands on the ground, which slides (field_slide_x).
 */
#include <stdlib.h>

#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "data/items_tables.h"
#include "input/pads.h"
#include "input/touch.h"

/* What the menu is at. One further down is left for those above it by going back. */
typedef enum TouchStage { AT_NOTHING, AT_COMMANDS, AT_TECHNIQUES, AT_ITEMS, AT_TARGETS } TouchStage;

enum { CELL = 8, LINES_IN_VIEW = WINDOW_LIST_LINES, NOWHERE = 0xFF };

/* ---- what the fingers have begun ---- */

enum { TRAIL = 4 };

typedef struct BattleFinger {
    u8 number;                          /* TouchPoint's */
    bool on;                            /* on the picture, or lifted and not dealt with yet */
    bool spent;                         /* it has done what it was for */
    bool reads;                         /* it is for the message in the band */
    u8 stage, member;                   /* TouchStage and whose menu it came down on */
    u8 aimed_before;                    /* who was aimed at then */
    u8 fighter;                         /* whom it means, as long as it stays where it came down */
    bool went;                          /* it does not */
    s16 from_column, from_line;
    s16 column, line;
    s16 moved;                          /* lines further down than where it came down */
    bool drags;                         /* it takes the list along */
    u8 from_top;                        /* the list's first line in view then */
    u8 frames;
    s16 trail[TRAIL];                   /* `moved` in the last frames, the newest first */
} BattleFinger;
static BattleFinger finger;

/* A list that goes on by itself behind a quick finger: 256ths of a dot. */
static struct { u8 stage; s32 speed, far; } roll;

/* What is done as soon as the menu is there: a touch on a place of its windows, or on a fighter. */
typedef struct Later {
    u8 left;                            /* frames; 0: nothing */
    u8 stage, member;
    u8 fighter;                         /* FIGHTER_NONE: the place */
    s16 column, line;
} Later;
static Later later;

static u16 asked;                       /* the buttons added here that the menu has not dealt with yet */
static u8 message_frames;               /* a message has been in the band for so long, and nothing will take it away */

/* As if it had just gone down on the pad. */
static void press(Buttons button)
{
    battle_buttons.presses |= button;
    asked |= button;
}

/* ---- the windows ---- */

static bool windows_there(void)
{
    return battle_screen.layout != LAYOUT_OPENING && battle_screen.layout != LAYOUT_CLOSING
        && battle_screen.layout != LAYOUT_LEAVING && battle_screen.layout != LAYOUT_NO_WINDOWS;
}

static TouchStage stage_now(void)
{
    if (!windows_there() || figure_show.battle_over || battle_menu.active >= MEMBERS) {
        return AT_NOTHING;
    }
    if (battle_targets.picking) {
        return AT_TARGETS;
    }
    return battle_menu.level == LEVEL_TECHNIQUES ? AT_TECHNIQUES
         : battle_menu.level == LEVEL_ITEMS ? AT_ITEMS : AT_COMMANDS;
}

static bool on_rows(s16 column, s16 line, s16 first, int lines)
{
    return column >= 0 && column < SCREEN_WIDTH && line >= first && line < first + lines;
}

static bool on_windows(s16 column, s16 line)
{
    return windows_there() && on_rows(column, line, battle_window_places().windows, WINDOW_LINES);
}

static bool on_band(s16 column, s16 line)
{
    return battle_screen.band_shown && windows_there()
        && on_rows(column, line, battle_window_places().band, BAND_WINDOW_LINES);
}

/* The lines of text in a window lie closer together than their cells do (screen_frame.c). */
enum { FIRST_TEXT_LINE = 19, TEXT_LINE = 12 };
static u8 text_line_at(s16 line)
{
    int row = line - battle_window_places().windows;
    int text = row < FIRST_TEXT_LINE ? 0 : 1 + (row - FIRST_TEXT_LINE) / TEXT_LINE;

    return (u8)(text < LINES_IN_VIEW ? text : LINES_IN_VIEW - 1);
}

/* The member whose command window this is, FIGHTER_NONE for none. Two beside each other share an edge, and it is the
   left one's. They are not shown while the panel is there to pick a target from a list's window. */
static u8 command_window_at(s16 column)
{
    enum { APART = 6 * CELL, WIDE = 7 * CELL };

    if (battle_menu.put_aside) {
        return FIGHTER_NONE;
    }
    for (u8 member = 0; member < MEMBERS; member++) {
        if (battle_menu.window_open[member] && column >= member * APART && column < member * APART + WIDE) {
            return member;
        }
    }
    return FIGHTER_NONE;
}

/* The member whose line of the panel this is: from the column on where the first of the numbers begins, however the
   gauges are shown. */
static u8 panel_member_at(s16 column, s16 line)
{
    enum { PARTY_LEFT = 13 * CELL };
    u8 member = text_line_at(line);

    return column >= PARTY_LEFT && figures[member].present ? member : FIGHTER_NONE;
}

/* ---- the fighters ---- */

/* How far a place is from a box, as a square; 0: on it. */
static int away_from(const Box *box, int column, int line)
{
    int across = column < box->left ? box->left - column : column > box->right ? column - box->right : 0;
    int down = line < box->top ? box->top - line : line > box->bottom ? line - box->bottom : 0;

    return across * across + down * down;
}

/* From what is seen of a fighter. An enemy may be a part of the place's own picture and have no sprites: then it is the
   box it stands in, and the spot where the hand points at it. */
static int away_from_fighter(u8 fighter, s16 column, s16 line)
{
    enum { LARGE = 16, BELOW = 8, HALF_SPOT = 8 };
    const BattleFigure *figure = &figures[fighter];
    int x = figure_mover(fighter)->x + figure->shift_x, y = figure_mover(fighter)->y + figure->shift_y;
    int at_x = column - field_slide_x - x, at_y = line - field_slide_y - y;
    const Box stands = { (s16)-figure->half_width, (s16)-figure->box_height, (s16)figure->half_width, BELOW };
    const Box spot = { (s16)(figure->body_x - HALF_SPOT), (s16)(figure->body_y - HALF_SPOT),
                       (s16)(figure->body_x + HALF_SPOT), (s16)(figure->body_y + HALF_SPOT) };
    int by_stand = away_from(&stands, at_x, at_y), by_spot = away_from(&spot, at_x, at_y);
    int least = 1 + (by_stand < by_spot ? by_stand : by_spot);

    for (unsigned n = 0; n < figure->sprite_count && figure->hiding == FIGURE_SEEN; n++) {
        const Sprite *part = &figure->sprites[n];
        const Box box = { part->x, part->y, (s16)(part->x + LARGE - 1), (s16)(part->y + LARGE - 1) };
        int away = away_from(&box, at_x, at_y);

        least = away < least ? away : least;
    }
    return least;
}

/* Which of these is nearest to a place of the picture; FIGHTER_NONE if all are far, or if a window lies over it. Of two
   that it is on it is the smaller one, and else the one in front. */
static u8 fighter_at(u16 which, s16 column, s16 line)
{
    enum { REACH = 16 };
    u8 found = FIGHTER_NONE;
    int least = REACH * REACH + 1;

    if (on_windows(column, line) || on_band(column, line)) {
        return FIGHTER_NONE;
    }
    for (u8 fighter = 0; fighter < FIGHTERS; fighter++) {
        int away = which >> fighter & 1 ? away_from_fighter(fighter, column, line) : least + 1;
        bool nearer = away < least;

        if (found != FIGHTER_NONE && away == least) {
            u8 size = figures[fighter].sprite_count, other = figures[found].sprite_count;

            nearer = size < other || (size == other && figure_mover(fighter)->y > figure_mover(found)->y);
        }
        if (nearer) {
            found = fighter;
            least = away;
        }
    }
    return found;
}

/* Whom the finger means. One that has not left its place stays on the fighter it came down on, however he walks. */
static u8 fighter_meant(u16 which)
{
    if (finger.went || finger.fighter == FIGHTER_NONE || !(which >> finger.fighter & 1)) {
        finger.fighter = fighter_at(which, finger.column, finger.line);
    }
    return finger.fighter;
}

/* The enemies that the hand can be put at (BattleGfxListFighters). */
static u16 enemies_there(void)
{
    u16 which = 0;

    for (u8 fighter = FIRST_ENEMY; fighter < FIGHTERS; fighter++) {
        const BattleFigure *figure = &figures[fighter];

        if (figure->present && figure->hiding != FIGURE_KEPT_BACK && !figure->is_out) {
            which |= (u16)(1u << fighter);
        }
    }
    return which;
}

/* The others who may be given a command. */
static u16 members_ready(void)
{
    u16 which = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if (battle_menu.window_open[member] && member != battle_menu.active) {
            which |= (u16)(1u << member);
        }
    }
    return which;
}

static bool is_ready(u8 member)
{
    return member < MEMBERS && (members_ready() >> member & 1) != 0;
}

/* ---- what has to wait for the menu ---- */

static void do_when_there(TouchStage stage, u8 fighter, s16 column, s16 line)
{
    enum { MOMENT = 60 };

    later = (Later){
        .left = MOMENT, .stage = (u8)stage, .member = battle_menu.active, .fighter = fighter,
        .column = column, .line = line
    };
}

/* ---- the commands ---- */

/* The menu goes to another member. The hand stays at the same command, or goes back to the one that each has kept, as
   it does for the pad. */
static void give_menu_to(u8 member)
{
    u8 before = battle_menu.active;

    if (battle_menu.keeps_command) {
        battle_menu.command_hand[before] = battle_menu.command_kept[before];
    } else {
        battle_menu.command_hand[member] = battle_menu.command_hand[before];
    }
    battle_menu.active = member;
    finger.member = member;
    BattleGfxHandSound();
}

static void put_command_hand(u8 command)
{
    u8 *hand = &battle_menu.command_hand[battle_menu.active];

    if (*hand != command) {
        *hand = command;
        battle_menu.command_hand_redraw = true;
        BattleGfxHandSound();
    }
}

/* An attack from the commands' own level, as the pad has a button of its own for it: the command that is kept for the
   next turn stays. The hand goes to that enemy once there is one. */
static void attack_enemy(u8 enemy)
{
    battle_menu.quick_attack = battle_menu.keeps_command;
    battle_menu.command_hand[battle_menu.active] = COMMAND_ATTACK;
    battle_menu.command_hand_redraw = true;
    press(BUTTON_A);
    do_when_there(AT_TARGETS, enemy, 0, 0);
}

/* A place on the panel and the command windows over it. */
static void touch_panel(s16 column, s16 line, bool chosen)
{
    u8 member = command_window_at(column);

    if (member == FIGHTER_NONE) {
        member = panel_member_at(column, line);
        if (chosen && is_ready(member)) {
            give_menu_to(member);
        }
        return;
    }
    if (member != battle_menu.active) {
        give_menu_to(member);
    }
    put_command_hand(text_line_at(line));
    if (chosen) {
        battle_menu.quick_attack = false;       /* one begun by a touch on an enemy may have been given up */
        press(BUTTON_A);
    }
}

static void touch_commands(bool lifted)
{
    u8 fighter;

    if (on_windows(finger.column, finger.line)) {
        touch_panel(finger.column, finger.line, lifted);
        return;
    }
    fighter = fighter_meant(members_ready() | enemies_there());
    if (!lifted || fighter == FIGHTER_NONE) {
        return;
    }
    if (is_member(fighter)) {
        give_menu_to(fighter);
    } else {
        attack_enemy(fighter);
    }
}

/* ---- the lists ---- */

typedef struct TouchList {
    ListPlace *place;
    u8 columns;                         /* entries on a line */
    u8 scroll;                          /* what ListPlace.top changes by from line to line */
    u8 top, last_top;                   /* lines; last_top 0: all of it is in the window */
    s16 second_column, right;           /* where the second entry of a line begins, and where the entries end */
} TouchList;

/* The first line in view when the last item is on the last one. The list has room for more behind it, which the pages
   go to. */
static u8 last_items_top(unsigned columns, unsigned top)
{
    enum { LAST_SCROLL = 0xFA };
    unsigned lines = 0, last;

    for (unsigned place = 0; place < BATTLE_ITEMS; place++) {
        if (battle_items[place].count != 0) {
            lines = place / columns + 1;
        }
    }
    last = lines > LINES_IN_VIEW ? lines - LINES_IN_VIEW : 0;
    last = last > LAST_SCROLL / columns ? LAST_SCROLL / columns : last;
    return (u8)(last > top ? last : top);
}

static TouchList list_of(TouchStage stage)
{
    enum { COSTS_LEFT = 21 * CELL, SECOND_TECHNIQUE = 11 * CELL, SECOND_ITEM = 15 * CELL };
    TouchList list = { .columns = (u8)list_columns() };

    if (stage == AT_TECHNIQUES) {
        unsigned lines = (technique_list_length[battle_menu.active] + list.columns - 1u) / list.columns;

        list.place = &battle_menu.technique_hand[battle_menu.active];
        list.scroll = 1;
        list.top = list.place->top;
        list.last_top = (u8)(lines > LINES_IN_VIEW ? lines - LINES_IN_VIEW : 0);
        list.second_column = SECOND_TECHNIQUE;
        list.right = COSTS_LEFT;
    } else {
        list.place = &battle_menu.item_hand;
        list.scroll = list.columns;
        list.top = list.place->top / list.scroll;
        list.last_top = last_items_top(list.columns, list.top);
        list.second_column = SECOND_ITEM;
        list.right = SCREEN_WIDTH;
    }
    return list;
}

/* The hand's rows count the entries in view. Whether it can stop at one when `top` is the first line. */
static bool hand_may_stop(TouchStage stage, const TouchList *list, unsigned top, unsigned row)
{
    unsigned entry = top * list->columns + row;

    if (stage == AT_ITEMS) {
        return entry < BATTLE_ITEMS;
    }
    return entry < technique_list_length[battle_menu.active] && technique_line_stops_hand(battle_menu.active, entry);
}

/* The entry that the hand stands at can be chosen. */
static bool has_entry(TouchStage stage, const TouchList *list)
{
    unsigned entry = list->top * list->columns + list->place->row;

    if (stage == AT_ITEMS) {
        return battle_items[entry].count != 0;
    }
    return technique_list[battle_menu.active][entry].line == LINE_TECHNIQUE;
}

/* The row nearest to the hand's at which it can stop when `top` is the first line in view; NOWHERE. */
static u8 row_for_hand(TouchStage stage, const TouchList *list, unsigned top)
{
    int rows = LINES_IN_VIEW * list->columns, row = list->place->row;

    for (int far = 0; far < rows; far++) {
        if (row - far >= 0 && hand_may_stop(stage, list, top, (unsigned)(row - far))) {
            return (u8)(row - far);
        }
        if (row + far < rows && hand_may_stop(stage, list, top, (unsigned)(row + far))) {
            return (u8)(row + far);
        }
    }
    return NOWHERE;
}

/* The list goes to a line, or as near to it as the hand finds a place. */
static void move_list(TouchStage stage, const TouchList *list, int top)
{
    top = top < 0 ? 0 : top > list->last_top ? list->last_top : top;
    for (; top != list->top; top += top < list->top ? 1 : -1) {
        u8 row = row_for_hand(stage, list, (unsigned)top);

        if (row == NOWHERE) {
            continue;
        }
        *list->place = (ListPlace){ .row = row, .top = (u8)(top * list->scroll) };
        if (stage == AT_ITEMS) {
            battle_menu.item_window_redraw = true;      /* the techniques are written anew in every turn */
        }
        BattleGfxHandSound();
        return;
    }
}

/* The hand goes to the entry at a place of the window. False when there is none. */
static bool lead_in_list(TouchStage stage, const TouchList *list, s16 column, s16 line)
{
    unsigned row;

    if (!on_windows(column, line) || column >= list->right) {
        return false;
    }
    row = text_line_at(line) * list->columns + (list->columns > 1 && column >= list->second_column);
    if (!hand_may_stop(stage, list, list->top, row)) {
        return false;
    }
    if (list->place->row != row) {
        list->place->row = (u8)row;
        BattleGfxHandSound();
    }
    return true;
}

static void touch_entry(TouchStage stage, s16 column, s16 line, bool chosen)
{
    TouchList list = list_of(stage);

    if (lead_in_list(stage, &list, column, line) && chosen && has_entry(stage, &list)) {
        press(BUTTON_A);
    }
}

/* How fast the finger was when it was lifted: 256ths of a dot a frame, more is further down. */
static s32 finger_speed(void)
{
    int frames = finger.frames - 1 < TRAIL - 1 ? finger.frames - 1 : TRAIL - 1;

    return frames <= 0 ? 0 : (finger.trail[0] - finger.trail[frames]) * 256 / frames;
}

/* The finger takes the list along, a line for each it goes itself. */
static void drag_list(TouchStage stage, const TouchList *list, bool lifted)
{
    enum { QUICK = 2 * 256 };
    int far = -finger.moved, lines = (far + (far < 0 ? -TEXT_LINE / 2 : TEXT_LINE / 2)) / TEXT_LINE;

    move_list(stage, list, finger.from_top + lines);
    if (lifted && abs(finger_speed()) >= QUICK) {
        roll.stage = (u8)stage;
        roll.speed = -finger_speed();
        roll.far = 0;
    }
}

static void touch_list(TouchStage stage, bool lifted)
{
    enum { BEGINS = 8 };
    TouchList list = list_of(stage);

    if (!finger.drags && list.last_top != 0 && abs(finger.moved) >= BEGINS
        && on_windows(finger.from_column, finger.from_line)) {
        finger.drags = true;
        finger.from_top = list.top;
    }
    if (finger.drags) {
        drag_list(stage, &list, lifted);
    } else if (on_windows(finger.column, finger.line)) {
        touch_entry(stage, finger.column, finger.line, lifted);
    } else if (lifted) {
        u8 member = fighter_meant(members_ready());

        if (member != FIGHTER_NONE) {
            do_when_there(AT_COMMANDS, member, 0, 0);
        }
    }
}

static void stop_rolling(void)
{
    roll.speed = roll.far = 0;
}

static void roll_list(TouchStage stage)
{
    enum { LINE = TEXT_LINE * 256, SLOWEST = 64, SLOWS = 24 };
    TouchList list;
    int lines;

    if (roll.speed == 0) {
        return;
    }
    if (roll.stage != stage) {
        stop_rolling();
        return;
    }
    list = list_of(stage);
    roll.far += roll.speed;
    roll.speed -= roll.speed / SLOWS;
    lines = roll.far / LINE;
    roll.far -= lines * LINE;
    if (lines != 0) {
        move_list(stage, &list, list.top + lines);
    }
    if (abs(roll.speed) < SLOWEST || (roll.speed < 0 ? list.top == 0 : list.top == list.last_top)) {
        stop_rolling();
    }
}

/* The menu turns the pages of the items itself, by the buttons that the controls beside the windows stand for. The
   techniques have no pages there, so theirs are turned here. */
static void turn_technique_page(void)
{
    u16 page = battle_buttons.presses & pad_touched(0) & (BUTTON_L | BUTTON_R);
    TouchList list;

    if (page != BUTTON_L && page != BUTTON_R) {     /* both together are to run */
        return;
    }
    battle_buttons.presses &= (u16)~page;
    list = list_of(AT_TECHNIQUES);
    move_list(AT_TECHNIQUES, &list, list.top + (page == BUTTON_L ? LINES_IN_VIEW : -LINES_IN_VIEW));
}

/* ---- the targets ---- */

/* The kinds of reach that are aimed at an enemy and strike whoever else stands in an area by him (target_groups.c). For
   them BattleTargets.found has those in the area, and the hand's place counts the enemies there are. */
enum {
    REACH_LINE = 0x0B, REACH_BAND = 0x0C, REACH_LINE_FROM_ROBO = 0x0D, REACH_ROW = 0x0F, REACH_AROUND_ENEMY = 0x12,
    REACH_WIDE_AROUND_ENEMY = 0x1A
};

typedef enum AimWay {
    AIM_ONE,                            /* one of those in `found` */
    AIM_AREA,
    AIM_FIXED                           /* whoever is shown, and nobody else */
} AimWay;

static AimWay aim_way(void)
{
    if (battle_targets.one_only) {
        return AIM_ONE;
    }
    switch (battle_targets.kind & REACH_KIND) {
    case REACH_LINE:
    case REACH_BAND:
    case REACH_LINE_FROM_ROBO:
    case REACH_ROW:
    case REACH_AROUND_ENEMY:
    case REACH_WIDE_AROUND_ENEMY:
        return AIM_AREA;
    default:
        return AIM_FIXED;
    }
}

static u16 all_in(const u8 list[FIGHTERS + 1])
{
    u16 which = 0;

    for (unsigned n = 0; n < FIGHTERS; n++) {
        if (list[n] < FIGHTERS) {
            which |= (u16)(1u << list[n]);
        }
    }
    return which;
}

/* The hand's place for a fighter; NOWHERE if it cannot go there. */
static u8 hand_place_of(u8 fighter)
{
    u8 place = 0;

    if (aim_way() == AIM_ONE) {
        while (place < FIGHTERS && battle_targets.found[place] != fighter) {
            place++;
        }
        return place < FIGHTERS ? place : NOWHERE;
    }
    if (aim_way() != AIM_AREA || fighter >= FIGHTERS || !(enemies_there() >> fighter & 1)) {
        return NOWHERE;
    }
    for (u8 other = FIRST_ENEMY; other < fighter; other++) {
        place += enemies_there() >> other & 1;
    }
    return place;
}

static u8 aimed_at(void)
{
    for (u8 fighter = 0; fighter < FIGHTERS && battle_targets.picking; fighter++) {
        if (hand_place_of(fighter) == battle_targets.hand) {
            return fighter;
        }
    }
    return FIGHTER_NONE;
}

static void aim_at(u8 fighter)
{
    u8 place = hand_place_of(fighter);

    if (place != NOWHERE && place != battle_targets.hand) {
        battle_targets.hand = place;
        battle_targets.changed = true;
        BattleGfxHandSound();
    }
}

/* Those whom a touch can mean. */
static u16 targets_there(void)
{
    switch (aim_way()) {
    case AIM_ONE:
        return all_in(battle_targets.found);
    case AIM_AREA:
        return enemies_there();
    case AIM_FIXED:
        break;
    }
    return all_in(battle_targets.shown);
}

/* A touch on the windows behind the choice: it is given up, and what is touched there is done. */
static void touch_behind(s16 column, s16 line)
{
    if (battle_menu.level == LEVEL_COMMANDS) {
        u8 member = panel_member_at(column, line);

        if (command_window_at(column) != FIGHTER_NONE) {
            do_when_there(AT_COMMANDS, FIGHTER_NONE, column, line);
        } else if (is_ready(member)) {
            do_when_there(AT_COMMANDS, member, 0, 0);
        }
    } else {
        do_when_there(battle_menu.level == LEVEL_ITEMS ? AT_ITEMS : AT_TECHNIQUES, FIGHTER_NONE, column, line);
    }
}

static void touch_targets(bool lifted)
{
    u16 which = targets_there();
    u8 fighter;

    if (on_windows(finger.column, finger.line)) {
        bool panel = battle_menu.level == LEVEL_COMMANDS && command_window_at(finger.column) == FIGHTER_NONE;

        fighter = panel ? panel_member_at(finger.column, finger.line) : FIGHTER_NONE;
        if (fighter == FIGHTER_NONE || !(which >> fighter & 1)) {
            if (lifted) {
                touch_behind(finger.column, finger.line);
            }
            return;
        }
    } else {
        fighter = fighter_meant(which);
    }
    if (fighter == FIGHTER_NONE) {
        fighter = fighter_meant(members_ready());
        if (lifted && fighter != FIGHTER_NONE) {
            do_when_there(AT_COMMANDS, fighter, 0, 0);
        }
        return;
    }
    aim_at(fighter);
    if (lifted && (aim_way() != AIM_AREA || fighter == finger.aimed_before)) {
        press(BUTTON_A);
    }
}

/* ---- the message ---- */

/* It waits to be read: its first 16 frames no button takes it away, and never the one that says that the party has got
   away. An explanation, and what an enemy says, go by themselves. */
static bool message_waits(void)
{
    enum { LISTENS_AFTER = 16 };

    return message_frames >= LISTENS_AFTER && escape_effort == 0;
}

static void count_message(void)
{
    if (!battle_screen.band_shown || message_band.timed) {
        message_frames = 0;
    } else if (message_frames != UINT8_MAX) {
        message_frames++;
    }
}

/* ---- once a frame ---- */

/* What the finger is doing now. A finger belongs to what it came down on: when something else has come under it, it
   does nothing more. False when there is none, or none that counts. */
static bool follow_finger(TouchStage stage)
{
    enum { STAYS = 8 };                 /* dots */
    TouchPoint now = touch_point();

    if (now.number != finger.number) {
        finger = (BattleFinger){
            .number = now.number, .on = true, .spent = roll.speed != 0, .stage = (u8)stage,
            .member = battle_menu.active, .aimed_before = aimed_at(), .fighter = FIGHTER_NONE,
            .from_column = now.column, .from_line = now.line,
            .reads = battle_screen.band_shown && (stage == AT_NOTHING || on_band(now.column, now.line))
        };
        stop_rolling();
        later.left = 0;
    }
    if (now.given_up) {
        finger.on = false;
    }
    if (!finger.on) {
        return false;
    }
    finger.column = now.column;
    finger.line = now.line;
    finger.moved = now.moved;
    finger.went = finger.went || abs(now.column - finger.from_column) > STAYS
        || abs(now.line - finger.from_line) > STAYS;
    if (now.held) {
        for (unsigned n = TRAIL - 1; n > 0; n--) {
            finger.trail[n] = finger.trail[n - 1];
        }
        finger.trail[0] = now.moved;
        finger.frames += finger.frames != UINT8_MAX;
    }
    if (finger.stage != stage || (stage != AT_NOTHING && finger.member != battle_menu.active)) {
        finger.spent = true;
    }
    return true;
}

static void act(TouchStage stage, bool lifted)
{
    switch (stage) {
    case AT_COMMANDS:
        touch_commands(lifted);
        break;
    case AT_TECHNIQUES:
    case AT_ITEMS:
        touch_list(stage, lifted);
        break;
    case AT_TARGETS:
        touch_targets(lifted);
        break;
    case AT_NOTHING:
        break;
    }
}

/* Back, a step in each turn of the menu, until it is where the touch was meant for. */
static void do_later(TouchStage stage)
{
    if (later.left == 0) {
        return;
    }
    if (later.member != battle_menu.active || stage == AT_NOTHING) {
        later.left = 0;
        return;
    }
    later.left--;
    if (stage > later.stage) {
        press(BUTTON_B);
        return;
    }
    if (stage < later.stage) {
        return;
    }
    later.left = 0;
    if (stage == AT_TARGETS) {
        aim_at(later.fighter);
    } else if (stage == AT_COMMANDS && later.fighter == FIGHTER_NONE) {
        touch_panel(later.column, later.line, true);
    } else if (stage == AT_COMMANDS) {
        if (is_ready(later.fighter)) {
            give_menu_to(later.fighter);
        }
    } else {
        touch_entry(stage, later.column, later.line, true);
    }
}

/* The menu has not had its turn since something was pressed here, or does not know yet what can be used. */
static bool menu_is_behind(TouchStage stage)
{
    return asked != 0 || (stage == AT_TECHNIQUES && !battle_menu.techniques_checked);
}

/* Whoever holds Run wants to be gone: an open list, for which the battle may stand still, is left for it, and does not
   turn a page when the finger is lifted. */
static bool leaves_to_run(TouchStage stage)
{
    const u16 both = BUTTON_L | BUTTON_R;

    if ((pad_touched(0) & both) != both) {
        return false;
    }
    battle_buttons.presses &= (u16)~both;
    if (stage <= AT_COMMANDS) {
        return false;
    }
    press(BUTTON_B);
    return true;
}

void BattleTouchStep(void)
{
    TouchStage stage = stage_now();
    bool there, held;

    if (battle_screen.demo) {
        return;
    }
    count_message();
    asked &= battle_buttons.presses;
    if (touch_spot_held(SPOT_NEXT) && (asked & BUTTON_A) == 0) {
        battle_buttons.presses &= (u16)~BUTTON_A;       /* it is for the message, and not for the menu too */
    }
    there = follow_finger(stage);
    held = touch_point().held;
    if (there && (finger.reads || finger.spent)) {
        if (finger.reads && message_waits()) {
            battle_buttons.held |= BUTTON_A;
        }
        finger.on = held;
        there = false;
    }
    if (menu_is_behind(stage)) {
        return;                         /* a finger that is lifted meanwhile counts then */
    }
    if (leaves_to_run(stage)) {
        return;
    }
    do_later(stage);
    if (there && asked == 0) {
        act(stage, !held);
        finger.on = held;
    }
    roll_list(stage);
    if (stage == AT_TECHNIQUES) {
        turn_technique_page();
    }
}

/* ---- what there is beside the windows ---- */

/* While an action is shown running rests, but whoever holds the button need not let go of it. */
static bool may_run(void)
{
    return !no_escape && (battle_request.setup & SETUP_NO_ESCAPE) == 0 && !defeat_shown && !figure_show.battle_over
        && escape_effort == 0;
}

static u64 stage_spots(TouchStage stage)
{
    switch (stage) {
    case AT_TECHNIQUES:
    case AT_ITEMS:
        return SPOT_BIT(SPOT_BACK)
             | (list_of(stage).last_top != 0 ? SPOT_BIT(SPOT_PAGE_UP) | SPOT_BIT(SPOT_PAGE_DOWN) : 0);
    case AT_TARGETS:
        return SPOT_BIT(SPOT_BACK) | (aim_way() != AIM_ONE ? SPOT_BIT(SPOT_DONE) : 0);
    case AT_COMMANDS:
    case AT_NOTHING:
        break;
    }
    return 0;
}

/* The lines between the windows and the band, also while the band is not shown, so that the buttons stay where they
   are when it comes. */
static void say_free_lines(TouchGame *say)
{
    WindowPlaces places = battle_window_places();

    if (battle_screen.windows_low) {
        say->free_from = (s16)(places.band + BAND_WINDOW_LINES);
        say->free_to = places.windows;
    } else {
        say->free_from = (s16)(places.windows + WINDOW_LINES);
        say->free_to = places.band;
    }
}

/*
 * WHAT IT DOES: Says what the controls beside the picture can do in the battle now.
 * HOW: Before the windows are open, when they have closed, and in the battle behind the title, there is nothing to
 *   choose, and a touch anywhere is a button.
 */
TouchGame BattleTouchGame(void)
{
    TouchGame say = { .layout = TOUCH_WATCH, .leader = game.march[0] & 7 };
    bool opens_or_closes = battle_screen.layout == LAYOUT_OPENING || battle_screen.layout == LAYOUT_CLOSING
                        || battle_screen.layout == LAYOUT_LEAVING;

    if (battle_screen.demo || battle_screen.stage != STAGE_WHOLE || opens_or_closes) {
        return say;
    }
    say.layout = TOUCH_BATTLE;
    say.done_confirms = true;
    say.spots = stage_spots(stage_now());
    if (message_waits()) {              /* its place is the one of the button that says yes */
        say.spots = (say.spots & ~SPOT_BIT(SPOT_DONE)) | SPOT_BIT(SPOT_NEXT);
    }
    if (may_run()) {
        say.spots |= SPOT_BIT(SPOT_RUN);
    }
    if (windows_there() && BattleGfxWindowsStandStill()) {
        say.spots |= SPOT_BIT(SPOT_MOVE);
    }
    say_free_lines(&say);
    return say;
}
