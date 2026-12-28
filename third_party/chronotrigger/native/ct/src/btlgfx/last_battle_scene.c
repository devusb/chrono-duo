/*
 * last_battle_scene.c: the living background of the last battle: its pictures, and colours that run through it and
 * change with how much life the first enemy has left.
 *
 * Fourteen colours run through three palettes of the place, each of which begins at another one of them.
 */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "data/btlgfx_scene_tables.h"
#include "data/field_places_tables.h"
#include "system/game.h"

enum { RUNNING_PALETTE = 5, RUNNING_PALETTES = 3, PALETTE_COLOURS = 16 };
enum { SCENE_SIDE_TILES = FIELD_SIDE_TILES + 4096 };    /* behind those of the place's own sides */

/* ---- the running colours ---- */

/*
 * @routine D1:EA01 BattleGfxFindSceneStep
 * WHAT IT DOES: Finds how far the running colours have come when the battle begins: where the first of them is in the
 *   first palette. If it is not there they are at their beginning.
 */
void BattleGfxFindSceneStep(void)
{
    const u16 *palette = &screen_colours[RUNNING_PALETTE * PALETTE_COLOURS + 1];

    living_scene.count = 0;
    for (u8 step = 0; step < SCENE_SET_COLOURS; step++) {
        if (palette[step] == scene_colour_sets[0][0]) {
            living_scene.count = step;
            return;
        }
    }
}

/* Brings a colour a step nearer to the one that is wanted: red, green and blue by one level each. */
static u16 nearer(u16 colour, u16 wanted)
{
    enum { PART_BITS = 5, PARTS = 3, PART = 31 };

    for (unsigned shift = 0; shift < PARTS * PART_BITS; shift += PART_BITS) {
        unsigned now = colour >> shift & PART, goal = wanted >> shift & PART;

        if (now < goal) {
            colour = (u16)(colour + (1u << shift));
        } else if (now > goal) {
            colour = (u16)(colour - (1u << shift));
        }
    }
    return colour;
}

/*
 * @routine D1:EBDF BattleGfxPutSceneColours, D1:EBD0 BattleGfxSceneStart
 * WHAT IT DOES: Puts the colours that run now into one of the three palettes, by where they have come to. The signal of
 *   an effect lets them run the other way.
 */
static void BattleGfxPutSceneColours(unsigned palette)
{
    unsigned first = (RUNNING_PALETTE + palette) * PALETTE_COLOURS + 1;
    unsigned start = scene_starts[palette][living_scene.count];

    if (!screen_effect.signal) {
        start = SCENE_SET_COLOURS - start;
    }
    for (unsigned n = 0; n < SCENE_SET_COLOURS; n++) {
        screen_colours[first + n] = shown_colours[first + n] = living_scene.set[(start + n) % SCENE_SET_COLOURS];
    }
}

/* A step of the change to another set. */
static void change_set(void)
{
    const u16 *wanted = scene_colour_sets[living_scene.step];

    for (unsigned n = 0; n < SCENE_SET_COLOURS; n++) {
        living_scene.set[n] = nearer(living_scene.set[n], wanted[n]);
    }
    if (--living_scene.frames == 0) {
        living_scene.moving = false;
    }
    for (unsigned palette = 0; palette < RUNNING_PALETTES; palette++) {
        BattleGfxPutSceneColours(palette);
    }
}

/* In which eighth of the life it can have the first enemy is, 1 to 8. */
static u8 life_in_eighths(void)
{
    enum { EIGHTHS = 8 };
    const Fighter *enemy = &fighters[FIRST_ENEMY];
    unsigned share = enemy->hp_most / EIGHTHS;
    u8 eighth = 1;

    while (eighth < EIGHTHS && enemy->hp >= share * eighth) {
        eighth++;
    }
    return eighth;
}

/* Whether an effect or one of the battle's changes of colours has the colours now. */
static bool colours_are_busy(void)
{
    for (unsigned n = BATTLE_MOVES; n < MOVING_COLOURS; n++) {
        if (moving_colours[n].kind != COLOURS_REST) {
            return true;
        }
    }
    return screen_effect.running;
}

/*
 * @routine D1:EA4B BattleGfxRunSceneColours
 * WHAT IT DOES: Lets the background change its colours as the first enemy's life goes down.
 * HOW: A change takes 32 steps, and goes to the next set in the direction of the one for the eighth of life that the
 *   enemy is in. A script can name the set, and then the change goes right to it. Nothing happens while an effect or
 *   moving colours are at work.
 */
void BattleGfxRunSceneColours(void)
{
    enum { GIVEN = 0x80, CHANGE_STEPS = 32 };
    bool given = (living_scene.order & GIVEN) != 0;
    u8 wanted;

    if (colours_are_busy()) {
        return;
    }
    if (living_scene.moving) {
        change_set();
        return;
    }
    wanted = given ? living_scene.order & (u8)~GIVEN : life_in_eighths();
    if (wanted == living_scene.shown) {
        return;
    }
    memcpy(living_scene.set, scene_colour_sets[living_scene.shown], sizeof living_scene.set);
    if (given) {
        living_scene.shown = wanted;
    } else if (wanted > living_scene.shown) {
        living_scene.shown++;
    } else {
        living_scene.shown--;
    }
    living_scene.step = living_scene.shown;
    living_scene.moving = true;
    living_scene.frames = CHANGE_STEPS;
}

/* ---- the pictures ---- */

static void load_sheets(const u8 sheets[SCENE_SHEETS])
{
    enum { NO_SHEET = 0xFF };

    for (unsigned n = 0; n < SCENE_SHEETS; n++) {
        Bytes tiles;
        unsigned count;

        if (sheets[n] == NO_SHEET) {
            continue;
        }
        tiles = block(&ground_sheets, sheets[n]);
        count = tiles.size / sizeof(Tile);
        tiles_write(&field_ground_tiles, SCENE_FIRST_TILE + n * SCENE_SHEET_TILES, (const Tile *)(const void *)tiles.at,
                    count < SCENE_SHEET_TILES ? count : SCENE_SHEET_TILES);
    }
}

/* What a cell of layer 2 shows. A wide picture has other things on each side of the screen's 32 columns, of which those
   on the left are the map's last ones, since it goes round. */
static const Cell *scene_cell(u8 picture_number, unsigned column, unsigned row)
{
    unsigned across = (column + SCENE_AROUND) % FIELD_MAP_CELLS;

    if (view.margin > 0 && across < SCENE_WIDE_CELLS) {
        return &scene_wide_maps[picture_number][row][across];
    }
    return &last_battle_maps[picture_number][row][column % SCENE_MAP_CELLS];
}

/* The sixth map ($D0:F198) uses the tiles of the battle itself. It is layer 1
   two rows down, with palettes 5..7 changed to 2..4. Reuse its wide sides too. */
static void other_picture(void)
{
    for (unsigned row = 0; row < FIELD_MAP_CELLS; row++) {
        for (unsigned column = 0; column < FIELD_MAP_CELLS; column++) {
            Cell cell = *map_at(&field_maps[LAYER_1], column, row + 2);

            if (cell.palette >= 5) {
                cell.palette -= 3;
            }
            *map_at(&field_maps[LAYER_2], column, row) = cell;
        }
    }
    map_changed(&field_maps[LAYER_2], 0, FIELD_MAP_CELLS);
}

/*
 * @routine D1:ECF3 BattleGfxLoadScene
 * WHAT IT DOES: Loads one of the background's pictures: its tiles, three palettes, and the map, which fills the place's
 *   layer 2 over and over, or has more beside it in a wide picture. The colours are only noted; a fade brings them to be seen.
 */
Flow BattleGfxLoadScene(u8 picture_number)
{
    enum { FIRST_PALETTE = 2, MAP_PARTS = 2 };
    enum { START, TRANSFER };
    struct { u16 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    /* The two scripts of the ending exchange signals through a single bit. Keep the
       transfer frames of CD:3ED2 even with the pictures already in memory, or two
       signals arrive during the same fade and the second one is lost. */
    if (step->at == START) {
        living_scene.loads = true;
        living_scene.picture = picture_number;
        if (screen_effect.number == EFFECT_CORE_ENDING) {
            /* First a 2 KB map in 1 KB parts, then one frame per 4 KB sheet
               and one for the map once the ending enables long transfers. */
            k->left = picture_number == SCENE_PICTURES ? MAP_PARTS : SCENE_SHEETS + 1;
        }
        step->at = TRANSFER;
    }
    if (flow_wait_frames(&k->left) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    living_scene.loads = false;
    if (picture_number == SCENE_PICTURES) {
        other_picture();
        return flow_done();
    }
    if (picture_number > SCENE_PICTURES) {
        return flow_done();
    }
    load_sheets(scene_pictures[picture_number]);
    memcpy(&screen_colours[FIRST_PALETTE * PALETTE_COLOURS], scene_colours[picture_number],
           sizeof scene_colours[picture_number]);
    if (view.margin > 0) {
        Bytes tiles = block(&scene_side_art, picture_number);

        tiles_write(&field_ground_tiles, SCENE_SIDE_TILES, (const Tile *)(const void *)tiles.at,
                    tiles.size / sizeof(Tile));
    }
    for (unsigned row = 0; row < FIELD_MAP_CELLS; row++) {
        for (unsigned column = 0; column < FIELD_MAP_CELLS; column++) {
            *map_at(&field_maps[LAYER_2], column, row) =
                *scene_cell(picture_number, column, row % SCENE_MAP_CELLS);
        }
    }
    map_changed(&field_maps[LAYER_2], 0, FIELD_MAP_CELLS);
    return flow_done();
}
