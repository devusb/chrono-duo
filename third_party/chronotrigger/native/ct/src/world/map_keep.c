/* map_keep.c: what stays of a world while another screen is shown. */
#include <string.h>

#include "world/world_craft.h"
#include "world/world_effects.h"
#include "world/world_map.h"

/* Of the picture, all that scripts can have changed. The maps and tiles are the world's own and need no keeping. */
typedef struct KeptScreen {
    u16 colours[256];
    u8 mode, main, sub;
    u8 mosaic[LAYERS];
    s16 layer_3_x, layer_3_y;
    nshvc_window window[2];
    u8 window_use[COUNT(picture.window_use)];
    u8 window_main, window_sub;
    bool math_subtract, math_half, math_with_sub;
    u8 math_layers;
    u8 math_black, math_off;            /* ColourRegion */
    u16 fixed_colour;
} KeptScreen;

static WorldObject kept_objects[WORLD_OBJECTS];
static KeptScreen kept_screen;
static WorldLineChannel kept_lines[LINE_CHANNELS];
static WorldFade kept_fades[COLOUR_LINES];
static WorldTiltedGround kept_ground;
static u8 kept_mark;

/*
 * @routine C2:2E23 WorldKeepWorkRam
 *
 * WHAT IT DOES: Keeps what another screen uses for itself: the objects, the colours and what changes them, and the
 * settings of the picture. Then no object runs and no line of the picture has anything of its own.
 */
void WorldKeep(void)
{
    memcpy(kept_objects, world_objects, sizeof kept_objects);
    memcpy(kept_lines, world_line_channels, sizeof kept_lines);
    memcpy(kept_fades, world_fades, sizeof kept_fades);
    kept_ground = world_tilted_ground;
    kept_mark = world_map.mark;

    memcpy(kept_screen.colours, picture.colours, sizeof kept_screen.colours);
    kept_screen.mode = picture.mode;
    kept_screen.main = picture.main;
    kept_screen.sub = picture.sub;
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        kept_screen.mosaic[layer] = picture.layer[layer].mosaic;
    }
    kept_screen.layer_3_x = picture.layer[LAYER_3].scroll_x;
    kept_screen.layer_3_y = picture.layer[LAYER_3].scroll_y;
    memcpy(kept_screen.window, picture.window, sizeof kept_screen.window);
    memcpy(kept_screen.window_use, picture.window_use, sizeof kept_screen.window_use);
    kept_screen.window_main = picture.window_main;
    kept_screen.window_sub = picture.window_sub;
    kept_screen.math_subtract = picture.math_subtract;
    kept_screen.math_half = picture.math_half;
    kept_screen.math_with_sub = picture.math_with_sub;
    kept_screen.math_layers = picture.math_layers;
    kept_screen.math_black = (u8)picture.math_black;
    kept_screen.math_off = (u8)picture.math_off;
    kept_screen.fixed_colour = picture.fixed_colour;

    WorldClearObjects();
    WorldClearSprites();
    WorldLinesOff();
    WorldClearColours();
    world_tilted_ground.on = false;
}

/*
 * @routine C2:2E72 WorldBringBackWorkRam
 * @routine C2:2C93 WorldLoadAgain
 *
 * WHAT IT DOES: Puts it all back, dark as it was, with the party's tiles and colours as the members are now.
 */
void WorldBringBack(void)
{
    WorldSetScreen();

    WorldClearObjects();
    memcpy(world_objects, kept_objects, sizeof kept_objects);
    memcpy(world_line_channels, kept_lines, sizeof kept_lines);
    memcpy(world_fades, kept_fades, sizeof kept_fades);
    world_tilted_ground = kept_ground;
    world_map.mark = kept_mark;

    memcpy(picture.colours, kept_screen.colours, sizeof kept_screen.colours);
    picture.mode = kept_screen.mode;
    picture.main = kept_screen.main;
    picture.sub = kept_screen.sub;
    for (unsigned layer = 0; layer < LAYERS; layer++) {
        picture.layer[layer].mosaic = kept_screen.mosaic[layer];
    }
    picture.layer[LAYER_3].scroll_x = kept_screen.layer_3_x;
    picture.layer[LAYER_3].scroll_y = kept_screen.layer_3_y;
    memcpy(picture.window, kept_screen.window, sizeof kept_screen.window);
    memcpy(picture.window_use, kept_screen.window_use, sizeof kept_screen.window_use);
    picture.window_main = kept_screen.window_main;
    picture.window_sub = kept_screen.window_sub;
    picture.math_subtract = kept_screen.math_subtract;
    picture.math_half = kept_screen.math_half;
    picture.math_with_sub = kept_screen.math_with_sub;
    picture.math_layers = kept_screen.math_layers;
    picture.math_black = (ColourRegion)kept_screen.math_black;
    picture.math_off = (ColourRegion)kept_screen.math_off;
    picture.fixed_colour = kept_screen.fixed_colour;

    WorldLoadParty();
    WorldLoadYearSign();
}
