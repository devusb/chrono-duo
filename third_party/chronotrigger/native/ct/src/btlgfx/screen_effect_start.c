/*
 * screen_effect_start.c: an effect over the whole screen from its beginning to its end: the place makes room for it,
 * its scripts are started, and the place comes back when it is over.
 */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"

/*
 * @routine CD:0E9D BattleGfxEffectUsesLayers
 * WHAT IT DOES: Tells whether the effect draws on the layers; six of them do not, and the place stays as it is.
 */
bool BattleGfxEffectUsesLayers(void)
{
    enum { WITHOUT = 0x86, FIRST_WITHOUT = 0x7B, LAST_WITHOUT = 0x7F };
    unsigned number = screen_effect.number;

    return number != WITHOUT && (number < FIRST_WITHOUT || number > LAST_WITHOUT);
}

/* ---- the place's colours meanwhile ---- */

/*
 * @routine CD:0E23 BattleGfxRestoreEffectColours
 * WHAT IT DOES: Puts back the eight colours that an effect borrows.
 */
static void BattleGfxRestoreEffectColours(void)
{
    memcpy(&screen_colours[EFFECT_COLOURS_FIRST], kept_effect_colours, sizeof kept_effect_colours);
    memcpy(&shown_colours[EFFECT_COLOURS_FIRST], kept_effect_colours, sizeof kept_effect_colours);
}

/*
 * @routine CD:0E35 BattleGfxFindSceneFade, CD:0E8F BattleGfxOrderFade
 * WHAT IT DOES: Orders a fade of the place's colours to black or back. The last battle has one of its own; where the
 *   place mixes its colours by halves there is none.
 */
static void order_scene_fade(SceneFade way)
{
    enum { PLACE = 0, LAST_BATTLE = 2 };
    const ColourChange *change = &scene_fades[living_scene.darkened ? LAST_BATTLE : PLACE][way];

    BattleGfxRestoreEffectColours();
    if (field_screen.mixing.half) {
        return;
    }
    ordered_fade = (MovingColours){
        .kind = COLOURS_DARKEN, .first = change->first, .count = change->count, .step = change->step,
        .clock = change->clock, .frames = change->frames, .parts = change->parts, .level = change->level,
        .end_level = change->end_level, .object = NO_OBJECT
    };
    fade_ordered = true;
}

/*
 * @routine CD:0E79 BattleGfxFadeSceneOut
 * WHAT IT DOES: Starts the fade that darkens the place for an effect.
 */
void BattleGfxFadeSceneOut(void)
{
    order_scene_fade(SCENE_FADES_OUT);
}

/*
 * @routine CD:0E61 BattleGfxFadeSceneBack
 * WHAT IT DOES: Starts the fade that brings the place's colours back after an effect.
 */
void BattleGfxFadeSceneBack(void)
{
    order_scene_fade(SCENE_FADES_BACK);
}

/* Whether the place's layer 3 is seen, which an effect takes away. */
static bool place_has_layer_3(void) { return ((field_screen.main | field_screen.sub) & SHOW_3) != 0; }

/* ---- the beginning ---- */

/* One of the effects comes in three forms, by where the fifth enemy is among the first two targets. */
static u8 choose_form(u8 number)
{
    enum { THREE_FORMS = 0x88, WANTED = FIRST_ENEMY + 4 };

    if (number != THREE_FORMS) {
        return number;
    }
    if (action_show.targets[1] == WANTED) {
        return THREE_FORMS;
    }
    return action_show.targets[0] == WANTED ? THREE_FORMS + 1 : THREE_FORMS + 2;
}

/* The counts that shapes and waves grow by begin anew, and no layer waves. */
static void clear_counts(void)
{
    spiral_count = 0;
    screen_effect.colour_count = 0;
    memset(layer_waves, 0, sizeof layer_waves);
    band_half_height = band_side = bar_across = bar_upright = 0;
    wave_count = wave_clock = 0;
}

/* The layer is the effect's from now on, and everything goes by the windows until its scripts say otherwise. */
static void take_layers(void)
{
    enum { CUT = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES };

    battle_look.layer_3_front = true;
    battle_look.window_main = battle_look.window_sub = CUT;
    BattleGfxLoadEffectTiles(screen_effect.number);
    BattleGfxClearEffectMaps();
    BattleGfxLoadEffectColours();
    screen_effect.layers_taken = true;
}

/*
 * @routine CD:0EBD BattleGfxLoadScreenEffect
 * WHAT IT DOES: Gets an effect ready: its scripts' numbers, and if it draws on the layers its tiles and colours, after
 *   the place has made room.
 * HOW: The colours of the place fade away first if the effect takes something of it from the screen: layer 3, or in the
 *   last battle the living background. Then the mixing of colours ends.
 */
Flow BattleGfxLoadScreenEffect(u8 number)
{
    enum { BEGINS, FADES, BARE, UNMIXED, TAKES };
    enum { FRAMES_DARK = 15, FRAMES_LAST_BATTLE = 31, DIMMEST = 31 };
    FlowStep *step = FLOW_ENTER_PLAIN();
    const EffectRecord *record;

    switch (step->at) {
    case BEGINS:
        screen_effect.number = choose_form(number);
        clear_counts();
        record = &effect_records[screen_effect.number];
        memcpy(screen_effect.colour_sets, record->colours, sizeof screen_effect.colour_sets);
        colour_band_dimming = DIMMEST;
        if (!BattleGfxEffectUsesLayers()) {
            return flow_done();
        }
        if (living_scene.darkened || place_has_layer_3()) {
            BattleGfxFadeSceneOut();
        }
        step->at = FADES;
        // fall through
    case FADES:
        if ((living_scene.darkened || place_has_layer_3())
            && BattleGfxWaitFrames(living_scene.darkened ? FRAMES_LAST_BATTLE : FRAMES_DARK) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_look.main = living_scene.darkened ? battle_look.main & (u8)~SHOW_2 : SHOW_1 | SHOW_2 | SHOW_SPRITES;
        battle_look.window_main = battle_look.window_sub = 0;
        step->at = BARE;
        // fall through
    case BARE:
        if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        look_take_tint(0);
        look_take_control(0);
        look_take_math(0);
        step->at = UNMIXED;
        // fall through
    case UNMIXED:
        if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = TAKES;
        // fall through
    case TAKES:
        take_layers();
    }
    return flow_done();
}

/*
 * @routine CD:0D33 BattleGfxStartEffectScripts
 * WHAT IT DOES: Starts the one or two scripts of the effect that is ready, with everything of theirs at its beginning.
 */
void BattleGfxStartEffectScripts(void)
{
    const EffectRecord *record = &effect_records[screen_effect.number];

    memset(screen_scripts, 0, sizeof screen_scripts);
    for (unsigned n = 0; n < SCREEN_SCRIPTS; n++) {
        if (record->scripts[n] != EFFECT_NONE) {
            BattleGfxStartScreenScript(record->scripts[n], &screen_scripts[n]);
        }
    }
}

/*
 * @routine CD:0D28 BattleGfxStartScreenEffect
 * WHAT IT DOES: Gets an action's effect ready. It runs once the action's animation script says so, so that the two keep
 *   time with each other.
 */
Flow BattleGfxStartScreenEffect(u8 number)
{
    enum { BEGINS, LOADS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case BEGINS:
        screen_effect.running = false;
        step->at = LOADS;
        // fall through
    case LOADS:
        if (BattleGfxLoadScreenEffect(number) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxStartEffectScripts();
    }
    return flow_done();
}

/*
 * @routine CD:0E05 BattleGfxPlayScreenEffect, CD:0DFA BattleGfxWaitEffectEnd
 * WHAT IT DOES: Plays an effect from its beginning to its end. One that still runs comes to its own end first.
 */
Flow BattleGfxPlayScreenEffect(u8 number)
{
    enum { OTHER_RUNS, LOADS, FRAME, WORK };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        switch (step->at) {
        case OTHER_RUNS:
            if (screen_effect.running) {
                if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
                    return FLOW_WAITS;
                }
                continue;
            }
            step->at = LOADS;
            // fall through
        case LOADS:
            if (BattleGfxLoadScreenEffect(number) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleGfxStartEffectScripts();
            screen_effect.running = true;
            step->at = FRAME;
            // fall through
        case FRAME:
            if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = WORK;
            // fall through
        case WORK:
            if (BattleGfxScreenWork() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (!screen_effect.running) {
                return flow_done();
            }
            step->at = FRAME;
            continue;
        }
    }
}

/* ---- the end ---- */

/* Layer 3 is the place's again. */
static void give_layers_back(void)
{
    screen_effect.layers_taken = false;
    scroll_way = SCROLL_PLACE;
}

/* The place's layer 3 comes back, but the look stays the effect's: so the layer is not seen. Every script ends with it
   off, and it would lie under the effect's mixing and windows. */
static void give_layers_back_unseen(void)
{
    give_layers_back();
    battle_look.main &= (u8)~SHOW_3;
    battle_look.sub &= (u8)~SHOW_3;
}

static void forget_effect(void)
{
    screen_effect.number = 0;
    screen_effect.layers_to_restore = false;
    BattleGfxRestoreEffectColours();
}

/*
 * @routine CD:0453 BattleGfxRestoreLayers
 * WHAT IT DOES: Brings the place back after an effect: its layers, their mixing, and the colours that had faded.
 * HOW: Not after an effect that is to stay, nor in a battle whose special enemy ends in a way of its own: there the
 *   layers are left as the effect has them, without layer 3. Otherwise layer 3 and the look change in one frame.
 */
Flow BattleGfxRestoreLayers(void)
{
    enum { BEGINS, FADES, SHOWN, LAST };
    enum { FRAMES_BACK = 15 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        switch (step->at) {
        case BEGINS:
            if (special_enemy.ends || screen_effect.keeps_picture) {
                give_layers_back_unseen();
                forget_effect();
                step->at = LAST;
                continue;
            }
            if (BattleGfxEffectUsesLayers() && (living_scene.darkened || place_has_layer_3())) {
                BattleGfxFadeSceneBack();
            }
            step->at = FADES;
            // fall through
        case FADES:
            if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            give_layers_back();
            BattleGfxSetLayerDefaults();
            step->at = SHOWN;
            // fall through
        case SHOWN:
            if (BattleGfxWaitFrames(FRAMES_BACK) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            forget_effect();
            step->at = LAST;
            // fall through
        case LAST:
            if (BattleGfxWaitFrameWithMenus() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            return flow_done();
        }
    }
}

/* ---- between frames ---- */

/*
 * @routine CD:04AA BattleGfxScreenWork
 * WHAT IT DOES: What the main program does for the screen between two frames: plays the sound that an effect has asked
 *   for, brings the place back when an effect is over and no action plays any more, and loads a picture of the living
 *   background.
 */
Flow BattleGfxScreenWork(void)
{
    enum { BEGINS, RESTORES, SCENE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    for (;;) {
        switch (step->at) {
        case BEGINS:
            BattleGfxPlayAskedSound();
            step->at = screen_effect.layers_to_restore && !action_show.playing ? RESTORES : SCENE;
            continue;
        case RESTORES:
            if (BattleGfxRestoreLayers() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = SCENE;
            // fall through
        case SCENE:
            if (living_scene.asked && !living_scene.loads) {
                if (BattleGfxLoadScene(living_scene.picture_wanted) == FLOW_WAITS) {
                    return FLOW_WAITS;
                }
                living_scene.asked = false;
            }
            return flow_done();
        }
    }
}
