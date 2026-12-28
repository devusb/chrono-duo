/*
 * event_palettes.c: event commands that change colours: another palette number for an object, and the moves of colours
 * that then go on by themselves (palette_animation.c, colour_fades.c).
 */
#include "field/field_colours.h"
#include "field/field_events.h"
#include "field/field_objects.h"

/* The kind, in the high half of a command's second byte, that puts colours down. The others are ColourMove's. */
enum { SET_COLOURS = 8 };
enum {
    FADE_STEP = 8,                      /* how much a script's fade goes on by each time */
    LEVEL_FIXED = 0x80                  /* in the frames of a fade */
};

/*
 * @routine C0:3711 EventObjectPalette
 * WHAT IT DOES: Command $33: gives the object one of the eight palette numbers and loads its colours. From then on the
 *   numbers are the scripts' matter, and nobody gets another one by the game.
 */
EventNext EventObjectPalette(u16 at)
{
    palette_numbers_stay = true;
    OBJECT_NOW->palette_number = EventByte((u16)(at + 1)) & 7;
    ObjectLoadColours(OBJECT_NOW);
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4B2C EventFindPaletteEffect
 * WHAT IT DOES: Looks for a free slot among the moving colours; NULL: all that scripts may use are taken.
 */
static MovingColours *free_slot(void)
{
    for (unsigned slot = 0; slot < EVENT_COLOUR_MOVES; slot++) {
        if (moving_colours[slot].kind == COLOURS_REST) {
            return &moving_colours[slot];
        }
    }
    return NULL;
}

/* A colour of the object's palette, as a number of screen_colours. One without a number is meant by itself: then only
   the colour's place in the palette counts. */
static u8 own_colour(const FieldObject *object, u8 colour)
{
    u8 palette = object->palette_number == NO_PALETTE_NUMBER ? 0 : object->palette_number;

    return (u8)(SPRITE_COLOURS + palette * 16 + colour);
}

/* A fade's strengths, at its start and at its end, are the two halves of a byte, each doubled into a whole one. */
static void begin_fade(MovingColours *slot, u8 kind, u8 first, u8 count, u8 strengths, u8 frames, u8 object)
{
    *slot = (MovingColours){
        .kind = kind >> 4, .parts = kind & 15, .first = first, .count = count, .step = FADE_STEP, .frames = frames,
        .level = (u8)((strengths >> 4) * 0x11), .end_level = (u8)((strengths & 15) * 0x11), .object = object
    };
    if (frames & LEVEL_FIXED) {
        slot->level_fixed = true;
        slot->level = frames;
    }
    FieldColourMoveStart(slot);
}

/* Colours that stand in the script itself. The word at `at` is the length of what is left of the command, itself
   counted in. */
static EventNext set_colours(u16 at, u8 first, u8 object)
{
    u16 colours[256];
    u16 length = EventWord(at);
    unsigned count = length < 2 ? 0 : (length - 2u) / 2;

    count = count < 256 ? count : 256;
    for (unsigned n = 0; n < count; n++) {
        colours[n] = EventWord((u16)(at + 2 + n * 2));
    }
    FieldColoursPut(first, colours, count, object);
    return event_go_on((u16)(at + length));
}

static bool is_fade(u8 kind)
{
    return kind >> 4 == COLOURS_LIGHTEN || kind >> 4 == COLOURS_DARKEN;
}

/* The object's own colours again, if it has begun to turn them. */
static void end_turn(FieldObject *object)
{
    if (object->colour_effect != NO_COLOUR_EFFECT) {
        moving_colours[object->colour_effect].kind = COLOURS_REST;
        object->colour_effect = NO_COLOUR_EFFECT;
        ObjectLoadColours(object);
    }
}

/*
 * @routine C0:4892 EventObjectPaletteEffect
 * WHAT IT DOES: Command $88: starts or stops a move of the object's own colours, or sets some of them.
 * HOW: The second byte is the kind. 0 ends the turn that the object has begun. $20 and $30 let colours change places: a
 *   byte with the first colour within the palette and how far the last one is from it, and one with the frames from
 *   step to step. $40 to $5F are fades, with one byte more between the two, for the strength at the start and at the
 *   end. $80 to $8F set colours from that one on. Any other kind is passed over. When all slots are taken the command
 *   is passed over too, and the object is done for the frame.
 */
EventNext EventObjectPaletteEffect(u16 at)
{
    enum { STOP = 0x00, TURN_LEFT = COLOURS_TURN_LEFT << 4, TURN_RIGHT = COLOURS_TURN_RIGHT << 4 };
    FieldObject *object = OBJECT_NOW;
    u8 kind = EventByte((u16)(at + 1));
    u8 run = EventByte((u16)(at + 2));
    u8 first = own_colour(object, run >> 4);
    MovingColours *slot;

    if (kind == STOP) {
        end_turn(object);
    } else if (kind == TURN_LEFT || kind == TURN_RIGHT) {
        slot = free_slot();
        if (slot == NULL) {
            return event_stop((u16)(at + 4));
        }
        *slot = (MovingColours){
            .kind = kind >> 4, .first = first, .count = run & 15, .frames = EventByte((u16)(at + 3)),
            .object = current_object
        };
        FieldColourMoveStart(slot);
        object->colour_effect = (s8)(slot - moving_colours);
        return event_go_on((u16)(at + 4));
    } else if (is_fade(kind)) {
        slot = free_slot();
        if (slot == NULL) {
            return event_stop((u16)(at + 5));
        }
        begin_fade(slot, kind, first, run & 15, EventByte((u16)(at + 3)), EventByte((u16)(at + 4)), current_object);
        return event_go_on((u16)(at + 5));
    } else if (kind >> 4 == SET_COLOURS) {
        return set_colours((u16)(at + 2), own_colour(object, kind & 15), current_object);
    }
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4A4E EventPaletteEffect
 * WHAT IT DOES: Command $2E: starts a fade of any colours of the screen, or sets some of them.
 * HOW: As the kinds $40 to $5F and $80 of the command for an object's own colours, but the first colour and the number
 *   of colours are bytes of the command.
 */
EventNext EventPaletteEffect(u16 at)
{
    u8 kind = EventByte((u16)(at + 1));
    u8 first = EventByte((u16)(at + 2));

    if (is_fade(kind)) {
        MovingColours *slot = free_slot();

        if (slot == NULL) {
            return event_stop((u16)(at + 6));
        }
        begin_fade(slot, kind, first, EventByte((u16)(at + 3)), EventByte((u16)(at + 4)), EventByte((u16)(at + 5)),
                   NO_OBJECT);
        return event_go_on((u16)(at + 6));
    }
    if (kind >> 4 == SET_COLOURS) {
        return set_colours((u16)(at + 3), first, NO_OBJECT);
    }
    return event_go_on((u16)(at + 2));
}
