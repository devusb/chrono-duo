/*
 * event_party.c: event commands for who is in the party.
 *
 * Who is with it at all, active or waiting, is the menu's to keep. The field keeps besides which objects stand for the
 * three who are active (field_party.members).
 */
#include "field/field_colours.h"
#include "field/field_events.h"
#include "field/field_objects.h"
#include "menu/menu.h"

/*
 * @routine C0:388D EventIfAvailable
 * WHAT IT DOES: Command $CF: goes on if a character is with the party, active or waiting, and jumps ahead if not.
 */
EventNext EventIfAvailable(u16 at)
{
    return event_if(MenuIsWithUs(EventByte((u16)(at + 1))), (u16)(at + 2));
}

/*
 * @routine C0:38BE EventMakeAvailable
 * WHAT IT DOES: Command $D0: a character comes to the party, as one of those who wait. The turn ends.
 */
EventNext EventMakeAvailable(u16 at)
{
    MenuJoin(EventByte((u16)(at + 1)));
    return event_stop((u16)(at + 2));
}

/*
 * @routine C0:38D3 EventMakeUnavailable
 * WHAT IT DOES: Command $D1: a character is not with the party any more. The turn ends.
 */
EventNext EventMakeUnavailable(u16 at)
{
    MenuGoAway(EventByte((u16)(at + 1)));
    return event_stop((u16)(at + 2));
}

/*
 * @routine C0:38E8 EventIfInParty
 * WHAT IT DOES: Command $D2: goes on if a character is one of the active three, and jumps ahead if not.
 */
EventNext EventIfInParty(u16 at)
{
    return event_if(MenuIsInParty(EventByte((u16)(at + 1))), (u16)(at + 2));
}

/*
 * @routine C0:3919 EventJoinParty
 * WHAT IT DOES: Command $D3: a character becomes active, and its object follows as the second or the third. The turn
 *   ends.
 * HOW: What kind of object it is stays as it is until its script loads the character again.
 */
EventNext EventJoinParty(u16 at)
{
    u8 character = EventByte((u16)(at + 1));
    u8 object = character < CHARACTERS ? field_party.characters[character] : NO_OBJECT;

    MenuPutInParty(character);
    field_party.placed = 1;
    if (object != NO_OBJECT) {
        field_party.members[field_party.members[1] == NO_OBJECT ? 1 : 2] = object;
    }
    return event_stop((u16)(at + 2));
}

/* ---- who leaves ---- */

/* An object that has a palette number gets the one of its new place. Its colours are its own and stay as they are seen,
   and what a script has begun with them goes on. */
static void change_number(FieldObject *object)
{
    ObjectPalette *own = &object_palettes[object - field_objects];
    ObjectPalette kept = *own;
    unsigned first;

    if (palette_numbers_stay || object->palette_number == NO_PALETTE_NUMBER) {
        return;
    }
    ObjectTakePalette(object);
    *own = kept;
    if (object->palette_number == NO_PALETTE_NUMBER) {
        return;
    }
    first = SPRITE_COLOURS + object->palette_number * 16u;
    field_colours_set((u8)first, kept.meant, 16, true);
    field_colours_set((u8)first, kept.shown, 16, false);
    if (object->colour_effect != NO_COLOUR_EFFECT) {
        MovingColours *move = &moving_colours[object->colour_effect];

        move->first = (u8)(first + move->first % 16);
    }
}

static void change_type(FieldObject *object, ObjectType type)
{
    if (object != NULL) {
        object->type = (u8)type;
        object->out_of_play = false;
        change_number(object);
    }
}

/* Those behind an empty place move up. */
static void move_up(unsigned place)
{
    static const ObjectType types[PARTY] = { OBJECT_LEADER, OBJECT_SECOND, OBJECT_THIRD };

    for (; place < PARTY - 1; place++) {
        field_party.members[place] = field_party.members[place + 1];
        field_party.members[place + 1] = NO_OBJECT;
        change_type(party_object(place), types[place]);
    }
}

/* Looks for the object of a character among the three places; PARTY: it has none. `goes_on` says whether the turn goes
   on after the command: it does when the member that was looked at last is the one who leaves or has a higher
   number. */
static unsigned place_of(u8 character, bool *goes_on)
{
    for (unsigned place = 0; place < PARTY; place++) {
        const FieldObject *member = party_object(place);

        if (member == NULL) {
            continue;
        }
        *goes_on = member->kind >= character;
        if (member->kind == character) {
            return place;
        }
    }
    return PARTY;
}

static EventNext party_done(u16 next, bool goes_on)
{
    return goes_on ? event_go_on(next) : event_stop(next);
}

/*
 * @routine C0:394E EventLeaveParty, C0:39E1 FieldMoveUpSecondPalette, C0:39F4 FieldMoveUpThirdPalette
 * WHAT IT DOES: Command $D4: a character is active no more, and those behind move up. Its object goes on apart from the
 *   party.
 */
EventNext EventLeaveParty(u16 at)
{
    u8 leaving = EventByte((u16)(at + 1));
    bool goes_on = false;
    unsigned place = place_of(leaving, &goes_on);

    if (place < PARTY) {
        FieldObject *object = party_object(place);

        field_party.members[place] = NO_OBJECT;
        change_type(object, OBJECT_APART);
        move_up(place);
    } else if (field_party.members[1] == NO_OBJECT) {
        move_up(1);
    }
    MenuTakeFromParty(leaving);
    return party_done((u16)(at + 2), goes_on);
}

/*
 * @routine C0:3A07 EventDropFromParty
 * WHAT IT DOES: Command $D6: a character is taken out of the party on the field, and nobody moves up.
 */
EventNext EventDropFromParty(u16 at)
{
    u8 leaving = EventByte((u16)(at + 1));
    bool goes_on = false;
    unsigned place = place_of(leaving, &goes_on);

    if (place < PARTY) {
        party_object(place)->type = OBJECT_APART;
        field_party.members[place] = NO_OBJECT;
        game.march[place] = NOBODY;
    }
    return party_done((u16)(at + 2), goes_on);
}

/*
 * @routine C0:3A68 EventEquip
 * WHAT IT DOES: Command $D5: gives a character a piece of equipment to wear. The turn ends.
 */
EventNext EventEquip(u16 at)
{
    MenuEquipForField(EventByte((u16)(at + 2)), EventByte((u16)(at + 1)));
    return event_stop((u16)(at + 3));
}
