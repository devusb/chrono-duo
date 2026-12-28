/* battle_frame_work.c: what moves by itself in a battle's picture, once a frame: colours that glow or turn round, the
   counts of frames, running away, the numbers that bounce, the hops and the trails of the figures. */
#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_figures_tables.h"
#include "input/pads.h"
#include "system/system.h"

enum { ROW_COLOURS = 16 };

/* ---- colours ---- */

/* The colours from first to last move up by one place, and the last comes in at the front. */
static void turn_colours(unsigned first, unsigned last)
{
    u16 came_out = shown_colours[last];

    for (unsigned at = last; at > first; at--) {
        shown_colours[at] = shown_colours[at - 1];
    }
    shown_colours[first] = came_out;
}

/* Twelve colours of the sprites go round, and if it is asked for those of the background too that the special enemy
   has: from its first colour to the end of the row, and each row behind that without its colour 0. */
static void step_colour_round(void)
{
    enum { ROUND_FIRST = SPRITE_COLOURS + PALETTE_ROUND * ROW_COLOURS + 1, ROUND_COLOURS = 12 };

    if (!colour_round.on || --colour_round.countdown != 0) {
        return;
    }
    colour_round.countdown = colour_round.period;
    turn_colours(ROUND_FIRST, ROUND_FIRST + ROUND_COLOURS - 1);
    if (colour_round.background_too) {
        unsigned end = special_enemy.first_colour | (ROW_COLOURS - 1u);

        turn_colours(special_enemy.first_colour, end);
        for (end += ROW_COLOURS; end < SPRITE_COLOURS; end += ROW_COLOURS) {
            turn_colours(end - (ROW_COLOURS - 2), end);
        }
    }
}

/*
 * @routine CF:E7D7 BattleGfxGlowMembers
 * WHAT IT DOES: Makes two colours of the members glow whose state asks for it.
 * HOW: The look of the state picks a list of 62 colours, which goes round by one a frame. The colour is number 1 and
 *   number 12 of the member's palette. Not while the sprites' palettes are exchanged, nor while the member is drawn
 *   in an effect's colours.
 */
static void BattleGfxGlowMembers(void)
{
    enum { GLOW_COLOUR = 1, GLOW_COLOUR_2 = 12 };

    for (unsigned member = 0; member < MEMBERS; member++) {
        BattleFigure *figure = &figures[member];
        u16 *palette = &shown_colours[SPRITE_COLOURS + figure->palette * ROW_COLOURS];

        if (!figure->glows || figure_show.palettes_swapped || figure->palette == PALETTE_ROUND) {
            continue;
        }
        palette[GLOW_COLOUR] = palette[GLOW_COLOUR_2] = glow_colours[figure->look_wanted][figure->glow_step];
        figure->glow_step = (u8)((figure->glow_step + 1) % GLOW_STEPS);
    }
}

unsigned figure_palette(unsigned figure)
{
    return is_enemy((u8)figure) && figures[figure].palette == PALETTE_ACTION ? PALETTE_OWN + (figure - FIRST_ENEMY)
                                                                             : figures[figure].palette;
}

/* One part of a colour, changed as far on the way to black or to full light as `now` is from `usual`; both are sums of
   that part over the `count` colours that it is compared with. */
static unsigned change_part(unsigned part, unsigned usual, unsigned now, unsigned count)
{
    unsigned full = 31 * count;

    if (now <= usual) {
        return usual == 0 ? part : part * now / usual;
    }
    return part + (31 - part) * (now - usual) / (full - usual);
}

/*
 * WHAT IT DOES: Shows the enemies that have colours of their own. In the original such an enemy, a fourth kind of
 *   colours on the field, was drawn in the line of the action's sprites, whatever that had in it.
 * HOW: Fades and flashes know the sprites' colours by their eight lines. What they have made of the first of the
 *   enemies' lines is done to these too, each of red, green and blue as far as there.
 */
void BattleGfxOwnColours(void)
{
    enum { FIRST = SPRITE_COLOURS + PALETTE_ENEMIES * ROW_COLOURS + 1, PARTS = 3, PART_BITS = 5, PART_MOST = 31 };
    unsigned usual[PARTS] = { 0 }, now[PARTS] = { 0 };

    for (unsigned n = 0; n < FIGURE_COLOURS; n++) {
        for (unsigned part = 0; part < PARTS; part++) {
            usual[part] += screen_colours[FIRST + n] >> part * PART_BITS & PART_MOST;
            now[part] += shown_colours[FIRST + n] >> part * PART_BITS & PART_MOST;
        }
    }
    for (unsigned enemy = 0; enemy < ENEMIES; enemy++) {
        if (!enemy_figure(enemy)->present || enemy_figure(enemy)->palette != PALETTE_ACTION) {
            continue;
        }
        for (unsigned n = 0; n < FIGURE_COLOURS; n++) {
            u16 meant = figure_colours[battle_request.enemies[enemy].colours][n];
            unsigned colour = 0;

            for (unsigned part = 0; part < PARTS; part++) {
                colour |= change_part(meant >> part * PART_BITS & PART_MOST, usual[part], now[part], FIGURE_COLOURS)
                          << part * PART_BITS;
            }
            battle_palette(PALETTE_OWN + enemy)[1 + n] = (u16)colour;
        }
    }
}

/* The hands and the marker have a colour that runs. */
static void glow_pointer(void)
{
    enum { POINTER_COLOUR = 14 };

    figure_show.pointer_step = (u8)((figure_show.pointer_step + 1) % GLOW_STEPS);
    battle_palette(PALETTE_HANDS)[POINTER_COLOUR] = pointer_colours[figure_show.pointer_step];
}

/* ---- the buttons that are held ---- */

/* In a battle that plays by itself any button ends it: the picture darkens, and the game begins again. */
static bool demo_was_ended(void)
{
    if ((battle_request.setup & SETUP_SHOW) == 0) {
        return false;
    }
    if (buttons.bare != 0) {
        battle_screen.demo_ends = true;
    }
    if (!battle_screen.demo_ends) {
        return false;
    }
    if (battle_look.brightness > 0) {
        battle_look.brightness--;
    }
    return battle_look.brightness == 0;
}

/* L and R held together: after two seconds the party tries to run, more every frame. */
static void count_escape(void)
{
    enum { TWO_SECONDS = 120 };

    if ((buttons.bare & BUTTON_L) == 0 || (buttons.bare & BUTTON_R) == 0) {
        escape_tried = false;
        escape_held_frames = 0;
        return;
    }
    escape_held_frames++;
    if (escape_held_frames >= TWO_SECONDS && (battle_request.setup & SETUP_NO_ESCAPE) == 0) {
        escape_effort++;
    }
}

static void count_frames(void)
{
    enum { BLINK_FRAMES = 12, MENU_FRAMES = 4 };

    if (--figure_show.blink_countdown == 0) {
        figure_show.blink_countdown = BLINK_FRAMES;
        battle_menu.low_life_blink = !battle_menu.low_life_blink;
    }
    battle_frames++;
    action_show.frames++;
    if (action_show.frames % MENU_FRAMES == 0) {
        battle_menu.turn_waits = true;
    }
}

/* ---- the figures ---- */

/*
 * @routine CF:EC78 BattleGfxStepFigures
 * WHAT IT DOES: Moves the figures that are on a hop from square to square by one of its eight steps.
 */
static void BattleGfxStepFigures(void)
{
    for (unsigned n = 0; n < FIGHTERS; n++) {
        BattleFigure *figure = &figures[n];
        const HopStep *step;

        if (!figure->path.on || figure->path.countdown < 0) {
            continue;
        }
        step = &hop_ways[figure->path.turn][HOP_STEPS - 1 - figure->path.countdown];
        figure_mover(n)->x += step->x;
        figure_mover(n)->y += step->y;
        figure->path.countdown--;
    }
}

/*
 * @routine CF:ECC2 BattleGfxCarryEffects
 * WHAT IT DOES: Keeps the effect sprites that hang on something at its place: a figure's, or another effect sprite's.
 */
static void BattleGfxCarryEffects(void)
{
    for (unsigned n = EFFECT_SPRITES; n-- > 0;) {
        u8 leader = effect_sprites[n].leader;
        const Mover *of;

        if (leader == LEADER_NONE) {
            continue;
        }
        of = leader >= LEADER_SPRITE ? sprite_mover((unsigned)(leader - LEADER_SPRITE)) : figure_mover(leader);
        sprite_mover(n)->x = of->x;
        sprite_mover(n)->y = of->y;
    }
}

/*
 * @routine CF:ED18 BattleGfxKeepTrails
 * WHAT IT DOES: Remembers where the figures that leave a trail have been: four places, for the copies behind them.
 * HOW: Every so many frames the places move back by one, and the present one comes in at the front. Drawing the copies
 *   counts by the same countdown (battle_sprite_list.c).
 */
static void BattleGfxKeepTrails(void)
{
    for (unsigned n = 0; n < FIGHTERS; n++) {
        BattleFigure *figure = &figures[n];

        if (!figure->trail.on || --figure->trail.countdown != 0) {
            continue;
        }
        figure->trail.countdown = figure->trail.delay;
        for (unsigned copy = TRAIL_COPIES - 1; copy > 0; copy--) {
            figure->trail.places[copy] = figure->trail.places[copy - 1];
        }
        figure->trail.places[0] = (Point){
            (s16)(figure_mover(n)->x + figure->shift_x), (s16)(figure_mover(n)->y + figure->shift_y)
        };
    }
}

/*
 * @routine CF:E781 BattleGfxBounceNumbers
 * WHAT IT DOES: Lets the numbers over the figures bounce, a step a frame, until the list of steps is at its end.
 */
static void BattleGfxBounceNumbers(void)
{
    if (!action_show.numbers_bounce) {
        return;
    }
    if (action_show.number_step == BOUNCE_STEPS) {
        action_show.numbers_bounce = false;
        return;
    }
    for (unsigned n = 0; n < FIGHTERS; n++) {
        BattleFigure *figure = &figures[n];
        s8 by = number_bounces[figure->number_bounces_low ? 1 : 0][action_show.number_step];

        for (unsigned digit = 0; digit < 4; digit++) {
            figure->number.digits[digit].y += by;
        }
    }
    action_show.number_step++;
}

/*
 * @routine CF:F9D3 BattleGfxKeepFormation
 * WHAT IT DOES: Keeps all enemies at their distances from one of them, in battles where they move as one.
 */
static void BattleGfxKeepFormation(void)
{
    const Mover *leader = figure_mover(FIRST_ENEMY + figure_show.leader);

    for (unsigned enemy = ENEMIES; enemy-- > 0;) {
        Mover *mover = figure_mover(FIRST_ENEMY + enemy);

        if (enemy_figure(enemy)->present) {
            mover->x = (s16)(leader->x + enemy_figures[enemy].leader_x);
            mover->y = (s16)(leader->y + enemy_figures[enemy].leader_y);
        }
    }
}

/*
 * @routine CF:E58A BattleGfxFrameWork
 * WHAT IT DOES: A frame of all that goes on by itself: colours that glow or turn round, the counts, the end of a battle
 *   that plays by itself, running away with L and R, the moves of figures and effect sprites, and at last the sprites.
 * HOW: The low hit points blink every 12 frames. The menu gets a turn every fourth frame. The sprites are not made anew
 *   while an effect has them stand still.
 */
void BattleGfxFrameSprites(void)
{
    enum { JOINED_FIRST = FIRST_ENEMY, JOINED_OTHER = FIRST_ENEMY + 6 };

    count_frames();
    if (figure_show.joined_enemy) {
        figures[JOINED_OTHER].palette = figures[JOINED_FIRST].palette;
    }
    BattleGfxGlowMembers();
    glow_pointer();
    step_colour_round();
    if (demo_was_ended()) {
        system_restart();
        return;
    }
    if (!action_show.playing) {
        count_escape();
    }
    BattleGfxStepPaths();
    if (action_show.playing) {
        BattleGfxStepFigures();
        BattleGfxCarryEffects();
        BattleGfxKeepTrails();
        BattleGfxBounceNumbers();
    }
    if (figure_show.leader_present) {
        BattleGfxKeepFormation();
    }
    if (!figure_show.sprites_held) {
        BattleGfxBuildSpriteList();
    }
}
