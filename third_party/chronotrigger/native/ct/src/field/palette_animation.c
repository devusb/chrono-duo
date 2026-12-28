/*
 * palette_animation.c: the colours that move by themselves (field_colours.h): each slot counts frames, and when its
 * clock comes round the routine of its kind makes a step. Here are the colours that go through pictures of themselves
 * and those that change places; the fades are in colour_fades.c.
 */
#include <string.h>

#include "data/field_moving_tables.h"
#include "field/field.h"
#include "field/field_colours.h"
#include "field/field_map.h"

/*
 * @routine FD:E275 FieldClearPaletteSlots, FD:FFEE FieldClearPaletteSlotsEntry
 * WHAT IT DOES: Stops all moving colours.
 */
void FieldClearMovingColours(void)
{
    for (unsigned slot = 0; slot < MOVING_COLOURS; slot++) {
        moving_colours[slot].kind = COLOURS_REST;
    }
}

/*
 * @routine FD:E292 FieldLoadPaletteAnimations, FD:FFF4 FieldLoadPaletteAnimationsEntry
 * WHAT IT DOES: Gets the moving colours of the place that was just entered ready: the first slots are its own, the
 *   others rest.
 */
void FieldLoadPaletteAnimations(void)
{
    const PlaceColourMove *own = place_moving_colours[place_record->colours];

    for (unsigned slot = 0; slot < MOVING_COLOURS; slot++) {
        moving_colours[slot] = (MovingColours){ .kind = COLOURS_REST, .object = NO_OBJECT };
        if (slot < PLACE_COLOUR_MOVES) {
            moving_colours[slot] = (MovingColours){
                .kind = own[slot].kind, .steps = own[slot].steps, .first = own[slot].first, .count = own[slot].count,
                .frames = own[slot].frames, .pictures = own[slot].pictures, .list = own[slot].list, .object = NO_OBJECT
            };
        }
    }
}

/* A move that has just been filled in: its first step comes after its full number of frames, and nothing is to be seen
   of it before. */
void FieldColourMoveStart(MovingColours *move)
{
    move->clock = 0;
}

/* ---- pictures ---- */

/*
 * @routine FD:E437 FieldColoursInOrder, FD:E485 FieldColoursByList
 * WHAT IT DOES: Shows the next picture of a run of colours: the one of its step, or the one that its list has for the
 *   step.
 */
static void show_picture(const u16 *meant, u16 *shown, unsigned count, const MovingColours *move, unsigned first)
{
    unsigned picture = move->kind == COLOURS_IN_ORDER ? move->step : moving_colour_lists[move->list + move->step];

    (void)meant;
    memcpy(shown, &moving_colour_pictures[move->pictures + picture * move->count + first], count * sizeof *shown);
}

/* ---- turns ---- */

/*
 * @routine FD:E4E8 FieldTurnColoursRight, FD:E532 FieldTurnColoursLeft
 * WHAT IT DOES: Moves the colours of a run one place on, or back; the one that has no place left goes to the other end.
 */
static void turn(u16 *colours, unsigned count, bool back)
{
    if (back) {
        u16 first = colours[0];

        memmove(&colours[0], &colours[1], (count - 1) * sizeof *colours);
        colours[count - 1] = first;
    } else {
        u16 last = colours[count - 1];

        memmove(&colours[1], &colours[0], (count - 1) * sizeof *colours);
        colours[0] = last;
    }
}

/* ---- the frame ---- */

/* The next picture's turn, for those that go through pictures; after the last one the first. */
static void next_step(MovingColours *move)
{
    if (move->kind == COLOURS_IN_ORDER || move->kind == COLOURS_BY_LIST) {
        move->step++;
        if (move->step == move->steps) {
            move->step = 0;
        }
    }
}

/*
 * @routine FD:E39C FieldMoveColours, FD:FFF7 FieldMoveColoursEntry
 * WHAT IT DOES: Moves all colours that move, once a frame. The clocks of the slots that rest go on too.
 */
void FieldMoveColours(void)
{
    for (unsigned slot = 0; slot < MOVING_COLOURS; slot++) {
        MovingColours *move = &moving_colours[slot];

        move->clock++;
        if (move->clock != move->frames) {
            continue;
        }
        move->clock = 0;
        next_step(move);
        switch (move->kind) {
        case COLOURS_REST:
            break;
        case COLOURS_TURN_LEFT:
            field_colours_turn(move, turn, true);
            break;
        case COLOURS_TURN_RIGHT:
            field_colours_turn(move, turn, false);
            break;
        case COLOURS_LIGHTEN:
            FieldLightToLevel(move);
            break;
        case COLOURS_DARKEN:
            FieldDarkToLevel(move);
            break;
        case COLOURS_LIGHT_WAVE:
            FieldLightWave(move);
            break;
        case COLOURS_DARK_WAVE:
            FieldDarkWave(move);
            break;
        default:
            field_colours_change(move, show_picture);
            break;
        }
    }
}
