/*
 * event_object_walk.c: event commands that make an object go somewhere: to a tile, to another object, to a member of
 * the party.
 *
 * A walk is a row of steps. Each lasts until the object's script has its next turn, and before each the direction is
 * worked out anew. The commands come in three sorts: those that walk turn the object and animate it, those that slide
 * leave its side and its animation alone, and those of a single step last as many frames as the script says, or less
 * when the object is there before.
 */
#include "data/field_numbers_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"

enum {
    SIDESTEP = 0x30,                    /* how far a walker turns aside for somebody in its way */
    TILE_MIDDLE = 0x80, TILE_FOOT = 0xF0,       /* where a walk ends in its tile, in whole dots */
    WHOLE_DOTS = 0xFFF0
};

static TileSpot tile_of(const FieldObject *object)
{
    return (TileSpot){ object_column(object), object_row(object) };
}

/* One direction of the way to a goal that is a tile away at most: a dot nearer, or nothing. */
static s16 dot_towards(u16 own, u16 goal)
{
    if (own == goal) {
        return 0;
    }
    return goal > own ? STEP_DOT : -STEP_DOT;
}

/*
 * @routine C0:305D ObjectStepToMiddle
 * WHAT IT DOES: Brings an object that has reached its goal's tile a dot nearer to the middle of the tile's lower edge.
 *   False: it is there.
 */
static bool ObjectStepToMiddle(FieldObject *object)
{
    object->step_x = dot_towards(object->x & 0xF0, TILE_MIDDLE);
    object->step_y = dot_towards(object->y & 0xF0, TILE_FOOT);
    if (object->step_x == 0 && object->step_y == 0) {
        return false;
    }
    object->steps_left = 1;
    return true;
}

/*
 * @routine C0:30B3 ObjectStepOntoObject
 * WHAT IT DOES: Brings an object that is beside another one a dot nearer to the very same place. False: it is there.
 */
static bool ObjectStepOntoObject(FieldObject *object, const FieldObject *other)
{
    object->step_x = dot_towards(object->x & WHOLE_DOTS, other->x & WHOLE_DOTS);
    object->step_y = dot_towards(object->y & WHOLE_DOTS, other->y & WHOLE_DOTS);
    if (object->step_x == 0 && object->step_y == 0) {
        return false;
    }
    object->steps_left = 1;
    object->walk_state = 1;
    return true;
}

/* A step towards a tile that lasts so many frames, a little aside of the way if somebody stands in it. `turns`: the
   object faces where it goes and is animated. */
static void step_towards(FieldObject *object, TileSpot goal, u8 frames, bool turns)
{
    u8 direction = ObjectDirectionTo(tile_of(object), goal);

    if (turns) {
        object->facing = facing_of_angle[direction];
    }
    if (ObjectFindBlocker(object)) {
        direction = (u8)(direction + SIDESTEP);
        if (turns) {
            object->facing = facing_of_angle[direction];
        }
    }
    object->steps_left = frames;
    object->walk_state = frames;
    ObjectStepOnGround(object, direction);
    if (turns) {
        ObjectAnimateWalk(object);
    }
}

/* A step until the object's script has its next turn. */
static EventNext step_until_turn(u16 at, TileSpot goal, bool turns)
{
    step_towards(OBJECT_NOW, goal, OBJECT_NOW->script_delay, turns);
    return event_stop(at);
}

/* The only step of a command. */
static EventNext step_for_frames(u16 at, TileSpot goal, u8 frames)
{
    OBJECT_NOW->command_under_way = true;
    step_towards(OBJECT_NOW, goal, frames, true);
    return event_stop(at);
}

/* ---- to a tile ---- */

static bool on_tile(const FieldObject *object, TileSpot goal)
{
    return object_column(object) == goal.column && object_row(object) == goal.row;
}

/* On the goal's tile: whether it still has to get to the middle of it. */
static bool still_centring(FieldObject *object)
{
    return object->arrives_mid_tile && ObjectStepToMiddle(object);
}

static TileSpot tile_named(u16 at)
{
    return (TileSpot){ EventByte(at), EventByte((u16)(at + 1)) };
}

static TileSpot tile_in_variables(u16 at)
{
    return (TileSpot){ (u8)*EventVariableAt(at), (u8)*EventVariableAt((u16)(at + 1)) };
}

static EventNext walk_to_tile(u16 at, TileSpot goal, bool turns)
{
    FieldObject *object = OBJECT_NOW;

    if (object->steps_left != 0) {
        return event_stop(at);
    }
    if (!on_tile(object, goal)) {
        return step_until_turn(at, goal, turns);
    }
    if (still_centring(object)) {
        if (turns) {
            ObjectAnimateWalk(object);
        }
        return event_stop(at);
    }
    if (turns) {
        ObjectAnimateStand(object);
    }
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:4F61 EventWalkToTile
 * WHAT IT DOES: Command $96: the object walks to a tile. On it, it may still go to the middle, if its switch for that
 *   is set, and then stands.
 */
EventNext EventWalkToTile(u16 at)
{
    return walk_to_tile(at, tile_named((u16)(at + 1)), true);
}

/*
 * @routine C0:5084 EventWalkToTileByVariables
 * WHAT IT DOES: Command $97: the same, to the tile that two of the script's variables name.
 */
EventNext EventWalkToTileByVariables(u16 at)
{
    return walk_to_tile(at, tile_in_variables((u16)(at + 1)), true);
}

/*
 * @routine C0:5129 EventSlideToTile
 * WHAT IT DOES: Command $A0: the object moves to a tile without turning or walking.
 */
EventNext EventSlideToTile(u16 at)
{
    return walk_to_tile(at, tile_named((u16)(at + 1)), false);
}

/*
 * @routine C0:5191 EventSlideToTileByVariables
 * WHAT IT DOES: Command $A1: the same, to the tile that two of the script's variables name.
 */
EventNext EventSlideToTileByVariables(u16 at)
{
    return walk_to_tile(at, tile_in_variables((u16)(at + 1)), false);
}

/*
 * @routine C0:4FEA EventStepToTile
 * WHAT IT DOES: Command $9A: the object walks towards a tile for so many frames, or until it is there.
 */
EventNext EventStepToTile(u16 at)
{
    FieldObject *object = OBJECT_NOW;
    TileSpot goal = tile_named((u16)(at + 1));

    if (object->command_under_way) {
        if (object->steps_left != 0) {
            return event_stop(at);
        }
    } else if (!on_tile(object, goal)) {
        return step_for_frames(at, goal, EventByte((u16)(at + 3)));
    } else if (still_centring(object)) {
        ObjectAnimateWalk(object);
        return event_stop(at);
    }
    object->command_under_way = false;
    ObjectAnimateStand(object);
    return event_go_on((u16)(at + 4));
}

/* ---- to another object ---- */

static bool within_one(u8 own, u8 goal)
{
    return own == goal || (u8)(own + 1) == goal || (u8)(own - 1) == goal;
}

/* On the same tile or next to each other, slantwise too. */
static bool beside(const FieldObject *object, const FieldObject *other)
{
    return within_one(object_row(object), object_row(other)) && within_one(object_column(object), object_column(other));
}

/* Nobody can walk to an object that is out of play, or to a member that the party does not have: the walk is over. */
static bool can_be_reached(const FieldObject *other)
{
    return other != NULL && !other->out_of_play;
}

static bool still_closing_in(FieldObject *object, const FieldObject *other)
{
    return object->arrives_exactly && ObjectStepOntoObject(object, other);
}

/*
 * @routine C0:5228 EventWalkAfter, C0:52D3 EventSlideAfter
 * WHAT IT DOES: The common part of the commands that go to an object: takes the next step, or ends the walk. It ends
 *   beside the other object, or, if the object's switch for that is set, at the very same place.
 */
static EventNext go_after(u16 at, const FieldObject *other, bool turns)
{
    FieldObject *object = OBJECT_NOW;

    if (object->steps_left != 0) {
        return event_stop(at);
    }
    if (can_be_reached(other)) {
        if (!beside(object, other)) {
            return step_until_turn(at, tile_of(other), turns);
        }
        if (still_closing_in(object, other)) {
            if (turns) {
                ObjectAnimateWalk(object);
            }
            return event_stop(at);
        }
    }
    if (turns) {
        ObjectAnimateStand(object);
    }
    return event_go_on((u16)(at + 2));
}

/*
 * @routine C0:5215 EventWalkToObject
 * WHAT IT DOES: Command $94: the object walks to another one.
 */
EventNext EventWalkToObject(u16 at)
{
    return go_after(at, &field_objects[EventObjectAt((u16)(at + 1))], true);
}

/*
 * @routine C0:5410 EventWalkToMember
 * WHAT IT DOES: Command $95: the object walks to a member of the party.
 */
EventNext EventWalkToMember(u16 at)
{
    return go_after(at, EventMemberAt((u16)(at + 1)), true);
}

/*
 * @routine C0:52C0 EventSlideToObject
 * WHAT IT DOES: Command $9E: the object moves to another one without turning or walking.
 */
EventNext EventSlideToObject(u16 at)
{
    return go_after(at, &field_objects[EventObjectAt((u16)(at + 1))], false);
}

/*
 * @routine C0:54F5 EventSlideToMember
 * WHAT IT DOES: Command $9F: the object moves to a member of the party without turning or walking.
 */
EventNext EventSlideToMember(u16 at)
{
    return go_after(at, EventMemberAt((u16)(at + 1)), false);
}

/*
 * @routine C0:3546 EventFollowObject
 * WHAT IT DOES: Command $B5: the object walks after another one for ever.
 */
EventNext EventFollowObject(u16 at)
{
    (void)EventWalkToObject(at);
    return event_stop(at);
}

/*
 * @routine C0:354F EventFollowMember
 * WHAT IT DOES: Command $B6: the object walks after a member of the party for ever. Unlike $B5 the command is looked at
 *   again in the same turn when the object has arrived.
 */
EventNext EventFollowMember(u16 at)
{
    return (EventNext){ at, EventWalkToMember(at).more };
}

/*
 * @routine C0:536B EventStepAfter
 * WHAT IT DOES: The common part of the two commands that walk towards an object for a number of frames.
 */
static EventNext step_after(u16 at, const FieldObject *other)
{
    FieldObject *object = OBJECT_NOW;

    if (object->command_under_way) {
        if (object->steps_left != 0) {
            return event_stop(at);
        }
        object->command_under_way = false;
        return event_go_on((u16)(at + 3));
    }
    if (can_be_reached(other)) {
        if (!beside(object, other)) {
            return step_for_frames(at, tile_of(other), EventByte((u16)(at + 2)));
        }
        if (still_closing_in(object, other)) {
            ObjectAnimateWalk(object);
            return event_stop(at);
        }
    }
    ObjectAnimateStand(object);
    return event_go_on((u16)(at + 3));
}

/*
 * @routine C0:534A EventStepToObject
 * WHAT IT DOES: Command $98: the object walks towards another one for so many frames, or until it is there.
 */
EventNext EventStepToObject(u16 at)
{
    return step_after(at, &field_objects[EventObjectAt((u16)(at + 1))]);
}

/*
 * @routine C0:550E EventStepToMember
 * WHAT IT DOES: Command $99: the object walks towards a member of the party for so many frames, or until it is there.
 */
EventNext EventStepToMember(u16 at)
{
    return step_after(at, EventMemberAt((u16)(at + 1)));
}

/*
 * @routine C0:5429 EventKeepNearMember, C0:54B6 EventStepAfterMember
 * WHAT IT DOES: Command $8F: the object stays near a member of the party: it walks after it only while it is itself
 *   near the edge of the original's screen or beyond it. Else, or beside the member, it stands and the script goes on.
 */
EventNext EventKeepNearMember(u16 at)
{
    enum { NEAR_LEFT = 1, NEAR_RIGHT = 14, NEAR_TOP = 1, NEAR_FOOT = 13 };
    FieldObject *object = OBJECT_NOW;
    const FieldObject *member = EventMemberAt((u16)(at + 1));

    if (object->steps_left != 0) {
        return event_stop(at);
    }
    if (can_be_reached(member) && !beside(object, member)) {
        u8 column = (u8)(object_column(object) - (MapViewLeft() >> 1));
        u8 row = (u8)(object_row(object) - (MapViewTop() >> 1));

        if (column <= NEAR_LEFT || column >= NEAR_RIGHT || row <= NEAR_TOP || row >= NEAR_FOOT) {
            return step_until_turn(at, tile_of(member), true);
        }
    }
    ObjectAnimateStand(object);
    return event_go_on((u16)(at + 2));
}
