/* battle_palettes.c: changes to whole lines of colours during a battle, and holding the place's moving colours.
   screen_colours has the colours as they are meant, shown_colours as they are seen; what is changed here is changed in
   both, so that nothing goes back to what it was by itself. */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "data/btlgfx_scene_tables.h"

enum {
    LINE = 16, THREE_LINES = 3 * LINE, WHITE = 0x7FFF,
    LOWER_LINES = 2 * LINE,             /* the place's lines 2 to 4 */
    UPPER_LINES = 5 * LINE              /* and 5 to 7 */
};
/* The place's first three moving colours work on the upper lines, the next three on the lower ones. */
enum { SCENE_MOVES = 3, LINES_APART = UPPER_LINES - LOWER_LINES };

static void exchange(u16 *one, u16 *other, unsigned count)
{
    for (unsigned n = 0; n < count; n++) {
        u16 first = one[n];

        one[n] = other[n];
        other[n] = first;
    }
}

/*
 * @routine D1:E70A BattleGfxSwapSpritePalettes
 * WHAT IT DOES: Exchanges the sprites' lines of colours 1 to 3 with 5 to 7, and ends the time in which the
 *   fighters are drawn with the others of the two.
 * HOW: Where the place's moving colours go on for the sprites too, the one that works on them goes along to the other
 *   lines.
 */
void BattleGfxSwapSpritePalettes(void)
{
    enum { FIRST = SPRITE_COLOURS + LINE, OTHER = SPRITE_COLOURS + 5 * LINE, SPRITES_MOVE = 7, FOUR_LINES = 4 * LINE };

    figure_show.palettes_swapped = false;
    if (battle_request.scene_marks & SCENE_KEEPS_COLOUR_MOVES) {
        moving_colours[SPRITES_MOVE].first ^= FOUR_LINES;
    }
    exchange(&shown_colours[FIRST], &shown_colours[OTHER], THREE_LINES);
    exchange(&screen_colours[FIRST], &screen_colours[OTHER], THREE_LINES);
}

static void make_white(unsigned first, unsigned count)
{
    for (unsigned n = first; n < first + count; n++) {
        screen_colours[n] = shown_colours[n] = WHITE;
    }
}

/*
 * @routine D1:E899 BattleGfxWhiteScene
 * WHAT IT DOES: Makes the scene white: the place's lines 2 to 7 and the sprites' lines 1 to 3.
 */
void BattleGfxWhiteScene(void)
{
    make_white(LOWER_LINES, 2 * THREE_LINES);
    make_white(SPRITE_COLOURS + LINE, THREE_LINES);
}

/*
 * @routine D1:E8C1 BattleGfxWhiteUpperSprites
 * WHAT IT DOES: Makes the sprites' lines 5 to 7 white.
 */
void BattleGfxWhiteUpperSprites(void)
{
    make_white(SPRITE_COLOURS + 5 * LINE, THREE_LINES);
}

/* What three of the moving colours do from the next frame on: BattleGfxHoldPaletteAnimations gives them the noted kinds
   when nothing holds the colours. */
static void note_scene_moves(unsigned first, ColourMove kind)
{
    for (unsigned n = first; n < first + SCENE_MOVES; n++) {
        kept_colour_kinds[n] = (u8)kind;
    }
}

/*
 * @routine D1:E91A BattleGfxMoveScenePalettes
 * WHAT IT DOES: Moves the place's lines 2 to 4 up to 5 to 7, with the colours that move in them, and leaves black
 *   behind. This makes room for the next picture of the last battle.
 */
void BattleGfxMoveScenePalettes(void)
{
    memcpy(&screen_colours[UPPER_LINES], &screen_colours[LOWER_LINES], THREE_LINES * sizeof *screen_colours);
    memcpy(&shown_colours[UPPER_LINES], &screen_colours[LOWER_LINES], THREE_LINES * sizeof *shown_colours);
    memset(&screen_colours[LOWER_LINES], 0, THREE_LINES * sizeof *screen_colours);
    memset(&shown_colours[LOWER_LINES], 0, THREE_LINES * sizeof *shown_colours);
    for (unsigned n = 0; n < SCENE_MOVES; n++) {
        moving_colours[n] = moving_colours[SCENE_MOVES + n];
        moving_colours[n].first += LINES_APART;
        moving_colours[n].kind = COLOURS_TURN_RIGHT;
    }
    note_scene_moves(0, COLOURS_TURN_RIGHT);
    note_scene_moves(SCENE_MOVES, COLOURS_REST);
    living_scene.waves_off = false;
    battle_screen.place_colours_held = true;
}

/*
 * @routine D1:E984 BattleGfxLoadScenePalettes
 * WHAT IT DOES: Gives the place's lines 2 to 4 the colours of the last battle's other picture, and has colours move in
 *   them as in the lines 5 to 7, a step a frame. The picture's waves are turned off.
 */
void BattleGfxLoadScenePalettes(void)
{
    living_scene.waves_off = true;
    memcpy(&screen_colours[LOWER_LINES], scene_other_colours, THREE_LINES * sizeof *screen_colours);
    memcpy(&shown_colours[LOWER_LINES], scene_other_colours, THREE_LINES * sizeof *shown_colours);
    for (unsigned n = 0; n < SCENE_MOVES; n++) {
        MovingColours *move = &moving_colours[SCENE_MOVES + n];

        *move = moving_colours[n];
        move->first -= LINES_APART;
        move->clock = 0;
        move->frames = 1;
        move->level_fixed = false;
        move->kind = COLOURS_TURN_RIGHT;
    }
    note_scene_moves(SCENE_MOVES, COLOURS_TURN_RIGHT);
    battle_screen.place_colours_held = true;
}

/*
 * @routine D1:F411 BattleGfxNotePaletteStates
 * WHAT IT DOES: Notes what the place's moving colours do, to go back to it.
 */
void BattleGfxNotePaletteStates(void)
{
    for (unsigned n = 0; n < PLACE_COLOUR_RECORDS; n++) {
        kept_colour_kinds[n] = moving_colours[n].kind;
    }
}

/*
 * @routine D1:F426 BattleGfxHoldPaletteAnimations
 * WHAT IT DOES: Holds the place's moving colours while an effect asks for it, and lets them go on after it.
 * HOW: Once a frame, and it acts when the wish changes. Those that go through pictures of their colours rest; the noted
 *   kinds bring them back. Those that turn or fade go on.
 */
void BattleGfxHoldPaletteAnimations(void)
{
    if (battle_screen.holds_place_colours == battle_screen.place_colours_held) {
        return;
    }
    battle_screen.place_colours_held = battle_screen.holds_place_colours;
    if (!battle_screen.holds_place_colours) {
        for (unsigned n = 0; n < PLACE_COLOUR_RECORDS; n++) {
            moving_colours[n].kind = kept_colour_kinds[n];
        }
        return;
    }
    BattleGfxNotePaletteStates();
    for (unsigned n = 0; n < PLACE_COLOUR_RECORDS; n++) {
        if (moving_colours[n].kind == COLOURS_IN_ORDER || moving_colours[n].kind >= COLOURS_BY_LIST) {
            moving_colours[n].kind = COLOURS_REST;
        }
    }
}
