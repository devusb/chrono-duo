/* script_lines.c: what differs from line to line: the channels, what of the picture each of them has, layers that are
   torn, and waves that run up through layer 2. */
#include <string.h>

#include "data/world_figures_tables.h"
#include "world/world_effects.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

WorldLineChannel world_line_channels[LINE_CHANNELS];

/* ---- fields of the picture ---- */

/* The fields that have lines of the channels': sets of these. Another screen may have lines of its own, so only what is
   noted here is ever taken away. */
enum {
    FIELD_WINDOW = 1,                   /* and the next one: the edges of the windows */
    FIELD_WIPE = 4,
    FIELD_LIGHT = 8,
    FIELD_ACROSS = 0x10,                /* and the next two: of the layers */
    FIELD_DOWN = 0x80,
    FIELDS = 10
};
static u16 fields_on;

static void field_off(unsigned field)
{
    switch (field) {
    case FIELD_WINDOW:
        picture_window_edges_off(0);
        break;
    case FIELD_WINDOW << 1:
        picture_window_edges_off(1);
        break;
    case FIELD_WIPE:
        picture_lines_off(NSHVC_LINE_WIN1_LEFT);
        picture_lines_off(NSHVC_LINE_WIN1_RIGHT);
        break;
    case FIELD_LIGHT:
        picture_lines_off(NSHVC_LINE_FIXED);
        break;
    default:
        for (unsigned layer = 0; layer <= LAYER_3; layer++) {
            if (field == (unsigned)FIELD_ACROSS << layer) {
                picture_lines_off(NSHVC_LINE_SCROLL_X + layer);
                picture_lines_off(NSHVC_LINE_SCROLL_X_SUB + layer);
            }
            if (field == (unsigned)FIELD_DOWN << layer) {
                picture_lines_off(NSHVC_LINE_SCROLL_Y + layer);
                picture_lines_off(NSHVC_LINE_SCROLL_Y_SUB + layer);
            }
        }
        break;
    }
}

/* From now on these have lines, and no others. */
static void keep_fields(u16 fields)
{
    for (unsigned n = 0; n < FIELDS; n++) {
        if ((fields_on & ~fields & 1u << n) != 0) {
            field_off(1u << n);
        }
    }
    fields_on = fields;
}

WorldScrollLines WorldLinesOfLayer(unsigned layer, bool down)
{
    const Layer *shown = &picture.layer[layer];
    WorldScrollLines lines;

    if (down) {
        lines.dots = picture_lines_tall(NSHVC_LINE_SCROLL_Y + layer);
        lines.parts = picture_lines_tall(NSHVC_LINE_SCROLL_Y_SUB + layer);
        lines.place = (layer == LAYER_3 ? shown->scroll_y : world_map.layers[layer].y) * 256 + shown->scroll_y_part;
    } else {
        lines.dots = picture_lines_tall(NSHVC_LINE_SCROLL_X + layer);
        lines.parts = picture_lines_tall(NSHVC_LINE_SCROLL_X_SUB + layer);
        lines.place = (layer == LAYER_3 ? shown->scroll_x : world_map.layers[layer].x) * 256 + shown->scroll_x_part;
    }
    return lines;
}

/* ---- the channels ---- */

WorldLineChannel *WorldStartLines(unsigned channel, WorldLinesKind kind)
{
    WorldLineChannel *started = &world_line_channels[channel];

    *started = (WorldLineChannel){ .kind = (u8)kind, .shown = true };
    return started;
}

void WorldLinesOff(void)
{
    memset(world_line_channels, 0, sizeof world_line_channels);
    keep_fields(0);
}

/* ---- the torn picture ---- */

/*
 * @routine C2:7A56 WorldNoiseStart
 *
 * WHAT IT DOES: Makes layers 1 and 2 ready to be torn: each line is to jump sideways to a place by chance. They rest
 * until they are shown so.
 */
void WorldNoiseStart(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    (void)WorldStartLines(LINE_CHANNEL_1, LINES_NOISE_1);
    (void)WorldStartLines(LINE_CHANNEL_2, LINES_NOISE_2);
}

static void set_noise(s16 phase, s16 strength)
{
    for (unsigned channel = LINE_CHANNEL_1; channel <= LINE_CHANNEL_2; channel++) {
        world_line_channels[channel].phase = phase;
        world_line_channels[channel].strength = strength;
    }
}

/*
 * @routine C2:7AAF WorldNoiseMove
 *
 * WHAT IT DOES: Makes the torn picture flicker: every line takes the place of the 32nd below it.
 */
void WorldNoiseMove(WorldObject *object, s32 given)
{
    enum { FURTHER = 32 };

    (void)object;
    (void)given;
    set_noise((s16)((world_line_channels[LINE_CHANNEL_1].phase + FURTHER) % WORLD_NOISE_LINES),
              world_line_channels[LINE_CHANNEL_1].strength);
}

/*
 * @routine C2:7ADA WorldLinesShowFirst
 *
 * WHAT IT DOES: Shows the picture torn.
 */
void WorldNoiseShow(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    set_noise(0, 1);
}

/*
 * @routine C2:7AEB WorldLinesShowSecond
 *
 * WHAT IT DOES: Shows the picture as it is.
 */
void WorldNoiseRest(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    set_noise(0, 0);
}

/* Each line of the layer lies at a place of its own: the nearest one that looks so, as what is there comes round after
   NOISE_ROUND dots. */
static void draw_noise(const WorldLineChannel *channel, unsigned layer)
{
    enum { NOISE_ROUND = 512 };
    WorldScrollLines lines = WorldLinesOfLayer(layer, false);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        int at = (line + channel->phase) % WORLD_NOISE_LINES;
        int way = world_noise[at < 0 ? at + WORLD_NOISE_LINES : at] - (lines.place >> 8);

        way = ((way + NOISE_ROUND / 2) & (NOISE_ROUND - 1)) - NOISE_ROUND / 2;
        world_scroll_line(lines, line, way * 256);
    }
}

/* ---- waves that run up through layer 2 ---- */

/* How far each line of the two waves swings, in 256ths of a dot: the screen's, and so many above it. */
enum { WAVE_ABOVE = 128, WAVE_LINES = WAVE_ABOVE + SCREEN_LINES, WAVE_OF_LINE = 16 };
static s32 waves[2][WAVE_LINES];

static void start_wave(unsigned channel, WorldLinesKind kind)
{
    (void)WorldStartLines(channel, kind);
    memset(waves[channel], 0, sizeof waves[channel]);
}

/* The wave goes up by a line, and the next bit of it comes in at the screen's foot, as strong as the object's first
   number says. The two behind that one are the angle. */
static void move_wave(unsigned channel, WorldObject *object)
{
    enum { NUMBER_STRENGTH = 0, NUMBER_ANGLE = 2 };
    WorldLineChannel *moved = &world_line_channels[channel];
    s32 *lines = waves[channel];

    moved->phase = (s16)(world_number_pair(object, NUMBER_ANGLE) + WAVE_OF_LINE);
    moved->strength = object->numbers[NUMBER_STRENGTH];
    world_number_pair_set(object, NUMBER_ANGLE, moved->phase);
    memmove(lines, lines + 1, (WAVE_LINES - 1) * sizeof *lines);
    lines[WAVE_LINES - 1] = WorldSineFine(moved->phase) * moved->strength;
}

/* Below the screen is what is to come in next. */
static void draw_wave(unsigned channel, bool down)
{
    const WorldLineChannel *shown = &world_line_channels[channel];
    WorldScrollLines lines = WorldLinesOfLayer(LAYER_2, down);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        int at = line + WAVE_ABOVE;
        s32 swing;

        if (at >= WAVE_LINES) {
            swing = WorldSineFine(shown->phase + (at - WAVE_LINES + 1) * WAVE_OF_LINE) * shown->strength;
        } else {
            swing = waves[channel][at < 0 ? 0 : at];
        }
        world_scroll_line(lines, line, swing);
    }
}

/*
 * @routine C2:7C56 WorldSwayStart
 *
 * WHAT IT DOES: Makes layer 2 ready to sway from side to side line by line.
 */
void WorldSwayStart(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    start_wave(LINE_CHANNEL_1, LINES_SWAY);
}

/*
 * @routine C2:7C97 WorldHeaveStart
 *
 * WHAT IT DOES: Makes layer 2 ready to heave up and down line by line.
 */
void WorldHeaveStart(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    start_wave(LINE_CHANNEL_2, LINES_HEAVE_2);
}

/*
 * @routine C2:7CD8 WorldSwayMove
 *
 * WHAT IT DOES: Lets the sideways wave run up by a line.
 */
void WorldSwayMove(WorldObject *object, s32 given)
{
    (void)given;
    move_wave(LINE_CHANNEL_1, object);
}

/*
 * @routine C2:7D5E WorldHeaveMove
 *
 * WHAT IT DOES: Lets the up and down wave run up by a line.
 */
void WorldHeaveMove(WorldObject *object, s32 given)
{
    (void)given;
    move_wave(LINE_CHANNEL_2, object);
}

/* ---- all of them ---- */

/* Gives a channel's field its lines and says which field that is. */
static u16 show_channel(unsigned channel)
{
    const WorldLineChannel *shown = &world_line_channels[channel];

    switch ((WorldLinesKind)shown->kind) {
    case LINES_WINDOW_1:
        WorldDrawRound(0, &shown->round);
        return FIELD_WINDOW;
    case LINES_WINDOW_2:
        WorldDrawRound(1, &shown->round);
        return FIELD_WINDOW << 1;
    case LINES_WIPE:
        WindowWipeDraw(0);
        return FIELD_WIPE;
    case LINES_LIGHT_LIST:
        WorldDrawLightList(shown);
        return FIELD_LIGHT;
    case LINES_GROUND_LIGHT:
        WorldDrawGroundLight(shown);
        return FIELD_LIGHT;
    case LINES_NOISE_1:
    case LINES_NOISE_2:
        if (shown->strength == 0) {
            return 0;
        }
        draw_noise(shown, shown->kind == LINES_NOISE_1 ? LAYER_1 : LAYER_2);
        return shown->kind == LINES_NOISE_1 ? FIELD_ACROSS << LAYER_1 : FIELD_ACROSS << LAYER_2;
    case LINES_SWAY:
        draw_wave(channel, false);
        return FIELD_ACROSS << LAYER_2;
    case LINES_HEAVE_1:
        WorldDrawLayer1Heave(shown);
        return FIELD_DOWN << LAYER_1;
    case LINES_HEAVE_2:
        draw_wave(channel, true);
        return FIELD_DOWN << LAYER_2;
    case LINES_WAVE_3:
        WorldDrawLayer3Wave(shown);
        return FIELD_ACROSS << LAYER_3;
    case LINES_INTERLACE_3:
        WorldDrawLayer3Interlace(shown);
        return FIELD_ACROSS << LAYER_3;
    case LINES_NONE:
        break;
    }
    return 0;
}

/*
 * WHAT IT DOES: Brings what the channels have into the picture. A channel that is hidden or at rest leaves its field to
 * the picture's own value.
 */
void WorldShowLines(void)
{
    u16 fields = 0;

    for (unsigned channel = 0; channel < LINE_CHANNELS; channel++) {
        if (world_line_channels[channel].shown) {
            fields |= show_channel(channel);
        }
    }
    keep_fields(fields);
}
