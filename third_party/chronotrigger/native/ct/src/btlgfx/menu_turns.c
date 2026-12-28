/* menu_turns.c: the menu's turn, one frame in four, a round of the battle's display, and the line of those who may
   choose a command. */
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "sound/sound.h"

/* ---- who may choose ---- */

static void menu_sound(u8 sound)
{
    SoundRequest(SOUND_EFFECT_LOWER, sound, SOUND_MIDDLE, 0);
}

/*
 * @routine C1:1B55 BattleGfxHandSound
 * WHAT IT DOES: Plays the sound of the hand.
 */
void BattleGfxHandSound(void)
{
    enum { SOUND_HAND = 0 };

    menu_sound(SOUND_HAND);
}

/* The place in line; how many are in it if the member is not. */
static unsigned place_in_line(u8 member)
{
    unsigned place = 0;

    while (place < battle_menu.line_length && battle_menu.line[place] != member) {
        place++;
    }
    return place;
}

/* Those behind a place in line move up. */
static void leave_line(unsigned place)
{
    for (; place + 1 < battle_menu.line_length; place++) {
        battle_menu.line[place] = battle_menu.line[place + 1];
    }
    battle_menu.line_length--;
    battle_menu.line[battle_menu.line_length] = FIGHTER_NONE;
}

/*
 * @routine C1:1B19 BattleGfxQueueMember
 * WHAT IT DOES: A member's gauge is full: he takes his place at the end of the line of those who may choose, with the
 *   hand at the command he chose last, and there is a sound.
 */
void BattleGfxMayChoose(u8 member)
{
    enum { SOUND_READY = 0x42 };

    if (battle_menu.window_open[member] || place_in_line(member) != battle_menu.line_length) {
        return;
    }
    member_orders[member].menu = MENU_OPEN;
    battle_menu.line[battle_menu.line_length++] = member;
    battle_menu.line[battle_menu.line_length] = FIGHTER_NONE;
    battle_menu.command_hand[member] = battle_menu.command_kept[member];
    menu_sound(SOUND_READY);
}

/*
 * @routine C1:1B67 BattleGfxOpenNextWindow
 * WHAT IT DOES: Opens the command window of the first in line, with the list of techniques where it stood at the
 *   member's last choice. It becomes the active one if there was none.
 */
static void BattleGfxOpenNextWindow(void)
{
    u8 member = battle_menu.line[0];

    if (battle_menu.line_length == 0) {
        return;
    }
    leave_line(0);
    battle_menu.technique_hand[member] = battle_menu.technique_place_kept[member];
    battle_menu.window_open[member] = true;
    battle_menu.windows_open++;
    battle_menu.drawn = WINDOW_DRAW_AGAIN;
    if (!is_member(battle_menu.active)) {
        battle_menu.active = member;
    }
}

/* Whatever the active member was choosing is given up. */
static void give_menu_up(void)
{
    battle_menu.put_aside = false;
    battle_menu.panel_held = false;
    battle_menu.quick_attack = false;
    battle_menu.level = LEVEL_COMMANDS;
    battle_menu.item_hand_drawn = (ListPlace){ WINDOW_NONE, WINDOW_NONE };
    battle_targets.picking = false;
    battle_targets.hand = 0;
    battle_waits = false;
    battle_menu.active = first_open_window();
}

/*
 * @routine C1:1BAA BattleGfxRemoveMember
 * WHAT IT DOES: A member can no longer choose: he leaves the line, or his window is closed. Was it the active one, then
 *   the menu goes to the first that is still open.
 */
void BattleGfxMayNotChoose(u8 member)
{
    if (!battle_menu.window_open[member]) {
        unsigned place = place_in_line(member);

        if (place != battle_menu.line_length) {
            leave_line(place);
        }
        return;
    }
    battle_menu.window_open[member] = false;
    battle_menu.windows_open--;
    battle_menu.drawn = WINDOW_DRAW_AGAIN;
    if (member == battle_menu.active) {
        give_menu_up();
    }
    BattleGfxClearWindowLayer();
}

/* ---- the turns ---- */

/*
 * @routine C1:10E3 BattleGfxMenuStep
 * WHAT IT DOES: Gives the menu its turn if it is time for it: who opens, what is drawn, what the buttons do, and where
 *   the hands are.
 */
void BattleGfxMenuStep(void)
{
    if (!battle_menu.turn_waits) {
        return;
    }
    battle_menu.turn_waits = false;
    BattleGfxOpenNextWindow();
    BattleGfxDrawMenu();
    BattleGfxMenuButtons();
    BattleGfxMenuHands();
}

/*
 * @routine C1:10FA BattleGfxMenuAndEffectStep
 * WHAT IT DOES: The menu's turn while an action is played, and the screen's work.
 */
Flow BattleGfxMenuAndEffectStep(void)
{
    enum { MENU, SCREEN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case MENU:
        BattleGfxMenuStep();
        step->at = SCREEN;
        // fall through
    case SCREEN:
        if (BattleGfxScreenWork() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* Whoever tries to run where nobody can is told so, once in a battle. */
static void answer_escape(void)
{
    enum { HELP_NO_ESCAPE = 0x75 };

    if (escape_held_frames == 0 || (battle_request.setup & SETUP_NO_ESCAPE) == 0) {
        return;
    }
    escape_held_frames = 0;
    if (!escape_tried) {
        escape_tried = true;
        BattleGfxTechHelp(HELP_NONE);
        BattleGfxTechHelp(HELP_NO_ESCAPE);
    }
}

/*
 * @routine C1:106E BattleGfxFrame
 * WHAT IT DOES: One round of the battle's display, two frames long: the figures' pictures, the enemies' own walks and
 *   everybody's place, and the menu when it is time for it.
 */
Flow BattleGfxFrame(void)
{
    enum { BEGINS, FIRST_FRAME, SECOND_FRAME };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BEGINS:
        if (!defeat_shown) {
            figure_show.walks_held = false;
            answer_escape();
        }
        step->at = FIRST_FRAME;
        return flow_wait();
    case FIRST_FRAME:
        if (BattleGfxScreenWork() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxAnimate();
        BattleGfxEnemiesWander();
        BattleGfxFindAllBoxes();
        step->at = SECOND_FRAME;
        return flow_wait();
    case SECOND_FRAME:
        if (BattleGfxScreenWork() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMenuStep();
        BattleGfxEnemiesWander();
        BattleGfxFindAllBoxes();
    }
    return flow_done();
}
