/*
 * event_characters.c: event commands that say who an object is: one of the party's seven, a person or thing, or an
 * enemy. Each gives the object its looks; it begins with its first animation, facing down, solid, and in front of the
 * layers that people stand before.
 */
#include "field/field_events.h"
#include "system/game.h"

/*
 * @routine C0:448D EventLoadCharacterLooks, C0:4557 EventBeginLoading
 * WHAT IT DOES: Gives the object at work its type, the number of who it is, and the looks that go with that.
 * HOW: ObjectPosesRun sees it when an object has got another figure, and makes its pose anew.
 */
static void become(ObjectType type, u8 kind, const FigureLook *look)
{
    enum { IN_FRONT = 2 };
    FieldObject *object = OBJECT_NOW;

    object->type = (u8)type;
    object->out_of_play = false;
    object->kind = kind;
    object->look = *look;
    object->colours = look->colours;
    object->upper_priority = object->lower_priority = IN_FRONT;
    object->animation = 0;
    object->animation_step = 0;
    object->facing = FACE_DOWN;
    object->solid = true;
    ObjectLoadColours(object);
}

/* Where the party came in, and the way it faces there. Two bits of how it came in move it by half a tile. */
static void put_at_entrance(FieldObject *object)
{
    enum { HALF_LEFT = 0x04, HALF_UP = 0x08 };
    u8 facing = game.arrival.facing;

    object_to_tile(object, game.arrival.x, game.arrival.y, facing & HALF_LEFT ? 0x00 : 0x80,
                   facing & HALF_UP ? 0x7F : 0xFF);
    object->facing = facing % FACINGS;
}

/* A follower stands where the leader does, if there is one already, and the trail to follow begins anew. */
static void put_behind_leader(FieldObject *object)
{
    const FieldObject *leader = party_object(0);

    if (field_party.placed != 0) {
        field_party.placed = 2;
        object->pose_ticks = 0;
    }
    for (unsigned member = 0; member < PARTY; member++) {
        field_party.trail_places[member] = 0;
    }
    if (leader == NULL) {
        put_at_entrance(object);
        return;
    }
    object->x = leader->x;
    object->y = leader->y;
    object->step_x = object->step_y = 0;
    object->facing = leader->facing;
}

/*
 * @routine C0:426A EventPlaceCharacter, C0:421A EventLoadCharacterNumber
 * WHAT IT DOES: Makes the object one of the party's seven, and with that the leader or a follower, if the character
 *   goes along, or takes it out of play if not. Which place it has in the party is by the order they march in.
 */
static void place_character(u8 character)
{
    FieldObject *object = OBJECT_NOW;

    if (character < CHARACTERS) {
        field_party.characters[character] = current_object;
        for (unsigned member = 0; member < PARTY; member++) {
            if (game.march[member] != character) {
                continue;
            }
            become((ObjectType)(OBJECT_LEADER + member), character, &character_looks[character]);
            object->keeps_off_closed = object->stops_for_objects = false;
            object->drawing_state = 1;
            object->script_delay = 1;
            field_party.members[member] = current_object;
            if (member == 0) {
                put_at_entrance(object);
            } else {
                put_behind_leader(object);
            }
            return;
        }
    }
    object->out_of_play = true;
    object->kind = character;
}

/*
 * @routine C0:41E4 EventLoadCharacter0
 * WHAT IT DOES: Event command $57: the object is Crono, if he is in the party. The six after it are the same for the
 *   others.
 */
EventNext EventLoadCharacter0(u16 at)
{
    place_character(CRONO);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:41EC EventLoadCharacter1
 * WHAT IT DOES: Event command $5C: Marle.
 */
EventNext EventLoadCharacter1(u16 at)
{
    place_character(MARLE);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:41F4 EventLoadCharacter2
 * WHAT IT DOES: Event command $62: Lucca.
 */
EventNext EventLoadCharacter2(u16 at)
{
    place_character(LUCCA);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:4204 EventLoadCharacter3
 * WHAT IT DOES: Event command $6A: Robo.
 */
EventNext EventLoadCharacter3(u16 at)
{
    place_character(ROBO);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:41FC EventLoadCharacter4
 * WHAT IT DOES: Event command $68: Frog.
 */
EventNext EventLoadCharacter4(u16 at)
{
    place_character(FROG);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:420C EventLoadCharacter5
 * WHAT IT DOES: Event command $6C: Ayla.
 */
EventNext EventLoadCharacter5(u16 at)
{
    place_character(AYLA);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:4214 EventLoadCharacter6
 * WHAT IT DOES: Event command $6D: Magus.
 */
EventNext EventLoadCharacter6(u16 at)
{
    place_character(MAGUS);
    return event_go_on((u16)(at + 1));
}

/*
 * @routine C0:421E EventLoadCharacter
 * WHAT IT DOES: Event command $80: the object is the character whose number is in the command, if that one is in the
 *   party.
 */
EventNext EventLoadCharacter(u16 at)
{
    place_character(EventByte((u16)(at + 1)));
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4476 EventLoadCharacterApart
 * WHAT IT DOES: Event command $81: the object is one of the party's seven characters, whether in the party or not, but
 *   acts apart from it.
 */
EventNext EventLoadCharacterApart(u16 at)
{
    u8 character = EventByte((u16)(at + 1));

    if (character < CHARACTER_LOOKS) {  /* there are looks for the seven alone */
        become(OBJECT_APART, character, &character_looks[character]);
    }
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:4590 EventLoadPerson
 * WHAT IT DOES: Event command $82: the object is a person or a thing out of the table of those who are not enemies.
 */
EventNext EventLoadPerson(u16 at)
{
    u8 person = EventByte((u16)(at + 1));

    become(OBJECT_PERSON, person, &person_looks[person]);
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:46DF EventLoadEnemy
 * WHAT IT DOES: Event command $83: the object is an enemy. Its number, and its place in battles.
 * HOW: The places are counted behind the party's three. With the top bit set the enemy is not dissolved when it is
 *   beaten. One of the very largest has a single pose, which is made here at once.
 */
EventNext EventLoadEnemy(u16 at)
{
    enum { STAYS = 0x80, BATTLE_PLACES = 8 };
    FieldObject *object = OBJECT_NOW;
    u8 enemy = EventByte((u16)(at + 1)), what = EventByte((u16)(at + 2));
    int place = (what & (STAYS - 1)) - PARTY;

    become(what & STAYS ? OBJECT_ENEMY_STAYS : OBJECT_ENEMY, enemy, &enemy_looks[enemy]);
    object->battle_place = place >= 0 && place < BATTLE_PLACES ? (u8)place : NO_OBJECT;
    if (object->look.size == LOOK_HUGE) {
        field_party.large_object = current_object;
        ObjectPoseMake(object);
    }
    return event_go_on((u16)(at + 3));
}
