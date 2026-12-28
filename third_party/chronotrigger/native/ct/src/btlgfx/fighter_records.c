/* fighter_records.c: small services on the records of fighters and items: an item that was won, the digits of a number,
   and the enemies that are beaten. */
#include <string.h>

#include "battle/battle_party.h"
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/*
 * @routine CF:FAE2 BattleGfxHandItemBack
 * WHAT IT DOES: Puts the items that members have won in the middle of the battle into the list of items. A list that is
 *   open is drawn again.
 */
void BattleGfxHandItemBack(void)
{
    for (u8 member = MEMBERS; member-- > 0;) {
        if (!item_won_waits[member]) {
            continue;
        }
        BattleListWonItem(member);
        if (battle_menu.active != FIGHTER_NONE && battle_menu.level == LEVEL_ITEMS) {
            battle_menu.item_window_redraw = true;
        }
    }
}

/*
 * @routine CF:FDAD BattleGfxNumberTiles
 * WHAT IT DOES: Gives the four digits of a number as tiles of the sprites, thousands first, the noughts in front too.
 */
void BattleGfxNumberTiles(unsigned number, u16 tiles[4])
{
    enum { DIGITS = 4, TEN = 10, TILE_NOUGHT = 0x90 };

    for (unsigned place = DIGITS; place-- > 0; number /= TEN) {
        tiles[place] = (u16)(TILE_NOUGHT + number % TEN);
    }
}

/* An enemy that dissolves fades in a line of colours of its own, so that nobody else fades with it. */
static void take_round_palette(unsigned figure)
{
    enum { FIRST = SPRITE_COLOURS + PALETTE_ROUND * 16 + 1, FIGURE_PALETTES = 8 };
    unsigned palette = figure_palette(figure);
    const u16 *own = palette < FIGURE_PALETTES ? &shown_colours[SPRITE_COLOURS + palette * 16]
                                               : battle_palette(palette);

    memmove(&shown_colours[FIRST], &own[1], FIGURE_COLOURS * sizeof *own);
    memcpy(&screen_colours[FIRST], &shown_colours[FIRST], FIGURE_COLOURS * sizeof *own);
    figures[figure].palette = PALETTE_ROUND;
}

/*
 * @routine CF:FE20 BattleGfxRemoveFallen
 * WHAT IT DOES: Takes the enemies that the rules have found beaten out of the picture, the last one first.
 * HOW: Each of them stands still from then on and cannot be aimed at. It dissolves, one after the other. One whose
 *   sprites have lost their priority is only taken out, and so is one that is hidden. One that is to stay lying there
 *   stays.
 */
Flow BattleGfxRemoveFallen(void)
{
    enum { LOOK, DISSOLVES };
    struct { u8 looked_at; } *k;
    FlowStep *step = FLOW_ENTER(k);

    while (k->looked_at < ENEMIES) {
        unsigned enemy = ENEMIES - 1u - k->looked_at;
        BattleFigure *figure = enemy_figure(enemy);

        if (step->at == LOOK && enemy_falls[enemy]) {
            enemy_falls[enemy] = false;
            if (figure->hiding == FIGURE_SEEN) {
                figure->is_out = true;
                enemy_figures[enemy].walks = false;
                if (figure->priority != 0 && battle_request.enemies[enemy].stays) {
                    k->looked_at++;
                    continue;
                }
                if (figure->priority != 0) {
                    take_round_palette(FIRST_ENEMY + enemy);
                    step->at = DISSOLVES;
                }
            }
            if (step->at == LOOK) {
                figure->present = false;
            }
        }
        if (step->at == DISSOLVES) {
            if (BattleGfxDissolveBattler(FIRST_ENEMY + enemy) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            figure->present = false;
            step->at = LOOK;
        }
        k->looked_at++;
    }
    return flow_done();
}
