/* event_player_control.c: event commands that hand a party member over to the player, and what happens to an object the
   player walks into. */
#include "field/field_events.h"

/*
 * @routine C0:31B1 EventPushObject
 * WHAT IT DOES: Pushes an object that can be pushed one tile on, the way the leader faces.
 * HOW: One push at a time, and none if the object's script is at the most urgent level. The tile must lie on the map
 *   and must not be closed to objects. It goes into the game's own little script for stepping to a tile, which the
 *   object runs then.
 */
static void push(u8 number)
{
    static const s8 ways[FACINGS][2] = {
        [FACE_UP] = { 0, -1 }, [FACE_DOWN] = { 0, 1 }, [FACE_LEFT] = { -1, 0 }, [FACE_RIGHT] = { 1, 0 }
    };
    const FieldObject *object = &field_objects[number], *leader = party_object(0);
    const MapLayer *map = &field_map.layers[LAYER_1];
    int column, row;

    if (field_party.push_under_way || object->level == 0 || !object->can_be_pushed || leader == NULL) {
        return;
    }
    column = object_column(object) + ways[leader->facing % FACINGS][0];
    row = object_row(object) + ways[leader->facing % FACINGS][1];
    if (column < 0 || column >= map->columns || row < 0 || row >= map->rows
        || field_map.ground[row][column].closed_to_objects) {
        return;
    }
    script_data[OWN_SCRIPT_PUSH_TILE] = (u8)column;
    script_data[OWN_SCRIPT_PUSH_TILE + 1] = (u8)row;
    EventBeginFunction(number, 0, OWN_SCRIPT_PUSH);
    field_party.push_under_way = true;
}

/*
 * @routine C0:3154 EventTouchObject
 * WHAT IT DOES: The leader has walked into an object: starts the script the object has for that, and may push it
 *   aside.
 * HOW: Nothing happens if the object's functions or its script are switched off, or it is out of play. The function
 *   starts only if the object was at a less urgent level; pushing is tried in any case.
 */
static void touch(u8 number)
{
    enum { TOUCHED = 2 };               /* the function, and its level */
    const FieldObject *object = &field_objects[number];

    if (object->functions_off || object->out_of_play || object->script_off) {
        return;
    }
    if (object->level > TOUCHED) {
        EventBeginFunction(number, TOUCHED, EventFunction(number, TOUCHED));
    }
    push(number);
}

/*
 * @routine C0:3002 EventControl, C0:5B8D ObjectIsOneTouched
 * WHAT IT DOES: Event command $B0: this member of the party is moved by the player from now on: the leader follows the
 *   buttons, the two others follow the leader. While the view goes to a whole tile nothing moves.
 */
EventNext EventControl(u16 at)
{
    FieldObject *object = OBJECT_NOW;

    if (field_view_align != 0 || !object_is_party(object)) {
        return event_stop(at);
    }
    object->steps_left = 1;
    if (object->type != OBJECT_LEADER) {
        PartyFollowerStep(object->type);
        return event_stop(at);
    }
    PartyLeaderStep();
    if (field_party.talk != NO_OBJECT) {
        touch(field_party.talk);
    }
    return event_stop(at);
}

/*
 * @routine C0:2FFD EventControlOnce
 * WHAT IT DOES: Event command $AF: the player moves the party for one frame, and the script goes on after that.
 */
EventNext EventControlOnce(u16 at)
{
    EventControl(at);
    return event_stop((u16)(at + 1));
}
