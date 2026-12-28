/* script_layers.c: what moves layer 3, clouds and light, and layer 1 by themselves: drifting, sliding and waves. */
#include "world/world_craft.h"
#include "world/world_effects.h"
#include "world/world_map.h"

enum { PART_DOTS = 256 };               /* 256ths of a dot */

/* ---- places in fractions ---- */

/* Takes the whole dots out of a place in 256ths and leaves the rest in `part`. */
static int whole_dots(u8 *part, s32 way)
{
    s32 place = *part + way;

    *part = (u8)place;
    return place >> 8;
}

void WorldMoveLayer(unsigned layer, s32 across, s32 down)
{
    Layer *shown = &picture.layer[layer];
    int dots_across = whole_dots(&shown->scroll_x_part, across);
    int dots_down = whole_dots(&shown->scroll_y_part, down);

    if (layer == LAYER_3) {
        shown->scroll_x = (s16)(shown->scroll_x + dots_across);
        shown->scroll_y = (s16)(shown->scroll_y + dots_down);
    } else {
        WorldScrollAcross(layer, dots_across);
        WorldScrollUpOrDown(layer, dots_down);
    }
}

/* Nothing of this moves while the Epoch goes through time. */
static bool all_rests(void)
{
    return (game.travel.epoch_status & EPOCH_IN_TIME) != 0;
}

/* Layer 3 goes along with the map, as far as the party has moved it since the last time. */
static void go_along_with_map(void)
{
    WorldMoveLayer(LAYER_3, world_map.moved_x * PART_DOTS, world_map.moved_y * PART_DOTS);
    world_map.moved_x = 0;
    world_map.moved_y = 0;
}

/* ---- drifting and sliding ---- */

/*
 * @routine C2:75C3 WorldLayer3Drift
 *
 * WHAT IT DOES: The object that lets layer 3 drift over the world: a quarter of a dot to the right and an eighth up in
 * each frame.
 */
bool WorldLayer3Drift(WorldObject *object)
{
    (void)object;
    if (!all_rests()) {
        WorldMoveLayer(LAYER_3, -PART_DOTS / 4, PART_DOTS / 8);
        go_along_with_map();
    }
    return false;
}

/*
 * @routine C2:75FD WorldLayer3WaveDrift
 *
 * WHAT IT DOES: The object that lets layer 3 drift while another one makes it wave: a quarter of a dot to the right and
 * up. The waves stay with the ground when the map moves up or down.
 */
bool WorldLayer3WaveDrift(WorldObject *object)
{
    enum { WAVE_OF_LINE = 16 };

    (void)object;
    if (!all_rests()) {
        world_line_channels[LINE_CHANNEL_LAYER_3].phase += (s16)(world_map.moved_y * WAVE_OF_LINE);
        WorldMoveLayer(LAYER_3, -PART_DOTS / 4, PART_DOTS / 4);
        go_along_with_map();
    }
    return false;
}

/* Slides layer 3 by the object's speed; its place has what is less than a 256th. */
static void slide(WorldObject *object, s32 x_speed, s32 y_speed)
{
    if (all_rests()) {
        return;
    }
    if (object->state == 0) {
        object->state = 1;
        object->x = 0;
        object->y = 0;
        object->x_speed = x_speed;
        object->y_speed = y_speed;
    }
    WorldMoveObject(object);
    WorldMoveLayer(LAYER_3, object->x >> 8, object->y >> 8);
    object->x &= PART_DOTS - 1;
    object->y &= PART_DOTS - 1;
    go_along_with_map();
}

/*
 * @routine C2:7702 WorldLayer3Slide
 *
 * WHAT IT DOES: The object that slides layer 3 over the world, about three and a half dots to the right and two up in
 * each frame.
 */
bool WorldLayer3Slide(WorldObject *object)
{
    enum { ACROSS = -0x376CF, DOWN = 2 * WORLD_DOT };

    slide(object, ACROSS, DOWN);
    return false;
}

/*
 * @routine C2:77F2 WorldLayer3SlideFast
 *
 * WHAT IT DOES: The same much faster, about seventeen dots to the right and ten down.
 */
bool WorldLayer3SlideFast(WorldObject *object)
{
    enum { ACROSS = -0x11520C, DOWN = -10 * WORLD_DOT };

    slide(object, ACROSS, DOWN);
    return false;
}

/*
 * @routine C2:7849 WorldLayer1Creep
 *
 * WHAT IT DOES: The object that moves layer 1 to the left, a dot in four frames.
 */
bool WorldLayer1Creep(WorldObject *object)
{
    (void)object;
    WorldMoveLayer(LAYER_1, PART_DOTS / 4, 0);
    return false;
}

/* ---- waves ---- */

/* A frame of an object that makes layer 3 wave: it starts the lines, and from then on the wave goes on by so much. */
static void go_on_waving(WorldObject *object, WorldLinesKind kind, int steps)
{
    if (all_rests()) {
        return;
    }
    if (object->state == 0) {
        object->state = 1;
        (void)WorldStartLines(LINE_CHANNEL_LAYER_3, kind);
    } else {
        world_line_channels[LINE_CHANNEL_LAYER_3].phase += (s16)steps;
    }
}

/*
 * @routine C2:7652 WorldLayer3Wave
 *
 * WHAT IT DOES: The object that makes layer 3 wave from side to side.
 */
bool WorldLayer3Wave(WorldObject *object)
{
    go_on_waving(object, LINES_WAVE_3, 1);
    return false;
}

/* A wave as wide as a quarter of the sine, 64 lines long. */
void WorldDrawLayer3Wave(const WorldLineChannel *channel)
{
    enum { A_LINE = 16 };
    WorldScrollLines lines = WorldLinesOfLayer(LAYER_3, false);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        world_scroll_line(lines, line, WorldSineFine(channel->phase + A_LINE * line) * PART_DOTS / 4);
    }
}

/*
 * @routine C2:7759 WorldLayer3Interlace
 *
 * WHAT IT DOES: The object that makes every second line of layer 3 wave and leaves the others still.
 */
bool WorldLayer3Interlace(WorldObject *object)
{
    go_on_waving(object, LINES_INTERLACE_3, 4);
    return false;
}

/* A long wave, as wide as the whole sine, through the odd lines. */
void WorldDrawLayer3Interlace(const WorldLineChannel *channel)
{
    WorldScrollLines lines = WorldLinesOfLayer(LAYER_3, false);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        world_scroll_line(lines, line, (line & 1) != 0 ? WorldSineFine(channel->phase + (line >> 1)) * PART_DOTS : 0);
    }
}
