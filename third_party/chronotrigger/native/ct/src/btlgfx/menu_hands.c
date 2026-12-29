/* menu_hands.c: what points at somebody in a battle: the marker over the member who chooses, and the hands at the
   targets and at those who take part in a combined technique. They are the first sprites of the picture. The hand in
   the list of the items and its arrows are letters of that window. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "data/btlgfx_figures_tables.h"
#include "data/items_tables.h"

static void add_sprite(int x, int y, u16 tile, bool hflip, bool vflip)
{
    if (menu_sprite_count < MENU_SPRITES) {
        menu_sprites[menu_sprite_count++] = (Sprite){
            .x = (s16)x, .y = (s16)y, .tile = tile, .palette = PALETTE_HANDS, .hflip = hflip, .vflip = vflip,
            .large = true, .shown = true
        };
    }
}

/* A hand stands so far to the left of the middle of a body. */
static void point_at(u8 fighter)
{
    enum { HAND = 0, LEFT_OF_BODY = 16 };

    if (fighter < FIGHTERS) {
        add_sprite(figure_mover(fighter)->x + figures[fighter].body_x - LEFT_OF_BODY,
                   figure_mover(fighter)->y + figures[fighter].body_y, HAND, false, false);
    }
}

/*
 * @routine C1:1115 BattleGfxMarkActiveMember
 * WHAT IT DOES: Puts the marker over the member whose window is active: a corner four times.
 */
void BattleGfxMarkActiveMember(void)
{
    enum { CORNER = 6, LEFT = -12, RIGHT = -4, UPPER = -36, LOWER = -12 };
    int x, y;

    menu_sprite_count = 0;
    if (!is_member(battle_menu.active)) {
        return;
    }
    x = figure_mover(battle_menu.active)->x;
    y = figure_mover(battle_menu.active)->y;
    add_sprite(x + LEFT, y + UPPER, CORNER, false, false);
    add_sprite(x + RIGHT, y + UPPER, CORNER, true, false);
    add_sprite(x + LEFT, y + LOWER, CORNER, false, true);
    add_sprite(x + RIGHT, y + LOWER, CORNER, true, true);
}

/* With a combined technique at the hand, hands point at all who take part in it. */
static void technique_hands(void)
{
    const TechniqueEntry *technique = technique_at_hand();

    if (technique == NULL || technique->number < FIRST_PAIR_TECHNIQUE || technique->number == TECHNIQUE_NONE
        || technique->partners[0] == FIGHTER_NONE) {
        BattleGfxMarkActiveMember();
        return;
    }
    menu_sprite_count = 0;
    point_at(battle_menu.active);
    for (unsigned n = 0; n < COUNT(technique->partners); n++) {
        point_at(technique->partners[n]);
    }
}

/* ---- the window of the items ---- */

/* The arrows say that the list goes on above and below. */
static void put_arrows(void)
{
    enum { COLUMN = 30, UPPER_ROW = 1, LOWER_ROW = 5 };
    u8 top = battle_menu.item_hand.top;

    put_letter(PAGE_ITEMS, UPPER_ROW, COLUMN, top == 0 ? LETTER_BLANK : LETTER_ARROW, TEXT_WHITE);
    put_letter(PAGE_ITEMS, LOWER_ROW, COLUMN, top >= LAST_ITEM_TOP ? LETTER_BLANK : LETTER_ARROW, TEXT_WHITE);
    window_text[PAGE_ITEMS][LOWER_ROW][COLUMN].vflip = true;
}

static void item_hand(void)
{
    ListPlace hand = battle_menu.item_hand, drawn = battle_menu.item_hand_drawn;
    unsigned columns = list_columns();

    if (hand.row == drawn.row && hand.top == drawn.top) {
        return;
    }
    for (unsigned row = 0; row < list_rows_in_view(); row++) {
        window_hand_away(PAGE_ITEMS, row / columns, HAND_COLUMN + row % columns * ITEMS_APART);
    }
    window_hand(PAGE_ITEMS, hand.row / columns, HAND_COLUMN + hand.row % columns * ITEMS_APART);
    put_arrows();
    battle_menu.item_hand_drawn = hand;
    BattleGfxShowWindowText(PAGE_ITEMS);
}

/* ---- the targets ---- */

/* The band names the enemy pointed at, with its hit points if a member can see them. Some are not told apart by their
   names, and are not named here. */
static void name_enemy(u8 fighter)
{
    u8 enemy = (u8)(fighter - FIRST_ENEMY);
    u8 subject;

    if (is_member(fighter) || fighter >= FIGHTERS) {
        return;
    }
    subject = enemy_names_hidden[enemy_figures[enemy].kind] != 0 ? HELP_NONE : fighter;
    if (enemy_life_shown && enemy_life_known[enemy]) {
        BattleGfxHelpMessage11(subject);
    } else {
        BattleGfxHelpMessage12(subject);
    }
}

/* When the hand has gone to somebody near the head or the foot, the windows make way to the other end. */
static void windows_make_way(int hand_line)
{
    enum { NEAR_HEAD = 0x2D, NEAR_FOOT = 0x9C };

    if (!battle_screen.windows_low_wanted && hand_line < NEAR_HEAD) {
        battle_screen.windows_low_wanted = true;
    } else if (battle_screen.windows_low_wanted && hand_line >= NEAR_FOOT) {
        battle_screen.windows_low_wanted = false;
    }
}

static void one_target(u8 target)
{
    battle_targets.named = target;
    point_at(target);
    if (battle_menu.level == LEVEL_COMMANDS) {
        name_enemy(target);
    }
    if (battle_targets.changed) {
        battle_targets.changed = false;
        if (battle_targets.one_only) {
            windows_make_way(figure_mover(target)->y + figures[target].body_y);
        }
    }
}

/* The hand at the first, the one that is aimed at, stands still. Those at the others flash, so that the two can be told
   apart: they come in threes, and every other three have theirs in one turn of the menu, the rest in the next. */
static void many_targets(void)
{
    enum { GROUP = 3 };

    point_at(battle_targets.shown[0]);
    for (unsigned n = 1; n < FIGHTERS; n++) {
        if ((n / GROUP % 2 != 0) == battle_targets.second_hands) {
            point_at(battle_targets.shown[n]);
        }
    }
    battle_targets.second_hands = !battle_targets.second_hands;
}

static void target_hands(void)
{
    if (battle_targets.nobody) {
        return;
    }
    if (battle_menu.level == LEVEL_TECHNIQUES) {
        BattleGfxClearTechHand();
        BattleGfxShowWindowText(PAGE_TECHNIQUES);
    }
    menu_sprite_count = 0;
    if (battle_targets.shown[1] == FIGHTER_NONE) {
        if (battle_targets.shown[0] < FIGHTERS) {
            one_target(battle_targets.shown[0]);
        }
        return;
    }
    many_targets();
}

/*
 * @routine C1:17DD BattleGfxMenuHands
 * WHAT IT DOES: Puts the hands of the battle's menu where they belong now, and forgets the buttons.
 * HOW: None without an active window. While a target is picked there is one at the fighter that is aimed at, and an
 *   enemy that is alone in that is named in the band; the others that would be hit have hands that flash. In the list
 *   of the techniques they are at those who would take part in a combined one, and the list of the items has its hand
 *   and arrows in its own text. Else the marker is over the active member.
 */
void BattleGfxMenuHands(void)
{
    if (!is_member(battle_menu.active)) {
        menu_sprite_count = 0;
    } else if (battle_targets.picking) {
        target_hands();
    } else if (battle_menu.level == LEVEL_TECHNIQUES) {
        technique_hands();
    } else {
        BattleGfxMarkActiveMember();
        if (battle_menu.level == LEVEL_ITEMS) {
            item_hand();
        }
    }
    battle_buttons.presses = 0;
}
