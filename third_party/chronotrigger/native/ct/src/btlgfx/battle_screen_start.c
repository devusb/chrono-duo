/* battle_screen_start.c: the battle's screen as it begins: how the place is shown, no effect and no message, and the
   colours to go back to. Everything else that an effect uses is empty already (battle_open_close.c). */
#include <string.h>

#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "field/field.h"

/* The place's moving colours in the sprites' half would run through the battle's own sprites. */
static void stop_sprite_colours(void)
{
    if (battle_request.scene_marks & SCENE_KEEPS_COLOUR_MOVES) {
        return;
    }
    for (unsigned n = 0; n < PLACE_COLOUR_RECORDS; n++) {
        if (moving_colours[n].first >= SPRITE_COLOURS) {
            moving_colours[n].kind = COLOURS_REST;
        }
    }
}

/* Behind the last battle layer 2 lives by itself, and no effect can switch it on. */
static void start_living_scene(void)
{
    enum { PACE = 7, FIRST_SHOWN = 8, WITHOUT_LAYER_2 = 0xFD };

    living_scene.darkened = (battle_request.scene_marks & SCENE_LIVING) != 0;
    living_scene.own_colour_changes = (battle_request.scene_marks & SCENE_KEEPS_COLOUR_MOVES) != 0;
    living_scene.shown = FIRST_SHOWN;
    BattleGfxFindSceneStep();
    living_scene.pace = PACE;
    look_layers_allowed = living_scene.darkened ? WITHOUT_LAYER_2 : 0xFF;
}

/* No shape is open, nothing is cut beside the battle's own windows, and no map or colours of an effect are there. */
static void close_shapes(void)
{
    for (unsigned window = 0; window < 2; window++) {
        battle_look.rest[window] = EDGE_WHOLE;
        for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
            *window_row(window, line) = window_straight(EDGE_NOTHING);
        }
    }
    memset(screen_effect.shown_map, MAP_NONE, sizeof screen_effect.shown_map);
    memset(screen_effect.colour_sets, EFFECT_NONE, sizeof screen_effect.colour_sets);
}

/*
 * @routine D1:F1B0 BattleGfxStartScreen
 * WHAT IT DOES: Sets the battle's screen up: the place as it is, the side of the windows, no effect, the colours to go
 *   back to, no message, and the battle's music.
 */
void BattleGfxStartScreen(void)
{
    BattleGfxSetLayerDefaults();
    battle_screen.windows_low = battle_screen.windows_low_wanted;
    battle_screen.stage = STAGE_SETTING_UP;
    battle_screen.layout = LAYOUT_LEAVING;
    battle_screen.demo = (battle_request.setup & SETUP_SHOW) != 0;
    start_living_scene();
    stop_sprite_colours();
    close_shapes();
    BattleGfxNotePaletteStates();
    memcpy(kept_effect_colours, &screen_colours[EFFECT_COLOURS_FIRST], sizeof kept_effect_colours);
    message_band.speech_line = message_band.subject = HELP_NONE;
    BattleGfxClearMessage();
    FieldBattleMusic();
}
