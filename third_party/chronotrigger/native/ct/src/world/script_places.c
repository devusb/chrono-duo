/* script_places.c: the values that the worlds' scripts ask for and change, and the commands that change them. */
#include "input/pads.h"
#include "video/picture.h"
#include "world/world_craft.h"
#include "world/world_effects.h"
#include "world/world_map.h"
#include "world/world_scripts.h"

enum { TILE_DOTS = 8, GROUND_MODE = 7 };

/* ---- values of several parts ---- */

/* The fixed colour's three parts, by where they begin in it. */
enum { RED = 0, GREEN = 5, BLUE = 10, SHADES = 31 };

static s32 fixed_part(unsigned from)
{
    return picture.fixed_colour >> from & SHADES;
}

static void set_fixed_part(unsigned from, s32 to)
{
    picture.fixed_colour = (u16)((picture.fixed_colour & ~(SHADES << from)) | (to & SHADES) << from);
}

static void set_window_all(bool open)
{
    picture.window[0] = open ? (nshvc_window){ PICTURE_LEFT, PICTURE_RIGHT } : (nshvc_window){ 1, 0 };
}

/* What of a use says how the two windows are joined; the rest is for the layer itself. */
enum { WINDOWS_JOINED = NSHVC_WIN_XNOR };

static void set_window_use(unsigned layer, s32 to, u8 bits)
{
    picture.window_use[layer] = (u8)((picture.window_use[layer] & ~bits) | (to & bits));
}

/* The tilted ground lies over the picture's lines and leaves the mode alone. It has layer 1 and the sprites to
   itself. */
static void set_mode(s32 to)
{
    if (to == GROUND_MODE) {
        picture.main &= SHOW_1 | SHOW_SPRITES;
        picture.sub &= SHOW_1 | SHOW_SPRITES;
        return;
    }
    if (world_tilted_ground.on) {
        world_tilted_ground.on = false;
        picture_ground_off();
    }
    picture.mode = (u8)to;
}

/* A layer's place is set by whole small tiles. */
static void set_column(unsigned layer, s32 to)
{
    world_map.layers[layer].x = (u16)world_wrap_x(to * TILE_DOTS);
    picture.layer[layer].scroll_x_part = 0;
}

static void set_row(unsigned layer, s32 to)
{
    world_map.layers[layer].y = (u16)world_wrap_y(to * TILE_DOTS);
    picture.layer[layer].scroll_y_part = 0;
}

/* The whole dots alone; the fraction stays. */
static s32 with_whole(s32 place, s32 to)
{
    return to * WORLD_DOT + (place & (WORLD_DOT - 1));
}

/* ---- all of them ---- */

s32 WorldValueGet(const WorldObject *object, WorldValue value)
{
    if (value < VALUE_X) {
        return object->numbers[value - VALUE_NUMBER];
    }
    if (value >= VALUE_PARTY_MEMBER && value < VALUE_PARTY_MEMBER_END) {
        return world_map.party_kept[value - VALUE_PARTY_MEMBER];
    }
    if (value >= VALUE_REGION_SONG && value < VALUE_REGION_SONG_END) {
        return world_map.region_songs[value - VALUE_REGION_SONG];
    }
    if (value >= VALUE_EVENT_FLAGS && value < VALUE_EVENT_FLAGS_END) {
        return world_event_flags()[value - VALUE_EVENT_FLAGS];
    }
    if (value >= VALUE_COLOUR && value < VALUE_COLOUR_END) {
        return picture.colours[value - VALUE_COLOUR];
    }
    switch ((int)value) {
    case VALUE_X: return world_whole(object->x);
    case VALUE_Y: return world_whole(object->y);
    case VALUE_TILE: return object->tile;
    case VALUE_IN_FRONT: return object->in_front;
    case VALUE_UNSORTED: return object->unsorted;
    case VALUE_LARGE: return object->large;
    case VALUE_ON_MAP: return object->on_map;
    case VALUE_STOPPED: return object->stopped;
    case VALUE_WAY: return object->walk.way;

    case VALUE_TRAVEL_BY: return game.travel.by;
    case VALUE_TRAVEL_BY_BEFORE: return game.travel.by_before;
    case VALUE_CRAFT: return game.travel.craft;
    case VALUE_CHOSEN_TIME: return game.travel.chosen_time;
    case VALUE_EPOCH_STATUS: return game.travel.epoch_status;
    case VALUE_EPOCH_X: return game.travel.epoch.x;
    case VALUE_EPOCH_Y: return game.travel.epoch.y;
    case VALUE_WORLD_OF_EPOCH: return game.travel.world_of_epoch;
    case VALUE_DACTYL_STATUS: return game.travel.dactyl_status;
    case VALUE_AIR_PLACE_X: return game.travel.air_place.x;
    case VALUE_AIR_PLACE_Y: return game.travel.air_place.y;
    case VALUE_PLACE: return game.arrival.place;
    case VALUE_PLACE_X: return game.arrival.x;
    case VALUE_PLACE_Y: return game.arrival.y;
    case VALUE_PARTY_WAY: return game.arrival.facing;

    case VALUE_ANSWER: return world_map.answer;
    case VALUE_MAIN_STATE: return world_map.main_state;
    case VALUE_EVENT_OVER: return world_map.event_over;
    case VALUE_PLACE_NAME: return world_map.place_name;
    case VALUE_STILL: return world_map.frames_still;
    case VALUE_MARK: return world_map.mark;
    case VALUE_CHANCE: return world_map.chance_place;
    case VALUE_BUTTONS: return buttons.pressed & 0xFF;
    case VALUE_OTHER_BUTTONS: return buttons.pressed >> 8;
    case VALUE_MOVED_X: return world_map.moved_x;
    case VALUE_MOVED_Y: return world_map.moved_y;
    case VALUE_LAYER_1_COLUMN: return world_map.layers[0].x / TILE_DOTS;
    case VALUE_LAYER_2_COLUMN: return world_map.layers[1].x / TILE_DOTS;
    case VALUE_LAYER_1_ROW: return world_map.layers[0].y / TILE_DOTS;
    case VALUE_LAYER_2_ROW: return world_map.layers[1].y / TILE_DOTS;
    case VALUE_STORY_POINT: return game.story[STORY_PROGRESS];

    case VALUE_MODE: return world_tilted_ground.on ? GROUND_MODE : picture.mode;
    case VALUE_MAIN: return picture.main;
    case VALUE_SUB: return picture.sub;
    case VALUE_WINDOW_ALL: return picture.window[0].left <= picture.window[0].right;
    case VALUE_WINDOW_USE_1: return picture.window_use[LAYER_1];
    case VALUE_WINDOW_USE_2: return picture.window_use[LAYER_2];
    case VALUE_WINDOW_USE_3: return picture.window_use[LAYER_3];
    case VALUE_WINDOW_USE_SPRITES: return picture.window_use[LAYER_SPRITES];
    case VALUE_WINDOW_USE_COLOUR: return picture.window_use[LAYER_BACKDROP] & ~WINDOWS_JOINED;
    case VALUE_WINDOW_JOIN_COLOUR: return picture.window_use[LAYER_BACKDROP] & WINDOWS_JOINED;
    case VALUE_WINDOW_MAIN: return picture.window_main;
    case VALUE_WINDOW_SUB: return picture.window_sub;
    case VALUE_MATHS_OFF: return (s32)picture.math_off;
    case VALUE_MATHS_WITH_SUB: return picture.math_with_sub;
    case VALUE_MATHS_SUBTRACT: return picture.math_subtract;
    case VALUE_MATHS_HALF: return picture.math_half;
    case VALUE_MATHS_LAYERS: return picture.math_layers;
    case VALUE_FIXED_RED: return fixed_part(RED);
    case VALUE_FIXED_GREEN: return fixed_part(GREEN);
    case VALUE_FIXED_BLUE: return fixed_part(BLUE);
    case VALUE_LINES_1: return world_line_channels[LINE_CHANNEL_1].shown;
    case VALUE_LINES_2: return world_line_channels[LINE_CHANNEL_2].shown;

    case VALUE_GROUND_TILT: return world_tilted_ground.tilt;
    case VALUE_GROUND_SIZE: return world_tilted_ground.size;
    case VALUE_GROUND_X: return (s32)world_tilted_ground.x;
    case VALUE_GROUND_Y: return (s32)world_tilted_ground.y;
    default: return 0;                  /* no other number is one of a value */
    }
}

void WorldValueSet(WorldObject *object, WorldValue value, s32 to)
{
    if (value < VALUE_X) {
        object->numbers[value - VALUE_NUMBER] = (u8)to;
        return;
    }
    if (value >= VALUE_PARTY_MEMBER && value < VALUE_PARTY_MEMBER_END) {
        world_map.party_kept[value - VALUE_PARTY_MEMBER] = (u8)to;
        return;
    }
    if (value >= VALUE_REGION_SONG && value < VALUE_REGION_SONG_END) {
        world_map.region_songs[value - VALUE_REGION_SONG] = (u8)to;
        return;
    }
    if (value >= VALUE_EVENT_FLAGS && value < VALUE_EVENT_FLAGS_END) {
        world_event_flags()[value - VALUE_EVENT_FLAGS] = (u8)to;
        return;
    }
    if (value >= VALUE_COLOUR && value < VALUE_COLOUR_END) {
        picture.colours[value - VALUE_COLOUR] = (u16)(to & 0x7FFF);
        return;
    }
    switch ((int)value) {
    case VALUE_X: object->x = with_whole(object->x, to); break;
    case VALUE_Y: object->y = with_whole(object->y, to); break;
    case VALUE_TILE: object->tile = (u16)to; break;
    case VALUE_IN_FRONT: object->in_front = to != 0; break;
    case VALUE_UNSORTED: object->unsorted = to != 0; break;
    case VALUE_LARGE: object->large = to != 0; break;
    case VALUE_ON_MAP: object->on_map = to != 0; break;
    case VALUE_STOPPED: object->stopped = to != 0; break;
    case VALUE_WAY: object->walk.way = (u8)to; break;

    case VALUE_TRAVEL_BY: game.travel.by = (u8)to; break;
    case VALUE_TRAVEL_BY_BEFORE: game.travel.by_before = (u8)to; break;
    case VALUE_CRAFT: game.travel.craft = (u8)to; break;
    case VALUE_CHOSEN_TIME: game.travel.chosen_time = (u16)to; break;
    case VALUE_EPOCH_STATUS: game.travel.epoch_status = (u8)to; break;
    case VALUE_EPOCH_X: game.travel.epoch.x = (u16)to; break;
    case VALUE_EPOCH_Y: game.travel.epoch.y = (u16)to; break;
    case VALUE_WORLD_OF_EPOCH: game.travel.world_of_epoch = (u16)to; break;
    case VALUE_DACTYL_STATUS: game.travel.dactyl_status = (u8)to; break;
    case VALUE_AIR_PLACE_X: game.travel.air_place.x = (u16)to; break;
    case VALUE_AIR_PLACE_Y: game.travel.air_place.y = (u16)to; break;
    case VALUE_PLACE: game.arrival.place = (u16)to; break;
    case VALUE_PLACE_X: game.arrival.x = (u8)to; break;
    case VALUE_PLACE_Y: game.arrival.y = (u8)to; break;
    case VALUE_PARTY_WAY: game.arrival.facing = (u8)to; break;

    case VALUE_ANSWER: world_map.answer = (u8)to; break;
    case VALUE_MAIN_STATE: world_map.main_state = (u8)to; break;
    case VALUE_EVENT_OVER: world_map.event_over = to != 0; break;
    case VALUE_PLACE_NAME: world_map.place_name = (u8)to; break;
    case VALUE_STILL: world_map.frames_still = (u8)to; break;
    case VALUE_MARK: world_map.mark = (u8)to; break;
    case VALUE_CHANCE: world_map.chance_place = (u8)to; break;
    case VALUE_MOVED_X: world_map.moved_x = (s16)to; break;
    case VALUE_MOVED_Y: world_map.moved_y = (s16)to; break;
    case VALUE_LAYER_1_COLUMN: set_column(0, to); break;
    case VALUE_LAYER_2_COLUMN: set_column(1, to); break;
    case VALUE_LAYER_1_ROW: set_row(0, to); break;
    case VALUE_LAYER_2_ROW: set_row(1, to); break;
    case VALUE_STORY_POINT: game.story[STORY_PROGRESS] = (u8)to; break;

    case VALUE_MODE: set_mode(to); break;
    case VALUE_MAIN: picture.main = (u8)to; break;
    case VALUE_SUB: picture.sub = (u8)to; break;
    case VALUE_WINDOW_ALL: set_window_all(to != 0); break;
    case VALUE_WINDOW_USE_1: set_window_use(LAYER_1, to, (u8)~WINDOWS_JOINED); break;
    case VALUE_WINDOW_USE_2: set_window_use(LAYER_2, to, (u8)~WINDOWS_JOINED); break;
    case VALUE_WINDOW_USE_3: set_window_use(LAYER_3, to, (u8)~WINDOWS_JOINED); break;
    case VALUE_WINDOW_USE_SPRITES: set_window_use(LAYER_SPRITES, to, (u8)~WINDOWS_JOINED); break;
    case VALUE_WINDOW_USE_COLOUR: set_window_use(LAYER_BACKDROP, to, (u8)~WINDOWS_JOINED); break;
    case VALUE_WINDOW_JOIN_COLOUR: set_window_use(LAYER_BACKDROP, to, WINDOWS_JOINED); break;
    case VALUE_WINDOW_MAIN: picture.window_main = (u8)to; break;
    case VALUE_WINDOW_SUB: picture.window_sub = (u8)to; break;
    case VALUE_MATHS_OFF: picture.math_off = (ColourRegion)to; break;
    case VALUE_MATHS_WITH_SUB: picture.math_with_sub = to != 0; break;
    case VALUE_MATHS_SUBTRACT: picture.math_subtract = to != 0; break;
    case VALUE_MATHS_HALF: picture.math_half = to != 0; break;
    case VALUE_MATHS_LAYERS: picture.math_layers = (u8)to; break;
    case VALUE_FIXED_RED: set_fixed_part(RED, to); break;
    case VALUE_FIXED_GREEN: set_fixed_part(GREEN, to); break;
    case VALUE_FIXED_BLUE: set_fixed_part(BLUE, to); break;
    case VALUE_LINES_1: world_line_channels[LINE_CHANNEL_1].shown = to != 0; break;
    case VALUE_LINES_2: world_line_channels[LINE_CHANNEL_2].shown = to != 0; break;

    case VALUE_GROUND_TILT: world_tilted_ground.tilt = (u8)to; break;
    case VALUE_GROUND_SIZE: world_tilted_ground.size = (u8)to; break;   /* a script adds 252 to take away 4 */
    case VALUE_GROUND_X: world_tilted_ground.x = (float)(u8)to; break;
    case VALUE_GROUND_Y: world_tilted_ground.y = (float)(u8)to; break;
    default: break;                     /* the buttons alone: they are only read */
    }
}

/* ---- the commands ---- */

/* The value that a step names, as it is and as it is to be. */
static s32 now(const WorldObject *object, const WorldStep *step)
{
    return WorldValueGet(object, (WorldValue)step->what);
}

static WorldScriptGoes change(WorldObject *object, const WorldStep *step, s32 to)
{
    WorldValueSet(object, (WorldValue)step->what, to);
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:120C WorldScriptClearField
 * @routine C2:1243 WorldScriptSetField
 * @routine C2:1285 WorldScriptClearByte
 * @routine C2:12B8 WorldScriptSetByte
 *
 * WHAT IT DOES: Sets a value.
 */
WorldScriptGoes WorldStepSet(WorldObject *object, const WorldStep *step)
{
    return change(object, step, step->x);
}

/*
 * @routine C2:121D WorldScriptCountFieldUp
 * @routine C2:1230 WorldScriptCountFieldDown
 * @routine C2:1296 WorldScriptCountByteUp
 * @routine C2:12A7 WorldScriptCountByteDown
 * @routine C2:1ACA WorldScriptAddToField
 * @routine C2:1AE1 WorldScriptTakeFromField
 * @routine C2:1AFB WorldScriptAddToByte
 * @routine C2:1B15 WorldScriptTakeFromByte
 *
 * WHAT IT DOES: Adds a number to a value, or takes one away.
 */
WorldScriptGoes WorldStepAdd(WorldObject *object, const WorldStep *step)
{
    return change(object, step, now(object, step) + step->x);
}

/*
 * @routine C2:1257 WorldScriptSetFieldBits
 * @routine C2:12CE WorldScriptSetByteBits
 *
 * WHAT IT DOES: Sets bits of a value.
 */
WorldScriptGoes WorldStepSetBits(WorldObject *object, const WorldStep *step)
{
    return change(object, step, now(object, step) | step->x);
}

/*
 * @routine C2:126D WorldScriptClearFieldBits
 * @routine C2:12E7 WorldScriptClearByteBits
 *
 * WHAT IT DOES: Clears bits of a value.
 */
WorldScriptGoes WorldStepClearBits(WorldObject *object, const WorldStep *step)
{
    return change(object, step, now(object, step) & ~step->x);
}

/*
 * @routine C2:1302 WorldScriptCopyFieldToByte
 * @routine C2:131C WorldScriptCopyByteToField
 * @routine C2:1350 WorldScriptCopyByte
 *
 * WHAT IT DOES: Gives a value what another one has.
 */
WorldScriptGoes WorldStepCopy(WorldObject *object, const WorldStep *step)
{
    return change(object, step, WorldValueGet(object, (WorldValue)step->to));
}
