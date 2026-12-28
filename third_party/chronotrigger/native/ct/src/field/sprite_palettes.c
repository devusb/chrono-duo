/*
 * sprite_palettes.c: the colours of a place and of those who are in it (field_colours.h).
 *
 * In the original each object that was drawn needed one of the sprites' eight palettes, shared it with whoever had the
 * same colours, and went without when there was none left. Here each has a palette of its own. The number of the one it
 * had, or would have had, is found by the original's rules all the same, because scripts and colour effects mean
 * objects by it.
 */
#include <string.h>

#include "data/field_places_tables.h"
#include "data/field_screen_tables.h"
#include "field/field_colours.h"
#include "system/game.h"

enum {
    FIGURE_FIRST = 1,                   /* a figure's colours in its palette */
    PALETTE_LEADER = 5, PALETTE_SECOND, PALETTE_THIRD
};

ObjectPalette object_palettes[FIELD_OBJECTS];
bool palette_numbers_stay;

/* For everybody who is seen but has no palette number, because they are at the side of a wide picture, off the original's
   screen, or because all numbers are taken: the one that they would have. Whatever changes the colours of that palette
   reaches them by it. Scripts see nothing of it. NO_PALETTE_NUMBER: none is found yet. */
static u8 side_numbers[FIELD_OBJECTS];

/* ---- the place's own ---- */

/*
 * @routine C0:7084 MapLoadColours
 * WHAT IT DOES: Fetches the colours of the place's ground: 15 of each of the palettes 1 to 7. They are shown with the
 *   window's (MapLoadWindowColours).
 */
void MapLoadColours(void)
{
    for (unsigned palette = 0; palette < PLACE_PALETTES; palette++) {
        memcpy(&screen_colours[(palette + 1) * 16 + 1], place_colours[place_record->colours][palette],
               sizeof place_colours[0][0]);
    }
}

/*
 * @routine C0:70E9 MapLoadWindowColours
 * WHAT IT DOES: Fetches the colours of the dialogue window, in the design the player has chosen, and has all colours
 *   shown as they are meant.
 */
void MapLoadWindowColours(void)
{
    enum { GREYS = 1 + DESIGN_COLOURS };

    memcpy(&screen_colours[1], window_design_colours[game.settings.window_design & 7], sizeof window_design_colours[0]);
    screen_colours[GREYS] = 0x0C63;
    screen_colours[GREYS + 1] = 0x18C6;
    screen_colours[GREYS + 2] = 0x739C;
    memcpy(shown_colours, screen_colours, sizeof shown_colours);
    for (unsigned object = 0; object < FIELD_OBJECTS; object++) {
        memcpy(object_palettes[object].shown, object_palettes[object].meant, sizeof object_palettes[object].shown);
    }
}

/* ---- the objects' ---- */

static unsigned number_of(const FieldObject *object) { return (unsigned)(object - field_objects); }
static unsigned first_colour(u8 palette) { return SPRITE_COLOURS + palette * 16u; }

/* An object's own colours as they are in the data. Those that no figure has come from the palette of its number. */
static void load_own(const FieldObject *object)
{
    ObjectPalette *own = &object_palettes[number_of(object)];

    if (object->palette_number != NO_PALETTE_NUMBER) {
        unsigned first = first_colour(object->palette_number);

        memcpy(own->meant, &screen_colours[first], sizeof own->meant);
        memcpy(own->shown, &shown_colours[first], sizeof own->shown);
    }
    memcpy(&own->meant[FIGURE_FIRST], figure_colours[object->colours], sizeof figure_colours[0]);
    memcpy(&own->shown[FIGURE_FIRST], figure_colours[object->colours], sizeof figure_colours[0]);
}

/* The palette of an object's number, which is what scripts can see. */
static void load_numbered(const FieldObject *object)
{
    if (object->palette_number != NO_PALETTE_NUMBER) {
        unsigned first = first_colour(object->palette_number) + FIGURE_FIRST;

        memcpy(&screen_colours[first], figure_colours[object->colours], sizeof figure_colours[0]);
        memcpy(&shown_colours[first], figure_colours[object->colours], sizeof figure_colours[0]);
    }
}

/* If that object has the number; with `sides` also if it is only seen, and would have it. */
static bool has_number(unsigned n, u8 number, bool sides)
{
    const FieldObject *object = &field_objects[n];

    if (object->palette_number != NO_PALETTE_NUMBER) {
        return object->palette_number == number;
    }
    return sides && object->in_picture && side_numbers[n] == number;
}

/*
 * WHAT IT DOES: Gives an object its figure's colours as they are in the data, whatever a fade had made of them, and the
 *   palette of its number too. All who have the same colours by that number get theirs back with it.
 */
void ObjectLoadColours(FieldObject *object)
{
    u8 number = object->palette_number;

    side_numbers[number_of(object)] = NO_PALETTE_NUMBER;
    load_numbered(object);
    load_own(object);
    for (unsigned n = 0; number != NO_PALETTE_NUMBER && n < object_count; n++) {
        const FieldObject *other = &field_objects[n];

        if (other != object && has_number(n, number, true) && other->colours == object->colours) {
            load_own(other);
        }
    }
}

/*
 * @routine C0:7155 ObjectPalettesFree
 * WHAT IT DOES: Takes all palette numbers away, unless a script has given them.
 */
void ObjectPalettesFree(void)
{
    memset(side_numbers, NO_PALETTE_NUMBER, sizeof side_numbers);
    if (palette_numbers_stay) {
        return;
    }
    for (unsigned object = 0; object < FIELD_OBJECTS; object++) {
        field_objects[object].palette_number = NO_PALETTE_NUMBER;
    }
}

/* Whose palette it is: anybody else's who has the number. */
static const FieldObject *holder(const FieldObject *object, u8 palette, bool sides)
{
    for (unsigned n = 0; n < object_count; n++) {
        if (&field_objects[n] != object && has_number(n, palette, sides)) {
            return &field_objects[n];
        }
    }
    return NULL;
}

/* The numbers that an object can have, up to `end`: the party's three have one each, 5 to 7, enemies 1 to 3 and all
   others 0 to 4. */
typedef struct Numbers { u8 first, end; } Numbers;

static const Numbers enemy_numbers = { 1, 4 };

static Numbers numbers_for(const FieldObject *object)
{
    switch (object->type) {
    case OBJECT_LEADER:
    case OBJECT_SECOND:
    case OBJECT_THIRD:
        return (Numbers){ (u8)(PALETTE_LEADER + object->type), (u8)(PALETTE_LEADER + object->type + 1) };
    case OBJECT_ENEMY:
    case OBJECT_ENEMY_STAYS:
        return enemy_numbers;
    default:
        return (Numbers){ 0, PALETTE_LEADER };
    }
}

/*
 * @routine C0:721C ObjectFindPalette, C0:72B4 ObjectFindEnemyPalette, C0:719B ObjectTakeOwnPalette
 * WHAT IT DOES: Finds the palette number for an object: that of somebody with the same colours, or else the first that
 *   nobody has; or NO_PALETTE_NUMBER. `sides` as in has_number: never for a number that scripts can see.
 */
static u8 find_number(const FieldObject *object, Numbers of, bool sides)
{
    u8 found = NO_PALETTE_NUMBER;

    for (u8 palette = of.first; palette < of.end; palette++) {
        const FieldObject *who = holder(object, palette, sides);

        if (who != NULL && who->colours == object->colours) {
            return palette;
        }
        if (who == NULL && found == NO_PALETTE_NUMBER) {
            found = palette;
        }
    }
    return found;
}

/* The object has a number now, or none, and its colours all the same. Who was seen at the side of the picture before, and
   comes to have the number that they were reached by there, keeps the colours that they are seen in. */
static void take_number(FieldObject *object, u8 number)
{
    bool seen = object->pose != NO_POSE && number != NO_PALETTE_NUMBER && side_numbers[number_of(object)] == number;

    object->palette_number = number;
    side_numbers[number_of(object)] = NO_PALETTE_NUMBER;
    load_numbered(object);
    if (!seen) {
        load_own(object);
    }
}

/*
 * @routine C0:7170 ObjectTakePalette, C0:7199 ObjectTakePaletteFirst, C0:7212 ObjectTakePaletteSecond,
 *   C0:7217 ObjectTakePaletteThird
 * WHAT IT DOES: Gives an object that comes onto the screen its colours and a palette number.
 */
void ObjectTakePalette(FieldObject *object)
{
    if (!palette_numbers_stay && !object->out_of_play) {
        take_number(object, find_number(object, numbers_for(object), false));
    }
}

void ObjectFindEnemyPalette(FieldObject *object)
{
    take_number(object, find_number(object, enemy_numbers, false));
}

/*
 * @routine C0:734C ObjectReleasePalette
 * WHAT IT DOES: Takes the palette number of an object that is no longer on the screen. While it is still seen at the side
 *   of the picture it goes on to be reached by that number.
 */
void ObjectReleasePalette(FieldObject *object)
{
    if (!palette_numbers_stay && object->palette_number != NO_PALETTE_NUMBER) {
        side_numbers[number_of(object)] = object->palette_number;
        object->palette_number = NO_PALETTE_NUMBER;
    }
}

/* ---- wherever a colour is ---- */

/* The part of a run that lies in the palette of a number. False: none of it, or there is no number. */
static bool part_of(u8 number, unsigned first, unsigned count, unsigned *from, unsigned *end)
{
    unsigned palette;

    if (number == NO_PALETTE_NUMBER) {
        return false;
    }
    palette = first_colour(number);
    *from = first > palette ? first : palette;
    *end = first + count < palette + 16 ? first + count : palette + 16;
    return *from < *end;
}

static bool is_fade(const MovingColours *move)
{
    return move->kind == COLOURS_LIGHTEN || move->kind == COLOURS_DARKEN || move->kind == COLOURS_LIGHT_WAVE
           || move->kind == COLOURS_DARK_WAVE;
}

/*
 * WHAT IT DOES: The number that an object is reached by: its palette number, or, for one who is seen without any, the one
 *   that it would have on the screen. That is found anew when somebody with other colours has it. Where scripts have
 *   given the numbers nobody would come to have one.
 *   If there is none, a fade takes the last of those that the object could have: nobody is to stay bright where others
 *   darken. Whatever else is done to a palette is meant for those alone who have it by right.
 */
static u8 number_reached(const FieldObject *object, bool fade)
{
    u8 *side = &side_numbers[number_of(object)];
    const FieldObject *who;

    if (object->palette_number != NO_PALETTE_NUMBER) {
        return object->palette_number;
    }
    if (!object->in_picture) {
        return NO_PALETTE_NUMBER;
    }
    who = *side == NO_PALETTE_NUMBER ? NULL : holder(object, *side, true);
    if (who != NULL && who->colours != object->colours) {
        *side = NO_PALETTE_NUMBER;
    }
    if (*side == NO_PALETTE_NUMBER && !palette_numbers_stay && !object->out_of_play) {
        *side = find_number(object, numbers_for(object), true);
    }
    return *side == NO_PALETTE_NUMBER && fade ? (u8)(numbers_for(object).end - 1) : *side;
}

/* The part of a run of colours that an object has in its own palette, as numbers of screen_colours. All who change sprite
   colours find by this whom they reach. False: none of it. */
static bool part_reached(unsigned object, bool fade, unsigned first, unsigned count, unsigned *from, unsigned *end)
{
    return part_of(number_reached(&field_objects[object], fade), first, count, from, end);
}

/* An object that a move is for and that has no number: only its own palette is meant. */
static bool only_its_own(u8 object)
{
    return object < FIELD_OBJECTS && field_objects[object].palette_number == NO_PALETTE_NUMBER;
}

/* A run of colours ends with the last of the 256, or, of one object's, with its palette. */
static unsigned count_within(unsigned first, unsigned count, unsigned end)
{
    return first + count > end ? end - first : count;
}

void field_colours_change(const MovingColours *move, ColourWork *work)
{
    unsigned count = count_within(move->first, move->count, 256);

    if (only_its_own(move->object)) {
        ObjectPalette *own = &object_palettes[move->object];
        unsigned first = move->first % 16;

        work(&own->meant[first], &own->shown[first], count_within(first, count, 16), move, 0);
        return;
    }
    work(&screen_colours[move->first], &shown_colours[move->first], count, move, 0);
    for (unsigned object = 0; object < object_count; object++) {
        unsigned from, end;

        if (part_reached(object, is_fade(move), move->first, count, &from, &end)) {
            ObjectPalette *own = &object_palettes[object];

            work(&own->meant[from % 16], &own->shown[from % 16], end - from, move, from - move->first);
        }
    }
}

void field_colours_turn(const MovingColours *move, ColourTurn *turn, bool back)
{
    unsigned first = move->first;
    unsigned count = move->count + 1u;

    if (only_its_own(move->object)) {
        ObjectPalette *own = &object_palettes[move->object];

        first %= 16;
        count = count_within(first, count, 16);
        turn(&own->meant[first], count, back);
        turn(&own->shown[first], count, back);
        return;
    }
    count = count_within(first, count, 256);
    turn(&screen_colours[first], count, back);
    turn(&shown_colours[first], count, back);
    for (unsigned object = 0; object < object_count; object++) {
        unsigned from, end;

        if (part_reached(object, false, first, count, &from, &end)) {
            ObjectPalette *own = &object_palettes[object];

            turn(&own->meant[from % 16], end - from, back);
            turn(&own->shown[from % 16], end - from, back);
        }
    }
}

void field_colours_set(u8 first, const u16 *colours, unsigned count, bool meant)
{
    count = count_within(first, count, 256);
    memcpy(&(meant ? screen_colours : shown_colours)[first], colours, count * sizeof *colours);
    for (unsigned object = 0; object < object_count; object++) {
        unsigned from, end;

        if (part_reached(object, false, first, count, &from, &end)) {
            ObjectPalette *own = &object_palettes[object];

            memcpy(&(meant ? own->meant : own->shown)[from % 16], &colours[from - first], (end - from) * sizeof *colours);
        }
    }
}

void FieldColoursPut(u8 first, const u16 *colours, unsigned count, u8 object)
{
    if (only_its_own(object)) {
        first %= 16;
        count = count_within(first, count, 16);
        memcpy(&object_palettes[object].meant[first], colours, count * sizeof *colours);
        memcpy(&object_palettes[object].shown[first], colours, count * sizeof *colours);
        return;
    }
    field_colours_set(first, colours, count, true);
    field_colours_set(first, colours, count, false);
}

u16 FieldColourMeant(u8 number)
{
    return screen_colours[number];
}

void FieldColourSet(u8 number, u16 colour, bool meant)
{
    field_colours_set(number, &colour, 1, meant);
}
