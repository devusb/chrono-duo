/* map_layer_setup.c: where the three layers begin as a place comes up: how large they are, how far the view may go,
   and which part of the place is shown first. */
#include <string.h>

#include "field/field_map.h"
#include "system/game.h"

FieldMap field_map;
WalkStep walk_step;
Arrival exit_taken;
MapCopy map_copy;
u8 field_view_align;

/*
 * @routine C0:7F7E MapClearLayerState
 * WHAT IT DOES: Forgets everything about the layers and their scrolling. That the place has no layer 3 is found out
 *   before this, and stays; so do the switches that are not the layers'.
 */
void MapClearLayerState(void)
{
    memset(field_map.layers, 0, sizeof field_map.layers);
    memset(&walk_step.push_x, 0, offsetof(WalkStep, leader_height));
    field_map.goal_state = SCROLL_NO_GOAL;
    field_map.goal_column_reached = field_map.goal_row_reached = false;
    field_map.goal_left = field_map.goal_top = 0;
    field_map.event_scroll_frames = 0;
    memset(field_screen.scroll_x, 0, sizeof field_screen.scroll_x);
    memset(field_screen.scroll_y, 0, sizeof field_screen.scroll_y);
    memset(field_screen.waves, 0, sizeof field_screen.waves);
    field_screen.wave_line = 0;
}

/* What keeps a tile's number inside a layer of this size. 48 tiles are kept as 64 are. */
static u8 mask_of(u8 size)
{
    return size == 16 ? 15 : size == 32 ? 31 : 63;
}

/*
 * @routine C0:7399 MapSetSizes
 * WHAT IT DOES: Works out what the layers' sizes and the place's record mean for drawing and for scrolling.
 */
void MapSetSizes(void)
{
    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        MapLayer *of = &field_map.layers[layer];

        of->column_mask = mask_of(of->columns);
        of->row_mask = mask_of(of->rows);
        /* the two sizes of a map that the original drew whole */
        of->loop_columns = 64;
        of->loop_rows = 32;
        if (of->columns == 16 && of->rows != 16) {
            of->loop_columns = 32;
            of->loop_rows = 64;
        }
    }
    if (place_record->no_limits) {
        field_map.limits = (ScrollLimits){
            .right = (u8)(field_map.layers[LAYER_1].columns - 1), .bottom = (u8)(field_map.layers[LAYER_1].rows - 1)
        };
    } else {
        field_map.limits = place_record->limits;
    }
}

/* The view's edge, one way, in units of 8 dots: with the player in the middle, unless the limit is nearer. */
static u8 centre_on_player(u8 tile, u8 lowest, u8 highest, u8 length, u8 to_end)
{
    enum { MIDDLE = 8 };

    if (tile <= lowest + MIDDLE) {
        return (u8)(lowest * 2);
    }
    if ((u8)(highest - to_end) < tile) {
        return (u8)((highest + 1) * 2 - length);
    }
    return (u8)((tile - MIDDLE) * 2);
}

/*
 * @routine C0:74A6 MapPlacePicture, C0:7506 MapPlacePictureAcross, C0:7553 MapPlacePictureDown
 * WHAT IT DOES: Chooses the part of the place that is shown as it comes up: the player's tile in the middle, or as near
 *   to it as the limits allow. The layers that go along with the view begin at the same part, one of half speed at half
 *   of it; those that go round begin at their corner.
 */
void MapPlacePicture(void)
{
    enum { TO_RIGHT_EDGE = 8, TO_LOWER_EDGE = 6 };
    u8 left = centre_on_player(game.arrival.x, field_map.limits.left, field_map.limits.right, VIEW_COLUMNS,
    TO_RIGHT_EDGE); u8 top = centre_on_player(game.arrival.y, field_map.limits.top, field_map.limits.bottom, VIEW_ROWS,
    TO_LOWER_EDGE);

    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        MapLayer *of = &field_map.layers[layer];

        if (of->goes_round) {
            of->x = of->y = 0;
        } else {
            /* the view can begin left of the map or above it, where the limits are narrower than the screen */
            of->x = (s8)left < 0 && left >= 0xF0 ? (left - 0x100) * 8 : left * 8;
            of->y = (s8)top < 0 && top >= 0xE0 ? (top - 0x100) * 8 : top * 8;
            if (of->half_speed) {
                /* the original began on a whole map tile across: x is in halves of a dot */
                of->x = ((left >> 1) & ~1) * 8 * 2;
                of->y = (top >> 1) * 8 * 2;
            }
        }
        field_screen.scroll_x[layer] = MapLayerX(of);
        field_screen.scroll_y[layer] = MapLayerY(of);
    }
}

/*
 * @routine C0:74D4 MapRestartLayer1, C0:74E8 MapRestartLayer2, C0:74F7 MapRestartLayer3, C0:74E1
 *   MapPlaceStripsAfterRestart
 * WHAT IT DOES: A layer that goes round by itself begins at its corner again. In the original this also put the others
 *   back to the start of the drawn part of them, where the same tiles were drawn anew; they stand where they stood, so
 *   nothing is to be done for them here.
 */
void MapRestartLayer(unsigned layer)
{
    MapLayer *of = &field_map.layers[layer];

    if (of->goes_round) {
        of->x = of->y = 0;
        field_screen.scroll_x[layer] = field_screen.scroll_y[layer] = 0;
    }
}
