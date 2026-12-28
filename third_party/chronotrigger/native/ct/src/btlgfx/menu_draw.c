/* menu_draw.c: what the menu shows at its present level: the panel with the command windows, or the window of the
   techniques with what the one at the hand would cost. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_figures.h"
#include "data/btlgfx_windows_tables.h"

/* The panel with its windows: the whole of it when another window has become the active one, else what changes. */
static void draw_commands(void)
{
    if (battle_menu.active != battle_menu.drawn) {
        battle_menu.drawn = battle_menu.active;
        BattleGfxClearWindowLayer();
        BattleGfxDrawPanel();
    } else {
        BattleGfxRefreshPanel();
        if (battle_menu.command_hand_redraw) {
            BattleGfxPlaceCommandHand();
        }
    }
    if (battle_menu.active == FIGHTER_NONE) {
        BattleGfxClearWindowLayer();
    }
    BattleGfxShowWindowText(PAGE_PANEL);
    BattleGfxShowWindowFrame();
}

/* ---- the techniques ---- */

enum { SIDE_COLUMN = 21, SIDE_CELLS = 9, POINTS_COLUMN = 24, STROKE_COLUMN = 27, COST_COLUMN = 29 };

const TechniqueEntry *technique_at_hand(void)
{
    if (!is_member(battle_menu.active) || battle_menu.technique >= TECHNIQUE_ENTRIES) {
        return NULL;
    }
    return &technique_menu[battle_menu.active][battle_menu.technique];
}

static void find_technique_at_hand(void)
{
    ListPlace hand = battle_menu.technique_hand[battle_menu.active];
    unsigned line = hand.top * list_columns() + hand.row;

    battle_menu.technique = TECHNIQUE_NONE;
    if (line < TECHNIQUE_ENTRIES && technique_list[battle_menu.active][line].line == LINE_TECHNIQUE) {
        battle_menu.technique = technique_list[battle_menu.active][line].entry;
    }
}

/* "MP", and in each member's line the magic points that are there. */
static void put_side(void)
{
    for (unsigned row = 0; row < WINDOW_ROWS; row++) {
        window_letters(PAGE_TECHNIQUES, row, SIDE_COLUMN, technique_window_side[row], SIDE_CELLS, TEXT_WHITE);
    }
    for (unsigned member = 0; member < MEMBERS; member++) {
        unsigned row = 2 * member + 1;
        NumberLetters points;

        if (!figures[member].present) {
            put_letter(PAGE_TECHNIQUES, row, STROKE_COLUMN, LETTER_BLANK, TEXT_WHITE);
            continue;
        }
        points = BattleGfxTwoDigits(fighters[member].mp);
        BattleGfxBlankZeros(&points);
        window_letters(PAGE_TECHNIQUES, row, POINTS_COLUMN, &points.digits[2], 2, TEXT_WHITE);
    }
}

/* Beside them what the technique at the hand takes from each. A number below ten stands where the tens would. */
static void put_costs(const TechniqueEntry *technique)
{
    for (unsigned member = 0; member < MEMBERS && technique != NULL; member++) {
        NumberLetters cost;

        if (technique->costs[member] == COST_NONE) {
            continue;
        }
        cost = BattleGfxTwoDigits(technique->costs[member]);
        if (cost.digits[2] == LETTER_ZERO) {
            cost.digits[2] = cost.digits[3];
            cost.digits[3] = LETTER_BLANK;
        }
        window_letters(PAGE_TECHNIQUES, 2 * member + 1, COST_COLUMN, &cost.digits[2], 2, TEXT_WHITE);
    }
}

static void draw_techniques(void)
{
    u8 row = battle_menu.technique_hand[battle_menu.active].row;

    BattleGfxBuildTechList();
    BattleGfxCheckTechs();
    find_technique_at_hand();
    put_side();
    put_costs(technique_at_hand());
    BattleGfxClearTechHand();
    if (!battle_targets.picking && row < list_rows_in_view()) {
        window_hand(PAGE_TECHNIQUES, row / list_columns(), HAND_COLUMN + row % list_columns() * TECHNIQUES_APART);
    }
    if (battle_menu.explains) {
        BattleGfxTechHelp(technique_at_hand() == NULL ? HELP_NONE : technique_at_hand()->number);
    }
    BattleGfxShowWindowText(PAGE_TECHNIQUES);
    if (battle_menu.frame_wanted) {
        window_frame_put(FRAME_TECHNIQUES);
        battle_menu.frame_wanted = false;
    }
}

/*
 * @routine C1:0C2D BattleGfxDrawMenu
 * WHAT IT DOES: Draws what the menu shows at its present level.
 * HOW: The commands: the whole panel when the active window has changed, else its numbers, and the hand if it is asked
 *   for. The techniques: the lines in view, each member's magic points and what the technique at the hand would cost,
 *   the hand unless a target is picked, and the explanation if the player wants it. The items are drawn when their
 *   window opens and when their list moves.
 */
void BattleGfxDrawMenu(void)
{
    if (battle_menu.level == LEVEL_COMMANDS) {
        draw_commands();
    } else if (battle_menu.level == LEVEL_TECHNIQUES && is_member(battle_menu.active)) {
        draw_techniques();
    }
}
