/* target_groups.c: finding whom an attack, a technique or an item can go to, by its reach: a list of those who can be
   chosen, and those of them whom the hands point at. */
#include <string.h>

#include "battle/battle_party.h"
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "input/pads.h"

/* ---- lists ---- */

/*
 * @routine C1:27C5 BattleGfxCloseListGap
 * WHAT IT DOES: If the first place of a list is empty, moves the others up by one.
 */
void BattleGfxCloseListGap(u8 list[FIGHTERS + 1])
{
    if (list[0] == FIGHTER_NONE) {
        memmove(&list[0], &list[1], FIGHTERS);
        list[FIGHTERS] = FIGHTER_NONE;
    }
}

/*
 * @routine C1:27AD BattleGfxPutMiddleFirst
 * WHAT IT DOES: Puts the fighter that an area was laid by at the front of the list, which was kept free, if he is of
 *   the side that is looked for. If he is not, the others move up.
 */
void BattleGfxPutMiddleFirst(u8 list[FIGHTERS + 1], u8 fighter)
{
    if (is_enemy(fighter) != search_area.of_members) {
        list[0] = fighter;
    }
    BattleGfxCloseListGap(list);
}

/*
 * @routine C1:27D9 BattleGfxEmptyTargets
 * WHAT IT DOES: Empties both lists of targets: those that can be chosen and those pointed at.
 */
void BattleGfxEmptyTargets(void)
{
    memset(battle_targets.found, FIGHTER_NONE, sizeof battle_targets.found);
    memset(battle_targets.shown, FIGHTER_NONE, sizeof battle_targets.shown);
}

/*
 * @routine C1:27E8 BattleGfxTakeAllTargets
 * WHAT IT DOES: Points at all targets of the list, as a group.
 */
static void BattleGfxTakeAllTargets(void)
{
    battle_targets.whole_group = true;
    memcpy(battle_targets.shown, battle_targets.found, sizeof battle_targets.shown);
}

/* How many can be chosen (BattleGfxIsListEmpty, C1:282D). */
static unsigned targets_found(void)
{
    unsigned count = 0;

    while (battle_targets.found[count] != FIGHTER_NONE) {
        count++;
    }
    return count;
}

/* ---- one side or both ---- */

typedef enum Taken { TAKES_ONE, TAKES_ALL } Taken;

/*
 * @routine C1:2045 BattleGfxListFighters
 * WHAT IT DOES: Lists the fighters from `first` up to `end` that can be chosen, and points at the one at the hand's
 *   place or at all of them.
 * HOW: One counts if he is there, not held back, not out, and takes part. Reach 4 takes those who are out too. The
 *   member who chooses is the first in the list, the others follow by their numbers.
 */
static void BattleGfxListFighters(unsigned first, unsigned end, Taken taken)
{
    enum { REACH_EVEN_IF_OUT = 4 };
    bool even_if_out = (battle_targets.kind & 0x7F) == REACH_EVEN_IF_OUT;
    unsigned found = 1;

    for (unsigned n = first; n < end; n++) {
        const BattleFigure *figure = &figures[n];

        if (!figure->present || figure->hiding == FIGURE_KEPT_BACK || (figure->is_out && !even_if_out)
            || (n < MEMBERS && member_sits_out[n])) {
            continue;
        }
        if (n == battle_targets.member) {
            battle_targets.found[0] = (u8)n;
        } else {
            battle_targets.found[found++] = (u8)n;
        }
    }
    BattleGfxCloseListGap(battle_targets.found);
    if (taken == TAKES_ALL) {
        BattleGfxTakeAllTargets();
    } else if (battle_targets.hand < FIGHTERS) {
        battle_targets.shown[0] = battle_targets.found[battle_targets.hand];
    }
}

/*
 * @routine C1:203A BattleGfxTargetOneMember
 * WHAT IT DOES: Reach: one member of the party.
 */
static void BattleGfxTargetOneMember(void)
{
    battle_targets.one_only = true;
    BattleGfxListFighters(0, MEMBERS, TAKES_ONE);
}

/*
 * @routine C1:209A BattleGfxTargetParty
 * WHAT IT DOES: Reach: the whole party.
 */
static void BattleGfxTargetParty(void)
{
    BattleGfxListFighters(0, MEMBERS, TAKES_ALL);
}

/*
 * @routine C1:20A9 BattleGfxTargetOneEnemy
 * WHAT IT DOES: Reach: one enemy.
 */
static void BattleGfxTargetOneEnemy(void)
{
    battle_targets.one_only = true;
    BattleGfxListFighters(FIRST_ENEMY, FIGHTERS, TAKES_ONE);
}

/*
 * @routine C1:20B6 BattleGfxTargetEnemies
 * WHAT IT DOES: Reach: all enemies.
 */
static void BattleGfxTargetEnemies(void)
{
    BattleGfxListFighters(FIRST_ENEMY, FIGHTERS, TAKES_ALL);
}

/*
 * @routine C1:20C6 BattleGfxTargetEveryone
 * WHAT IT DOES: Reach: everyone on the field.
 */
static void BattleGfxTargetEveryone(void)
{
    BattleGfxListFighters(0, FIGHTERS, TAKES_ALL);
}

/* ---- certain members ---- */

/*
 * @routine C1:20D6 BattleGfxTargetSelf
 * WHAT IT DOES: Reach: the member who chooses.
 */
static void BattleGfxTargetSelf(void)
{
    battle_targets.found[0] = battle_targets.shown[0] = battle_targets.member;
}

/*
 * @routine C1:20E0 BattleGfxTargetFallen
 * WHAT IT DOES: Reach: one member who has fallen.
 */
static void BattleGfxTargetFallen(void)
{
    unsigned found = 0;

    battle_targets.one_only = true;
    for (unsigned member = 0; member < MEMBERS; member++) {
        if (figures[member].present && !member_sits_out[member]
            && (fighters[member].states[ROW_FALLEN] & STATE_FALLEN) != 0) {
            battle_targets.found[found++] = (u8)member;
        }
    }
    if (battle_targets.hand < FIGHTERS) {
        battle_targets.shown[0] = battle_targets.found[battle_targets.hand];
    }
}

/*
 * @routine C1:213A BattleGfxTargetCharacter, C1:2136 BattleGfxTargetAyla, C1:2163 BattleGfxTargetFrog
 * WHAT IT DOES: Reach: a certain character, wherever in the party. Nobody, if that one is not there or takes no part.
 */
static void BattleGfxTargetCharacter(CharacterNumber character)
{
    battle_targets.one_only = true;
    for (unsigned member = MEMBERS; member-- > 0;) {
        if (figures[member].present && !member_sits_out[member] && member_figures[member].character == character) {
            battle_targets.found[0] = battle_targets.shown[0] = (u8)member;
            return;
        }
    }
}

/* ---- areas ---- */

enum { HALF_WIDTH_OF_LINE = 2, NEAR_ENEMY = 9, NEAR_MEMBER = 16, FAR_ROUND = 25 };

/* A character's place in the party, or FIGHTER_NONE. */
static u8 place_of_character(CharacterNumber character)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (figures[member].present && member_figures[member].character == character) {
            return member;
        }
    }
    return FIGHTER_NONE;
}

/*
 * @routine C1:27FA BattleGfxHandForward, C1:2814 BattleGfxHandBack
 * WHAT IT DOES: The enemy that an area is laid by: lists the enemies, and lets the buttons move the hand to the next or
 *   the one before, from the last on to the first. FIGHTER_NONE if there is none.
 */
static u8 choose_enemy(void)
{
    enum { FORWARD = BUTTON_RIGHT | BUTTON_UP, BACK = BUTTON_LEFT | BUTTON_DOWN };
    unsigned count;

    BattleGfxTargetOneEnemy();
    battle_targets.one_only = false;
    battle_targets.shown[0] = FIGHTER_NONE;
    count = targets_found();
    if (count == 0) {
        return FIGHTER_NONE;
    }
    if (battle_targets.hand >= count) {
        battle_targets.hand = 0;
    }
    if ((battle_buttons.presses & FORWARD) != 0) {
        BattleGfxHandSound();
        battle_targets.hand = (u8)((battle_targets.hand + 1u) % count);
    } else if ((battle_buttons.presses & BACK) != 0) {
        BattleGfxHandSound();
        battle_targets.hand = (u8)((battle_targets.hand + count - 1u) % count);
    }
    return battle_targets.found[battle_targets.hand];
}

/* Lays an area over the enemies and takes all whom it holds. */
static void take_area(SearchArea area)
{
    search_area = area;
    BattleGfxEmptyTargets();
    switch ((AreaShape)area.shape) {
    case AREA_LINE:
        BattleGfxFindInLine(battle_targets.found);
        break;
    case AREA_CIRCLE:
        BattleGfxFindInCircle(battle_targets.found);
        break;
    case AREA_TRIANGLE:
        BattleGfxFindInTriangle(battle_targets.found);
        break;
    case AREA_ROW:
        BattleGfxFindInRow(battle_targets.found);
        break;
    }
    BattleGfxTakeAllTargets();
}

/*
 * @routine C1:2169 BattleGfxTargetLine, C1:21AF BattleGfxTargetLineFromRobo, C1:2203 BattleGfxTargetBand
 * WHAT IT DOES: Reach: a line from a member through an enemy and all who stand on it, 16 dots to either side; a band
 *   ends at the enemy. Nobody, if the member is not there.
 */
static void target_line(u8 member, bool ends_at_enemy)
{
    u8 enemy = choose_enemy();

    take_area((SearchArea){
        .shape = AREA_LINE, .fighters = { member, enemy }, .size = HALF_WIDTH_OF_LINE, .ends_at_second = ends_at_enemy
    });
}

/*
 * @routine C1:224B BattleGfxTargetAroundSelf, C1:22A4 BattleGfxTargetAroundRobo, C1:22D3 BattleGfxTargetAroundMagus
 * @routine C1:225F BattleGfxTargetAroundEnemy
 * WHAT IT DOES: Reach: the enemies near a member, or an enemy and those near it.
 */
static void target_around(u8 middle, u8 size)
{
    take_area((SearchArea){ .shape = AREA_CIRCLE, .fighters = { middle }, .size = size });
}

/*
 * @routine C1:22F5 BattleGfxTargetRow
 * WHAT IT DOES: Reach: an enemy and all that stand at about its height.
 */
static void BattleGfxTargetRow(void)
{
    take_area((SearchArea){ .shape = AREA_ROW, .fighters = { choose_enemy() } });
}

/*
 * @routine C1:2329 BattleGfxTargetTriangle
 * WHAT IT DOES: Reach: the enemies inside the triangle that the three members stand in.
 */
static void BattleGfxTargetTriangle(void)
{
    take_area((SearchArea){ .shape = AREA_TRIANGLE });
}

/* ---- what is asked of them ---- */

/* By the reach that items and techniques have. All that are not named take one member (BattleGfxTargetKind). */
static void find_by_reach(unsigned reach)
{
    switch (reach) {
    case 0x01:
    case 0x04:
        BattleGfxTargetParty();
        break;
    case 0x02:
        BattleGfxTargetSelf();
        break;
    case 0x03:
        BattleGfxTargetFallen();
        break;
    case 0x05:
        BattleGfxTargetCharacter(AYLA);
        break;
    case 0x06:
        BattleGfxTargetCharacter(FROG);
        break;
    case 0x07:
        BattleGfxTargetOneEnemy();
        break;
    case 0x08:
    case 0x0A:
        BattleGfxTargetEnemies();
        break;
    case 0x09:
        BattleGfxTargetEveryone();
        break;
    case 0x0B:
        target_line(battle_targets.member, false);
        break;
    case 0x0C:
        target_line(battle_targets.member, true);
        break;
    case 0x0D:
        target_line(place_of_character(ROBO), false);
        break;
    case 0x0F:
        BattleGfxTargetRow();
        break;
    case 0x11:
        target_around(battle_targets.member, NEAR_MEMBER);
        break;
    case 0x12:
        target_around(choose_enemy(), NEAR_ENEMY);
        break;
    case 0x13:
        target_around(place_of_character(ROBO), NEAR_MEMBER);
        break;
    case 0x14:
        target_around(place_of_character(ROBO), FAR_ROUND);
        break;
    case 0x18:
        BattleGfxTargetTriangle();
        break;
    case 0x1A:
        target_around(choose_enemy(), FAR_ROUND);
        break;
    case 0x1B:
        target_around(place_of_character(MAGUS), FAR_ROUND);
        break;
    default:
        BattleGfxTargetOneMember();
        break;
    }
}

/* The list that is open gives way to the panel, so that the party can be seen, and is kept to come back to. */
static void put_menu_aside(void)
{
    if (!battle_targets.shows_panel || battle_menu.put_aside) {
        return;
    }
    battle_menu.level_kept = battle_menu.level;
    battle_menu.put_aside = true;
    battle_menu.level = LEVEL_COMMANDS;
    battle_menu.drawn = WINDOW_DRAW_AGAIN;
    battle_menu.panel_held = true;
    BattleGfxClearWindowLayer();
}

/*
 * @routine C1:1F79 BattleGfxFindTargets
 * WHAT IT DOES: Finds the targets for what a member has picked in the menu: as the choice begins, and again in every
 *   turn of the menu while it lasts, for the fighters move and fall meanwhile.
 * HOW: Both lists are filled by the reach. With its bit 7 the open list is put aside first and the panel shown. For the
 *   areas that an enemy is chosen for, the buttons move the hand from enemy to enemy here. The reach says all that is
 *   to be known of an area, so `area` is not looked at.
 */
void BattleGfxFindTargets(u8 member, u8 reach, u8 area)
{
    enum { SHOWS_PANEL = 0x80 };

    (void)area;
    battle_targets.member = member;
    battle_targets.kind = reach;
    battle_targets.shows_panel = (reach & SHOWS_PANEL) != 0;
    battle_targets.whole_group = battle_targets.one_only = false;
    BattleGfxEmptyTargets();
    put_menu_aside();
    find_by_reach(reach & (u8)~SHOWS_PANEL);
    battle_targets.nobody = battle_targets.shown[0] == FIGHTER_NONE;
}

/*
 * @routine C1:1FDD BattleGfxFindGroup
 * WHAT IT DOES: Finds who stands in search_area for the battle's rules, into area_found.
 */
void BattleGfxFindGroup(void)
{
    memset(area_found, FIGHTER_NONE, sizeof area_found);
    switch ((AreaShape)search_area.shape) {
    case AREA_LINE:
        BattleGfxFindInLine(area_found);
        break;
    case AREA_CIRCLE:
        BattleGfxFindInCircle(area_found);
        break;
    case AREA_TRIANGLE:
        BattleGfxFindInTriangle(area_found);
        break;
    case AREA_ROW:
        BattleGfxFindInRow(area_found);
        break;
    }
}
