/*
 * event_layers.c: event commands that work on the map's layers: a piece of the map copied, layers that scroll, and the
 * third layer as the staff's names use it (credits_lines.c writes them).
 */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/* ---- a piece of the map ---- */

static MapCopy copy_named(u16 at)
{
    return (MapCopy){
        .first_column = EventByte((u16)(at + 1)), .first_row = EventByte((u16)(at + 2)),
        .last_column = EventByte((u16)(at + 3)), .last_row = EventByte((u16)(at + 4)),
        .to_column = EventByte((u16)(at + 5)), .to_row = EventByte((u16)(at + 6)), .parts = EventByte((u16)(at + 7))
    };
}

/* The layers whose tiles a copy changes. */
static u8 layers_changed(u8 parts)
{
    u8 layers = parts & (COPY_LAYER_1 | COPY_LAYER_2 | COPY_LAYER_3);

    if (parts & (COPY_SHAPES | COPY_LAYER_1_SET)) {
        layers |= SHOW_1;
    }
    if (parts & (COPY_SHAPES | COPY_LAYER_2_SET)) {
        layers |= SHOW_2;
    }
    return layers;
}

/*
 * @routine C0:3D97 EventCopyMapPiece
 * WHAT IT DOES: Command $E4: copies a rectangle of the map over another part of it, such as an open door over a shut
 *   one. The turn ends.
 * HOW: What of it is on the game's own screen is not drawn: it is seen only once the view has moved away and come back.
 *   Scripts go by that. After a battle the place's own script runs again and may change what is to change before
 *   everybody's eyes only later, with $E5: the bridge under the Dragon Tank is whole until the tank bursts.
 */
EventNext EventCopyMapPiece(u16 at)
{
    MapCopy copy = copy_named(at);

    MapCopyBlock(&copy);
    MapDrawCopyUnseen(&copy, layers_changed(copy.parts));
    return event_stop((u16)(at + 8));
}

/*
 * @routine C0:3DC5 EventCopyMapPieceLater
 * WHAT IT DOES: Command $E5: the same, but the main loop makes the copy when the frame is over, and shows it at once.
 *   The turn ends.
 */
EventNext EventCopyMapPieceLater(u16 at)
{
    map_copy = copy_named(at);
    field_requests.layers_to_redraw = map_copy.parts & (SHOW_1 | SHOW_2 | SHOW_3);
    field_requests.map_copy = true;
    return event_stop((u16)(at + 8));
}

/* ---- scrolling ---- */

/*
 * @routine C0:3DF4 EventScrollLayers
 * WHAT IT DOES: Command $E6: gives some of the three layers a step of their own, across and down, for so many frames,
 *   or for good with 0.
 */
EventNext EventScrollLayers(u16 at)
{
    u8 layers = EventByte((u16)(at + 3));

    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        if (layers & SHOW_1 << layer) {
            field_map.layers[layer].event_x = (s8)EventByte((u16)(at + 1));
            field_map.layers[layer].event_y = (s8)EventByte((u16)(at + 2));
        }
    }
    field_map.event_scroll_frames = EventByte((u16)(at + 4));
    return event_go_on((u16)(at + 5));
}

/*
 * @routine C0:3E30 EventScrollTo
 * WHAT IT DOES: Command $E7: scrolls the view until a tile of the map is at its corner, and waits until it is there.
 */
EventNext EventScrollTo(u16 at)
{
    switch (field_map.goal_state) {
    case SCROLL_NO_GOAL:
        field_map.goal_left = (u8)(EventByte((u16)(at + 1)) * 2);
        field_map.goal_top = (u8)(EventByte((u16)(at + 2)) * 2);
        field_map.goal_state = SCROLL_UNDER_WAY;
        field_party.player_control = false;
        return event_stop(at);
    case SCROLL_UNDER_WAY:
        return event_stop(at);
    default:
        field_map.goal_state = SCROLL_NO_GOAL;
        return event_go_on((u16)(at + 3));
    }
}

/* ---- the staff's names ---- */

/*
 * @routine C0:3E84 EventBeginCredits
 * WHAT IT DOES: Command $29: gets the third layer ready for the staff's names and chooses the text.
 * HOW: The layer stands still and goes round after its first cells: 32 across and 64 down with the top bit of the byte,
 *   else 64 and 32.
 */
EventNext EventBeginCredits(u16 at)
{
    enum { TALL = 0x80, TEXT = 0x7F };
    MapLayer *layer = &field_map.layers[LAYER_3];
    u8 how = EventByte((u16)(at + 1));

    layer->on_its_own = true;
    layer->goes_round = true;
    layer->loop_columns = how & TALL ? 32 : 64;
    layer->loop_rows = how & TALL ? 64 : 32;
    layer->drift_x = layer->drift_y = 0;
    MapLoadOtherLayer3Tiles();
    MapClearLayerPicture(LAYER_3);
    credits.text = how & TEXT;
    credits.text_at = 0;
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:3ED6 EventClearCreditsUpper, C0:3ED8 EventSetCreditsFlags
 * WHAT IT DOES: Command $2A: empties the upper half of the third layer. The turn ends.
 */
EventNext EventClearCreditsUpper(u16 at)
{
    credits.wipe_upper = true;
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3EDE EventClearCreditsLower
 * WHAT IT DOES: Command $2B: empties its lower half. The turn ends.
 */
EventNext EventClearCreditsLower(u16 at)
{
    credits.wipe_lower = true;
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3EE2 EventNextCreditsLine
 * WHAT IT DOES: Command $32: writes the next lines of the staff's names, up to the end of the text. The turn ends.
 */
EventNext EventNextCreditsLine(u16 at)
{
    credits.write_line = true;
    return event_stop((u16)(at + 1));
}

/*
 * @routine C0:3EE6 EventPlaceThirdLayer
 * WHAT IT DOES: Command $2C: puts the third layer at a position, given in tiles of 8 dots. The turn ends.
 */
EventNext EventPlaceThirdLayer(u16 at)
{
    MapLayer *layer = &field_map.layers[LAYER_3];

    layer->rest_x = layer->rest_y = 0;
    layer->x = EventByte((u16)(at + 1)) * 8;
    layer->y = EventByte((u16)(at + 2)) * 8;
    field_screen.scroll_x[LAYER_3] = layer->x;
    field_screen.scroll_y[LAYER_3] = layer->y;
    return event_stop((u16)(at + 3));
}

/*
 * @routine C0:3F12 EventPlaceCreditsLine
 * WHAT IT DOES: Command $2F: sets the column and the row where the next line of the staff's names goes.
 */
EventNext EventPlaceCreditsLine(u16 at)
{
    credits.column = EventByte((u16)(at + 1));
    credits.row = EventByte((u16)(at + 2));
    return event_go_on((u16)(at + 3));
}
